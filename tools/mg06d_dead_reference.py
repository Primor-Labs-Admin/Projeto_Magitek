#!/usr/bin/env python3
"""INT-06D archived Snes9x reference checks (no fresh emulator execution).
Emits only scope counts, addresses, public checkpoint IDs and hashes.
"""
import argparse, ctypes as c, hashlib, json, sys, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from mg06b_victory_reference import raw_wram, CORE_SHA
from mg06b_victory_reference import ANCHOR_SHA, ANCHOR_WRAM
from studio_import import read_rom, SHA
from magitek.native_host import MagitekNativeHost
SCOPE=(0x2f4e,0x2f4f,0x3a42,*range(0x3a74,0x3a7a))
INIT_SCOPE=tuple(i for a,b in ((0x3018,0x3034),(0x3f44,0x3f54),(0x2001,0x200d),(0x3a73,0x3a74),(0x3ed4,0x3ed6)) for i in range(a,b))
START_IDS={'guard_battle_start','lobo_battle_start','third_guard_start','pincer_battle_start'}
def sha(b):return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok:raise RuntimeError(str(msg))
def compare_dead(w,frame):
    n=MagitekNativeHost();n.load_wram(w);n.set_context(4,frame)
    require(n.lib.magitek_battle_update_dead(c.byref(n.state))==1,'UpdateDead refused')
    diff=[hex(i) for i in SCOPE if w[i]!=n.state.wram[i]]
    active=[i for i in range(10) if w[0x3aa0+2*i]&64]
    require(not diff or (active and diff==['0x3a75','0x3a77']),('unexpected divergence',diff,active))
    return dict(scope_bytes=len(SCOPE),scope_mismatches=len(diff),mismatch_addresses=diff,action_active=bool(active))
def compare_init(w,rom):
    n=MagitekNativeHost();n.state.mode=4;n.state.wram[0x11e0:0x11e2]=w[0x11e0:0x11e2]
    f=n.lib.magitek_battle_init_prefix;f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t];f.restype=c.c_int
    require(f(c.byref(n.state),rom,len(rom))==1,'init prefix refused')
    diff=[hex(i) for i in INIT_SCOPE if w[i]!=n.state.wram[i]];require(not diff,('init prefix scope mismatch',diff))
    return dict(scope_bytes=len(INIT_SCOPE),scope_mismatches=len(diff))
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('rom','r04','gd130'):p.add_argument('--'+k,required=True,type=Path)
    p.add_argument('--out',type=Path);a=p.parse_args();rom=read_rom(a.rom)
    cases=[];starts=[]
    with zipfile.ZipFile(a.r04) as z:
        m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified'],'reference provenance')
        for f in m['fixtures']:
            if not f['save_state_path'].startswith('battle/'):continue
            data=z.read('fixtures/r04/'+f['save_state_path']);require(sha(data)==f['hashes']['save_state_path'],'state hash');w=raw_wram(data);require(sha(w)==f['hashes']['wram'],'WRAM hash')
            cases.append(dict(id=f['id'],**compare_dead(w,f['frame'])))
            if f['id'] in START_IDS:starts.append(dict(id=f['id'],**compare_init(w,rom)))
    require(len(cases)==18 and len(starts)==4,'reference set incomplete')
    with zipfile.ZipFile(a.gd130) as z:
        matches=[n for n in z.namelist() if n.endswith('.state') and sha(z.read(n))==ANCHOR_SHA];require(len(matches)==1,'anchor identity')
        w=raw_wram(z.read(matches[0]));require(sha(w)==ANCHOR_WRAM,'anchor WRAM identity');anchor=compare_dead(w,0);require(anchor['scope_mismatches']==0,'anchor mismatch')
    report=dict(reference='hash-verified archived Snes9x 1.63 states; no fresh replay',fresh_emulator_replay=False,core_required_sha256=CORE_SHA,gd210_anchor_recovered=True,gd210_anchor_sha256=ANCHOR_SHA,gd210_anchor_wram_sha256=ANCHOR_WRAM,gd210_anchor_update_dead=anchor,update_dead_cases=cases,init_prefix_cases=starts,update_dead_scope_bytes=sum(x['scope_bytes'] for x in cases),update_dead_scope_mismatches=sum(x['scope_mismatches'] for x in cases),init_prefix_scope_bytes=sum(x['scope_bytes'] for x in starts),init_prefix_scope_mismatches=sum(x['scope_mismatches'] for x in starts),limitation='Five mid-action snapshots contain stale original enemy mask/count; comparison is observational and not an execution of UpdateDead on original at the same instruction boundary.')
    out=json.dumps(report,indent=2)+'\n';print(out,end='')
    if a.out:a.out.write_text(out)
if __name__=='__main__':main()

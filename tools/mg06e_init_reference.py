#!/usr/bin/env python3
"""Compare scoped INT-06E character scalar/AI initialization against archived
Snes9x observations. Does not run the emulator or distribute private data."""
import argparse, ctypes as c, hashlib, json, sys, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from mg06b_victory_reference import raw_wram, CORE_SHA
from mg06b_victory_reference import ANCHOR_SHA, ANCHOR_WRAM
from studio_import import read_rom, SHA
from magitek.native_host import MagitekNativeHost
START_IDS=('guard_battle_start','lobo_battle_start','third_guard_start','pincer_battle_start')
WORDS=(0x3ed8,0x3010,0x3b18,0x3b2c,0x3b40,0x3b54,0x3b68,0x3b7c,0x3bb8,0x3bf4,0x3c08,0x3c1c,0x3c30,0x3ca8)
SCOPE=sorted({a+2*i+j for a in WORDS for i in range(3) for j in range(2)})
AI_SCOPE=tuple(range(0x325c,0x3268))+tuple(range(0x3270,0x327c))
def sha(b):return hashlib.sha256(b).hexdigest()
def require(ok,msg):
    if not ok:raise RuntimeError(str(msg))
def call(n,name,r):
    f=getattr(n.lib,'magitek_battle_'+name);f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t];f.restype=c.c_int
    return f(c.byref(n.state),r,len(r))
def compare(w,r,frame,id):
    n=MagitekNativeHost();n.load_wram(w);n.set_context(4,frame);s=n.state
    s.wram[0x3ed8:0x3ee0]=b'\xff'*8;s.wram[0x3010:0x3018]=b'\xff'*8;s.wram[0x3a8d]=0
    require(call(n,'init_party_props',r)==1,'party projection refused')
    dif=[hex(a) for a in SCOPE if w[a]!=s.wram[a]]
    # Preserve all divergences. These are later snapshots, not instruction-
    # synchronized original LoadCharProp. Do not silently exclude max MP.
    require(not dif or (id!=START_IDS[0] and dif==['0x3c32','0x3c34']),('unexpected party differences',id,dif))
    s.wram[0x325c:0x3268]=b'\xff'*12;s.wram[0x3270:0x327c]=b'\xff'*12
    require(call(n,'init_monster_ai',r)==1,'AI pointer projection refused')
    ai=[hex(a) for a in AI_SCOPE if w[a]!=s.wram[a]];require(not ai,('AI pointer differences',ai))
    rate_scope=[0x3a90]+[a+2*i+j for i in range(10) if w[0x3aa0+2*i]&1 for a,k in ((0x3ac8,2),(0x3add,1)) for j in range(k)]
    require(n.lib.magitek_battle_init_atb_rates(c.byref(s))==1,'ATB rate projection refused')
    rates=[hex(a) for a in rate_scope if w[a]!=s.wram[a]];require(not rates,('ATB rate differences',rates))
    return dict(rate_scope_bytes=len(rate_scope),rate_mismatches=len(rates),id=id,party_scope_bytes=len(SCOPE),party_mismatches=len(dif),party_mismatch_addresses=dif,ai_scope_bytes=len(AI_SCOPE),ai_mismatches=len(ai))
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('rom','r04','anchor'):p.add_argument('--'+k,required=True,type=Path)
    p.add_argument('--out',type=Path);a=p.parse_args();r=read_rom(a.rom);results=[]
    with zipfile.ZipFile(a.r04) as z:
        m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified'],'reference provenance')
        for id in START_IDS:
            f=next(x for x in m['fixtures'] if x['id']==id);data=z.read('fixtures/r04/'+f['save_state_path']);require(sha(data)==f['hashes']['save_state_path'],'state hash');w=raw_wram(data);require(sha(w)==f['hashes']['wram'],'WRAM hash');results.append(compare(w,r,f['frame'],id))
    ss=a.anchor.read_bytes();require(sha(ss)==ANCHOR_SHA and sha(raw_wram(ss))==ANCHOR_WRAM,'GD210 identity')
    out=dict(reference='archived Snes9x observations; no fresh emulator replay',fresh_emulator_replay=False,core_required_sha256=CORE_SHA,gd210_anchor_sha256=ANCHOR_SHA,gd210_anchor_wram_sha256=ANCHOR_WRAM,cases=results,party_scope_bytes=sum(x['party_scope_bytes'] for x in results),party_mismatches=sum(x['party_mismatches'] for x in results),ai_scope_bytes=sum(x['ai_scope_bytes'] for x in results),ai_mismatches=sum(x['ai_mismatches'] for x in results),rate_scope_bytes=sum(x['rate_scope_bytes'] for x in results),rate_mismatches=sum(x['rate_mismatches'] for x in results),limitation='Six temporary-character maximum MP byte differences in later original snapshots. Subsequent command/spell/status setup remains unimplemented. ATB arithmetic tested synthetically, not validated at an original instruction boundary.')
    j=json.dumps(out,indent=2)+'\n';print(j,end='');
    if a.out:a.out.write_text(j)
if __name__=='__main__':main()

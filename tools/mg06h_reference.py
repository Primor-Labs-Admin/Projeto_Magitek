#!/usr/bin/env python3
"""Archived list/enablement observations; no live emulator replay."""
import argparse, ctypes as c, json, zipfile
from pathlib import Path
from mg06g_reference import START_IDS,call,require,raw_wram,CORE_SHA,ANCHOR_SHA,ANCHOR_WRAM,read_rom,SHA,MagitekNativeHost,sha

def compare(w,r,frame,id):
    n=MagitekNativeHost();n.load_wram(w);n.set_context(4,frame);v=n.state.wram
    present=[i for i in range(4) if w[0x3ed8+2*i]!=255]
    # Restore original pre-rotation flags; retain captured learned Lore/Esper
    # entries as INPUT only, since their initialization is not implemented.
    flags=[0x208e + 316*i+4*j+1 for i in present for j in range(79)]
    for a in flags:v[a]=255
    for i in reversed(present):require(n.lib.magitek_battle_update_enabled_magic(c.byref(n.state),i)==1,(id,i))
    flags_result={'bytes':len(flags),'mismatches':[hex(a) for a in flags if v[a]!=w[a]]}
    # Reconstruct all ordinary lists on another copy. Do not count Lore or
    # Esper entry data or state bytes supplied as inputs as reconstructed.
    n.load_wram(w);n.set_context(4,frame);v=n.state.wram
    scopes={'mask':list(range(0x3a20,0x3a28)), 'hands':list(range(0x2b86,0x2bae)), 'inventory':list(range(0x2686,0x2b86)), 'master':list(range(0x3034,0x306a))+list(range(0x3084,0x30ba)), 'ordinary_magic':[0x208e + 316*i+4*(j+1)+k for i in present for j in range(54) for k in (0,2,3)]}
    for addresses in scopes.values():
        for a in addresses:v[a]=w[a]^255
    require(call(n,'init_ordinary_lists',r)==1,id)
    results={k:{'bytes':len(aa),'mismatches':[hex(a) for a in aa if v[a]!=w[a]]} for k,aa in scopes.items()}
    results['enabled_flags']=flags_result
    return dict(id=id,scopes=results)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('rom','r04','anchor'):p.add_argument('--'+k,required=True,type=Path)
    p.add_argument('--out',type=Path);a=p.parse_args();r=read_rom(a.rom);cases=[]
    with zipfile.ZipFile(a.r04) as z:
        m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified'],'provenance')
        for id in START_IDS:
            f=next(x for x in m['fixtures'] if x['id']==id);d=z.read('fixtures/r04/'+f['save_state_path']);require(sha(d)==f['hashes']['save_state_path'],'state hash');w=raw_wram(d);require(sha(w)==f['hashes']['wram'],'WRAM hash');cases.append(compare(w,r,f['frame'],id))
    ss=a.anchor.read_bytes();require(sha(ss)==ANCHOR_SHA and sha(raw_wram(ss))==ANCHOR_WRAM,'GD210 identity')
    out=dict(reference='archived observations only',fresh_emulator_replay=False,gd210_anchor_verified=True,cases=cases,totals={k:{'bytes':sum(x['scopes'][k]['bytes'] for x in cases),'mismatches':sum(len(x['scopes'][k]['mismatches']) for x in cases)} for k in cases[0]['scopes']},limitations='Enabled flags use existing spell IDs, costs and MP; no Lore/Esper list initialization or spell execution. Hand residual fields may differ. No live or whole-machine equivalence.')
    j=json.dumps(out,indent=2)+'\n';print(j,end='');
    if a.out:a.out.write_text(j)
if __name__=='__main__':main()

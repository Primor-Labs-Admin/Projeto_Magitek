#!/usr/bin/env python3
"""Scoped archived R04 projections, no live replay or fixture publication."""
import argparse,ctypes as c,json,zipfile
from pathlib import Path
from mg06e_init_reference import START_IDS,call,require,raw_wram,CORE_SHA,ANCHOR_SHA,ANCHOR_WRAM,read_rom,SHA,MagitekNativeHost,sha

def compare(w,r,frame,id):
 n=MagitekNativeHost();n.load_wram(w);n.set_context(4,frame);s=n.state;v=s.wram
 scopes={'masks':list(range(0x3a20,0x3a28)), 'equipped':[0x2b86+20*h+5*i+j for h in range(2) for i in range(4) if w[0x3ed8+2*i]!=255 for j in range(5)], 'inventory':list(range(0x2686,0x2b86)), 'master':list(range(0x3034,0x306a))+list(range(0x3084,0x30ba)), 'actor_magic':[0x208e+316*i+4*(j+1)+k for i in range(4) if w[0x3ed8+2*i]!=255 for j in range(54) for k in (0,2,3)]}
 for scope in scopes.values():
  for a in scope:v[a]=w[a]^255
 v[0x2e74]=w[0x2e74]^255
 for f in ('init_equip_masks','init_equipped_inventory','init_inventory','init_actor_magic'):require(call(n,f,r)==1,(id,f))
 result={k:{'bytes':len(vv),'mismatches':[hex(a) for a in vv if v[a]!=w[a]]} for k,vv in scopes.items()}
 require(not any(x['mismatches'] for x in result.values()),(id,result));return dict(id=id,scopes=result)

def main():
 p=argparse.ArgumentParser(description=__doc__)
 for k in ('rom','r04','anchor'):p.add_argument('--'+k,required=True,type=Path)
 p.add_argument('--out',type=Path);a=p.parse_args();r=read_rom(a.rom);cases=[]
 with zipfile.ZipFile(a.r04) as z:
  m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified'],'provenance')
  for id in START_IDS:
   f=next(x for x in m['fixtures'] if x['id']==id);d=z.read('fixtures/r04/'+f['save_state_path']);require(sha(d)==f['hashes']['save_state_path'],'state hash');w=raw_wram(d);require(sha(w)==f['hashes']['wram'],'WRAM hash');cases.append(compare(w,r,f['frame'],id))
 ss=a.anchor.read_bytes();require(sha(ss)==ANCHOR_SHA and sha(raw_wram(ss))==ANCHOR_WRAM,'GD210 identity')
 out=dict(reference='archived observations only; no fresh replay',fresh_emulator_replay=False,gd210_anchor_verified=True,cases=cases,totals={k:sum(x['scopes'][k]['bytes'] for x in cases) for k in cases[0]['scopes']},limitations='Occupied hand slots only; ordinary learned spell ID, target, MP only. Runtime disabled flags, esper/lore/Gogo, KO and graphics not validated by these captures.')
 j=json.dumps(out,indent=2)+'\n';print(j,end='');
 if a.out:a.out.write_text(j)
if __name__=='__main__':main()

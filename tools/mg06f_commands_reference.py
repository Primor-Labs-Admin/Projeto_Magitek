#!/usr/bin/env python3
"""Archived R04 command/MP/inventory observations (not live replay).
The item-list projection uses the original last right-hand item's target
property as the input buffer seed; actor masks are pre-existing inputs.
Do not claim validation of the equipped-hand lists or graphics flags.
"""
import argparse,hashlib,json,zipfile
from pathlib import Path
from mg06e_init_reference import (START_IDS,SCOPE,call,require,raw_wram,CORE_SHA,ANCHOR_SHA,ANCHOR_WRAM,read_rom,SHA,MagitekNativeHost)

def sha(b):return hashlib.sha256(b).hexdigest()
def compare(w,r,frame,id):
 n=MagitekNativeHost();n.load_wram(w);n.set_context(4,frame);s=n.state
 s.wram[0x3ed8:0x3ee0]=b'\xff'*8;s.wram[0x3010:0x3018]=b'\xff'*8;s.wram[0x3a8d]=0
 require(call(n,'init_party_props',r)==1,'party props')
 pre=[hex(a) for a in SCOPE if w[a]!=s.wram[a]]
 s.wram[0x202e:0x205e]=b'\xff'*48
 require(call(n,'init_commands',r)==1,'commands')
 post=[hex(a) for a in SCOPE if w[a]!=s.wram[a]]
 cmd=[a for a in range(0x202e,0x2052) if (a-0x202e)%3!=1]
 cmd_dif=[hex(a) for a in cmd if w[a]!=s.wram[a]]
 # Slot 0 is last copied right-hand item. Only the target byte is carried
 # over by LoadItemProp for empty entries; derive it from local item data.
 off=int.from_bytes(bytes(s.wram[0x3010:0x3012]),'little');require(off<37*16 and off%37==0,'slot zero pointer')
 item=s.wram[0x161f+off];require(item!=255,'last right hand seed unavailable')
 s.wram[0x2e74]=r[0x185000+30*item+14];s.wram[0x2686:0x2b86]=b'\xff'*1280
 require(call(n,'init_inventory',r)==1,'inventory')
 inv=[hex(a) for a in range(0x2686,0x2b86) if w[a]!=s.wram[a]]
 require(not(post or cmd_dif or inv),('scope mismatch',id,post,cmd_dif,inv))
 return dict(id=id,party_bytes=len(SCOPE),party_before_mismatches=pre,party_after_mismatches=post,command_bytes=len(cmd),command_mismatches=cmd_dif,inventory_bytes=1280,inventory_mismatches=inv)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for k in ('rom','r04','anchor'):p.add_argument('--'+k,required=True,type=Path)
 p.add_argument('--out',type=Path);a=p.parse_args();r=read_rom(a.rom);results=[]
 with zipfile.ZipFile(a.r04) as z:
  m=json.loads(z.read('fixtures/r04/manifest.json'));require(m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified'],'provenance')
  for id in START_IDS:
   f=next(x for x in m['fixtures'] if x['id']==id);data=z.read('fixtures/r04/'+f['save_state_path']);require(sha(data)==f['hashes']['save_state_path'],'state hash');w=raw_wram(data);require(sha(w)==f['hashes']['wram'],'WRAM hash');results.append(compare(w,r,f['frame'],id))
 ss=a.anchor.read_bytes();require(sha(ss)==ANCHOR_SHA and sha(raw_wram(ss))==ANCHOR_WRAM,'GD210 identity')
 out=dict(reference='archived observations only; no fresh emulator replay',fresh_emulator_replay=False,gd210_anchor_verified=True,cases=results,party_bytes=sum(x['party_bytes'] for x in results),party_before_mismatches=sum(len(x['party_before_mismatches']) for x in results),party_after_mismatches=sum(len(x['party_after_mismatches']) for x in results),command_bytes=sum(x['command_bytes'] for x in results),command_mismatches=sum(len(x['command_mismatches']) for x in results),inventory_bytes=sum(x['inventory_bytes'] for x in results),inventory_mismatches=sum(len(x['inventory_mismatches']) for x in results),limitations='Later observed command IDs and targeting only; disabled flags change later. Actor masks and targeting seed supplied. No equipped hand list, battle spell-list, lethal-action or graphics differential.')
 j=json.dumps(out,indent=2)+'\n';print(j,end='')
 if a.out:a.out.write_text(j)
if __name__=='__main__':main()

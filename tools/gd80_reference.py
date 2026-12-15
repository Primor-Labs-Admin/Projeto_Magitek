#!/usr/bin/env python3
"""Scoped battle-table/ATB differential; reference-conditioned, not battle emulation."""
import argparse, ctypes as c, json
from pathlib import Path
from gd35_extend_bank import sha, read_rom, LibretroHost, observe
from magitek.native_host import MagitekNativeHost

def word(w,p): return int.from_bytes(w[p:p+2],'little')
def run(rom,core,bank,out,report):
 b=read_rom(rom); m=json.loads((bank/'manifest.json').read_text()); assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
 a=next(x for x in m['fixtures'] if x['id']=='bridge_battle_progress'); ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path']
 out.mkdir(parents=True,exist_ok=False); records=[]; counts=dict(unchanged=0,increment_match=0,overflow_match=0,changed_mismatch=0); mismatches=[]; constant_checks=[];table_result=None;monster_checks=[];stats_checks=[]
 n=MagitekNativeHost(); l=n.lib;l.magitek_battle_load_tables.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.c_uint];l.magitek_battle_load_tables.restype=c.c_int
 l.magitek_atb_constant.argtypes=[c.c_uint8]*4;l.magitek_atb_constant.restype=c.c_uint16;l.magitek_atb_add.argtypes=[c.c_uint16,c.c_uint16,c.POINTER(c.c_uint16)];l.magitek_atb_add.restype=c.c_int
 l.magitek_battle_slot.argtypes=[c.c_char_p,c.c_size_t,c.c_uint,c.POINTER(c.c_uint16),c.POINTER(c.c_uint8)];l.magitek_battle_slot.restype=c.c_int
 l.magitek_battle_load_monster_stats.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.c_uint,c.c_uint];l.magitek_battle_load_monster_stats.restype=c.c_int
 route={40:'bridge_atb_first_ticks',120:'bridge_atb_charging',180:'bridge_atb_first_ready'}
 for rep in range(2):
  h=LibretroHost(core)
  try:
   h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=a['frame'];w=h.read_wram();assert sha(w)==a['hashes']['wram']; parent=a['id'];last=0
   if not rep:
    fid=word(w,0x11e0);assert l.magitek_battle_load_tables(c.byref(n.state),b,len(b),fid)==0; nw=bytes(n.state.wram)
    table_result={'formation_id':fid,'formation_bytes_match':sum(x==y for x,y in zip(nw[0x3f44:0x3f54],w[0x3f44:0x3f54])),'formation_bytes_total':16,'auxiliary_bytes_match':sum(x==y for x,y in zip(nw[0x2f48:0x2f4c],w[0x2f48:0x2f4c])),'auxiliary_bytes_total':4}
    for i in range(6):
     mid=c.c_uint16();present=c.c_uint8();assert l.magitek_battle_slot(nw[0x3f44:0x3f54],16,i,c.byref(mid),c.byref(present))==0
     x=2*(i+4); ref=word(w,0x1ff9+x); monster_checks.append(dict(slot=i,id=mid.value,reference_id=ref,present=present.value,reference_present=w[0x3aa0+x]&1,id_match=(mid.value==ref or (mid.value==511 and ref==65535))))
    for i in range(6):
     slot=monster_checks[i];x=2*(i+4)
     if not slot["present"] or slot["id"]>=384:continue
     assert l.magitek_battle_load_monster_stats(c.byref(n.state),b,len(b),i,slot["id"])==0
     fields=[(p,2) for p in (0x1ff9,0x33a8,0x3bb8,0x3d84,0x3d98,0x3bf4,0x3c1c,0x3c08,0x3c30)]+[(p,1) for p in (0x3b68,0x3ca8,0x3b7c,0x3b18,0x3b19,0x3b41)]
     nw=bytes(n.state.wram); stats_checks.append(dict(slot=i,fields=len(fields),mismatches=[hex(p+x) for p,z in fields if nw[p+x:p+x+z]!=w[p+x:p+x+z]]))
    for i in range(10):
     x=2*i
     if not w[0x3aa0+x]&1:continue
     v=l.magitek_atb_constant(w[0x3b19+x],w[0x3ef8+x],i>=4,w[0x3a90]); ref=word(w,0x3ac8+x);constant_checks.append(dict(slot=i,native=v,reference=ref,match=v==ref))
   for frame in range(1,181):
    old=w;h.step((),1);w=h.read_wram()
    if not rep:
     for i in range(10):
      x=2*i
      if not old[0x3aa0+x]&1 or not w[0x3aa0+x]&1:continue
      before=word(old,0x3218+x);after=word(w,0x3218+x);inc=word(old,0x3ac8+x);v=c.c_uint16();overflow=l.magitek_atb_add(before,inc,c.byref(v))
      if before==after:counts['unchanged']+=1
      elif v.value==after:counts['overflow_match' if overflow else 'increment_match']+=1
      else:counts['changed_mismatch']+=1;mismatches.append(dict(frame=frame,slot=i,before=before,after=after,increment=inc,predicted=v.value))
    if frame not in route:continue
    name=route[frame];state=h.save_state();sr=h.read_sram();d=dict(save_state_path=sha(state),sram_path=sha(sr),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
    if rep:assert all(next(r for r in records if r['id']==name)['hashes'][k]==v for k,v in d.items())
    else:
     (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sr);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes());records.append(dict(id=name,parent=parent,frame=h.frame_count,frames=frame-last,inputs=[],phase='battle',ordinary_save_created=False,observation=observe(w,'battle'),save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
    parent=name;last=frame
  finally:h.close()
 assert len({r['hashes']['save_state_path'] for r in records})==len(records)
 (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,scope='emulator snapshots, not ordinary saves',fixtures=records),indent=2)+'\n')
 result=dict(scope='Formation tables, ATB constants and changed gauge arithmetic conditioned on prior reference frame. No scheduler or battle entry.',frames=180,tables=table_result,slots=monster_checks,monster_stats=stats_checks,constants=constant_checks,updates=counts,mismatches=mismatches,fixtures=[r['id'] for r in records]);report.write_text(json.dumps(result,indent=2)+'\n');return result
if __name__=='__main__':
 p=argparse.ArgumentParser();[p.add_argument('--'+x,type=Path,required=True) for x in ('rom','core','bank','out','report')];a=p.parse_args();print(json.dumps(run(a.rom,a.core,a.bank,a.out,a.report),indent=2))

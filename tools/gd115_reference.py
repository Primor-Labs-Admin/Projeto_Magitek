#!/usr/bin/env python3
"""Autonomous clock projection from one verified anchor; no per-frame reseeding."""
import argparse,ctypes as c,json
from pathlib import Path
from gd35_extend_bank import sha,read_rom,LibretroHost,observe
from magitek.native_host import MagitekNativeHost

def run(rom,core,bank,out,report):
 b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256'];a=next(x for x in m['fixtures'] if x['id']=='bridge_atb_first_ticks');ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path'];out.mkdir(parents=True,exist_ok=False)
 n=MagitekNativeHost();n.lib.magitek_battle_clock_prepare_frame.argtypes=[c.c_void_p];n.lib.magitek_battle_clock_prepare_frame.restype=c.c_int
 fields=[0xe,0x3a6c,0x3a3e,0x3a3f]+list(range(0x3218,0x322c))+list(range(0x3aa0,0x3ab4))+[0x3ab5+2*i for i in range(10)]+[0x322c+2*i for i in range(10)]+list(range(0x3a64,0x3a6a))+list(range(0x32cc,0x32e0))+list(range(0x3184,0x3204));matches=0;boundary=None;diff=None;records=[];route={181:'bridge_all_menus_ready',195:'bridge_monster_command_queued',196:'bridge_monster_before_attack',197:'bridge_monster_first_hit',329:'bridge_monster_second_hit',461:'bridge_two_monsters_queued',594:'bridge_fourth_monster_hit'}
 for rep in range(2):
  h=LibretroHost(core)
  try:
   h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=a['frame'];w=h.read_wram();assert sha(w)==a['hashes']['wram'];parent=a['id'];last=0
   if not rep:n.load_wram(w);n.state.mode=4;n.state.frame_count=a['frame']
   for frame in range(1,595):
    if not rep and boundary is None and diff is None:
     rc=n.lib.magitek_battle_clock_prepare_frame(c.byref(n.state))
     if rc not in (0,1,2,6,7):boundary=dict(frame=frame,status=rc)
    h.step((),1);w=h.read_wram()
    if not rep and boundary is None and diff is None:
     delta=[dict(address=hex(p),native=n.state.wram[p],reference=w[p]) for p in fields if n.state.wram[p]!=w[p]]
     if delta:diff=dict(frame=frame,fields=delta)
     else:matches+=1
    if frame not in route:continue
    name=route[frame];state=h.save_state();sr=h.read_sram();d=dict(save_state_path=sha(state),sram_path=sha(sr),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
    if rep:assert all(next(r for r in records if r['id']==name)['hashes'][k]==v for k,v in d.items())
    else:
     (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sr);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes());records.append(dict(id=name,parent=parent,frame=h.frame_count,frames=frame-last,inputs=[],phase='battle',ordinary_save_created=False,observation=observe(w,'battle'),save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
    parent=name;last=frame
  finally:h.close()
 assert len({r['hashes']['save_state_path'] for r in records})==len(records)
 (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,scope='emulator snapshots, no ordinary saves; no input',fixtures=records),indent=2)+'\n')
 result=dict(scope='Autonomous gauge, clock, menu flags and initial monster action preparation; one imported initial WRAM, no per-frame reseeding; no status effects, attack execution or graphics.',matched_frames=matches,compared_byte_offsets=[hex(p) for p in fields],boundary=boundary,first_mismatch=diff,fixtures=[r['id'] for r in records]);report.write_text(json.dumps(result,indent=2)+'\n');return result
if __name__=='__main__':
 p=argparse.ArgumentParser();[p.add_argument('--'+x,type=Path,required=True) for x in ('rom','core','bank','out','report')];a=p.parse_args();print(json.dumps(run(a.rom,a.core,a.bank,a.out,a.report),indent=2))

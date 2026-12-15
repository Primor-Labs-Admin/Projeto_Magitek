#!/usr/bin/env python3
"""Reference continuation and scoped native event comparisons; no ROM modifications."""
from gd35_extend_bank import *
import ctypes as c
from magitek.native_host import MagitekNativeHost
from magitek.libretro_host import BUTTON_BITS
ROUTE={1:'bridge_dialog_ack',16:'bridge_dialog_closed',18:'bridge_party_turn',75:'bridge_npc_action_checkpoint',151:'bridge_battle_request',186:'bridge_battle_enter',240:'bridge_battle_progress'}
FIELDS={'dialog':list(range(0xba,0xbd))+[0xcc,0xd3], 'event':list(range(0xe1,0xe9)), 'party':list(range(0xaf,0xb1))+[0x87c,0x87d,0x87e,0x87f], 'battle_request':list(range(0x11e0,0x11e5))+[0x1fa2,0x1fa3]}
def run(rom,core,bank,out,report):
 b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256'];a=next(x for x in m['fixtures'] if x['id']=='bridge_post_event_right');ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path'];out.mkdir(parents=True,exist_ok=False);rows=[];records=[];first=None;matched=0;pending=None
 for rep in range(2):
  h=LibretroHost(core)
  try:
   h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=a['frame'];w0=h.read_wram();assert sha(w0)==a['hashes']['wram'];parent=a['id'];last=0
   n=MagitekNativeHost();n.load_wram(w0);n.set_context(2,a['frame']);f=n.lib.magitek_step_event_frame;f.argtypes=[c.c_void_p,c.c_uint16,c.c_char_p,c.c_size_t,c.c_uint,c.POINTER(c.c_uint)];f.restype=c.c_int;active=True
   for frame in range(1,241):
    btn=('A',) if frame==1 else ();h.step(btn,1);w=h.read_wram();pc=int.from_bytes(w[0xe5:0xe8],'little')
    if not rep and active:
     count=c.c_uint();rc=f(c.byref(n.state),sum(1<<BUTTON_BITS[k] for k in btn),b,len(b),128,c.byref(count));nw=bytes(n.state.wram);delta={k:[hex(i) for i in offsets if nw[i]!=w[i]] for k,offsets in FIELDS.items() if k!='battle_request'};ok=not any(delta.values());matched+=ok
     if not ok and first is None:first=frame
     row=dict(frame=frame,status=rc,native_pc=hex(int.from_bytes(nw[0xe5:0xe8],'little')),reference_pc=hex(pc),match=ok,differences=delta);rows.append(row)
     if rc==6:
      pending=dict(frame=frame,native_battle_fields=nw[0x11e0:0x11e5].hex(),reference_battle_fields=w[0x11e0:0x11e5].hex(),native_rng=nw[0x1fa2:0x1fa4].hex(),reference_rng=w[0x1fa2:0x1fa4].hex(),native_pc=row['native_pc'],reference_pc=row['reference_pc']);active=False
     elif rc<0 or rc==3:active=False
    if frame not in ROUTE:continue
    name=ROUTE[frame];state=h.save_state();sr=h.read_sram();d=dict(save_state_path=sha(state),sram_path=sha(sr),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()));phase='battle' if w[0x1503]==0xc1 else 'field';obs=observe(w,phase);obs.update(handler_bank=hex(w[0x1503]),event_ptr=pc)
    if rep:assert all(next(x for x in records if x['id']==name)['hashes'][k]==v for k,v in d.items()),name
    else:
     (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sr);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes());records.append(dict(id=name,parent=parent,frame=h.frame_count,relative_frame=frame,inputs=['A'] if last==0 else [],frames=frame-last,phase=phase,ordinary_save_created=False,observation=obs,save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
    parent=name;last=frame
  finally:h.close()
 assert len({r['hashes']['save_state_path'] for r in records})==len(records);assert not {r['hashes']['save_state_path'] for r in records}.intersection(x['hashes']['save_state_path'] for x in m['fixtures'])
 (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,scope='emulator snapshots, not ordinary saves',fixtures=records),indent=2)+'\n');result=dict(scope='Reference-conditioned WRAM; selected dialogue/event/party offsets only, not complete frames; battle stops at request',fields=FIELDS,compared_frames=len(rows),matching_frames=matched,first_difference=first,battle_pending=pending,rows=rows,fixtures=[dict(id=r['id'],frame=r['frame'],phase=r['phase'],pc=hex(r['observation']['event_ptr'])) for r in records]);report.write_text(json.dumps(result,indent=2)+'\n');return {k:v for k,v in result.items() if k!='rows'}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();print(json.dumps(run(a.rom,a.core,a.bank,a.out,a.report),indent=2))

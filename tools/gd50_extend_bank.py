"""Deterministic reference branch; no native-save claims."""
from gd35_extend_bank import *
def run(rom,core,bank,out):
 b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256'];f=next(x for x in m['fixtures'] if x['id']=='bridge_event_settled');ss=(bank/f['save_state_path']).read_bytes();assert sha(ss)==f['hashes']['save_state_path'];out.mkdir(parents=True,exist_ok=False);records=[]
 for rep in range(2):
  h=LibretroHost(core)
  try:
   h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=f['frame'];assert sha(h.read_wram())==f['hashes']['wram'];parent=f['id']
   for i,(name,btn,n) in enumerate([('bridge_post_event_idle',(),60),('bridge_post_event_up',('UP',),32),('bridge_post_event_right',('RIGHT',),32)]):
    h.step(btn,n);w=h.read_wram();s=h.read_sram();state=h.save_state();o=observe(w,'field');d=dict(save_state_path=sha(state),sram_path=sha(s),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
    if rep:assert all(records[i]['hashes'][k]==v for k,v in d.items())
    else:
     (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(s);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes());records.append(dict(id=name,parent=parent,frames=n,inputs=list(btn),frame=h.frame_count,observation=o,save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
    parent=name
  finally:h.close()
 assert len({r['hashes']['save_state_path'] for r in records})==len(records)
 assert not {r['hashes']['save_state_path'] for r in records}.intersection(x['hashes']['save_state_path'] for x in m['fixtures'])
 (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],reference_replays=2,scope='emulator snapshots, not ordinary saves',fixtures=records),indent=2));return records
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();print([(r['id'],r['observation']['active_map'],r['observation']['party_tile'],r['observation']['event_ptr']) for r in run(a.rom,a.core,a.bank,a.out)])

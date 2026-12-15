"""Reference-only continuation of bridge event; two deterministic runs."""
from gd35_extend_bank import *
ROUTE43=[('bridge_event_running',16,0xcc9d34),('bridge_event_return',30,0xca0001),('bridge_event_settled',60,0xca0001)]
def extend(rom,core,bank,out):
 b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256'];f=next(x for x in m['fixtures'] if x['id']=='bridge_event_start');ss=(bank/f['save_state_path']).read_bytes();assert sha(ss)==f['hashes']['save_state_path'];out.mkdir(parents=True,exist_ok=False);records=[]
 for rep in range(2):
  h=LibretroHost(core)
  try:
   h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=f['frame'];assert sha(h.read_wram())==f['hashes']['wram'];parent=f['id']
   for i,(name,n,pc) in enumerate(ROUTE43):
    h.step((),n);w=h.read_wram();s=h.read_sram();state=h.save_state();o=observe(w,'field');assert o['active_map']==39 and o['event_ptr']==pc and o['party_tile']==[30,37];d=dict(save_state_path=sha(state),sram_path=sha(s),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
    if rep:assert all(records[i]['hashes'][k]==v for k,v in d.items())
    else:
     (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(s);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes());records.append(dict(id=name,parent=parent,frames=n,inputs=[],frame=h.frame_count,observation=o,save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
    parent=name
  finally:h.close()
 assert len({r['hashes']['save_state_path'] for r in records})==3
 assert not {r['hashes']['save_state_path'] for r in records}.intersection(x['hashes']['save_state_path'] for x in m['fixtures'])
 (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],reference_replays=2,scope='emulator snapshots, not ordinary saves',fixtures=records),indent=2));return records
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();print([(r['id'],r['frame']) for r in extend(a.rom,a.core,a.bank,a.out)])

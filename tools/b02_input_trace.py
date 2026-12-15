#!/usr/bin/env python3
"""Measure initial movement latency from real saved states; never tune by fixture ID."""
import sys,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from magitek.libretro_host import LibretroHost
from magitek.r04_observe import observe

def sha(b):return hashlib.sha256(b).hexdigest()
def run():
 bank=ROOT/'fixtures/r04'; mf=json.loads((bank/'manifest.json').read_text()); fs={f['id']:f for f in mf['fixtures']}
 rom=ROOT/'rom/ff3_usa_1.0.sfc';core=ROOT/'emu/snes9x_libretro.so';b=rom.read_bytes()
 if sha(b)!=mf['rom_sha256'] or sha(core.read_bytes())!=mf['core_sha256']:raise ValueError('Reference hash mismatch')
 h=LibretroHost(core);h.load_rom(b,str(rom));rows=[]
 try:
  for fid in ('town_control','menu_closed','third_guard_victory','pincer_victory','north_bridge_0027'):
   f=fs[fid];state=(bank/f['save_state_path']).read_bytes()
   if sha(state)!=f['hashes']['save_state_path']:raise ValueError('Fixture hash mismatch')
   h.load_state(state); samples=[]
   for i in range(6):
    w=h.read_wram();o=observe(w,'field');p=int.from_bytes(w[0x803:0x805],'little')
    samples.append({'frame_offset':i,'xy_fixed':o['object_xy_fixed'],'held_direction':w[7],'bg':[w[a] for a in (0x55a,0x55b,0x55c)],'object_collision':w[0x55e],'velocity_y':int.from_bytes(w[0x873+p:0x875+p],'little',signed=True)})
    if i<5:h.step(('UP',),1)
   first=next((s['frame_offset'] for s in samples[1:] if s['xy_fixed']!=samples[0]['xy_fixed']),None)
   rows.append({'id':fid,'idle_frames_before_movement':None if first is None else first-1,'samples':samples})
 finally:h.close()
 return rows
if __name__=='__main__':
 r=run();(ROOT/'reports/b02_input_trace.json').write_text(json.dumps(r,indent=2)+'\n');print([(x['id'],x['idle_frames_before_movement']) for x in r])

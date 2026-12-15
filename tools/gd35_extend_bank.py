#!/usr/bin/env python3
"""Reference-only progression branch from verified R04 north_bridge_crossing.
No cheats, no ROM writes, no claim of ordinary save-point/SRAM creation.
Two deterministic replays compare state, WRAM, SRAM and framebuffer hashes.
"""
from pathlib import Path
import argparse,json,hashlib,sys
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from magitek.libretro_host import LibretroHost
from magitek.r04_observe import observe
from studio_import import read_rom

ROUTE=[('bridge_wall_approach',('UP',),96,(26,42),(26,42),0xca0000,'approach blocked north edge'),
       ('bridge_wall_blocked',('UP',),32,(26,42),(26,42),0xca0000,'held UP against obstruction'),
       ('bridge_east_turn',('RIGHT',),16,(26,42),(27,42),0xca0000,'turn and cached tile lag'),
       ('bridge_north_turn',('UP',),48,(27,39),(27,39),0xca0000,'alternate traversable path'),
       ('bridge_upper_crossing',('RIGHT',),48,(29,39),(30,39),0xca0000,'east crossing with cached tile lag'),
       ('bridge_event_approach',('UP',),32,(30,37),(30,37),0xca0000,'arrival at event trigger'),
       ('bridge_event_start',(),1,(30,37),(30,37),0xcc9d1c,'event pointer advanced on following frame')]
def sha(x):return hashlib.sha256(x).hexdigest()
def run(rom,core,bank,out):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
    anchor=next(f for f in m['fixtures'] if f['id']=='north_bridge_crossing');state=(bank/anchor['save_state_path']).read_bytes();assert sha(state)==anchor['hashes']['save_state_path'];out.mkdir(parents=True,exist_ok=False)
    hashes=[];records=[]
    for repetition in range(2):
        h=LibretroHost(core)
        try:
            h.load_rom(b,str(rom));h.load_state(state);h.frame_count=anchor['frame'];assert sha(h.read_wram())==anchor['hashes']['wram'];parent='r04:'+anchor['id']
            for i,(name,buttons,frames,cached,actual,event,semantic) in enumerate(ROUTE):
                h.step(buttons,frames);wram=h.read_wram();sram=h.read_sram();ss=h.save_state();obs=observe(wram,'field')
                assert obs['active_map']==39 and tuple(obs['party_tile'])==cached and tuple(obs['object_xy_tile'])==actual and obs['event_ptr']==event and not wram[0x84],(name,obs)
                if h.last_frame_rgb is None:raise RuntimeError('missing reference framebuffer')
                digest=dict(save_state_path=sha(ss),sram_path=sha(sram),wram=sha(wram),rgb=sha(h.last_frame_rgb.tobytes()))
                if repetition:
                    assert digest==hashes[i],f'replay mismatch {name}'
                else:
                    hashes.append(digest.copy());(out/(name+'.state')).write_bytes(ss);(out/(name+'.srm')).write_bytes(sram);h.save_screenshot(out/(name+'.png'))
                    digest['reference_screenshot']=sha((out/(name+'.png')).read_bytes())
                    records.append(dict(id=name,origin='real_progression_reference_branch',phase='field',event_active=event!=0xca0000,parent=parent,frame=h.frame_count,inputs=list(buttons),frames=frames,semantic=semantic,save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=digest,observation=obs,z_level=wram[0xb2],ordinary_save_created=False))
                parent=name
        finally:h.close()
    assert len({r['hashes']['save_state_path'] for r in records})==len(records)
    assert not {r['hashes']['save_state_path'] for r in records}.intersection(f['hashes']['save_state_path'] for f in m['fixtures'])
    manifest=dict(schema_version=1,rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=anchor['id'],anchor_state_sha256=anchor['hashes']['save_state_path'],reference_replays=2,fixtures=records,scope='Emulator states of real unmodified reference branch, not native saves or ordinary SRAM save points')
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');return dict(new_fixtures=len(records),verified_replays=2,positions=[dict(id=r['id'],cached=r['observation']['party_tile'],actual=r['observation']['object_xy_tile'],event=hex(r['observation']['event_ptr'])) for r in records])
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();print(json.dumps(run(a.rom,a.core,a.bank,a.out),indent=2))

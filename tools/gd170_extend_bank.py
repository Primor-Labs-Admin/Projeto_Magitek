#!/usr/bin/env python3
"""Capture animation handoff milestones from the GD130 verified anchor.
Reference trace must be reproduced on both passes. No reference bytes are
injected into the native implementation after its initial anchor.
"""
import argparse,json,zipfile
from pathlib import Path
from gd35_extend_bank import sha,read_rom,LibretroHost,observe

ROUTE={397:'bridge_two_enemies_waiting_preparation',460:'bridge_one_prepared_one_waiting',466:'bridge_fourth_enemy_queued_during_hit',565:'bridge_third_attack_cleanup',593:'bridge_fourth_attack_release'}

def run(rom,core,bank,trace,out,prior=()):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text())
    assert sha(b)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
    a=next(x for x in m['fixtures'] if x['id']=='bridge_ordinary_loop_anchor')
    ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path']
    old={x['hashes']['save_state_path'] for x in m['fixtures']}
    for path in prior:
        with zipfile.ZipFile(path) as z:
            name=next(x for x in z.namelist() if x.endswith('/manifest.json') or x=='manifest.json')
            mm=json.loads(z.read(name))
            for x in mm.get('fixtures',[]):
                if 'save_state_path' in x.get('hashes',{}):old.add(x['hashes']['save_state_path'])
    t=trace.read_bytes();size=131072;assert len(t)>=553*size
    out.mkdir(parents=True,exist_ok=False);records=[]
    for rep in range(2):
        h=LibretroHost(core)
        try:
            h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=a['frame'];assert sha(h.read_wram())==a['hashes']['wram'];assert h.read_wram()==t[:size]
            parent=a['id'];last=42
            for f in range(43,595):
                h.step((),1);w=h.read_wram();assert w==t[(f-42)*size:(f-41)*size],(rep,f)
                if f not in ROUTE:continue
                name=ROUTE[f];state=h.save_state();sram=h.read_sram();d=dict(save_state_path=sha(state),sram_path=sha(sram),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
                if rep:
                    assert all(next(x for x in records if x['id']==name)['hashes'][k]==v for k,v in d.items())
                else:
                    assert d['save_state_path'] not in old,(name,'duplicate');old.add(d['save_state_path'])
                    (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sram);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes())
                    records.append(dict(id=name,parent=parent,frame=h.frame_count,relative_frame=f,frames=f-last,inputs=[],phase='battle',ordinary_save_created=False,observation=observe(w,'battle'),save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
                parent=name;last=f
        finally:h.close()
    (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,trace_frames_verified_per_replay=552,trace_sha256=sha(t),scope='Reference snapshots, not ordinary saves',fixtures=records),indent=2)+'\n')
    return dict(new_fixtures=len(records),reference_replays=2,trace_frames_verified_per_replay=552)
if __name__=='__main__':
    p=argparse.ArgumentParser();[p.add_argument('--'+x,type=Path,required=True) for x in ('rom','core','bank','trace','out')];p.add_argument('--prior',type=Path,action='append',default=[]);a=p.parse_args();print(run(a.rom,a.core,a.bank,a.trace,a.out,a.prior))

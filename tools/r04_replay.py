#!/usr/bin/env python3
"""Generate/reverify private R04 reference fixtures, with no ROM redistribution.
The route includes the original cold-boot anchor sequence; saves can be rebuilt
from the user's exact ROM and pinned Libretro core. Branches keep menu tests
separate from campaign progression. A state must match its observed SHA-256.
"""
from __future__ import annotations
import argparse,hashlib,json,os,re,shutil,sys,tempfile
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT))
from magitek.libretro_host import LibretroHost
from magitek.r04_observe import observe

def sha(b):return hashlib.sha256(b).hexdigest()
def filehash(p):return sha(p.read_bytes())
def write_json(p,obj):p.write_text(json.dumps(obj,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
def steps(h,seq):
    for s in seq:
        if not 0 < s['frames'] <= 10000: raise ValueError('Invalid route segment length')
        h.step(tuple(s['buttons']),s['frames']);h.audio_samples.clear()

def replay(plan_file:Path,rom_file:Path,core:Path,out:Path,legacy_root:Path|None=None):
    plan=json.loads(plan_file.read_text()); rom=rom_file.read_bytes()
    if len(rom)!=3145728 or sha(rom)!=plan['rom_sha256']: raise ValueError('ROM revision/hash mismatch')
    if filehash(core)!=plan['core_sha256']: raise ValueError('Reference core hash mismatch')
    out=out.resolve();out.parent.mkdir(parents=True,exist_ok=True)
    if out.exists(): raise FileExistsError(f'Refusing to overwrite {out}')
    stage=Path(tempfile.mkdtemp(prefix='r04-fixtures-',dir=out.parent)); states={}; entries=[]
    try:
        anchor=plan['anchor']; h=LibretroHost(core)
        try:
            h.load_rom(rom,str(rom_file))
            # Always reconstruct cold, even if a legacy save is supplied. Verify it too.
            steps(h,anchor['cold_steps']); b=h.save_state()
            if h.frame_count!=anchor['frame'] or sha(b)!=anchor['sha256']: raise RuntimeError('Cold anchor replay diverged')
            if legacy_root is not None and filehash(legacy_root/anchor['path'])!=anchor['sha256']: raise RuntimeError('Legacy anchor corrupt')
            states['legacy:fx50_narshe_north_advance']=(b,h.frame_count)
            system=h.system_info()
        finally:h.close()
        for branch in plan['branches']:
            parent_state,parent_frame=states[branch['parent']];h=LibretroHost(core)
            try:
                h.load_rom(rom,str(rom_file));h.load_state(parent_state);h.frame_count=parent_frame
                captures={x['after_step']:x for x in branch['captures']}
                for i,s in enumerate(branch['steps'],1):
                    h.step(tuple(s['buttons']),s['frames']);h.audio_samples.clear()
                    if i not in captures:continue
                    cap=captures[i];fid=cap['id'];phase=cap['phase']
                    if not re.fullmatch(r'[a-z0-9_]+',fid) or fid in states:raise ValueError('Invalid/duplicate fixture ID')
                    b=h.save_state();sram=h.read_sram();w=h.read_wram();
                    if sha(b)!=cap['expected_state_sha256']:raise RuntimeError(f'Observed state mismatch: {fid}')
                    if len(sram)!=8192 or len(w)!=131072 or h.last_frame_rgb is None:raise RuntimeError('Missing reference observation')
                    d=stage/phase;d.mkdir(exist_ok=True);sp=d/(fid+'.state');rp=d/(fid+'.srm');pp=d/(fid+'.png')
                    sp.write_bytes(b);rp.write_bytes(sram);h.save_screenshot(pp)
                    o=observe(w,phase);entries.append({'id':fid,'origin':'real_progression','phase':phase,'branch':branch['name'],'parent':branch['parent'],'after_step':i,'frame':h.frame_count,
                        'save_state_path':sp.relative_to(stage).as_posix(),'sram_path':rp.relative_to(stage).as_posix(),'reference_screenshot':pp.relative_to(stage).as_posix(),
                        'hashes':{'save_state_path':sha(b),'sram_path':sha(sram),'reference_screenshot':filehash(pp),'wram':sha(w),'rgb':sha(h.last_frame_rgb.tobytes())},'observation':o})
                    states[fid]=(b,h.frame_count)
            finally:h.close()
        manifest={'schema_version':2,'rom_sha256':plan['rom_sha256'],'core_sha256':plan['core_sha256'],'emulator':system,'route_sha256':filehash(plan_file),'anchor_verified':True,'fixtures':entries}
        write_json(stage/'manifest.json',manifest)
        if out.exists(): raise FileExistsError(out)
        os.rename(stage,out)
        return manifest
    finally:
        if stage.exists():shutil.rmtree(stage)

def verify_bank(bank:Path,rom_file:Path,core:Path):
    m=json.loads((bank/'manifest.json').read_text());rom=rom_file.read_bytes();assert sha(rom)==m['rom_sha256'] and filehash(core)==m['core_sha256']
    rows=[];seen=set(); h=LibretroHost(core)
    try:
        h.load_rom(rom,str(rom_file))
        for f in m['fixtures']:
            if f['id'] in seen:raise ValueError('Duplicate ID')
            seen.add(f['id']); checked={}
            for k in ('save_state_path','sram_path','reference_screenshot'):
                p=(bank/f[k]).resolve();
                if not p.is_relative_to(bank.resolve()):raise ValueError('Unsafe path')
                checked[k]=filehash(p)==f['hashes'][k]
            state=(bank/f['save_state_path']).read_bytes(); outputs=[]; read_ok=[]
            for _ in range(2):
                h.load_state(state);h.frame_count=f['frame'];w=h.read_wram();
                read_ok.append(sha(w)==f['hashes']['wram'] and sha(h.read_sram())==f['hashes']['sram_path'] and observe(w,f['phase'])==f['observation'])
                h.step((),10);outputs.append((sha(h.save_state()),sha(h.read_wram()),sha(h.read_sram()),sha(h.last_frame_rgb.tobytes()),sha(np.asarray(h.audio_samples,dtype='<i2').tobytes())))
            rows.append({'id':f['id'],'files_match':all(checked.values()),'restore_observation_match':all(read_ok),'repeat_10_frames':outputs[0]==outputs[1],'components':['state','wram','sram','video','audio']})
    finally:h.close()
    return {'total':len(rows),'files_match':sum(x['files_match'] for x in rows),'restore_observation_match':sum(x['restore_observation_match'] for x in rows),'repeat_10_frames':sum(x['repeat_10_frames'] for x in rows),'rows':rows}

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,default=ROOT/'rom/ff3_usa_1.0.sfc');p.add_argument('--core',type=Path,default=ROOT/'emu/snes9x_libretro.so');p.add_argument('--route',type=Path,default=ROOT/'fixtures/r04_route.json');p.add_argument('--out',type=Path,default=ROOT/'fixtures/r04');p.add_argument('--legacy-root',type=Path);p.add_argument('--verify-only',action='store_true');p.add_argument('--report',type=Path,default=ROOT/'reports/r04_replay.json');a=p.parse_args()
    if not a.verify_only: replay(a.route,a.rom,a.core,a.out,a.legacy_root)
    report=verify_bank(a.out,a.rom,a.core);a.report.parent.mkdir(parents=True,exist_ok=True);write_json(a.report,report);print({k:v for k,v in report.items() if k!='rows'});sys.exit(0 if all(report[k]==report['total'] for k in ('files_match','restore_observation_match','repeat_10_frames')) else 1)

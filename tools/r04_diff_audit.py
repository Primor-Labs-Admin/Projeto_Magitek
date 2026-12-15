#!/usr/bin/env python3
"""Actual reference-vs-C99 differential probes. No full-equivalence claim.
Each case starts from a visually verified reference FIELD state. A mismatch
is recorded as a regression target, not suppressed. Menu/battle simulation
is not implemented and intentionally not awarded coverage.
"""
from __future__ import annotations
import argparse,hashlib,json,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from magitek.libretro_host import LibretroHost
from magitek.native_host import MagitekNativeHost
from magitek.r04_observe import observe
from magitek.r04_compare import compare_snapshots

def sha(b):return hashlib.sha256(b).hexdigest()
CASES=[('town_control',('UP',),32,'straight_path'),('menu_closed',('UP',),32,'straight_path'),('third_guard_victory',('UP',),32,'straight_path'),('pincer_victory',('UP',),32,'straight_path'),('north_bridge_0027',('UP',),32,'bridge'),('town_border',('UP',),32,'map_transition'),('town_guard_approach',('UP',),96,'event_trigger')]

def scope(w,active_map,party_tile,phase='field'):
    o=observe(w,phase)
    return {'maps':active_map,'position':party_tile,'movement':{'object_xy_fixed':o.get('object_xy_fixed'),'steps':o['saved_steps']},'inventory':o['saved_inventory'],'character_states':o['saved_characters']}

def run(rom,core,bank):
    manifest=json.loads((bank/'manifest.json').read_text()); b=rom.read_bytes();assert sha(b)==manifest['rom_sha256'];assert sha(core.read_bytes())==manifest['core_sha256'];fs={f['id']:f for f in manifest['fixtures']};h=LibretroHost(core);rows=[]
    try:
        h.load_rom(b,str(rom));
        for fid,buttons,frames,kind in CASES:
            fx=fs[fid];assert fx['phase']=='field';state=(bank/fx['save_state_path']).read_bytes();assert sha(state)==fx['hashes']['save_state_path'];h.load_state(state);h.frame_count=fx['frame'];w0=h.read_wram();ref0=observe(w0,'field');n=MagitekNativeHost();n.load_wram(w0);n.load_sram(h.read_sram());n.set_context(2,fx['frame']);
            before=n.snapshot();assert before['maps']==ref0['active_map'] and list(before['position'])==ref0['party_tile']
            h.step(buttons,frames);n.step(buttons,frames);wr=h.read_wram();wn=bytes(n.state.wram);r=observe(wr,'field');ns=n.snapshot();
            # Raw field data is valid only while still in field. If reference crossed to an
            # event/load or non-field mode, mark it incomplete rather than decode battle RAM.
            field_stable=(r['event_ptr']==0xca0000 and wr[0x84]==0 and r['active_map']>=3)
            ref=scope(wr,r['active_map'],r['party_tile']) if field_stable else {}
            nat=scope(wn,ns['maps'],list(ns['position']) if ns['position'] is not None else None)
            comp=compare_snapshots(fid,ref,nat,required_dimensions=('maps','position','movement','inventory','character_states'))
            rows.append({'id':fid,'case':kind,'buttons':list(buttons),'frames':frames,'scope':'partial field transition; no collision/event/render/audio equivalence','start':ref0['party_tile'],'reference_after_raw':{'map':r['active_map'],'tile':r['party_tile'],'event_ptr':r['event_ptr'],'map_loading':wr[0x84]},'reference_field_stable':field_stable,'comparison':comp})
    finally:h.close()
    return {'cases':len(rows),'scoped_matches':sum(x['comparison']['status']=='match' for x in rows),'divergent':sum(x['comparison']['status']=='divergent' for x in rows),'incomplete':sum(x['comparison']['status']=='incomplete' for x in rows),'rows':rows}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,default=ROOT/'rom/ff3_usa_1.0.sfc');p.add_argument('--core',type=Path,default=ROOT/'emu/snes9x_libretro.so');p.add_argument('--bank',type=Path,default=ROOT/'fixtures/r04');p.add_argument('--report',type=Path,default=ROOT/'reports/r04_native_diff.json');a=p.parse_args();r=run(a.rom,a.core,a.bank);a.report.write_text(json.dumps(r,indent=2)+'\n');print({k:v for k,v in r.items() if k!='rows'});print([(x['id'],x['comparison']['status'],[d['dimension'] for d in x['comparison']['divergences']]) for x in r['rows']])

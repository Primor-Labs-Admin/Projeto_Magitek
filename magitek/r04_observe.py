# SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md
"""Read FF3 USA 1.0 WRAM with explicit, independently established phase.
Offsets: upstream/ff6/notes/{field,battle}-ram.txt and field/reset.asm.
This module decodes state; it does NOT simulate game logic or infer the phase.
"""
from __future__ import annotations

MODES = {'boot': 0, 'title': 1, 'field': 2, 'menu': 3, 'battle': 4, 'cutscene': None}

def le(w, p, n=2): return int.from_bytes(w[p:p+n], 'little')

def observe(w: bytes, phase: str) -> dict:
    if len(w) != 0x20000: raise ValueError('Exact 128 KiB WRAM required')
    if phase not in MODES: raise ValueError('Unknown phase')
    if phase in ('boot','title'): return {'phase': phase}
    # Save-data block is NOT live battle data. Mark it explicitly.
    inv=[{'slot':i,'id':w[0x1869+i],'qty':w[0x1969+i]} for i in range(256)
         if w[0x1869+i]!=0xff and w[0x1969+i]!=0]
    chars=[]
    for i in range(16):
        p=0x1600+37*i
        if w[p]==0xff: continue
        chars.append({'slot':i,'actor':w[p],'flags':w[0x1850+i], 'level':w[p+8],
            'hp':le(w,p+9),'max_hp_base':le(w,p+11)&0x3fff,
            'mp':le(w,p+13),'max_mp_base':le(w,p+15)&0x3fff,
            'xp':le(w,p+17,3),'status1':w[p+20],'status4':w[p+21],
            'esper':w[p+30], 'equipment':list(w[p+31:p+37])})
    out={'phase':phase,'saved_map_word':le(w,0x1f64), 'saved_gil':le(w,0x1860,3),
         'saved_steps':le(w,0x1866,3),'saved_inventory':inv,'saved_characters':chars,
         'saved_rng_index':w[0x1f6d], 'saved_event_flags':w[0x1dc9:0x1e1d].hex()}
    if phase in ('field','cutscene'):
        ptr=le(w,0x803); out.update(active_map=le(w,0x82)&0x3ff,
            party_tile=[w[0xaf],w[0xb0]],saved_scroll=list(w[0x1f66:0x1f68]),
            saved_facing=w[0x1f68],party_object_offset=ptr, event_ptr=le(w,0xe5,3))
        # 48 actor/NPC records; special camera and sentinel not a controllable party object.
        if ptr%41==0 and ptr<48*41:
            out['object_xy_fixed']=[le(w,0x869+ptr,3),le(w,0x86c+ptr,3)]
            out['object_facing']=w[0x87f+ptr]
            out['object_xy_tile']=[v>>12 for v in out['object_xy_fixed']]
        else: out['object_xy_fixed']=out['object_facing']=out['object_xy_tile']=None
    if phase=='battle':
        # Battle targets: 4 party + 6 monsters, 2-byte index stride, $3AA0 bit 0 = present.
        out['live_battle_targets']=[{'slot':i,'hp':le(w,0x3bf4+2*i),'mp':le(w,0x3c08+2*i),
            'max_hp':le(w,0x3c1c+2*i),'max_mp':le(w,0x3c30+2*i),
            'atb_remaining':le(w,0x3218+2*i)} for i in range(10) if w[0x3aa0+2*i]&1]
    return out

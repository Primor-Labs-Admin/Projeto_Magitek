#!/usr/bin/env python3
"""Reproducible scoped player-command/physical-hit comparison, USA 1.0.
The natural case uses controller input only; the Fight case explicitly alters
four initial WRAM bytes in a later queued Magitek action. No ROM modification.
No private payload is emitted. Reference timings are not inputs to the native
scheduler. Each case imports its own pre-action state and checks fixed scopes.
"""
import argparse, ctypes as c, json, hashlib
from pathlib import Path
from gd130_reference import Hit, load, delta, hit_fields
from magitek.libretro_host import LibretroHost, RETRO_MEMORY_SYSTEM_RAM
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom, SHA
from import_shared_assets import build_pack

CORE_SHA='370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3'
ANCHOR_SHA='1bad5ed24f5ff5c61c3ca18d0d1ee362b0576e2099ae167c729ee5f1d9a70415'
ANCHOR_WRAM='4d720faddea0ea06868ffef32e781356500ed3fac5feccd72932a08e20a3b657'
# S4035/S3831/S4419: command buffer, free/list arrays, prep ring, cursors,
# actor flags/wait, selected command, target, graphics producer metadata.
COMMAND_RANGES=((0x2bae,0x2bce),(0x3184,0x3204),(0x32cc,0x32e0),
    (0x3420,0x3720),(0x3720,0x3820),(0x3a64,0x3a6b),(0x3aa0,0x3ab4),
    (0x322c,0x3240),(0x3e4c,0x3e60),(0x3a7a,0x3a7c),(0xb8,0xba),
    (0x3a4a,0x3a4b),(0x7b80,0x7b81),(0xb1,0xb2),(0x3410,0x3411))
COMMAND_SCOPE=sorted({x for a,b in COMMAND_RANGES for x in range(a,b)})
HIT_SCOPE=hit_fields()

def sha(b):return hashlib.sha256(b).hexdigest()

def require(ok, message):
    if not ok:raise RuntimeError(str(message))

def api(n):
    signatures={'player_submit':[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16],
        'get_player_actions':[c.c_void_p], 'player_prepare':[c.c_void_p,c.c_char_p,c.c_size_t],
        'player_hit_frame':[c.c_void_p,c.c_char_p,c.c_size_t,c.POINTER(Hit)]}
    for name,args in signatures.items():
        f=getattr(n.lib,'magitek_battle_'+name);f.argtypes=args;f.restype=c.c_int
    return n.lib

def evaluate(pre,post,frame,scope,data,command):
    n=MagitekNativeHost();load(n,pre,frame-1);l=api(n);p=c.byref(n.state)
    if command:
        require(l.magitek_battle_player_submit(p,2,0x1d,0,0x0200)==1,'submit')
        require(l.magitek_battle_get_player_actions(p)==1,'consume')
        require(l.magitek_battle_player_prepare(p,data,len(data))==1,'prepare')
        result={'actor':2,'command':0x1d,'attack':0x83,'targets':0x0200}
    else:
        o=Hit();require(l.magitek_battle_player_hit_frame(p,data,len(data),c.byref(o))==1,'player hit')
        result={k:getattr(o,k) for k,_ in Hit._fields_}
        require((o.targets,o.base_damage,o.damage,o.hp_before,o.hp_after,o.rng_calls)==(0x0200,72,51,115,64,4),result)
    diff=delta(n,post,scope);require(not diff,diff)
    changes=[i for i,(a,b) in enumerate(zip(pre,n.state.wram)) if a!=b]
    diff=delta(n,post,changes);require(not diff,('native changes',diff))
    rec={'relative_frame':frame,'scope_bytes':len(scope),'scope_mismatches':0,
        'native_changed_bytes':len(changes),'native_changed_mismatches':0,
        'full_wram_mismatches':sum(a!=b for a,b in zip(n.state.wram,post)),
        'pre_sha256':sha(pre),'post_sha256':sha(post),'result':result}
    return rec,bytes(n.state)

def run(rom,core,anchor):
    r=read_rom(rom);ss=anchor.read_bytes()
    require(sha(r)==SHA,'ROM identity');require(sha(core.read_bytes())==CORE_SHA,'core identity');require(sha(ss)==ANCHOR_SHA,'anchor identity')
    pack=build_pack(r);runs=[]
    for rep in range(2):
        h=LibretroHost(core)
        try:
            h.load_rom(r);h.load_state(ss);require(sha(h.read_wram())==ANCHOR_WRAM,'anchor WRAM')
            # Replay original control, not scripted WRAM action injection.
            for f in range(42,188):
                pre=h.read_wram();h.step(('A',) if (f-42)%8==0 else (),1)
            post=h.read_wram();require(post[0x2bae:0x2bb6]==bytes((255,29,0,0,2,255,0,0)),'natural record')
            command,s1=evaluate(pre,post,188,COMMAND_SCOPE,r,True)
            command2,s2=evaluate(pre,post,188,COMMAND_SCOPE,pack,True)
            require(command==command2 and s1==s2,'command MGAS equivalence')
            for f in range(188,364):h.step((),1)
            pre=h.read_wram();x=4;lst=pre[0x32cc+x]
            require(lst==127 and pre[0x3420+2*lst:0x3422+2*lst]==bytes((0x1d,0x83)) and pre[0x3ee4+x]==8,'queued Magitek precondition')
            patch={0x3420+2*lst:0,0x3421+2*lst:255,0x3ee4+x:0,0x3e60+x:0}
            ptr=h.lib.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);require(ptr,'WRAM pointer')
            for k,v in patch.items():c.c_uint8.from_address(ptr+k).value=v
            pre=h.read_wram();require(all(pre[k]==v for k,v in patch.items()),'controlled initial patch')
            h.step((),1);post=h.read_wram()
            fight,s1=evaluate(pre,post,365,HIT_SCOPE,r,False)
            fight2,s2=evaluate(pre,post,365,HIT_SCOPE,pack,False)
            require(fight==fight2 and s1==s2,'hit MGAS equivalence')
            fight['controlled_initial_patch']={hex(k):v for k,v in patch.items()}
            runs.append({'command':command,'fight':fight})
        finally:h.close()
    require(runs[0]==runs[1],'reference reproducibility')
    return {'revision':'MGAS-INT-02','rom_sha256':SHA,'core_sha256':CORE_SHA,'anchor_sha256':ANCHOR_SHA,
        'anchor_relative_frame':42,'repetitions':2,'native_data_sources':['ROM','MGAS'],
        'command_scope_offsets':[hex(x) for x in COMMAND_SCOPE],'hit_scope_offsets':[hex(x) for x in HIT_SCOPE],
        'limitations':'Two independent pre-action WRAM imports; not whole-battle, full-WRAM or renderer validation. Fight is controlled, not natural gameplay.',**runs[0]}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ('rom','core','anchor','report'):p.add_argument('--'+arg,type=Path,required=True)
    a=p.parse_args();result=run(a.rom,a.core,a.anchor)
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:v for k,v in result.items() if not k.endswith('_offsets')},indent=2))

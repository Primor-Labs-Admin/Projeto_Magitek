#!/usr/bin/env python3
"""GD130: verify a real physical hit and autonomous ordinary battle loop.
No per-frame WRAM reseed. Start after graphical intro/menu setup (relative 42).
The hit ends mid-action. The separate finish test uses a new snapshot (298) and
an explicit animation-complete signal, not a guessed renderer duration.
Reference files remain private; only metrics and hashes go in source release.
"""
import argparse, ctypes as c, json
from pathlib import Path
from gd35_extend_bank import sha, read_rom, LibretroHost, observe
from magitek.native_host import MagitekNativeHost

class Hit(c.Structure):
    _fields_ = [(n,c.c_uint16) for n in ('targets','base_damage','damage','hp_before','hp_after')] + [(n,c.c_uint8) for n in ('actor','attack','hit_rate','hit_roll','critical_roll','variance_roll','rng_calls')]

def api(n):
    for name in ('magitek_battle_monster_hit_frame','magitek_battle_ordinary_frame'):
        f=getattr(n.lib,name);f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.POINTER(Hit)];f.restype=c.c_int
    f=n.lib.magitek_battle_finish_ordinary_hit;f.argtypes=[c.c_void_p,c.c_uint];f.restype=c.c_int
    return n.lib

def fields():
    # Fixed structural scope, not selected based on observed mismatches.
    return sorted(set([0xe,0xbe,0x3a6c,0x3a3e,0x3a3f,0x3a91,0x3a44,0x3a45,0x3a7a,0x3a7b,0x3a7c,0x3a7d]
        + list(range(0x3218,0x322c)) + list(range(0x3aa0,0x3ab4)) + [0x3ab5+2*i for i in range(10)]
        + [0x322c+2*i for i in range(10)] + list(range(0x3a64,0x3a6a)) + list(range(0x32cc,0x32e0))
        + list(range(0x3184,0x3204)) + list(range(0x3adc,0x3b04)) + list(range(0x3dc0,0x3dd4))
        + list(range(0x3e4c,0x3e60)) + list(range(0x3bf4,0x3c08))))

def hit_fields():
    # Extend the clock scope with combat records written by this implementation.
    return sorted(set(fields()+[0x3ec9,0x3a4c,0x3a82,0x3a83]+list(range(0x3a30,0x3a32))
        +list(range(0x3a4e,0x3a50))+list(range(0x3ab4,0x3ac8)) + list(range(0x3204,0x3218))
        +[base+2*i for base in (0x327c,0x3290,0x32a5,0x32e0,0x3d48,0x3d5d) for i in range(10)]))

def delta(n,w,offsets):
    return [dict(offset=hex(p),native=n.state.wram[p],reference=w[p]) for p in offsets if n.state.wram[p]!=w[p]]

def load(n,w,frame):
    n.load_wram(w);n.set_context(4,frame)

def run(rom,core,bank,gd115,out,report,prior_banks=()):
    b=read_rom(rom);m=json.loads((bank/'manifest.json').read_text());p=json.loads((gd115/'manifest.json').read_text())
    assert sha(b)==m['rom_sha256']==p['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']==p['core_sha256']
    a=next(x for x in m['fixtures'] if x['id']=='bridge_atb_first_ticks');ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path']
    old_hashes=set()
    for d in (bank,gd115,*prior_banks):
        old_hashes.update(x['hashes']['save_state_path'] for x in json.loads((d/'manifest.json').read_text())['fixtures'])
    expected={x['frame']-a['frame']:x for x in p['fixtures']}
    route={42:'bridge_ordinary_loop_anchor',298:'bridge_hit_before_atb_restart',299:'bridge_hit_atb_restarted',301:'bridge_attacker_first_recharge',327:'bridge_after_animation_loop_resume'}
    out.mkdir(parents=True,exist_ok=False)
    records=[];replays=[];native_report=None;fs=fields();hs=hit_fields()
    for rep in range(2):
        h=LibretroHost(core)
        n=MagitekNativeHost();l=api(n);one=MagitekNativeHost();oapi=api(one);finish=MagitekNativeHost();fapi=api(finish);hit=Hit();hit_one=Hit();matches=0;checked=0
        try:
            h.load_rom(b,str(rom));h.load_state(ss);h.frame_count=a['frame'];old=h.read_wram();assert sha(old)==a['hashes']['wram']
            parent=a['id'];last=0;hashes=[]
            for frame in range(1,328):
                if 42<frame<=197:
                    rc=l.magitek_battle_ordinary_frame(c.byref(n.state),b,len(b),c.byref(hit))
                    assert rc in (0,1,6,7,8),(frame,rc)
                    assert (rc==8)==(frame==197),(frame,rc)
                if frame==197:
                    load(one,old,a['frame']+196)
                    assert oapi.magitek_battle_monster_hit_frame(c.byref(one.state),b,len(b),c.byref(hit_one))==1
                if frame==299:
                    load(finish,old,a['frame']+298)
                    assert fapi.magitek_battle_finish_ordinary_hit(c.byref(finish.state),hit.actor)==1
                h.step((),1);w=h.read_wram()
                if frame==42:load(n,w,h.frame_count)
                if 42<frame<=197:
                    d=delta(n,w,fs);assert not d,(frame,d);matches+=1;checked+=len(fs)
                if frame in expected:
                    x=expected[frame];assert sha(w)==x['hashes']['wram'],(frame,x['id'])
                if frame==197:
                    assert not delta(one,w,hs),delta(one,w,hs)
                    assert not delta(n,w,hs),delta(n,w,hs)
                    assert bytes(hit)==bytes(hit_one)
                    before=bytes(n.state);assert l.magitek_battle_ordinary_frame(c.byref(n.state),b,len(b),c.byref(hit))==5 and bytes(n.state)==before
                    changed=[i for i,(x,y) in enumerate(zip(old,w)) if x!=y];native_changed=[i for i,(x,y) in enumerate(zip(old,one.state.wram)) if x!=y]
                    assert all(one.state.wram[i]==w[i] for i in native_changed)
                    native_report=dict(scope='stable no-input battle loop, one WRAM import at relative frame 42; partial hit at 197; no graphics, miss, critical or lethal paths',start_frame_relative=42,end_frame_relative=197,matched_frames=matches,clock_offsets=[hex(x) for x in fs],clock_bytes_per_frame=len(fs),clock_comparisons=checked,hit_offsets=[hex(x) for x in hs],hit_bytes=len(hs),hit_result={k:getattr(hit_one,k) for k,_ in Hit._fields_},single_step_native_changed_bytes=len(native_changed),single_step_reference_changed_bytes=len(changed),single_step_full_wram_mismatches=sum(x!=y for x,y in zip(one.state.wram,w)),single_step_changed_offsets=[hex(x) for x in native_changed],full_wram_equivalence=False,reference_before_sha256=sha(old),reference_after_sha256=sha(w))
                if frame==299:
                    # Only the cleanup hook's contract, not the clock/graphics tick.
                    ff=[0xb0,0x3204+2*hit.actor,0x3aa0+2*hit.actor,0x3218+2*hit.actor,0x3219+2*hit.actor,0x322c+2*hit.actor,0x3ab5+2*hit.actor]+[0x32e0+2*i for i in range(10)]
                    assert not delta(finish,w,ff),delta(finish,w,ff)
                    native_report['cleanup']=dict(frame_relative=299,external_animation_complete=True,compared_offsets=[hex(x) for x in ff],compared_bytes=len(ff),changed_bytes=sum(x!=y for x,y in zip(old,finish.state.wram)),gauge_before=int.from_bytes(old[0x3218+2*hit.actor:0x321a+2*hit.actor],'little'),gauge_after=int.from_bytes(w[0x3218+2*hit.actor:0x321a+2*hit.actor],'little'))
                if frame in route:
                    name=route[frame];state=h.save_state();sram=h.read_sram();d=dict(save_state_path=sha(state),sram_path=sha(sram),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
                    if rep:assert all(next(r for r in records if r['id']==name)['hashes'][k]==v for k,v in d.items())
                    else:
                        assert d['save_state_path'] not in old_hashes,(name,'duplicate')
                        (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sram);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes())
                        records.append(dict(id=name,parent=parent,frame=h.frame_count,frames=frame-last,inputs=[],phase='battle',ordinary_save_created=False,observation=observe(w,'battle'),save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
                    parent=name;last=frame;hashes.append(d['save_state_path'])
                old=w
            assert matches==155 and checked==155*len(fs)
            replays.append(hashes)
        finally:h.close()
    assert replays[0]==replays[1] and len(set(replays[0]))==len(route)
    (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,scope='Reference emulator snapshots, not ordinary saves',fixtures=records),indent=2)+'\n')
    native_report['reference_replays']=2;native_report['new_fixtures']=[x['id'] for x in records];report.write_text(json.dumps(native_report,indent=2)+'\n');return native_report

if __name__=='__main__':
    p=argparse.ArgumentParser();[p.add_argument('--'+x,type=Path,required=True) for x in ('rom','core','bank','gd115','out','report')];p.add_argument('--prior-bank',type=Path,action='append',default=[]);a=p.parse_args();result=run(a.rom,a.core,a.bank,a.gd115,a.out,a.report,a.prior_bank);print(json.dumps({k:v for k,v in result.items() if not k.endswith('offsets')},indent=2))

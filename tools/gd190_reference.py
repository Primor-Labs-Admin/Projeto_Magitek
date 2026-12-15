#!/usr/bin/env python3
"""GD190 continuous projection and controlled real-SNES attack outcomes.

The ordinary run imports one WRAM at 42. Graphics stall/completion/release
signals still come from the reference; the C99 free-loop dispatcher now
chooses preparation and attack execution itself. No per-frame WRAM reseed.
The branch diagnostics intentionally alter documented WRAM bytes at 196,
in both SNES and native initial states, without modifying the ROM. They are
not natural campaign saves. Only untouched reference replay yields snapshots.
"""
import argparse, ctypes as c, json, zipfile
from pathlib import Path
from gd130_reference import Hit, load, delta, fields, hit_fields, MagitekNativeHost
from gd150_reference import setup
from gd35_extend_bank import read_rom, sha, LibretroHost, observe
from magitek.libretro_host import RETRO_MEMORY_SYSTEM_RAM

FRAME_BYTES=131072
ANCHOR=42
END=799
TRACE_SHA='868a94b12ade4ea6530ab276429bdd24ea424eb7bfe50bae91b06d504b8c4881'
ANIM_RANGES=((198,326),(330,458),(463,592),(595,724))
RELEASES=(327,459,593,725)
ROUTE={595:'bridge_fourth_attack_recovery_start',697:'bridge_fourth_attack_cleanup',725:'bridge_fourth_renderer_release',726:'bridge_fourth_ordinary_loop_resume',799:'bridge_extended_idle_after_four_hits'}
# Branch experiments specify initial WRAM edits and independently checked outcomes.
# HP expectations and RNG draws are not given to the native implementation.
CASES=(
    ('miss_zero_rate',{0x3b55:0,0x3b57:0,0x3b59:0},(1,32,0,32,4)),
    ('miss_equal_threshold',{0x3b55:207},(1,32,0,32,4)),
    ('critical_roll_4',{0xbe:0x20},(1,32,15,17,6)),
    ('critical_roll_0',{0xbe:0x52},(1,32,15,17,6)),
    ('critical_target_3',{0xbe:0x73},(4,43,12,31,6)),
    ('critical_target_3_alt',{0xbe:0x7d},(4,43,12,31,6)),
    ('critical_target_2',{0xbe:0xaf},(2,58,11,47,6)),
    ('critical_odd_base',{0xbe:0x20,0x3b38:55},(1,32,13,19,6)),
    ('lethal_overkill',{0x3bf4:1},(1,1,8,0,6)),
    ('lethal_exact',{0x3bf4:8},(1,8,8,0,6)),
    ('critical_lethal_exact',{0xbe:0x20,0x3bf4:15},(1,15,15,0,6)),
)
STATUS_SCOPE=[0x3a56,0x3a57,0x3a5a,0x3a5b]+[p+i for p in (0x3ee4,0x3e60,0x3dd4,0x3de8,0x3dfc,0x3e10) for i in range(8)]
CLOCK_SCOPE=sorted(set(fields()+[0xb0]+STATUS_SCOPE))
HIT_SCOPE=sorted(set(CLOCK_SCOPE+hit_fields()+[0x3a89]))
DIAG_SCOPE=sorted(set(hit_fields()+STATUS_SCOPE+[0x3a89]))


def wr16(w,p):return int.from_bytes(w[p:p+2],'little')
def hitdict(o):return {k:getattr(o,k) for k,_ in Hit._fields_}
def frame(t,f):
    assert ANCHOR<=f<=END
    return t[(f-ANCHOR)*FRAME_BYTES:(f-ANCHOR+1)*FRAME_BYTES]
def extended(n,name):
    fn=getattr(n.lib,name);fn.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.POINTER(Hit)];fn.restype=c.c_int
    return fn


def compare_trace(r,t):
    n=MagitekNativeHost();l=setup(n);o=Hit();load(n,frame(t,ANCHOR),ANCHOR)
    free=extended(n,'magitek_battle_ordinary_frame_ex')
    l.magitek_battle_animation_clock_frame_ex.argtypes=[c.c_void_p,c.c_uint,c.c_int]
    l.magitek_battle_animation_clock_frame_ex.restype=c.c_int
    hits=[];preparations=[];finish=[];max_gap=0
    for f in range(ANCHOR+1,END+1):
        a,b=frame(t,f-1),frame(t,f)
        if any(lo<=f<=hi for lo,hi in ANIM_RANGES):
            # Explicit external graphics timing, not a completed native renderer.
            fin=next((i for i in range(4,10) if a[0x3aa0+2*i]&64 and not b[0x3aa0+2*i]&64),-1)
            elapsed=(b[0xe]-a[0x3a6c])&255
            interval=2 if b[0x3a6c]!=a[0x3a6c] else max(2,elapsed+1)
            if b[0x3a6c]!=a[0x3a6c]:max_gap=max(max_gap,elapsed)
            if fin>=0:finish.append([f,fin])
            rc=l.magitek_battle_animation_clock_frame_ex(c.byref(n.state),interval,fin)
        elif f in RELEASES:
            rc=l.magitek_battle_animation_release(c.byref(n.state))
        else:
            # No manual preparation/attack dispatch on any frame.
            rc=free(c.byref(n.state),r,len(r),c.byref(o))
        assert rc in (0,1,6,7,8),(f,rc)
        d=delta(n,b,CLOCK_SCOPE);assert not d,(f,d)
        if rc==7:preparations.append(f)
        if rc==8:
            d=delta(n,b,HIT_SCOPE);assert not d,(f,d)
            hits.append(dict(frame=f,**hitdict(o),full_wram_mismatches=sum(x!=y for x,y in zip(n.state.wram,b))))
    assert [h['frame'] for h in hits]==[197,329,462,594]
    assert preparations==[195,328,460,461]
    assert finish==[[299,6],[431,7],[565,5],[697,4]],finish
    return dict(anchor=ANCHOR,end=END,frames=END-ANCHOR,clock_bytes=len(CLOCK_SCOPE),clock_comparisons=(END-ANCHOR)*len(CLOCK_SCOPE),hit_bytes=len(HIT_SCOPE),hits=hits,preparation_frames=preparations,finish_signals=finish,release_signals=list(RELEASES),max_observed_animation_tick_gap=max_gap,full_wram_mismatches_at_end=sum(x!=y for x,y in zip(n.state.wram,frame(t,END))),renderer_signals='external timing, finish and release from reference; no manual preparation or attack dispatch',full_graphics_autonomy=False,clock_offsets=[hex(p) for p in CLOCK_SCOPE],hit_offsets=[hex(p) for p in HIT_SCOPE])


def old_state_hashes(manifest,prior):
    old={x['hashes']['save_state_path'] for x in manifest['fixtures']}
    for path in prior:
        with zipfile.ZipFile(path) as z:
            name=next(x for x in z.namelist() if x.endswith('/manifest.json') or x=='manifest.json')
            m=json.loads(z.read(name))
            for x in m.get('fixtures',[]):
                if 'save_state_path' in x.get('hashes',{}):old.add(x['hashes']['save_state_path'])
    return old


def replay_and_diagnose(r,core,bank,t,out,prior):
    m=json.loads((bank/'manifest.json').read_text());assert sha(r)==m['rom_sha256'] and sha(core.read_bytes())==m['core_sha256']
    a=next(x for x in m['fixtures'] if x['id']=='bridge_ordinary_loop_anchor')
    ss=(bank/a['save_state_path']).read_bytes();assert sha(ss)==a['hashes']['save_state_path']
    old=old_state_hashes(m,prior);records=[];diagnostics=[]
    out.mkdir(parents=True,exist_ok=False)
    for rep in range(2):
        h=LibretroHost(core)
        try:
            h.load_rom(r);h.load_state(ss);h.frame_count=a['frame']
            assert sha(h.read_wram())==a['hashes']['wram'] and h.read_wram()==frame(t,ANCHOR)
            parent=a['id'];last=ANCHOR;before_state=None
            for f in range(ANCHOR+1,END+1):
                h.step((),1);w=h.read_wram();assert w==frame(t,f),(rep,f)
                if f==196:before_state=h.save_state()
                if f not in ROUTE:continue
                name=ROUTE[f];state=h.save_state();sram=h.read_sram()
                d=dict(save_state_path=sha(state),sram_path=sha(sram),wram=sha(w),rgb=sha(h.last_frame_rgb.tobytes()))
                if rep:
                    assert all(next(x for x in records if x['id']==name)['hashes'][k]==v for k,v in d.items()),name
                else:
                    assert d['save_state_path'] not in old,(name,'duplicate');old.add(d['save_state_path'])
                    (out/(name+'.state')).write_bytes(state);(out/(name+'.srm')).write_bytes(sram);h.save_screenshot(out/(name+'.png'));d['reference_screenshot']=sha((out/(name+'.png')).read_bytes())
                    records.append(dict(id=name,parent=parent,frame=h.frame_count,relative_frame=f,frames=f-last,inputs=[],phase='battle',ordinary_save_created=False,observation=observe(w,'battle'),save_state_path=name+'.state',sram_path=name+'.srm',reference_screenshot=name+'.png',hashes=d))
                parent=name;last=f
            assert before_state is not None
            for name,patch,expected in CASES:
                h.load_state(before_state);h.frame_count=a['frame']+196-ANCHOR
                assert h.read_wram()==frame(t,196)
                ptr=h.lib.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);assert ptr
                for p,v in patch.items():c.c_uint8.from_address(ptr+p).value=v
                pre=h.read_wram();assert all(pre[p]==v for p,v in patch.items())
                h.step((),1);post=h.read_wram()
                n=MagitekNativeHost();load(n,pre,196);o=Hit();fn=extended(n,'magitek_battle_monster_hit_frame_ex')
                assert fn(c.byref(n.state),r,len(r),c.byref(o))==1,name
                d=delta(n,post,DIAG_SCOPE);assert not d,(name,d)
                actual=(o.targets,o.hp_before,o.damage,o.hp_after,o.rng_calls);assert actual==expected,(name,actual,expected)
                assert wr16(post,0x3a30)==o.targets and wr16(post,0x3a4e)==o.targets
                assert (post[0xbe]-pre[0xbe])&255==o.rng_calls
                slot=o.targets.bit_length()-1;assert wr16(pre,0x3bf4+2*slot)==o.hp_before and wr16(post,0x3bf4+2*slot)==o.hp_after
                if o.damage==0:
                    assert wr16(post,0x3a5a)==o.targets and o.critical_roll==o.variance_roll==255
                elif o.hp_after==0:
                    assert post[0x3ee4+2*slot]&0x80 and post[0x3204+2*slot]&0x40 and not post[0x3aa0+2*slot]&0x80 and wr16(post,0x3a56)&o.targets
                rec=dict(name=name,controlled_initial_wram_patch={hex(p):v for p,v in patch.items()},**hitdict(o),scope_bytes=len(DIAG_SCOPE),scope_mismatches=0,full_wram_mismatches=sum(x!=y for x,y in zip(n.state.wram,post)),pre_sha256=sha(pre),post_sha256=sha(post))
                if rep:assert rec==next(x for x in diagnostics if x['name']==name),name
                else:diagnostics.append(rec)
        finally:h.close()
    (out/'manifest.json').write_text(json.dumps(dict(rom_sha256=m['rom_sha256'],core_sha256=m['core_sha256'],anchor=a['id'],reference_replays=2,trace_frames_verified_per_replay=END-ANCHOR,trace_sha256=sha(t),scope='Unmodified reference snapshots, not ordinary saves or controlled diagnostic states',fixtures=records),indent=2)+'\n')
    return dict(reference_replays=2,trace_frames_verified_per_replay=END-ANCHOR,new_fixtures=len(records),diagnostic_replays=2,diagnostic_cases=len(diagnostics),diagnostic_scope_bytes=len(DIAG_SCOPE),diagnostic_scope_comparisons=len(DIAG_SCOPE)*len(diagnostics),diagnostic_scope_offsets=[hex(p) for p in DIAG_SCOPE],diagnostics=diagnostics)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    for x in ('rom','core','bank','trace','out','report'):p.add_argument('--'+x,type=Path,required=True)
    p.add_argument('--prior',type=Path,action='append',default=[]);a=p.parse_args()
    r=read_rom(a.rom);t=a.trace.read_bytes();assert len(t)==(END-ANCHOR+1)*FRAME_BYTES and sha(t)==TRACE_SHA
    result=dict(rom_sha256=sha(r),trace_sha256=sha(t),continuous=compare_trace(r,t),reference=replay_and_diagnose(r,a.core,a.bank,t,a.out,a.prior))
    a.report.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:v for k,v in result['continuous'].items() if not k.endswith('offsets')},indent=2))
    print(json.dumps({k:v for k,v in result['reference'].items() if k!='diagnostics' and not k.endswith('offsets')},indent=2))
    for d in result['reference']['diagnostics']:print(d['name'],d['hp_before'],d['damage'],d['hp_after'],d['rng_calls'],d['scope_bytes'])

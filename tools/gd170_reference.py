#!/usr/bin/env python3
"""GD170: four attacks without WRAM reinjection, with external graphics timing.
The trace is the oracle AND supplies graphics scheduling (explicit limitation).
The attack/target/damage/RNG/queue results are produced by C99, not copied.
"""
import argparse,json
from pathlib import Path
from gd150_reference import setup
from gd130_reference import Hit,load,delta,fields,hit_fields,c,MagitekNativeHost
from gd150_reference import sha
from studio_import import read_rom

def compare(rom,trace):
    r=read_rom(rom);t=trace.read_bytes();size=131072
    assert len(t)%size==0 and len(t)//size>=553
    def w(f):return t[(f-42)*size:(f-41)*size]
    n=MagitekNativeHost();l=setup(n);o=Hit();load(n,w(42),42)
    l.magitek_battle_animation_clock_frame_ex.argtypes=[c.c_void_p,c.c_uint,c.c_int]
    l.magitek_battle_animation_clock_frame_ex.restype=c.c_int
    hits=[];scope=fields();extra=hit_fields();total=0;max_gap=0;finish_signals=[]
    for f in range(43,595):
        a,b=w(f-1),w(f)
        if 198<=f<=326 or 330<=f<=458 or 463<=f<=592:
            # Test harness supplies measured graphics stalls and completion;
            # no WRAM or computed combat result is supplied to the engine.
            fin=next((i for i in range(4,10) if a[0x3aa0+2*i]&64 and not b[0x3aa0+2*i]&64),-1)
            elapsed=(b[0xe]-a[0x3a6c])&255
            interval=2 if b[0x3a6c]!=a[0x3a6c] else max(2,elapsed+1)
            if b[0x3a6c]!=a[0x3a6c]:max_gap=max(max_gap,elapsed)
            if fin>=0:finish_signals.append([f,fin])
            rc=l.magitek_battle_animation_clock_frame_ex(c.byref(n.state),interval,fin)
        elif f in (327,459,593):rc=l.magitek_battle_animation_release(c.byref(n.state))
        elif f in (328,460,461):rc=l.magitek_battle_resume_preparation(c.byref(n.state))
        elif f in (462,594):rc=8 if l.magitek_battle_monster_hit_frame(c.byref(n.state),r,len(r),c.byref(o))==1 else 5
        else:rc=l.magitek_battle_ordinary_frame(c.byref(n.state),r,len(r),c.byref(o))
        assert rc in (0,1,6,7,8),(f,rc)
        assert not delta(n,b,scope),(f,delta(n,b,scope))
        total+=len(scope)
        if rc==8:
            assert not delta(n,b,extra),(f,delta(n,b,extra))
            hits.append(dict(frame=f,**{k:getattr(o,k) for k,_ in Hit._fields_},full_wram_mismatches=sum(x!=y for x,y in zip(n.state.wram,b))))
    assert [h['frame'] for h in hits]==[197,329,462,594]
    return dict(anchor=42,end=594,frames=552,clock_bytes=len(scope),clock_comparisons=total,hit_bytes=len(extra),hits=hits,trace_sha256=sha(t),rom_sha256=sha(r),renderer_signals='external graphics clock intervals and action finish from reference; release/preparation/queued attack dispatch explicitly scheduled in harness',finish_signals=finish_signals,max_observed_animation_tick_gap=max_gap,full_graphics_autonomy=False,offsets=[hex(p) for p in scope])
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--trace',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();result=compare(a.rom,a.trace);a.report.write_text(json.dumps(result,indent=2)+'\n');print({k:v for k,v in result.items() if k!='offsets'})

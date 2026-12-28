#!/usr/bin/env python3
"""One WRAM import; renderer timing signals supplied from measured GD130 trace.
No post-anchor memory copying. This validates logic conditional on graphics
signals, not an autonomous graphics scheduler or a full WRAM match.
"""
import argparse, json
from pathlib import Path
from gd130_reference import Hit, api, load, delta, fields, hit_fields, c, MagitekNativeHost
import hashlib
from studio_import import read_rom

def sha(b):return hashlib.sha256(b).hexdigest()

def setup(n):
    l=api(n)
    for name,args in [('magitek_battle_animation_clock_frame',[c.c_void_p,c.c_uint,c.c_int]),('magitek_battle_animation_release',[c.c_void_p]),('magitek_battle_resume_preparation',[c.c_void_p])]:
        f=getattr(l,name);f.argtypes=args;f.restype=c.c_int
    return l

def compare(rom,trace):
    r=read_rom(rom); t=trace.read_bytes(); size=131072
    assert len(t)%size==0 and len(t)//size>=288
    def w(f):return t[(f-42)*size:(f-41)*size]
    n=MagitekNativeHost();l=setup(n);o=Hit();load(n,w(42),42)
    hits=[];scope=fields();extra=hit_fields();total=0
    for f in range(43,330):
        if 198<=f<=326:
            interval=4 if f<=201 else 7 if 218<=f<=224 else 8 if 227<=f<=234 else 3 if 239<=f<=241 else 2
            rc=l.magitek_battle_animation_clock_frame(c.byref(n.state),interval,6 if f==299 else -1)
        elif f==327:rc=l.magitek_battle_animation_release(c.byref(n.state))
        elif f==328:rc=l.magitek_battle_resume_preparation(c.byref(n.state))
        else:rc=l.magitek_battle_ordinary_frame(c.byref(n.state),r,len(r),c.byref(o))
        assert rc in (0,1,6,7,8),(f,rc)
        assert not delta(n,w(f),scope),(f,delta(n,w(f),scope))
        total+=len(scope)
        if rc==8:
            assert not delta(n,w(f),extra),(f,delta(n,w(f),extra))
            hits.append(dict(frame=f,**{k:getattr(o,k) for k,_ in Hit._fields_},full_wram_mismatches=sum(x!=y for x,y in zip(n.state.wram,w(f)))))
    assert [h['frame'] for h in hits]==[197,329]
    return dict(anchor=42,end=329,frames=287,clock_bytes=len(scope),clock_comparisons=total,hit_bytes=len(extra),hits=hits,trace_sha256=sha(t),rom_sha256=sha(r),renderer_signals='externally supplied measured intervals 4,7,8,3 and normal 2; finish 299; release 327; preparation 328',full_graphics_autonomy=False,offsets=[hex(p) for p in scope])
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--rom',type=Path,required=True);p.add_argument('--trace',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();result=compare(a.rom,a.trace);a.report.write_text(json.dumps(result,indent=2)+'\n');print({k:v for k,v in result.items() if k!='offsets'})

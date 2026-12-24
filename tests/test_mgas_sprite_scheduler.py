"""INT-03 extended sprite track dispatch; no private assets required."""
import ctypes as c
import pytest
from test_gd170_animation_and_queue import Anim,anim_api
from test_gd130_hit import state,step,synthetic_rom
from test_mgas_animation import scripts
class Track(c.Structure):
    _fields_=[('thread',Anim)]+[(k,c.c_uint8) for k in ('palette','priority','back_sprite','visible')]
class Event(c.Structure):
    _fields_=[(k,c.c_uint8) for k in ('kind','slot','value','pan')]

def init(p,slots,synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=anim_api();f=l.magitek_battle_sprite_frame
    f.argtypes=[c.c_void_p,c.POINTER(Track),c.c_size_t,c.c_void_p,c.c_size_t,c.c_uint8,c.POINTER(Event),c.c_size_t,c.POINTER(c.c_size_t)]
    a=(Track*max(9,max(slots)+1))()
    for slot,pc in slots.items():assert l.magitek_anim_start(c.byref(a[slot].thread),p,len(p),pc,1,0,0)==0
    return n,w,f,a

def ev(o,n):return [(v.kind,v.slot,v.value,v.pan) for v in o[:n]]

def test_dispatch_and_single_clock(synthetic_rom):
    p=scripts((0,b'\0\0\x90\x30\x99\x06\xf4\x01\x80\x8c\x00\x01\x1f\xff'),(32,b'\x10\0\x80\x8c\x16\x02\xff'))
    n,w,f,a=init(p,{0:0,84:32},synthetic_rom);frame=n.state.frame_count;rng=w[0xbe];o=(Event*32)();n_out=c.c_size_t()
    for tick,expected in enumerate([[(4,0,18,128),(1,0,1,0),(4,84,22,128),(1,84,2,0)],[(2,0,31,0)],[(3,0,0,0),(3,84,0,0)]],1):
        assert f(c.byref(n.state),a,len(a),p,len(p),18,o,len(o),c.byref(n_out)) in (0,1)
        assert ev(o,n_out.value)==expected and n.state.frame_count==frame+tick and w[0xbe]==rng
        assert (a[0].priority,a[0].palette,a[0].back_sprite,a[0].visible)==(48,6,1,int(tick==1))
    assert not a[84].thread.active and not a[84].visible
    before=bytes(n.state);assert f(c.byref(n.state),a,len(a),p,len(p),18,o,len(o),c.byref(n_out))==5 and bytes(n.state)==before

@pytest.mark.parametrize('bad',[b'\xfe',b'\x80\x87\x01',b'\x90\x01',b'\x99\x0f'])
def test_dispatch_unsupported_atomic(synthetic_rom,bad):
    p=scripts((0,b'\0\0\x80\x8c\x01\x01\xff'),(32,b'\0\0'+bad));n,w,f,a=init(p,{0:0,8:32},synthetic_rom)
    o=(Event*32)();n_out=c.c_size_t(99);before=(bytes(n.state),bytes(a),bytes(o))
    assert f(c.byref(n.state),a,len(a),p,len(p),0,o,len(o),c.byref(n_out))==5
    assert (bytes(n.state),bytes(a),bytes(o))==before and n_out.value==99

def test_dispatch_capacity_atomic(synthetic_rom):
    p=scripts((0,b'\0\0\x80\x8c\x01\x01\xff'));n,w,f,a=init(p,{0:0},synthetic_rom)
    o=(Event*1)();n_out=c.c_size_t(99);before=(bytes(n.state),bytes(a),bytes(o))
    assert f(c.byref(n.state),a,len(a),p,len(p),0,o,1,c.byref(n_out))==5
    assert (bytes(n.state),bytes(a),bytes(o))==before and n_out.value==99

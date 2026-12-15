import ctypes as c
import pytest
from gd150_reference import setup
from test_gd130_hit import state,step,synthetic_rom
from test_gd100_clock import put,get

@pytest.mark.parametrize('interval',[2,3,4,7,8])
def test_animation_clock_wait(interval,synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=setup(n);rng=w[0xbe];frame=n.state.frame_count;tick=get(w,0x3a3e)
    for i in range(interval):
        assert l.magitek_battle_animation_clock_frame(c.byref(n.state),interval,-1)==(1 if i==interval-1 else 0)
    assert w[0xbe]==rng and n.state.frame_count==frame+interval and get(w,0x3a3e)==tick+1

def test_finish_and_release(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=setup(n);rng=w[0xbe]
    assert l.magitek_battle_animation_release(c.byref(n.state))==5
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,6)==0
    assert w[0x3aac]==1 and get(w,0x3224)==447 and w[0xbe]==rng
    assert l.magitek_battle_animation_release(c.byref(n.state))==1 and w[0xbe]==rng+1

def test_enqueue_and_resume(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=setup(n);rng=w[0xbe];x=14
    w[0x3aa0+x]=1;put(w,0x3218+x,65500);put(w,0x3ac8+x,240)
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,-1)==0
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,-1)==1
    assert w[0x3aa0+x]==9 and w[0x3a65]==1 and w[0x3720]==x and w[0xbe]==rng
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,6)==0
    assert l.magitek_battle_animation_release(c.byref(n.state))==1
    assert l.magitek_battle_resume_preparation(c.byref(n.state))==7
    assert w[0x3a64]==1 and w[0x322c+x]==0 and w[0x32cc+x]<128 and w[0xbe]==rng+2

@pytest.mark.parametrize('interval,actor',[(0,-1),(9,-1),(2,10),(2,-2)])
def test_invalid_atomic(interval,actor):
    n,w=state();l=setup(n);before=bytes(n.state)
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),interval,actor)==-1 and bytes(n.state)==before

def test_special_atomic(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=setup(n);w[0x2f45]=1;before=bytes(n.state)
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,-1)==5 and bytes(n.state)==before

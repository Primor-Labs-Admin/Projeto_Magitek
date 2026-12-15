"""GD170 unit tests; real D0 script tests require the pinned USA ROM."""
import ctypes as c
import os
from pathlib import Path
import pytest
from gd35_extend_bank import read_rom
from gd150_reference import setup
from test_gd130_hit import state,step,synthetic_rom
from test_gd100_clock import put,get
from magitek.native_host import MagitekNativeHost

class Anim(c.Structure):
    _fields_=[(k,c.c_uint16) for k in ('pc','loop_pc','return_pc','loop_left')]+[(k,c.c_uint8) for k in ('rate','counter','active','loop_active','call_active','frame','pose_left','pose_right','action','armor_action','monster','needs_step','magitek')]+[(k,c.c_int32) for k in ('thread_x','thread_y','actor_x','actor_y')]

def anim_api():
    l=MagitekNativeHost().lib
    l.magitek_anim_start.argtypes=[c.POINTER(Anim),c.c_char_p,c.c_size_t,c.c_uint16,c.c_uint,c.c_uint,c.c_uint];l.magitek_anim_start.restype=c.c_int
    l.magitek_anim_step.argtypes=[c.POINTER(Anim),c.c_char_p,c.c_size_t];l.magitek_anim_step.restype=c.c_int
    return l

def anim_run(l,r,pc,monster=0,needs_step=0,magitek=0,limit=1000):
    a=Anim();assert l.magitek_anim_start(c.byref(a),r,len(r),pc,monster,needs_step,magitek)==0
    frames=[]
    for tick in range(1,limit+1):
        rc=l.magitek_anim_step(c.byref(a),r,len(r))
        assert rc>=0,(a.pc,rc)
        if rc==1:frames.append((tick,a.frame))
        if rc==2:return a,frames,tick
    pytest.fail('animation did not terminate')

@pytest.mark.parametrize('monster,needs_step,magitek,count',[(1,0,0,0),(0,1,0,0),(0,0,0,8),(0,0,1,24)])
def test_original_monster_attack_sprite(monster,needs_step,magitek,count):
    r=read_rom(Path(os.environ['MAGITEK_TEST_ROM']));l=anim_api()
    a,frames,tick=anim_run(l,r,0x6b40,monster,needs_step,magitek)
    assert frames==[(i,31) for i in range(1,count+1)]
    assert tick==count+1 and (a.pose_left,a.pose_right)==(7,7) and not a.active
    assert a.thread_x==a.actor_x==(24 if count else 0) and a.armor_action==0

def test_original_step_back():
    r=read_rom(Path(os.environ['MAGITEK_TEST_ROM']));l=anim_api()
    # Execute the original subroutine via a synthetic caller in a private in-memory copy.
    b=bytearray(r);b[0x10ff00:0x10ff06]=bytes((0,0x20,0xbf,0x40,0x70,0xff));r=bytes(b)
    a,frames,tick=anim_run(l,r,0xff00)
    assert len(frames)==8 and tick==9 and a.thread_x==a.actor_x==-24

@pytest.mark.parametrize('header,expected',[(0x00,[1,2,3]),(0x10,[1,3,5]),(0x30,[1,5,9])])
def test_frame_rate(header,expected):
    b=bytearray(0x300000);b[0x100000:0x100006]=bytes((header,0x20,4,5,6,255));l=anim_api();a,frames,tick=anim_run(l,bytes(b),0)
    assert [x[0] for x in frames]==expected and [x[1] for x in frames]==[4,5,6]
    assert tick==expected[-1]+(header>>4)+1

@pytest.mark.parametrize('script',[(0xfe,), (0x8a,), (0xbf,2,0), (0xfa,2,0), (0xc0,), (0x89,1,0x89,1), (0x83,0)])
def test_unsupported_script_atomic(script):
    b=bytearray(0x300000);b[0x100000:0x100002]=bytes((0,0x20));b[0x100002:0x100002+len(script)]=bytes(script);r=bytes(b);l=anim_api();a=Anim()
    assert l.magitek_anim_start(c.byref(a),r,len(r),0,0,0,0)==0
    before=bytes(a);assert l.magitek_anim_step(c.byref(a),r,len(r))==-2 and bytes(a)==before

def test_long_graphics_stall(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=setup(n);f=l.magitek_battle_animation_clock_frame_ex;f.argtypes=[c.c_void_p,c.c_uint,c.c_int];f.restype=c.c_int
    rng=w[0xbe];tick=get(w,0x3a3e)
    for i in range(9):assert f(c.byref(n.state),9,-1)==(1 if i==8 else 0)
    assert get(w,0x3a3e)==tick+1 and w[0xbe]==rng

def test_ready_execution_queue_hit(synthetic_rom):
    n,w=state();w[0x3aac]=0x29;w[0x3238]=255;w[0x3a67]=1;w[0x3820]=12
    rc,o=step(n,synthetic_rom)
    assert rc==1 and o.damage==8 and o.hp_after==24 and o.rng_calls==6
    assert w[0x3a66]==w[0x3a67]==1 and w[0x3aac]==0x41

def test_prepared_enemy_wait_during_animation(synthetic_rom):
    n,w=state();l=setup(n);put(w,0x3ab4+12,0);rng=w[0xbe]
    # Prepared actor has a zero advance-wait duration, and can be queued on the next tick.
    assert l.magitek_battle_animation_clock_frame(c.byref(n.state),2,-1)==1
    assert w[0x3aac]==0x29 and w[0x3238]==255 and w[0x3a67]==1 and w[0x3820]==12 and w[0xbe]==rng

@pytest.mark.parametrize('level,accepted',[(0,True),(4,True),(5,False),(7,False)])
def test_level_conditional_ai(synthetic_rom,level,accepted):
    n,w=state();w[0x3b18]=level;r=bytearray(synthetic_rom)
    r[0xf8700:0xf870f]=bytes((0xfc,0x0f,0x44,5,0xf1,0x43,0xba,0xfd,0xf0,0xee,0xfe,0xef,0xfe,0xee,0xff))
    before=bytes(n.state);rc,o=step(n,bytes(r))
    if accepted:assert rc==1 and o.rng_calls==6 and o.damage==8
    else:assert rc==0 and bytes(n.state)==before

def test_multiple_execution_entries_keep_second(synthetic_rom):
    n,w=state();w[0x3aac]=0x29;w[0x3238]=255
    w[0x3aae]=0x29;w[0x3aaf]=1;w[0x323a]=255
    append=n.lib.magitek_battle_action_append
    assert append(c.byref(n.state),7,0x1f,0,0,0)==126
    w[0x3a67]=2;w[0x3820]=12;w[0x3821]=14
    rc,o=step(n,synthetic_rom)
    assert rc==1 and o.actor==6 and w[0x3a66]==1 and w[0x3a67]==2
    assert w[0x3821]==14 and w[0x3aae]==0x29 and w[0x32da]==126

def test_new_preparation_precedes_queued_attack(synthetic_rom):
    n,w=state();w[0x3aac]=0x29;w[0x3238]=255;w[0x3a67]=1;w[0x3820]=12
    w[0x3aae]=1;put(w,0x3226,65500);put(w,0x3ad6,240)
    before=bytes(n.state);rc,_=step(n,synthetic_rom)
    assert rc==0 and bytes(n.state)==before

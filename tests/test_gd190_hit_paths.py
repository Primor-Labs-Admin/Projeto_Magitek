"""GD190 opt-in attack outcomes and sprite scheduler (synthetic unit states).
The controlled real-ROM diagnostic is tools/gd190_reference.py.
"""
import ctypes as c
import os
from pathlib import Path
import pytest
from gd130_reference import Hit
from gd35_extend_bank import read_rom
from test_gd130_hit import state,synthetic_rom,step
from test_gd100_clock import put,get
from test_gd170_animation_and_queue import Anim,anim_api


def extended(n,rom,ordinary=False):
    f=getattr(n.lib,'magitek_battle_ordinary_frame_ex' if ordinary else 'magitek_battle_monster_hit_frame_ex')
    f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.POINTER(Hit)];f.restype=c.c_int
    out=Hit();return f(c.byref(n.state),rom,len(rom),c.byref(out)),out


def ko_state(hp=8):
    n,w=state();put(w,0x3bf4,hp);put(w,0x3c1c,77);put(w,0x3018,1);put(w,0x331c,65535)
    w[0x3ee4]=8;w[0x3e60]=8
    return n,w


@pytest.mark.parametrize('evasion,hit_rate',[(0,0),(1,0),(128,50),(204,79),(207,80)])
def test_miss_skips_rng_and_damage(synthetic_rom,evasion,hit_rate):
    n,w=state();w[0x3ee4]=8;w[0x3b55]=evasion;w[0x327c]=255;w[0x3290]=255;w[0x32a5]=255
    rc,o=extended(n,synthetic_rom)
    assert rc==1 and (o.hit_rate,o.hit_roll,o.damage,o.hp_before,o.hp_after)==(hit_rate,80,0,32,32)
    assert (o.critical_roll,o.variance_roll,o.rng_calls,w[0xbe])==(255,255,4,0xa7)
    assert get(w,0x3a5a)==1 and get(w,0x3a30)==1 and w[0x32e0]==127
    assert w[0x327c]==w[0x3290]==w[0x32a5]==255
    assert w[0x32d8]==255 and w[0x3aac]==0x41


@pytest.mark.parametrize('critical_roll,expected_damage',[(0,15),(1,15),(7,15),(8,8),(255,8)])
def test_critical_threshold(synthetic_rom,critical_roll,expected_damage):
    n,w=state();r=bytearray(synthetic_rom);r[0xfda8]=critical_roll
    rc,o=extended(n,bytes(r));assert rc==1
    assert (o.base_damage,o.damage,o.hp_after,o.critical_roll,o.rng_calls)==(12,expected_damage,32-expected_damage,critical_roll,6)
    assert get(w,0x3a5a)==0


@pytest.mark.parametrize('level,power,strength',[(5,16,55),(3,16,22),(3,8,8),(5,18,62)])
def test_critical_rounds_half_before_scaling(synthetic_rom,level,power,strength):
    n,w=state();w[0x3b18+12]=level;w[0x3b68+12]=power;w[0x3b2c+12]=strength
    put(w,0x3bf4,500);r=bytearray(synthetic_rom);r[0xfda8]=7
    rc,o=extended(n,bytes(r));assert rc==1
    base=(((power*4+strength)*level)&65535)*level>>8
    scaled=min(65535,base+2*(base//2))
    damage=min(9999,(((scaled*(139|224)>>8)+1)*(255-97)>>8)+1)
    assert (o.base_damage,o.damage,o.hp_after)==(base,damage,500-damage)


@pytest.mark.parametrize('hp',[1,7,8])
def test_lethal_clamps_hp_and_marks_ko(synthetic_rom,hp):
    n,w=ko_state(hp);rc,o=extended(n,synthetic_rom);assert rc==1
    assert (o.damage,o.hp_before,o.hp_after,get(w,0x3bf4))==(8,hp,0,0)
    assert (w[0x3ee4],w[0x3ee5],w[0x3e60],w[0x3e61])==(0x88,0,0x88,2)
    assert get(w,0x3a56)==1 and w[0x3aa0]==0x0f and w[0x3204]==0x40 and get(w,0x3dd4)==0
    before=bytes(n.state);rc,_=extended(n,synthetic_rom,ordinary=True);assert rc==5 and bytes(n.state)==before


@pytest.mark.parametrize('p,v',[(0x331c,127),(0x3dd4,1),(0x3de8,1),(0x3dfc,1),(0x3e10,1),(0x3ed8,14),(0x3204,1),(0x32cc,1),(0x3e74,1),(0x3bf4,0)])
def test_unsupported_lethal_is_atomic(synthetic_rom,p,v):
    n,w=ko_state(1);w[p]=v;before=bytes(n.state);rc,_=extended(n,synthetic_rom)
    assert rc==0 and bytes(n.state)==before


def test_legacy_stays_strict_and_non_magitek_miss_stops(synthetic_rom):
    n,w=state();w[0x3b55]=0;before=bytes(n.state);rc,_=extended(n,synthetic_rom);assert rc==0 and bytes(n.state)==before
    w[0x3ee4]=8;before=bytes(n.state);assert step(n,synthetic_rom)[0]==0 and bytes(n.state)==before


def test_near_fatal_transition_not_claimed(synthetic_rom):
    n,w=ko_state(9);before=bytes(n.state);rc,_=extended(n,synthetic_rom);assert rc==0 and bytes(n.state)==before


def test_extended_loop_dispatches_critical(synthetic_rom):
    n,w=state();r=bytearray(synthetic_rom);r[0xfda8]=0
    rc,o=extended(n,bytes(r),ordinary=True)
    assert rc==8 and o.damage==15 and o.hp_after==17


class Group(c.Structure):
    _fields_=[('threads',Anim*8)]
class AnimFrame(c.Structure):
    _fields_=[('active_mask',c.c_uint8),('displayed_mask',c.c_uint8),('ended_mask',c.c_uint8)]


def group_api(n):
    l=n.lib;f=l.magitek_anim_start;f.argtypes=[c.POINTER(Anim),c.c_char_p,c.c_size_t,c.c_uint16,c.c_uint,c.c_uint,c.c_uint];f.restype=c.c_int
    f=l.magitek_battle_anim_group_frame;f.argtypes=[c.c_void_p,c.POINTER(Group),c.c_char_p,c.c_size_t,c.POINTER(AnimFrame)];f.restype=c.c_int
    return l


def test_real_threads_and_single_battle_clock(synthetic_rom):
    r=read_rom(Path(os.environ['MAGITEK_TEST_ROM']));n,w=state();assert step(n,synthetic_rom)[0]==1
    l=group_api(n);g=Group();out=AnimFrame();rng=w[0xbe];clock=w[0xe];frame=n.state.frame_count
    for slot,monster,magitek in ((0,1,0),(2,0,0),(7,0,1)):
        assert l.magitek_anim_start(c.byref(g.threads[slot]),r,len(r),0x6b40,monster,0,magitek)==0
    ended=0;counts=[0]*8
    for tick in range(1,26):
        assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),r,len(r),c.byref(out)) in (0,1)
        ended|=out.ended_mask
        for i in range(8):counts[i]+=bool(out.displayed_mask&(1<<i))
        assert w[0xbe]==rng and w[0xe]==(clock+tick)&255 and n.state.frame_count==frame+tick
    assert counts==[0,0,8,0,0,0,0,24] and ended==0x85 and out.active_mask==0
    assert w[0x3aac]==0x41 # sprite completion does not fake graphics release
    before=bytes(n.state);assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),r,len(r),c.byref(out))==5 and bytes(n.state)==before


def test_group_failure_is_atomic(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=group_api(n);g=Group();out=AnimFrame(12,34,56)
    r=bytearray(synthetic_rom);r[0x100000:0x100004]=bytes((0,0x20,1,255));r[0x100020:0x100023]=bytes((0,0x20,254));r=bytes(r)
    for i,pc in enumerate((0,0x20)):assert l.magitek_anim_start(c.byref(g.threads[i]),r,len(r),pc,1,0,0)==0
    before=(bytes(n.state),bytes(g),bytes(out));assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),r,len(r),c.byref(out))==5
    assert (bytes(n.state),bytes(g),bytes(out))==before


def test_group_clock_refusal_is_atomic(synthetic_rom):
    n,w=state();assert step(n,synthetic_rom)[0]==1;l=group_api(n);g=Group();out=AnimFrame(12,34,56)
    r=bytearray(synthetic_rom);r[0x100000:0x100004]=bytes((0,0x20,1,255));r=bytes(r)
    assert l.magitek_anim_start(c.byref(g.threads[0]),r,len(r),0,1,0,0)==0
    w[0x201f]=1;before=(bytes(n.state),bytes(g),bytes(out));assert l.magitek_battle_anim_group_frame(c.byref(n.state),c.byref(g),r,len(r),c.byref(out))==5
    assert (bytes(n.state),bytes(g),bytes(out))==before


def preparation_state():
    n,w=state();w[0x32d8]=255;w[0x3203]=255;w[0x3aad]=0;w[0x3238]=255
    w[0x3a65]=1;w[0x3720]=12;w[0xb0]=0x20
    return n,w


def test_extended_free_loop_dispatches_pending_preparation(synthetic_rom):
    n,w=preparation_state();rc,_=extended(n,synthetic_rom,ordinary=True)
    assert rc==7 and w[0x3a64]==w[0x3a65]==1 and w[0x3aad]==1
    assert w[0x3238]==0 and w[0x32d8]==127 and w[0xb0]&0x20==0 and w[0xbe]==0xa4


def test_extended_free_loop_dispatches_execution_ring(synthetic_rom):
    n,w=state();w[0x3aac]=0x29;w[0x3238]=255;w[0x3a67]=1;w[0x3820]=12
    rc,o=extended(n,synthetic_rom,ordinary=True)
    assert rc==8 and o.damage==8 and o.hp_after==24 and w[0x3a66]==w[0x3a67]==1


def test_mixed_rings_stop_before_consuming_either(synthetic_rom):
    n,w=preparation_state();w[0x3a67]=1;w[0x3820]=14
    before=bytes(n.state);rc,_=extended(n,synthetic_rom,ordinary=True)
    assert rc==4 and bytes(n.state)==before


def test_player_command_takes_precedence_over_preparation(synthetic_rom):
    n,w=preparation_state();w[0x2bae]=0
    before=bytes(n.state);rc,_=extended(n,synthetic_rom,ordinary=True)
    assert rc==4 and bytes(n.state)==before


def test_extended_free_loop_clears_post_graphics_flag(synthetic_rom):
    n,w=state();w[0x32d8]=255;w[0x3203]=255;w[0x3aac]=1;w[0x3238]=255;w[0x3a91]=11
    w[0xe]=1;w[0x3a6c]=1;put(w,0x3224,256);w[0xb0]=0x20
    rc,_=extended(n,synthetic_rom,ordinary=True);assert rc==0 and w[0xb0]&0x20==0 and w[0xbe]==0xa4

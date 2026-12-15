"""Unit tests use an explicitly synthetic ROM table and synthetic WRAM.
The real ROM differential is tools/gd130_reference.py, not these unit tests.
"""
import ctypes as c
import pytest
from magitek.native_host import MagitekNativeHost
from gd130_reference import Hit,api
from test_gd100_clock import put,get

@pytest.fixture(scope='module')
def synthetic_rom():
    r=bytearray(0x300000)
    # Only the synthetic data tables used by the primitive; not a valid ROM.
    r[0xf8700:0xf8705]=bytes((0xf0,0xee,0xee,0xef,0xff))
    r[0xfda4:0xfdaa]=bytes((34,83,144,207,122,139))
    return bytes(r)

def state():
    n=MagitekNativeHost();api(n);n.state.mode=4;w=n.state.wram
    for p in (0x3400,0x3402,0x3403,0x3404,0x3406,0x3407,0x3408,0x3409,0x340a,0x33f8,0x3ee2,0x2f43,0x2bae):w[p]=255
    w[0x32cc:0x32e0]=bytes([255])*20;w[0x3184:0x3204]=bytes([255])*128
    for i in range(10):
        x=2*i
        for p in (0x3395,0x32b9,0x3359,0x3358,0x336c,0x3269,0x3240,0x322c):w[p+x]=255
    w[0xe]=2;w[0x3a6c]=1;w[0x3a91]=12;w[0xbe]=0xa3
    w[0x3aa0]=0x8f;w[0x3a78]=1;w[0x3b55]=242;w[0x3bb8]=97;put(w,0x3bf4,32);w[0x32e0]=127
    x=12;w[0x3aa0+x]=9;w[0x3aa1+x]=1;w[0x322c+x]=0;put(w,0x3218+x,191);put(w,0x3ac8+x,240)
    w[0x3b18+x]=5;w[0x3b68+x]=16;w[0x3b7c+x]=100;w[0x3b2c+x]=62;w[0x3205+x]=255
    f=n.lib.magitek_battle_action_append;f.argtypes=[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16];f.restype=c.c_int
    assert f(c.byref(n.state),6,0x1f,0,0,0)==127
    return n,w

def step(n,r):
    out=Hit();rc=n.lib.magitek_battle_monster_hit_frame(c.byref(n.state),r,len(r),c.byref(out));return rc,out

@pytest.mark.parametrize('defense,level,power,strength',[(97,5,16,62),(20,6,17,44),(160,4,25,16),(255,5,16,62),(0,3,9,50)])
def test_composed_damage(synthetic_rom,defense,level,power,strength):
    n,w=state();w[0x3bb8]=defense;w[0x3b18+12]=level;w[0x3b68+12]=power;w[0x3b2c+12]=strength;put(w,0x3bf4,500)
    rc,o=step(n,synthetic_rom);assert rc==1
    base=(((power*4+strength)*level)&65535)*level>>8
    damage=(((base*(139|224)>>8)+1)*(255-defense)>>8)+1
    assert (o.base_damage,o.damage,o.hp_before,o.hp_after)==(base,damage,500,500-damage)
    assert get(w,0x3bf4)==500-damage and (o.actor,o.targets,o.attack)==(6,1,0xee)
    assert (o.hit_rate,o.hit_roll,o.critical_roll,o.variance_roll,o.rng_calls,w[0xbe])==(94,80,122,139,6,0xa9)
    assert (w[0x3aac],w[0x3238],w[0x32d8],w[0x3203],w[0x3a66],w[0x3a67])==(0x41,254,255,255,1,1)
    assert (get(w,0x361e),get(w,0x351e),w[0x32e0])==(1,0xee00,0x86)

@pytest.mark.parametrize('offset,value',[(0x3ee4,4),(0x3c58,2),(0x3bf4,1),(0x3b55,1),(0x322c+12,1),(0x3400,0),(0x3a69,1),(0x3203,0x80),(0x3ee4+12,1),(0x3a58,1)])
def test_reject_without_mutation(synthetic_rom,offset,value):
    n,w=state();w[offset]=value
    # The graphics-pending condition is checked by the ordinary loop wrapper.
    before=bytes(n.state);out=Hit();out.damage=123
    if offset==0x3a58:
        rc=n.lib.magitek_battle_ordinary_frame(c.byref(n.state),synthetic_rom,len(synthetic_rom),c.byref(out));assert rc==5
    else:
        rc=n.lib.magitek_battle_monster_hit_frame(c.byref(n.state),synthetic_rom,len(synthetic_rom),c.byref(out));assert rc==0
    assert bytes(n.state)==before and out.damage==123

@pytest.mark.parametrize('offset,value',[(0xfda8,1),(0xfda4,255),(0xf8704,0xfd),(0xf8700,0xfc)])
def test_reject_critical_special_or_unknown_ai(synthetic_rom,offset,value):
    n,w=state();r=bytearray(synthetic_rom);r[offset]=value;before=bytes(n.state);rc,_=step(n,bytes(r));assert rc==0 and bytes(n.state)==before

@pytest.mark.parametrize('target_roll,expected',[(0,0),(255,2)])
def test_target_selection_changes(synthetic_rom,target_roll,expected):
    n,w=state();w[0x3a78]=5;w[0x3aa4]=0x8f;w[0x3b59]=242;w[0x3bbc]=97;put(w,0x3bf8,32);w[0x32e4]=127
    r=bytearray(synthetic_rom);r[0xfda5]=target_roll;rc,o=step(n,bytes(r));assert rc==1 and o.targets==1<<expected
    assert get(w,0x3bf4+2*expected)==24

def test_cleanup_explicit(synthetic_rom):
    n,w=state();rc,o=step(n,synthetic_rom);assert rc==1
    before=bytes(n.state);assert n.lib.magitek_battle_ordinary_frame(c.byref(n.state),synthetic_rom,len(synthetic_rom),c.byref(o))==5 and bytes(n.state)==before
    frame=n.state.frame_count;rng=w[0xbe];assert n.lib.magitek_battle_finish_ordinary_hit(c.byref(n.state),6)==1
    assert get(w,0x3224)==447 and w[0x3aac]==1 and w[0x3238]==255 and w[0x3210]==0 and w[0x32e0]==6
    assert n.state.frame_count==frame and w[0xbe]==rng
    before=bytes(n.state);assert n.lib.magitek_battle_finish_ordinary_hit(c.byref(n.state),6)==0 and bytes(n.state)==before

@pytest.mark.parametrize('mode,size',[(2,0x300000),(4,0x2fffff)])
def test_invalid_context(synthetic_rom,mode,size):
    n,w=state();n.state.mode=mode;before=bytes(n.state);o=Hit()
    assert n.lib.magitek_battle_monster_hit_frame(c.byref(n.state),synthetic_rom,size,c.byref(o))==-1 and bytes(n.state)==before

def test_idle_wrapper_and_tick(synthetic_rom):
    n,w=state();w[0x32d8]=255;w[0x3203]=255;w[0x3aac]=1;w[0x3238]=255;w[0x3a91]=11;w[0xe]=1;w[0x3a6c]=1;put(w,0x3224,256);o=Hit();f=n.lib.magitek_battle_ordinary_frame
    assert f(c.byref(n.state),synthetic_rom,len(synthetic_rom),c.byref(o))==0
    assert w[0xbe]==0xa4 and w[0x3a91]==11
    assert f(c.byref(n.state),synthetic_rom,len(synthetic_rom),c.byref(o))==1
    assert w[0xbe]==0xa5 and w[0x3a91]==12 and get(w,0x3a44)==1 and get(w,0x3dcc)==1 and get(w,0x3224)==496

"""INT-06I: synthetic CheckRetal creation and KO queue cancellation."""
import ctypes as c
import pytest
from test_mgas_battle_init import battle
from test_mgas_victory import put,get
from test_mgas_encounter import setup
from test_mgas_aftermath import hit_setup

def reaction():
    n,w=battle();w[0x340a]=255;w[0x341a]=255;w[0x3184:0x3204]=b'\xff'*128;w[0x32cc:0x32e0]=b'\xff'*20
    w[0x3268:0x327c]=b'\xff'*20;w[0x3aa0]=3;w[0x3a7b]=0xab
    for i in (4,5):
        x=2*i;w[0x3aa0+x]=1;w[0x32e0+x]=128;put(w,0x3268+x,12+i)
    put(w,0x33fe,0x300);return n,w

def check(n):return n.lib.magitek_battle_check_retal_monsters(c.byref(n.state))

def test_descending_retal_creation():
    n,w=reaction();assert check(n)==1
    assert bytes(w[0x3920:0x3922])==bytes([10,8]) and w[0x3a69]==2
    assert (w[0x32d7],w[0x32d5])==(127,126)
    for node in (126,127):
        assert w[0x3184+node]==node and bytes(w[0x3420+2*node:0x3422+2*node])==bytes([31,171]) and get(w,0x3520+2*node)==1 and w[0x3620+2*node]==0
    assert get(w,0x33fe)==0
    assert check(n)==1 and w[0x3a69]==2

@pytest.mark.parametrize('kind,expected',[('counter',0),('dead_counter',1),('self',1),('disabled',0),('no_ai',1)])
def test_retal_gates(kind,expected):
    n,w=reaction()
    if kind=='counter':w[0xb1]=1
    if kind=='dead_counter':w[0xb1]=1;put(w,0x3a56,0x100)
    if kind=='self':w[0x32e8]=132
    if kind=='disabled':w[0x341a]=0
    if kind=='no_ai':put(w,0x3268+8,65535)
    assert check(n)==1 and w[0x3a69]==expected

@pytest.mark.parametrize('kind',['bad_actor','full_ring','full_pool','invalid_pointer','immediate','player'])
def test_retal_atomic(kind):
    n,w=reaction()
    if kind=='bad_actor':w[0x32e8]=255
    if kind=='full_ring':w[0x3a69]=255
    if kind=='full_pool':w[0x3184:0x3204]=bytes(range(128))
    if kind=='invalid_pointer':put(w,0x3268+8,0x4000)
    if kind=='immediate':w[0x340a]=1
    if kind=='player':w[0x32e0]=132;w[0x11a2]=1
    old=bytes(n.state);assert check(n)==-2 and bytes(n.state)==old

def test_ko_cleanup_pending_normal_action(setup):
    hit_setup(setup,10);n,s,w,e,d,r,run=setup;w[0x340a]=255
    f=n.lib.magitek_battle_action_append;f.argtypes=[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16]
    assert f(c.byref(s),4,0,255,1,0)==127
    assert run(10)==3 and w[0x32d4]==127
    assert run(11)==3 and w[0x32d4]==255 and w[0x3184+127]==255 and w[0x3a77]==0


def test_queued_ko_from_hit_through_controller(setup):
    hit_setup(setup,10,pending=True);n,s,w,e,d,r,run=setup
    assert w[0x32d4]==126 and run(10)==3 and w[0x32d4]==126
    assert run(11)==3 and w[0x32d4]==255 and w[0x3184+126]==255

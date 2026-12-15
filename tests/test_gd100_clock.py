import ctypes as c
import pytest
from magitek.native_host import MagitekNativeHost

class Action(c.Structure):
    _fields_=[('actor',c.c_uint8),('command',c.c_uint8),('attack',c.c_uint8),('targets',c.c_uint16)]

def setup():
    n=MagitekNativeHost();n.state.mode=4;w=n.state.wram;w[0x2bae]=255;w[0x33f8]=w[0x3ee2]=255
    n.lib.magitek_battle_clock_frame.argtypes=[c.c_void_p];n.lib.magitek_battle_clock_frame.restype=c.c_int
    n.lib.magitek_battle_peek_action.argtypes=[c.c_void_p,c.POINTER(Action)];n.lib.magitek_battle_peek_action.restype=c.c_int
    return n,w

def put(w,p,v):w[p:p+2]=v.to_bytes(2,'little')
def get(w,p):return int.from_bytes(w[p:p+2],'little')
def step(n):return n.lib.magitek_battle_clock_frame(c.byref(n.state))

@pytest.mark.parametrize('slot',range(10))
def test_autonomous(slot):
    n,w=setup();x=slot*2;w[0x3aa0+x]=1;put(w,0x3218+x,10000);put(w,0x3ac8+x,300)
    for i in range(100):assert step(n)==(0 if i%2==0 else 1)
    assert get(w,0x3218+x)==25000 and get(w,0x3a3e)==50 and n.state.frame_count==100

@pytest.mark.parametrize('flag',[0,5,17,33,65,117])
def test_ineligible(flag):
    n,w=setup();w[0x3aa0]=flag;put(w,0x3218,10000);put(w,0x3ac8,300);step(n);assert step(n)==1;assert get(w,0x3218)==10000

@pytest.mark.parametrize('flag,expected',[(1,3),(9,5)])
def test_boundary(flag,expected):
    n,w=setup();w[0x3aa0]=flag;put(w,0x3218,65530);put(w,0x3ac8,300);step(n);before=bytes(n.state);assert step(n)==expected;assert bytes(n.state)==before

def test_pause_wrap():
    n,w=setup();w[0xe]=w[0x3a6c]=255;w[0x2f41]=w[0x3a8f]=1;assert step(n)==2;assert w[0xe]==w[0x3a6c]==0;w[0x2f41]=0;assert step(n)==0;assert step(n)==1

@pytest.mark.parametrize('q',[0,8,16,24])
def test_action(q):
    n,w=setup();w[0x3a6a]=q;w[0x2bae+q:0x2bae+q+5]=bytes([2,0,4,0,5]);a=Action();before=bytes(n.state);assert n.lib.magitek_battle_peek_action(c.byref(n.state),c.byref(a))==1;assert (a.actor,a.command,a.attack,a.targets)==(2,0,4,1280);assert step(n)==4 and bytes(n.state)==before

def test_bad_queue():
    n,w=setup();w[0x3a6a]=1;assert step(n)==-1

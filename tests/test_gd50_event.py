import sys
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parents[1]),str(Path(__file__).resolve().parents[1]/"tools")]
import ctypes as c
import pytest
from magitek.native_host import MagitekNativeHost
from gd43_event import step_event
@pytest.fixture
def vm():
 n=MagitekNativeHost();r=bytearray(3145728);n.state.wram[0xe5:0xe8]=[1,0,202];f=n.lib.magitek_event_step;f.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t];f.restype=c.c_int
 def step():return f(c.byref(n.state),(c.c_ubyte*len(r)).from_buffer(r),len(r))
 return n,r,step
@pytest.mark.parametrize('op',list(range(0xd0,0xde))+[0xfb,0xfd,0])
def test_parity(vm,op):
 n,r,step=vm;r[0xa0001:0xa0003]=bytes([op,255]);w=bytearray(n.state.wram);expected=step_event(w,r);assert step()=={'continue':1,'yield':2,'unsupported_opcode':-1}[expected];assert bytes(n.state.wram)==w
@pytest.mark.parametrize('op,count',[(0xb2,1),(0xb3,3)])
def test_call(vm,op,count):
 n,r,step=vm;r[0xa0001:0xa0006]=bytes([op,16,0,0,0] if op==0xb2 else [op,count,16,0,0]);r[0xa0010]=0xfe
 assert step()==1;assert n.state.wram[0xe8]==3
 for i in range(count):assert step()==1
 assert n.state.wram[0xe8]==0;assert n.state.wram[0xe5]==(5 if op==0xb2 else 6)
def test_underflow(vm):
 n,r,step=vm;r[0xa0001]=0xfe;w=bytes(n.state.wram);assert step()==-2;assert bytes(n.state.wram)==w
class Entrance(c.Structure):
 _fields_=[('target',c.c_uint16),('raw_target',c.c_uint16),('x',c.c_uint8),('y',c.c_uint8)]
@pytest.mark.parametrize('long,raw,x,y',[(0,bytes([2,3,0x22,0x83,4,5]),2,3),(1,bytes([2,3,0x82,0x22,0x83,4,5]),2,5),(1,bytes([2,3,2,0x22,0x83,4,5]),4,3)])
def test_entrance(vm,long,raw,x,y):
 n,_,_=vm;f=n.lib.magitek_resolve_entrance;f.argtypes=[c.c_char_p,c.c_size_t,c.c_int,c.c_uint8,c.c_uint8,c.POINTER(Entrance)];o=Entrance();assert f(raw,len(raw),long,x,y,c.byref(o))==1;assert (o.target,o.raw_target,o.x,o.y)==(0x122,0x8322,4,5);assert f(raw,len(raw),long,0,0,c.byref(o))==0

def test_occupancy(vm):
 n,_,_=vm;f=n.lib.magitek_capture_occupancy;f.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.c_uint,c.c_uint];n.state.wram[0x86]=n.state.wram[0x87]=3;o=(c.c_uint8*4)();n.state.wram[0x2000]=128;assert f(c.byref(n.state),o,4,2,2)==0;assert list(o)==[0,1,1,1];n.state.wram[0x2001]=128;assert f(c.byref(n.state),o,4,2,2)==0;assert list(o)==[0,0,1,1]

def test_npc_switch(vm):
 n,_,_=vm;f=n.lib.magitek_npc_switch;f.argtypes=[c.c_void_p,c.c_uint];assert f(c.byref(n.state),255)==0;n.state.wram[0x1eff]=128;assert f(c.byref(n.state),255)==1;assert f(c.byref(n.state),256)==-1

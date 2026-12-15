import ctypes,sys
from pathlib import Path
R=Path(__file__).resolve().parents[1];sys.path[:0]=[str(R),str(R/'tools')]
from magitek.native_host import MagitekNativeHost
from gd43_event import step_event
import pytest

def test_timed_cache():
 n=MagitekNativeHost();n.lib.magitek_field_init(ctypes.byref(n.state),19,1,1);p=bytearray(512);p[0]=3;p[256]=15
 for _ in range(16):n.step_map(('RIGHT',),19,bytes(9),3,3,p,timed=True)
 assert n.snapshot()['position']==(1,1)
 assert int.from_bytes(bytes(n.state.wram[0x869:0x86c]),'little')==8192
 n.step_map((),19,bytes(9),3,3,p,timed=True);assert n.snapshot()['position']==(2,1)

def test_timed_height_and_gate():
 n=MagitekNativeHost();n.lib.magitek_field_init(ctypes.byref(n.state),19,1,1);p=bytearray(512);p[0]=1;p[256]=15;n.state.wram[0xb2]=2;n.state.wram[0x55a]=1
 n.step_map(('RIGHT',),19,bytes(9),3,3,p,timed=True);assert n.state.wram[0xb2]==2
 n.state.wram[0x55a]=5;n.step_map(('RIGHT',),19,bytes(9),3,3,p,timed=True);assert n.state.wram[0xb2]==1

@pytest.mark.parametrize('op',range(0xd0,0xde))
def test_event_bits(op):
 w=bytearray(131072);r=bytearray(3145728);pc=0xca0001;w[0xe5:0xe8]=pc.to_bytes(3,'little');r[0xa0001:0xa0003]=bytes([op,255]);at=0x1e80+((op-0xd0)//2)*32+31;w[at]=0xff if op&1 else 0
 assert step_event(w,r)=='continue';assert w[at]==(127 if op&1 else 128);assert int.from_bytes(w[0xe5:0xe8],'little')==pc+2

def test_event_unsupported_atomic():
 w=bytearray(131072);r=bytearray(3145728);w[0xe5:0xe8]=(0xca0001).to_bytes(3,'little');old=bytes(w);assert step_event(w,r)=='unsupported_opcode';assert bytes(w)==old

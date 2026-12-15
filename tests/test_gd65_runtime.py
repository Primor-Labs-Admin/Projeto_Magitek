import ctypes as c
import pytest
from test_gd50_event import vm
from magitek.native_host import MagitekNativeHost

def call(n,name,args,types):
 f=getattr(n.lib,name);f.argtypes=[c.c_void_p]+types;f.restype=c.c_int;return f(c.byref(n.state),*args)

def put(w,offset,v,size=2):w[offset:offset+size]=v.to_bytes(size,'little')
def get(w,offset,size=2):return int.from_bytes(w[offset:offset+size],'little')
@pytest.mark.parametrize('op',range(0xc0,0xd0))
@pytest.mark.parametrize('flag',[False,True])
def test_branch(vm,op,flag):
 n,r,step=vm;count=(op&7)+1;n.state.wram[0x1e80]=int(flag);body=bytes([op])+bytes([0,128])*count+bytes([0x80,0,0]);r[0xa0001:0xa0001+len(body)]=body
 assert step()==1;assert get(n.state.wram,0xe5,3)==(0xca0080 if flag else 0xca0001+len(body))
@pytest.mark.parametrize('op,frames',[(0x91,15),(0x92,30),(0x93,45),(0x94,60),(0x95,120),(0xb4,3),(0xb5,45)])
def test_pause(vm,op,frames):
 n,r,step=vm;r[0xa0001:0xa0003]=bytes([op,3]);assert step()==5;assert get(n.state.wram,0xe3)==frames
@pytest.mark.parametrize('op,amount',[(0x84,30),(0x85,10)])
def test_gil(vm,op,amount):
 n,r,step=vm;put(n.state.wram,0x1860,20,3);r[0xa0001:0xa0004]=bytes([op,10,0]);assert step()==1;assert get(n.state.wram,0x1860,3)==amount
@pytest.mark.parametrize('op,expected',[(0x80,2),(0x81,0)])
def test_item(vm,op,expected):
 n,r,step=vm;n.state.wram[0x1869]=7;n.state.wram[0x1969]=1;r[0xa0001:0xa0003]=bytes([op,7]);assert step()==1;assert n.lib.magitek_inventory_count(c.byref(n.state),7)==expected
@pytest.mark.parametrize('op,startup',[(0x4c,0xc0),(0x4d,0xe0)])
@pytest.mark.parametrize('rnd,expected',[(0x10,0x54),(0xc0,0x155)])
def test_battle_request(vm,op,startup,rnd,expected):
 n,r,step=vm;r[0xa0001:0xa0004]=bytes([op,4,8]);r[0xfd01]=rnd;r[0xf5010:0xf5014]=bytes([0x54,0,0x55,1]);assert step()==6;w=n.state.wram;assert get(w,0x11e0)==expected and w[0x11e2]==8 and w[0x56]==1 and w[0x11fa]==startup;assert get(w,0xe5,3)==0xca0004
@pytest.mark.parametrize('op,high',[(0xdc,0x0f),(0xdd,0x5f)])
def test_object_jump(vm,op,high):
 n,r,_=vm;w=n.state.wram;w[0xdd]=2;put(w,0x803,0);w[0x87c]=1;put(w,0x883,0xca0001,3);r[0xa0001:0xa0004]=bytes([op,0xe0,1]);r[0x59ad+high]=12
 assert call(n,'magitek_object_scripts_frame',[ (c.c_ubyte*len(r)).from_buffer(r),len(r),64],[c.c_void_p,c.c_size_t,c.c_uint])==0;assert w[0x887]==high-1 and w[0x86f]==12
@pytest.mark.parametrize('fade',[0,1])
def test_map_request(vm,fade):
 n,r,_=vm;n.lib.magitek_field_init(c.byref(n.state),19,2,3);w=n.state.wram;assert call(n,'magitek_request_event_map',[39,38,1,0x80,fade],[c.c_uint16,c.c_uint8,c.c_uint8,c.c_uint8,c.c_int])==1;assert get(w,0x1f64)==39 and list(w[0x1fc0:0x1fc2])==[38,1] and w[0x84]==1

def test_trigger(vm):
 n,r,_=vm;n.lib.magitek_field_init(c.byref(n.state),39,2,3);w=n.state.wram;put(w,0xe5,0xca0000,3);put(w,0xe8,0);put(w,0x869,2<<12,3);put(w,0x86c,3<<12,3);w[0xaf]=2;w[0xb0]=3;w[0x87c]=2;w[0x84]=w[0x59]=0
 assert call(n,'magitek_event_trigger_at',[bytes([2,3,0x10,0,0]),5],[c.c_char_p,c.c_size_t])==1;assert get(w,0xe5,3)==0xca0010 and w[0xe8]==3 and w[0x87c]==4

def test_real_map_record_tables():
 import os
 from pathlib import Path
 from studio_import import read_rom
 rom=os.environ.get('MAGITEK_TEST_ROM')
 if not rom:pytest.skip('Set MAGITEK_TEST_ROM to the verified USA 1.0 ROM')
 b=read_rom(Path(rom));f=MagitekNativeHost().lib.magitek_map_records;f.argtypes=[c.c_char_p,c.c_size_t,c.c_uint,c.c_uint,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)];f.restype=c.c_int
 for k,stride,expected in [(0,5,1164),(1,6,1129),(2,7,152)]:
  count=0
  for i in range(415):
   p=c.c_void_p();n=c.c_size_t();assert f(b,len(b),i,k,c.byref(p),c.byref(n))==0;assert n.value%stride==0;count+=n.value//stride
  assert count==expected

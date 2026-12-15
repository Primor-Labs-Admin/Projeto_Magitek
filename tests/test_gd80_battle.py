import ctypes as c, os
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom

@pytest.fixture(scope='module')
def api():
 n=MagitekNativeHost(); l=n.lib
 for name in ('formation','monster'):
  f=getattr(l,'magitek_battle_'+name); f.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.c_void_p,c.c_size_t]; f.restype=c.c_int
 l.magitek_atb_constant.argtypes=[c.c_uint8]*4;l.magitek_atb_constant.restype=c.c_uint16
 l.magitek_atb_add.argtypes=[c.c_uint16,c.c_uint16,c.POINTER(c.c_uint16)];l.magitek_atb_add.restype=c.c_int
 l.magitek_battle_slot.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.POINTER(c.c_uint16),c.POINTER(c.c_uint8)];l.magitek_battle_slot.restype=c.c_int
 return l
@pytest.mark.parametrize('speed,status,enemy,factor,expected',[(33,0,0,207,318),(35,0,0,207,330),(36,0,0,207,336),(25,0,1,207,216),(30,0,1,207,240),(33,4,0,207,159),(33,8,0,207,417),(255,0,0,207,114),(33,12,0,207,159)])
def test_constant(api,speed,status,enemy,factor,expected):assert api.magitek_atb_constant(speed,status,enemy,factor)==expected
@pytest.mark.parametrize('a,b,result,overflow',[(0,0,0,0),(0x9fff,318,0xa13d,0),(65535,1,0,1),(65530,318,56,1),(65535,65535,254,1)])
def test_add(api,a,b,result,overflow):
 o=c.c_uint16();assert api.magitek_atb_add(a,b,c.byref(o))==overflow and o.value==result
@pytest.mark.parametrize('slot',range(6))
def test_slot(api,slot):
 f=bytearray(16);f[1]=f[14]=1<<slot;f[2+slot]=12; a=c.c_uint16();p=c.c_uint8();assert api.magitek_battle_slot(bytes(f),16,slot,c.byref(a),c.byref(p))==0 and (a.value,p.value)==(268,1)
def test_tables(api):
 p=os.getenv('MAGITEK_TEST_ROM');assert p,'ROM required for GD80 real table test';b=read_rom(Path(p));
 for name,count,base,stride,sz in [('formation',576,0xf6200,15,16),('monster',384,0xf0000,32,32)]:
  f=getattr(api,'magitek_battle_'+name);o=(c.c_uint8*sz)()
  for i in range(count):assert f(b,len(b),i,o,sz)==0 and bytes(o)==b[base+i*stride:base+i*stride+sz]
  assert f(b,len(b),count,o,sz)==-1 and f(b,len(b)-1,0,o,sz)==-1 and f(b,len(b),0,o,sz-1)==-1

def test_native_monster_stats(api):
 b=read_rom(Path(os.environ['MAGITEK_TEST_ROM']));n=MagitekNativeHost();f=api.magitek_battle_load_monster_stats;f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.c_uint,c.c_uint];f.restype=c.c_int
 for i in range(384):
  assert f(c.byref(n.state),b,len(b),0,i)==0;p=b[0xf0000+i*32:0xf0020+i*32];w=n.state.wram;x=8
  for addr,off in [(0x3bb8,5),(0x3d84,12),(0x3d98,14),(0x3bf4,8),(0x3c1c,8),(0x3c08,10),(0x3c30,10)]:assert bytes(w[addr+x:addr+x+2])==p[off:off+2]
  for addr,off in [(0x3b68,1),(0x3ca8,26),(0x3b7c,2),(0x3b18,16),(0x3b19,0)]:assert w[addr+x]==p[off]
  assert w[0x3b41+x]==min(255,p[7]+p[7]//2)
 assert f(c.byref(n.state),b,len(b),6,0)==-1

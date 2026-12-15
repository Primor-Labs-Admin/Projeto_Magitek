import ctypes as c,os
from pathlib import Path
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom
from studio_field import layer_layout,terrain

def test_native_map_resources():
 b=read_rom(Path(os.environ['MAGITEK_TEST_ROM']));l=MagitekNativeHost().lib
 f=l.magitek_map_layout;f.argtypes=[c.c_char_p,c.c_size_t,c.c_uint,c.c_uint,c.c_void_p,c.c_size_t,c.POINTER(c.c_uint),c.POINTER(c.c_uint)];f.restype=c.c_int
 t=l.magitek_map_terrain;t.argtypes=[c.c_char_p,c.c_size_t,c.c_uint,c.c_void_p,c.c_size_t];t.restype=c.c_int
 out=(c.c_uint8*16384)();cache={};ok=0;bad=0
 for i in range(415):
  p=b[0x2d8f00+i*33:0x2d8f00+(i+1)*33];assert t(b,len(b),i,out,len(out))==0;assert bytes(out[:512])==terrain(b,p[4])
  for j in range(3):
   w=c.c_uint();h=c.c_uint();rc=f(b,len(b),i,j,out,len(out),c.byref(w),c.byref(h))
   try: v,x,y,_=layer_layout(b,p,j,cache)
   except ValueError: assert rc==-1;bad+=1;continue
   assert rc==0 and (w.value,h.value)==(x,y) and bytes(out[:x*y])==v;ok+=1
 assert ok==913 and bad==332

def test_lzss_bounds():
 l=MagitekNativeHost().lib;f=l.magitek_decode_lzss;f.argtypes=[c.c_char_p,c.c_size_t,c.c_void_p,c.c_size_t,c.POINTER(c.c_size_t)];f.restype=c.c_int
 o=(c.c_uint8*8)();n=c.c_size_t();assert f(b'\x04\x00\x01A',4,o,8,c.byref(n))==0 and n.value==1 and o[0]==65
 for bad,cap in [(b'\x05\x00\x01A',8),(b'\x04\x00\x00A',8),(b'\x04\x00\x01A',0)]:assert f(bad,len(bad),o,cap,c.byref(n))==-1

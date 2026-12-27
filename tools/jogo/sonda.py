"""Sonda interativa das telas do jogo (ROM em MAGITEK_TEST_ROM; nenhum dado do jogo fica aqui).

Uso, num script ao lado:
    from sonda import *
    load('estado.state'); run(20); tap('X', 90); print(ram[0x26]); shot().save('/tmp/tela.png')
Na primeira importacao compila sonda.c com o nucleo de oracle/lakesnes.
"""
import ctypes as C,os,subprocess,tempfile
from pathlib import Path
import numpy as np
from PIL import Image
RAIZ=Path(__file__).resolve().parents[2]
_so=Path(tempfile.mkdtemp())/'sonda.so'
_nucleo=RAIZ/'oracle'/'lakesnes'
subprocess.check_call(['cc','-O2','-w','-fPIC','-shared','-I',str(_nucleo),str(RAIZ/'tools/jogo/sonda.c'),*[str(f) for f in _nucleo.glob('*.c') if f.name!='ppu.c'],'-lm','-o',str(_so)])
L=C.CDLL(str(_so))
rom=Path(os.environ['MAGITEK_TEST_ROM']).read_bytes()
L.s_rom(rom,len(rom))
for f,t in(('s_ram',C.c_uint8),('s_vram',C.c_uint16),('s_oam',C.c_uint16),('s_hoam',C.c_uint8),('s_cg',C.c_uint16)):getattr(L,f).restype=C.POINTER(t)
ram=np.ctypeslib.as_array(L.s_ram(),(0x20000,));vram=np.ctypeslib.as_array(L.s_vram(),(0x8000,));oam=np.ctypeslib.as_array(L.s_oam(),(256,));hoam=np.ctypeslib.as_array(L.s_hoam(),(32,))
quer=C.c_int.in_dll(L,'quer');masc=C.c_int.in_dll(L,'mascara')
img=np.ctypeslib.as_array((C.c_uint32*(224*256)).in_dll(L,'img')).reshape(224,256)
linfo=np.ctypeslib.as_array((C.c_uint32*(225*24)).in_dll(L,'linfo')).reshape(225,24)
B=dict(B=1,Y=2,SEL=4,ST=8,U=16,D=32,L=64,R=128,A=256,X=512,l=1024,r=2048)
def load(p):d=open(p,'rb').read();assert L.s_load(d,len(d))
def save():
    n=L.s_save(None);b=C.create_string_buffer(n);L.s_save(b);return b.raw
def restore(d):assert L.s_load(d,len(d))
def run(n=1,*b):L.s_run(sum(B[x] for x in b),n)
def tap(b,w=12):run(4,b);run(w)
def shot(m=31):
    """um quadro sem gastar o estado"""
    s=save();quer.value=1;masc.value=m;run(1);quer.value=0;i=img.copy();restore(s)
    return Image.fromarray(np.stack([i>>16&255,i>>8&255,i&255],2).astype('uint8'))
def sheet(ims,f,c=3,z=1):
    w,h=256*z,224*z;S=Image.new('RGB',(c*(w+4),-(-len(ims)//c)*(h+4)),(255,0,255))
    for k,i in enumerate(ims):S.paste(i.resize((w,h),0),(k%c*(w+4),k//c*(h+4)))
    S.save(f)
def lines():
    s=save();quer.value=1;masc.value=31;run(1);quer.value=0;r=linfo.copy();restore(s)
    p=None
    for l in range(1,225):
        t=tuple(r[l][:18]);
        if t!=p:print(l,' '.join('%x'%v for v in t))
        p=t

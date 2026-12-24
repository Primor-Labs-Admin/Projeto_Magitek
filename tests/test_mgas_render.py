"""INT-03: independent planar/stencil reference, graphics frame and BRR assets."""
import ctypes as c
import os, random, struct
from pathlib import Path
import pytest
from test_trs_assets import lib, rom, pack
from test_mgas_animation import make_pack
from test_trs_av import ref_block
from mg03_render_reference import run

P=c.c_void_p;S=c.c_size_t;U=c.c_uint;B=c.c_uint8;I=c.c_int16
MON=128*128*4; EFFECT=256*224*4
class Info(c.Structure):
    _fields_=[('bytes',c.c_uint32),('loop',c.c_uint32),('pitch',c.c_uint16),('adsr',c.c_uint16)]
def api(l):
    l.magitek_decode_tile.argtypes=[P,S,U,U,P,S]
    l.magitek_render_monster.argtypes=[P,S,U,U,P,S]
    l.magitek_render_effect.argtypes=[P,S,U,U,U,c.c_int,c.c_int,U,P,S]
    l.magitek_instrument_info.argtypes=[P,S,U,c.POINTER(Info)]
    l.magitek_instrument_pcm.argtypes=[P,S,U,P,S,c.POINTER(S)]
    return l

def planar(tile,bpp):
    planes=[tile[0:16:2],tile[1:16:2]]
    if bpp==3:planes.append(tile[16:24])
    if bpp==4:planes.extend((tile[16:32:2],tile[17:32:2]))
    return [[sum(((plane[y]>>(7-x))&1)<<i for i,plane in enumerate(planes)) for x in range(8)] for y in range(8)]

def rgba(pal,index):
    if not index:return b'\0'*4
    v=int.from_bytes(pal[index*2:index*2+2],'little')
    return bytes([round(((v>>k)&31)*255/31) for k in (0,5,10)]+[255])

@pytest.mark.parametrize('bpp',[2,3,4])
@pytest.mark.parametrize('flags',[0,1,2,3])
def test_planar(lib,bpp,flags):
    f=api(lib).magitek_decode_tile;rng=random.Random(721+bpp);o=(B*64)()
    for i in range(10):
        t=bytes(rng.randrange(256) for _ in range(bpp*8));r=planar(t,bpp)
        assert f(t,len(t),bpp,flags,o,64)==1
        assert list(o)==[r[7-y if flags&2 else y][7-x if flags&1 else x] for y in range(8) for x in range(8)]
    before=bytes(o);assert f(t,len(t)-1,bpp,flags,o,64)==0 and bytes(o)==before

@pytest.mark.parametrize('large',[0,1])
@pytest.mark.parametrize('bpp',[3,4])
@pytest.mark.parametrize('flip',[0,1])
def test_synthetic_monster(lib,large,bpp,flip):
    meta=bytearray(384*5);meta[:5]=struct.pack('<H',0x8000 if bpp==3 else 0)+bytes([0x80 if large else 0,0,0])
    pals=bytearray(0x3000);struct.pack_into('<H',pals,2,0x001f);struct.pack_into('<H',pals,4,0x7c00)
    small=bytearray(128*8);big=bytearray(48*32);st=big if large else small;st[0]=0xa0
    gfx=bytearray(0x2c370);gfx[0:16:2]=b'\xff'*8;gfx[bpp*8+1:bpp*8+16:2]=b'\xff'*8
    p=make_pack((19,meta),(20,pals),(21,small),(22,big),(23,gfx));o=(B*MON)();f=api(lib).magitek_render_monster
    assert f(p,len(p),0,flip,o,MON)==1
    side=128 if large else 64;e=bytearray(MON)
    for y in range(8):
        for x in range(8):
            for offset,col in [(0,b'\xff\0\0\xff'),(16,b'\0\0\xff\xff')]:
                xx=x+offset;xx=side-1-xx if flip else xx;j=(128*y+xx)*4;e[j:j+4]=col
    assert bytes(o)==e
    before=bytes(o);assert f(p,len(p)-1,0,flip,o,MON)==0 and bytes(o)==before
    assert f(p,len(p),384,flip,o,MON)==0 and bytes(o)==before

@pytest.mark.parametrize('bpp',[2,3])
@pytest.mark.parametrize('flip',[0,1])
def test_synthetic_effect(lib,bpp,flip):
    prop=bytearray(650*6);prop[:6]=bytes([1|(128 if bpp==2 else 0),0,0,0,2,2])
    ptr=bytearray(2949*2);struct.pack_into('<HH',ptr,0,0x141,0x145)
    frames=bytearray(0xead8-0x141);frames[:4]=bytes((0x11,0,255,255))
    pal=bytearray(0xf00);struct.pack_into('<H',pal,2,0x03e0)
    maps=bytearray(0x2000 if bpp==2 else 0x6000);struct.pack_into('<H',maps,0,0x4001)
    gfx=bytearray(0x59a0 if bpp==2 else 0x1c998);gfx[8*bpp]=0x80
    p=make_pack((17,frames),(24,pal),(29,prop),(30,ptr),(26 if bpp==2 else 25,maps),(28 if bpp==2 else 27,gfx))
    o=(B*EFFECT)();f=api(lib).magitek_render_effect
    assert f(p,len(p),0,0,0,64,64,flip,o,EFFECT)==1
    e=bytearray(EFFECT);x=64+7 if not flip else 64-16+8;j=(64*256+x)*4;e[j:j+4]=b'\0\xff\0\xff';assert bytes(o)==e
    assert f(p,len(p),0,1,0,64,64,flip,o,EFFECT)==0 and bytes(o)==e
    assert f(p,len(p)-1,0,0,0,64,64,flip,o,EFFECT)==0 and bytes(o)==e

def test_synthetic_instrument(lib):
    ptr=bytearray(63*3);ptr[:3]=bytes((0x35,0x4a,0xc5));loop=bytearray(63*2);struct.pack_into('<H',loop,0,9)
    pitch=bytearray(126);adsr=bytearray(126);brr=bytearray(0x85c7a-0x54a35);brr[:11]=b'\x09\x00\x01'+b'\x12'*8
    p=make_pack((31,ptr),(32,loop),(33,pitch),(34,adsr),(35,brr));f=api(lib);info=Info();o=(I*16)();n=S(77)
    assert f.magitek_instrument_info(p,len(p),0,c.byref(info))==1 and (info.bytes,info.loop)==(9,9)
    assert f.magitek_instrument_pcm(p,len(p),0,o,15,c.byref(n))==0 and n.value==77 and not any(o)
    assert f.magitek_instrument_pcm(p,len(p),0,o,16,c.byref(n))==1 and n.value==16 and list(o)==ref_block(brr[2:11],[0,0])
    before=bytes(o);assert f.magitek_instrument_pcm(p,len(p),1,o,16,c.byref(n))==0 and bytes(o)==before

def test_real_all_monsters(lib,rom,pack):
    f=api(lib).magitek_render_monster;a=(B*MON)();b=(B*MON)()
    for i in range(384):
        assert f(rom,len(rom),i,0,a,MON)==1 and f(pack,len(pack),i,0,b,MON)==1 and bytes(a)==bytes(b)
        # Every decoded pixel checked against independent planar and stencil traversal.
        q=rom[0x127000+i*5:0x127005+i*5];ptr=int.from_bytes(q[:2],'little');p=int.from_bytes(q[2:4],'big');side=16 if p&0x8000 else 8
        bpp=3 if ptr&0x8000 else 4;pos=0x297000+(ptr&0x7fff)*8;pal=rom[0x127820+(p&1023)*16:0x127820+(p&1023)*16+32]
        stencil=0x12ac24+q[4]*32 if side==16 else 0x12a824+q[4]*8;exp=bytearray(MON)
        for y in range(side):
            mask=int.from_bytes(rom[stencil+y*(side//8):stencil+(y+1)*(side//8)],'big')
            for x in range(side):
                if not mask&(1<<(side-1-x)):continue
                tile=planar(rom[pos:pos+8*bpp],bpp);pos+=8*bpp
                for j in range(8):
                    for k in range(8):
                        off=((8*y+j)*128+8*x+k)*4;exp[off:off+4]=rgba(pal,tile[j][k])
        assert all(abs(v-w)<=1 for v,w in zip(a,exp)),i

def test_real_effect_frames(lib,rom,pack):
    f=api(lib).magitek_render_effect;a=(B*EFFECT)();b=(B*EFFECT)();counts={2:0,3:0};nonempty=0
    # Fixed first 100 graphics entries. Some are BG-only, refused as specified.
    for i in range(100):
        p=rom[0x14d000+i*6:0x14d006+i*6];count=p[0]&63
        if not count:continue
        for j in sorted({0,count-1}):
            rc=f(rom,len(rom),i,j,0,128,112,0,a,EFFECT)
            assert f(pack,len(pack),i,j,0,128,112,0,b,EFFECT)==rc
            if rc:
                assert bytes(a)==bytes(b);counts[2 if p[0]&128 else 3]+=1
                nonempty+=bool(any(a[3::4]))
    assert counts[2]>0 and counts[3]>0 and nonempty>0

def test_real_instruments(lib,rom,pack):
    l=api(lib);total=0
    for i in range(63):
        p=int.from_bytes(rom[0x53c5f+3*i:0x53c62+3*i],'little')-0xc00000;n=int.from_bytes(rom[p:p+2],'little')
        info=Info();assert l.magitek_instrument_info(pack,len(pack),i,c.byref(info))==1 and info.bytes==n
        assert info.loop==int.from_bytes(rom[0x53d1c+2*i:0x53d1e+2*i],'little')
        assert info.pitch==int.from_bytes(rom[0x53d9a+2*i:0x53d9c+2*i],'little')
        assert info.adsr==int.from_bytes(rom[0x53e18+2*i:0x53e1a+2*i],'little')
        cap=n//9*16;o=(I*cap)();written=S();assert l.magitek_instrument_pcm(pack,len(pack),i,o,cap,c.byref(written))==1 and written.value==cap
        hist=[0,0];exp=[]
        for off in range(0,n,9):
            pcm=ref_block(rom[p+2+off:p+11+off],hist);hist=pcm[-2:];exp.extend(pcm)
        assert list(o)==exp;total+=cap
    assert total==357616

def test_real_snes_monsters():
    keys=('MAGITEK_TEST_ROM','MAGITEK_TEST_CORE','MAGITEK_GD210_ANCHOR')
    if not all(os.getenv(x) for x in keys):pytest.skip('Private ROM/core/anchor required')
    r=run(*(Path(os.environ[x]) for x in keys));assert r['opaque_pixels']==5848 and r['outside_tolerance']==0

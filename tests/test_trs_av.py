"""Portable shared presentation and audio primitives; no game assets required."""
import ctypes as c
import io, struct, wave, random
import pytest
from test_trs_assets import lib, rom

P=c.c_void_p; S=c.c_size_t; U=c.c_uint; B=c.c_uint8; I=c.c_int16
class Cell(c.Structure):
    _fields_=[('cell',c.c_uint32),('flags',B)]
class Atlas(c.Structure):
    _fields_=[('rgba',P),('bytes',S),('w',U),('h',U)]
class PCM(c.Structure):
    _fields_=[('samples',c.POINTER(I)),('frames',S)]

def hd(lib):
    f=lib.magitek_hd_present_rgb24
    f.argtypes=[P,S,U,U,U,c.POINTER(Cell),S,c.POINTER(Atlas),P,S,P,S,P,S];f.restype=c.c_int
    return f

@pytest.mark.parametrize('factor',[2,4])
def test_scale_original(lib,factor):
    src=bytes((1,2,3,11,12,13));out=(B*(6*factor*factor))();f=hd(lib)
    assert f(src,len(src),2,1,factor,None,0,None,None,0,None,0,out,len(out))==1
    assert bytes(out)==(src[:3]*factor+src[3:]*factor)*factor

@pytest.mark.parametrize('flip',[0,1,2,3])
def test_authorized_atlas_flip(lib,flip):
    rgba=(B*16)(1,2,3,255,4,5,6,255,7,8,9,255,10,11,12,255)
    a=Atlas(c.cast(rgba,P),16,2,2);m=(Cell*1)(Cell(0,4|flip));o=(B*12)();f=hd(lib)
    assert f(b'abc',3,1,1,2,m,1,c.byref(a),None,0,None,0,o,12)==1
    expected=[]
    for y in range(2):
        for x in range(2):
            i=4*((y^(bool(flip&2)))*2+(x^(bool(flip&1))))
            expected.extend(rgba[i:i+3])
    assert list(o)==expected

def test_alpha_and_authority(lib):
    rgba=(B*16)(200,50,100,128,255,255,255,0,4,5,6,255,0,0,0,0)
    a=Atlas(c.cast(rgba,P),16,2,2);m=(Cell*1)(Cell(0,4));o=(B*12)();f=hd(lib)
    base=bytes((20,30,40));under=bytes((10,100,200))*4
    assert f(base,3,1,1,2,m,1,c.byref(a),None,0,None,0,o,12)==1
    assert bytes(o)==base*2+b'\x04\x05\x06'+base
    assert f(base,3,1,1,2,m,1,c.byref(a),under,12,b'\1',1,o,12)==1
    blend=bytes((x*128+y*127+127)//255 for x,y in zip((200,50,100),(10,100,200)))
    assert bytes(o)==blend+under[:3]+b'\x04\x05\x06'+under[:3]
    m[0].flags=0
    assert f(base,3,1,1,2,m,1,c.byref(a),under,12,b'\1',1,o,12)==1 and bytes(o)==base*4

def test_invalid_hd_atomic(lib):
    f=hd(lib);buf=(B*12)(*range(12));before=bytes(buf)
    assert f(buf,3,1,1,2,None,0,None,None,0,None,0,buf,12)==0
    assert f(b'abc',3,1,1,3,None,0,None,None,0,None,0,buf,12)==0
    assert f(b'abc',3,1,1,2,None,0,None,None,0,None,0,buf,11)==0
    assert bytes(buf)==before

def wav(ch,hz,values):
    b=io.BytesIO()
    with wave.open(b,'wb') as w:
        w.setnchannels(ch);w.setsampwidth(2);w.setframerate(hz)
        w.writeframes(struct.pack('<'+'h'*len(values),*values))
    return b.getvalue()

def pcm_api(lib):
    f=lib.CtExternalPcmWav;f.argtypes=[P,S,c.POINTER(PCM)];f.restype=c.c_int
    free=lib.CtExternalPcmFree;free.argtypes=[c.POINTER(PCM)];free.restype=None
    return f,free

@pytest.mark.parametrize('channels,hz,values,expected',[(1,32040,[-32768,0,32767],[-32768,-32768,0,0,32767,32767]),
    (2,32040,[-100,200,300,-400],[-100,200,300,-400]),(1,16020,[0,1000],[0,0,500,500,1000,1000,1000,1000])])
def test_pcm_resample(lib,channels,hz,values,expected):
    f,free=pcm_api(lib);data=wav(channels,hz,values);o=PCM()
    try:
        assert f(data,len(data),c.byref(o))==1
        assert o.frames==len(expected)//2 and list(o.samples[:2*o.frames])==expected
        assert f(data,len(data),c.byref(o))==0 # don't overwrite active buffer
    finally:free(c.byref(o))
    assert not o.samples and o.frames==0

def test_pcm_reject(lib):
    f,free=pcm_api(lib);d=wav(1,32040,[1,2,3]);o=PCM()
    for bad in (d[:-1],d[:8]+b'XXXX'+d[12:],d[:20]+b'\x03\x00'+d[22:],wav(3,32040,[0,0,0]),wav(1,4000,[0])):
        assert f(bad,len(bad),c.byref(o))==0 and not o.samples and o.frames==0
    free(c.byref(o))

def brr_api(lib):
    f=lib.magitek_brr_decode_block;f.argtypes=[P,S,c.POINTER(I),c.POINTER(I),S];f.restype=c.c_int;return f

# Independent integer formulation of the Rainbow Shell/LakeSnes block decoder.
# The two shifts >12 in the real ROM are not asserted against the original DSP.
def ref_block(block,hist):
    shift=block[0]>>4;filt=(block[0]>>2)&3;old,older=hist[1]//2,hist[0]//2;out=[]
    for b in block[1:]:
        for nibble in (b>>4,b&15):
            n=(nibble+8)%16-8
            x=n*(2**shift)//2 if shift<=12 else (-4096 if n<0 else 0)
            coeff=((0,0,1,0,0),(1,-1,16,0,0),(2,-3,32,-1,1),(2,-13,64,-1,3))[filt]
            x+=coeff[0]*old+(coeff[1]*old)//coeff[2]+coeff[3]*older+(coeff[4]*older)//16
            x=(2*max(-32768,min(32767,x))+32768)%65536-32768
            out.append(x);older,old=old,x//2
    return out

@pytest.mark.parametrize('filt',range(4))
def test_brr_all_shifts_and_histories(lib,filt):
    f=brr_api(lib);rng=random.Random(210+filt)
    for shift in range(16):
        for hist in ((0,0),(-32768,32766),(32766,-32768),(-80,400)):
            b=bytes((shift*16+filt*4+1,))+rng.randbytes(8)
            h=(I*2)(*hist);out=(I*16)();expected=ref_block(b,hist)
            assert f(b,9,h,out,16)==1 and list(out)==expected and list(h)==expected[-2:]

def test_brr_reject_atomic(lib):
    f=brr_api(lib);h=(I*2)(0,0);out=(I*16)(*range(16));before=bytes(out)
    b=b'\x01'+bytes(8)
    for n,cap in ((8,16),(10,16),(9,15)):
        assert f(b,n,h,out,cap)==0 and bytes(out)==before and list(h)==[0,0]
    h[1]=1;assert f(b,9,h,out,16)==0 and bytes(out)==before and list(h)==[0,1]

def test_real_instrument_blocks(rom,lib):
    # Local-only validation of all 63 BRR instruments: no PCM or bytes leave test.
    f=brr_api(lib);blocks=unusual=0
    for i in range(63):
        p=int.from_bytes(rom[0x53c5f+3*i:0x53c62+3*i],'little')-0xc00000
        size=int.from_bytes(rom[p:p+2],'little');assert size and size%9==0
        assert 0x54a35<=p<p+2+size<=0x85c7a
        h=(I*2)(0,0);out=(I*16)();hist=[0,0]
        for offset in range(0,size,9):
            b=rom[p+2+offset:p+11+offset];expected=ref_block(b,hist)
            assert f(b,9,h,out,16)==1 and list(out)==expected
            hist=expected[-2:];assert list(h)==hist
            blocks+=1;unusual+=b[0]>>4>12
    assert blocks==22351 and unusual==2

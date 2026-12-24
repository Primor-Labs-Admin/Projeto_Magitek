"""SPC700/S-DSP integration, no proprietary IPL or driver in tests."""
import ctypes as c
import hashlib
import struct
import pytest
from test_trs_assets import lib, rom, pack
from test_mgas_animation import make_pack
P=c.c_void_p; S=c.c_size_t; U=c.c_uint; B=c.c_uint8; I=c.c_int16
LOOP=bytes.fromhex('a3 12 34 56 77 98 ab cd ef') # original synthetic fixture
GOLD='44b43315ff9a308328667603070a78c10b3995119fd1f9f3f57cea88ed591cbd'

def api(l):
    signatures={'create':([],P),'free':([P],None),'reset':([P,P,S,U],c.c_int),
        'write_dsp':([P,U,U],c.c_int),'read_dsp':([P,U,P],c.c_int),
        'write_port':([P,U,U],c.c_int),'read_port':([P,U,P],c.c_int),
        'render':([P,P,S,S],c.c_int),'audition_brr':([P,P,S,S,U,U],c.c_int),
        'audition_instrument':([P,P,S,U,U,U],c.c_int)}
    for n,(args,res) in signatures.items():
        f=getattr(l,'magitek_audio_'+n);f.argtypes=args;f.restype=res
    return l

@pytest.fixture
def audio(lib):
    l=api(lib);a=l.magitek_audio_create();assert a
    try:yield l,a
    finally:l.magitek_audio_free(a)

def render(l,a,frames):
    o=(I*(frames*2))();assert l.magitek_audio_render(a,o,frames,len(o))==1
    return list(o)

def brr(l,a,b=LOOP,pitch=0x1000,loop=0,adsr=0):
    assert l.magitek_audio_audition_brr(a,b,len(b),loop,pitch,adsr)==1

def test_dsp_reference(audio):
    l,a=audio;brr(l,a);o=render(l,a,4096)
    assert min(o)==-7463 and max(o)==6821 and o[::2]==o[1::2]
    # From tools/mg04_dsp_reference.py, compiled against unmodified recovered DSP.
    assert hashlib.sha256(struct.pack('<'+'h'*len(o),*o)).hexdigest()==GOLD

@pytest.mark.parametrize('pitch',[0x800,0x1000,0x1800])
def test_stream_chunking_and_context_isolation(audio,pitch):
    l,a=audio;b=l.magitek_audio_create();assert b
    try:
        brr(l,a,pitch=pitch);brr(l,b,pitch=pitch)
        whole=render(l,a,65536)+render(l,a,128)
        chunks=[]
        for n in [1,7,513,1024,4096,32768,27000,255]: # 65664 samples, crossing 16-bit ring offset
            chunks+=render(l,b,n)
        assert len(chunks)==len(whole) and chunks==whole
    finally:l.magitek_audio_free(b)

@pytest.mark.parametrize('pc',[0x200,0xffc0])
def test_spc_real_port_and_dsp_io(audio,pc):
    l,a=audio;ram=bytearray(65536)
    # MOV $F1,#$80 (IPL bit ignored), MOV A,$F4, MOV $F5,A,
    # MOV $F2,#$0C, MOV $F3,#$5A, STOP. All original synthetic code.
    prog=bytes.fromhex('8f 80 f1 e4 f4 c4 f5 8f 0c f2 8f 5a f3 ff')
    ram[pc:pc+len(prog)]=prog
    assert l.magitek_audio_reset(a,bytes(ram),len(ram),pc)==1
    assert l.magitek_audio_write_port(a,0,123)==1
    assert not any(render(l,a,128))
    o=B();assert l.magitek_audio_read_port(a,1,c.byref(o))==1 and o.value==123
    assert l.magitek_audio_read_dsp(a,0x0c,c.byref(o))==1 and o.value==0x5a

def test_dsp_stereo_mute_and_keyoff(audio):
    l,a=audio;brr(l,a);assert l.magitek_audio_write_dsp(a,1,0)==1
    o=render(l,a,512);assert any(o[::2]) and not any(o[1::2])
    assert l.magitek_audio_write_dsp(a,0x6c,0x60)==1
    assert not any(render(l,a,128))
    assert l.magitek_audio_write_dsp(a,0x6c,0x20)==1
    assert any(render(l,a,128))
    assert l.magitek_audio_write_dsp(a,0x5c,1)==1
    assert not any(render(l,a,512)[-64:])

@pytest.mark.parametrize('header',[0x01,0x11,0xa1])
def test_nonlooping_endx(audio,header):
    l,a=audio;brr(l,a,bytes([header])+LOOP[1:],loop=9)
    o=render(l,a,512);assert not any(o[-64:])
    e=B();assert l.magitek_audio_read_dsp(a,0x7c,c.byref(e))==1 and e.value&1

def test_bad_input_atomic(audio):
    l,a=audio;o=(I*8)(*range(8));before=list(o)
    assert l.magitek_audio_render(a,o,4,8)==0 and list(o)==before
    brr(l,a);assert l.magitek_audio_render(a,o,4,7)==0 and list(o)==before
    for b,loop,pitch in [(LOOP[:-1],0,0x1000),(b'\x00'*9,0,0x1000),(LOOP,9,0x1000),(LOOP,1,0x1000),(LOOP,0,0x4000),(LOOP*2,0,0x1000)]:
        assert l.magitek_audio_audition_brr(a,b,len(b),loop,pitch,0)==0
    assert l.magitek_audio_write_dsp(a,128,0)==0 and l.magitek_audio_write_port(a,4,0)==0
    assert l.magitek_audio_reset(a,bytes(65535),65535,0)==0
    actual=render(l,a,4096);assert hashlib.sha256(struct.pack('<'+'h'*len(actual),*actual)).hexdigest()==GOLD

def test_synthetic_mgas_audio(audio):
    l,a=audio;ptr=bytearray(63*3);ptr[:3]=bytes((0x35,0x4a,0xc5));meta=bytes(126)
    payload=bytearray(0x85c7a-0x54a35);payload[:11]=b'\x09\0'+LOOP
    p=make_pack((31,ptr),(32,meta),(33,meta),(34,meta),(35,payload))
    assert l.magitek_audio_audition_instrument(a,p,len(p),0,0x1000,0)==1
    assert hashlib.sha256(struct.pack('<8192h',*render(l,a,4096))).hexdigest()==GOLD
    assert l.magitek_audio_audition_instrument(a,p,len(p)-1,0,0x1000,0)==0

def test_real_instrument_dsp_mgas_rom(audio,rom,pack):
    l,a=audio;nonzero=0
    for i in range(63):
        assert l.magitek_audio_audition_instrument(a,rom,len(rom),i,0x1000,0)==1,i
        r=render(l,a,1024)
        assert l.magitek_audio_audition_instrument(a,pack,len(pack),i,0x1000,0)==1,i
        assert r==render(l,a,1024),i
        nonzero+=bool(any(r))
    assert nonzero==63

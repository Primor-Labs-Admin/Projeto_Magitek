"""INT-06C controller boundaries; synthetic state is not an emulator oracle."""
import ctypes as c
import os
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from test_mgas_terminate import Return
from test_mgas_victory import Receipt, put, get
from test_mgas_victory_finish import Finish

class Encounter(c.Structure):
    _fields_=[('suspended',Return),('xp',Receipt),('victory',Finish),('phase',c.c_uint32),('map',c.c_uint16),('width',c.c_uint),('height',c.c_uint),('tiles',c.c_uint8*16384),('terrain',c.c_uint8*512)]
class Hit(c.Structure):
    _fields_=[('words',c.c_uint16*5),('bytes',c.c_uint8*7)]

def literal(data):
    raw=b''.join(bytes([255])+data[i:i+8] for i in range(0,len(data),8))
    return (len(raw)+2).to_bytes(2,'little')+raw

@pytest.fixture
def setup():
    n=MagitekNativeHost();s=n.state;w=s.wram;e=Encounter();h=Hit();d=c.c_int()
    r=bytearray(0x300000);p=0x2d8f00+39*33;put(r,p+13,1)
    lay=literal(bytes(256));r[0x19d1b0:0x19d1b0+len(lay)]=lay
    ter=literal(bytes(512));r[0x19a800:0x19a800+len(ter)]=ter
    for base,off in [(0x40000,0x342),(0x1fbb00,0x402),(0x2df480,0x402)]:
        put(r,base+2*39,off);put(r,base+2*40,off)
    n.lib.magitek_field_init(c.byref(s),39,3,4);w[0x87c]=2;w[0x87f]=2;w[0x86]=w[0x87]=15;w[0x56]=1;put(w,0x11e0,7)
    f=n.lib.magitek_encounter_frame;f.argtypes=[c.c_void_p,c.POINTER(Encounter),c.c_void_p,c.c_size_t,c.c_uint16,c.c_uint,c.POINTER(Hit),c.POINTER(c.c_int)];f.restype=c.c_int
    def step(signal=0,joy=0):return f(c.byref(s),c.byref(e),(c.c_ubyte*len(r)).from_buffer(r),len(r),joy,signal,c.byref(h),c.byref(d))
    return n,s,w,e,d,r,step

def ready(v):
    n,s,w,e,d,r,step=v;assert step()==1 and s.mode==4 and e.phase==1
    w[0x3000:0x3010]=bytes([255])*16;w[0x3a74]=w[0x3a76]=1;w[0x33fa]=255;w[0x3ee2]=255
    for i in range(4):w[0x3ed8+2*i]=255
    for i in range(256):w[0x2686+5*i]=255
    for i in range(6):put(w,0x2001+2*i,511)
    put(w,0x3ed4,7);assert step(1)==2 and e.phase==2

@pytest.mark.parametrize('event',[8,10])
def test_special_return_and_continue(setup,event):
    n,s,w,e,d,r,step=setup;ready(setup);w[0x3ee0]=1;w[0x3a6e]=event;w[0xe9f9]=2
    before=bytes(s);assert step()==3 and bytes(s)==before
    assert step(2)==4 and e.phase==3
    assert step()==4 and step()==4 and step()==5
    assert s.mode==2 and e.phase==0 and (e.map,e.width,e.height)==(39,16,16) and w[0x56]==0
    assert step()==0 and s.mode==2
    w[0x56]=1;put(w,0x11e0,8);assert step()==1 and e.suspended.formation==8 and not e.xp.applied and not e.victory.applied

@pytest.mark.parametrize('event',[2,6,12,14])
def test_unhandled_special_is_atomic(setup,event):
    n,s,w,e,d,r,step=setup;ready(setup);w[0x3ee0]=1;w[0x3a6e]=event
    before=bytes(s),bytes(e);assert step(2)==(-2 if event==14 else 7)
    assert (bytes(s),bytes(e))==before

def test_init_guard(setup):
    n,s,w,e,d,r,step=setup;assert step()==1;old=bytes(s),bytes(e);assert step(1)==-1;assert step()==1;assert (bytes(s),bytes(e))==old

def test_unsupported_map_atomic(setup):
    n,s,w,e,d,r,step=setup;r[0x2d8f00+39*33+13]=0;old=bytes(s),bytes(e);assert step()==-2 and (bytes(s),bytes(e))==old

def test_restore_reload_atomic(setup):
    n,s,w,e,d,r,step=setup;ready(setup);w[0x3ee0]=1;w[0x3a6e]=8;assert step(2)==4
    r[0x2d8f00+39*33+13]=0;old=bytes(s),bytes(e);assert step()==-2 and (bytes(s),bytes(e))==old
    r[0x2d8f00+39*33+13]=1;assert step()==5

def test_real_static_scene():
    from studio_import import read_rom
    from encounter_scene import reload_field_scene
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path:pytest.skip('local verified ROM required')
    b=read_rom(Path(path));n=MagitekNativeHost();n.lib.magitek_field_init(c.byref(n.state),39,30,37)
    image=reload_field_scene(n.state,b);assert image.width>=480 and image.height>=592 and image.getbbox()
    n.state.mode=4
    with pytest.raises(ValueError):reload_field_scene(n.state,b)

@pytest.mark.parametrize('gau,expected',[(True,14),(False,15)])
def test_random_event_handoff_atomic(setup,gau,expected):
    n,s,w,e,d,r,step=setup;ready(setup);w[0x3a76]=2;w[0xbe]=10;r[0xfd0b]=0
    if gau:w[0x300b]=0;w[0x11e4]=1
    else:w[0x3003]=0;w[0x1ede]=8
    old=bytes(s),bytes(e);assert step(2)==7 and d.value==expected and (bytes(s),bytes(e))==old

def test_random_guard_atomic(setup):
    n,s,w,e,d,r,step=setup;ready(setup);w[0x3003]=3;old=bytes(s),bytes(e)
    assert step(2)==-1 and (bytes(s),bytes(e))==old

@pytest.mark.parametrize("random_check",["none","gau","shadow","both"])
def test_real_ordinary_scheduler(random_check):
    from studio_import import read_rom
    from mg06b_victory_reference import raw_wram
    import json
    path=os.getenv('MAGITEK_TEST_ROM');bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
    if not path or not (bank/'manifest.json').exists():pytest.skip('private ROM and archived capture required')
    rom=read_rom(Path(path));m=json.loads((bank/'manifest.json').read_text());f=next(x for x in m['fixtures'] if x['id']=='guard_reward_xp');pre=raw_wram((bank/f['save_state_path']).read_bytes())
    n=MagitekNativeHost();s=n.state;w=s.wram;e=Encounter();h=Hit();d=c.c_int()
    n.lib.magitek_field_init(c.byref(s),39,30,37);w[0x87c]=w[0x87f]=2;w[0x56]=1;w[0x11e0:0x11e2]=pre[0x11e0:0x11e2]
    fn=n.lib.magitek_encounter_frame;fn.argtypes=[c.c_void_p,c.POINTER(Encounter),c.c_char_p,c.c_size_t,c.c_uint16,c.c_uint,c.POINTER(Hit),c.POINTER(c.c_int)];fn.restype=c.c_int
    def step(signal=0):return fn(c.byref(s),c.byref(e),rom,len(rom),0,signal,c.byref(h),c.byref(d))
    assert step()==1;n.load_wram(pre);assert step(1)==2
    if random_check!="none":
        # Explicitly select a cursor with two non-triggering original RNG bytes.
        cursor=next(i for i in range(256) if rom[0xfd00+(i+1)%256]>=160 and rom[0xfd00+(i+2)%256]>=16)
        w[0xbe]=cursor
        if random_check in ("gau","both"):w[0x300b]=0;w[0x11e4]|=1
        if random_check in ("shadow","both"):w[0x3003]=0
        # The actor index is a synthetic lookup for this control-flow test.
        # Do not claim a real Gau/Shadow battle capture.
    # Capture is a test boundary, not a driver for game execution.
    assert step(2)==4 and e.xp.applied and e.victory.applied
    if random_check!="none":
        drops=sum(bool(pre[0x3eec+i*2]&0xc2) for i in range(6))
        assert w[0xbe]==(cursor+drops+(2 if random_check=="both" else 1))%256
        if random_check in ("gau","both"):assert not w[0x11e4]&1
    for _ in range(256):
        rc=step()
        if rc==5:break
        assert rc==4
    assert s.mode==2 and e.phase==0 and get(w,0x1860,3)==e.xp.gil_after
    assert get(w,0x82)==39 and (w[0xaf],w[0xb0])==(30,37)

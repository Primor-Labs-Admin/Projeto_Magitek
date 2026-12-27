"""INT-06E isolated initialization and controller boundaries."""
import ctypes as c
import os, json, hashlib
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from test_mgas_battle_init import battle, init_rom, call_init
from test_mgas_victory import put,get
from test_mgas_encounter import setup, ready

P=c.c_void_p; D=c.c_char_p; S=c.c_size_t

def call(n,name,r):
    f=getattr(n.lib,'magitek_battle_'+name);f.argtypes=[P,D,S];f.restype=c.c_int
    return f(c.byref(n.state),bytes(r),len(r))

def init_party(n,w,r):
    w[0x1a6d]=1;w[0x3ee0]=255;w[0x2f49]=0
    w[0x3ed8:0x3ee0]=bytes([255])*8;w[0x3010:0x3018]=bytes([255])*8
    w[0x1850:0x1860]=bytes(16);w[0x1850]=0x21
    p=0x1600;w[p]=0;w[p+8]=7;put(w,p+9,100);put(w,p+11,120);put(w,p+13,10);put(w,p+15,20)
    w[p+26:p+30]=bytes([30,32,25,40]);w[p+31:p+37]=bytes([1,2,255,255,255,255])
    r[0x2d7ca0+10:0x2d7ca0+15]=bytes([10,20,30,5,10]);
    q=0x185000+30;r[q]=1;r[q+20]=20;r[q+21]=150;r[q+16]=0x19
    q=0x185000+60;r[q]=3;r[q+20]=8;r[q+21]=9;r[q+9]=8;r[q+26]=0x21
    q=0x185000+30*255;r[q]=1


def test_party_scalar_projection():
    n,w=battle();r=init_rom();init_party(n,w,r)
    assert call(n,'init_party_props',r)==1
    assert (w[0x3ed8],w[0x3ed9],get(w,0x3010),w[0x3aa0],w[0x3aa1])==(0,0,0,1,32)
    assert (w[0x3b18],w[0x3b19],w[0x3b2c],w[0x3b40],w[0x3b41])==(7,33,58,25,40)
    assert (w[0x3b54],w[0x3b55],w[0x3b68],w[0x3b69],w[0x3b7c],w[0x3bb8],w[0x3bb9])==(226,196,30,0,150,28,39)
    assert (get(w,0x3bf4),get(w,0x3c1c),get(w,0x3c08),get(w,0x3c30),get(w,0x160b))==(100,180,10,20,0x8078)
    before=bytes(n.state);assert call(n,'init_party_props',r)==-2 and bytes(n.state)==before

def test_party_relics_and_saved_status():
    # Relic flags, immunities and the saved status now reach the battle state.
    n,w=battle();r=init_rom();init_party(n,w,r);q=0x185000+60
    r[q+12]=2;r[q+6]=1;r[q+10]=4;w[0x1614]=4
    assert call(n,'init_party_props',r)==1
    assert w[0x3c58]==2 and w[0x331c]==0xfe and w[0x3c45]==0 and w[0x3c44]==8
    assert (w[0x3dd4],w[0x3ee4])==(4,0)      # pending, not applied by this step

@pytest.mark.parametrize('case',['duplicate_slot','invalid_actor','invalid_level','scripted','bad_evasion','no_party','duplicate_actor'])
def test_party_atomic(case):
    n,w=battle();r=init_rom();init_party(n,w,r)
    if case=='duplicate_slot':w[0x1851]=1
    if case=='invalid_actor':w[0x1600]=255
    if case=='invalid_level':w[0x1608]=0
    if case=='scripted':w[0x2f49]=128
    if case=='bad_evasion':r[0x185000+30+26]=15
    if case=='no_party':w[0x1a6d]=0
    if case=='duplicate_actor':w[0x1851]=9;w[0x1625:0x164a]=bytes(w[0x1600:0x1625])
    old=bytes(n.state);assert call(n,'init_party_props',r)==-2 and bytes(n.state)==old

@pytest.mark.parametrize('body,expected',[(bytes([0xf0,0xff,0xfe,0x55,0xfe,0xff,0xff]),(0,65535)),(bytes([0xfc,0xff,0xff,0xff,0xfe,0xff,0xee,0xff]),(0,6)),(bytes([0xee,0xff,0x00,0xff]),(0,2))])
def test_ai_opcode_boundaries(body,expected):
    n,w=battle();r=init_rom();r[0xf8700:0xf8700+len(body)]=body
    f=n.lib.magitek_battle_ai_pointers;f.argtypes=[D,S,c.c_uint,c.POINTER(c.c_uint16),c.POINTER(c.c_uint16)];f.restype=c.c_int
    a,b=c.c_uint16(100),c.c_uint16(200);assert f(bytes(r),len(r),0,c.byref(a),c.byref(b))==1
    assert (a.value,b.value)==expected

@pytest.mark.parametrize('off',[0x394d,0x394f,0x3950,65535])
def test_ai_bounds(off):
    n,w=battle();r=init_rom();put(r,0xf8400,off);r[0xf8700+0x394d:0xf8700+0x3950]=bytes([0xf0,255,255]);f=n.lib.magitek_battle_ai_pointers;f.argtypes=[D,S,c.c_uint,c.POINTER(c.c_uint16),c.POINTER(c.c_uint16)];f.restype=c.c_int
    a,b=c.c_uint16(100),c.c_uint16(200);assert f(bytes(r),len(r),0,c.byref(a),c.byref(b))<0;assert (a.value,b.value)==(100,200)

def test_ai_batch_atomic():
    n,w=battle();r=init_rom();w[0x2001:0x200d]=bytes([255])*12;put(w,0x2001,0);put(w,0x2003,384);r[0xf8700:0xf8702]=b'\xff\xff'
    old=bytes(n.state);assert call(n,'init_monster_ai',r)==-2 and bytes(n.state)==old
    put(w,0x2003,65535);assert call(n,'init_monster_ai',r)==1;assert get(w,0x325c)==0 and get(w,0x3270)==65535

@pytest.mark.parametrize('seed',[0,127,255])
@pytest.mark.parametrize('prefilled',[False,True])
def test_gauge_normal(seed,prefilled):
    n,w=battle();r=init_rom();w[0x3ee1]=255;w[0xbe]=seed;r[0xfd00:0xfe00]=bytes(range(256));w[0x3aa0]=w[0x3aa8]=1
    for i in range(10):w[0x3b19+2*i]=10+i;put(w,0x3218+2*i,0xff35)
    if prefilled:w[0x3219]=0
    left=list(range(10));cursor=seed;expected=[0]*10
    for i in reversed(range(10)):
        cursor=(cursor+1)%256;k=left.pop(cursor*len(left)//256)
        if prefilled and i==0:continue
        cursor=(cursor+1)%256;expected[i]=min(255,1+cursor*(10+i)//256+10+i+8*k+128)
    assert call(n,'init_gauges_normal',r)==1 and w[0xbe]==cursor
    assert [w[0x3219+2*i] for i in range(10)]==expected
    assert all(w[0x3218+2*i]==0x35 for i in range(10))

@pytest.mark.parametrize('p,v',[(0x201f,1),(0x3ee1,0),(0xb0,64),(0x3a40,1)])
def test_gauge_refusal(p,v):
    n,w=battle();r=init_rom();w[0x3ee1]=255;w[p]=v;old=bytes(n.state)
    assert call(n,'init_gauges_normal',r)==-2 and bytes(n.state)==old

def test_controller_properties(setup):
    n,s,w,e,d,r,run=setup;assert run()==1
    r[:]=init_rom();put(w,0x11e0,7);assert run(3)==1
    init_party(n,w,r);r[0xf8700:0xf8702]=b'\xff\xff'
    assert run(6)==1 and e.phase==5 and w[0x3b68]==30
    before=bytes(s),bytes(e);assert run(6)==-1 and (bytes(s),bytes(e))==before
    assert run(1)==2 and e.phase==2

def test_controller_player_prepare(setup):
    n,s,w,e,d,r,run=setup;ready(setup);w[0x3a77]=1;w[0x2bae:0x2bce]=bytes([255])*32;w[0x3184:0x3204]=bytes([255])*128
    w[0x32cc:0x32e0]=bytes([255])*20;w[0x3aa0]=0x8f;w[0x3aa8]=1;w[0x3255]=128;w[0x322c]=255
    put(w,0x3bf4,50);put(w,0x3bfc,100);put(w,0x3a78,0x100);r[0x2067b]=16
    f=n.lib.magitek_battle_player_submit;f.argtypes=[P,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16];f.restype=c.c_int
    assert f(c.byref(s),0,0,255,0x100)==1;assert run(7)==3 and w[0x322c]==16
    before=bytes(s),bytes(e);assert run(7)==-2 and (bytes(s),bytes(e))==before
    assert run(8)==-2 and (bytes(s),bytes(e))==before

@pytest.mark.parametrize('id',['guard_battle_start','lobo_battle_start','third_guard_start','pincer_battle_start'])
def test_real_archived_properties(id):
    from studio_import import read_rom
    from mg06b_victory_reference import raw_wram
    p=os.getenv('MAGITEK_TEST_ROM');bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
    if not p or not (bank/'manifest.json').exists():pytest.skip('private ROM and archived capture required')
    r=read_rom(Path(p));m=json.loads((bank/'manifest.json').read_text());f=next(x for x in m['fixtures'] if x['id']==id);data=(bank/f['save_state_path']).read_bytes();assert hashlib.sha256(data).hexdigest()==f['hashes']['save_state_path'];w=raw_wram(data);assert hashlib.sha256(w).hexdigest()==f['hashes']['wram']
    n,_=battle();n.load_wram(w);s=n.state;s.wram[0x3ed8:0x3ee0]=b'\xff'*8;s.wram[0x3010:0x3018]=b'\xff'*8;s.wram[0x3a8d]=0
    assert call(n,'init_party_props',r)==1
    # Fixed observable scalar scope (13 words per actor); temporary MaxMP
    # differs after later original spell/command setup, recorded separately.
    for i in range(3):
        for a in (0x3ed8,0x3010,0x3b18,0x3b2c,0x3b40,0x3b54,0x3b68,0x3b7c,0x3bb8,0x3bf4,0x3c08,0x3c1c,0x3ca8):
            a+=2*i;assert w[a:a+2]==bytes(s.wram[a:a+2])
        a=0x3c30+2*i
        if id=='guard_battle_start' or i==0:assert w[a:a+2]==bytes(s.wram[a:a+2])
        else:assert get(s.wram,a)==4 and int.from_bytes(w[a:a+2],'little')==0
    s.wram[0x325c:0x3268]=b'\xff'*12;s.wram[0x3270:0x327c]=b'\xff'*12
    assert call(n,'init_monster_ai',r)==1
    assert bytes(s.wram[0x325c:0x3268])==w[0x325c:0x3268] and bytes(s.wram[0x3270:0x327c])==w[0x3270:0x327c]

def test_controller_player_hit(setup):
    n,s,w,e,d,r,run=setup;ready(setup);w[0x3a77]=1;w[0x2bae:0x2bce]=bytes([255])*32;w[0x3184:0x3204]=bytes([255])*128
    w[0x32cc:0x32e0]=bytes([255])*20;w[0x3aa0]=0x2b;w[0x3aa1]=1;w[0x3aa8]=1;w[0x322c]=255;w[0x3ee2]=255;w[0x3b18]=5;w[0x3b68]=20;w[0x3b2c]=60;w[0x3b7c]=150;w[0x3b55+8]=255;w[0x3bb8+8]=50
    put(w,0x3bf4,100);put(w,0x3bfc,200);put(w,0x3c24,200);put(w,0x3a78,0x100);w[0xbe]=10;r[0xfd0b:0xfd0f]=bytes([0,0,100,255]);w[0x3a67]=1;w[0x3820]=0
    f=n.lib.magitek_battle_action_append;f.argtypes=[P,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16];f.restype=c.c_int
    assert f(c.byref(s),0,0,255,0x100,0)==127
    assert run(8)==3 and w[0x3aa0]==0x43 and w[0x3a66]==1 and w[0xbe]==14
    assert get(w,0x3bfc)==200-25
    before=bytes(s),bytes(e);assert run(8)==-2 and (bytes(s),bytes(e))==before

@pytest.mark.parametrize('config',[0,3,7,255])
@pytest.mark.parametrize('status,rate',[(0,64),(4,32),(8,84),(12,32)])
def test_atb_rates(config,status,rate):
    n,w=battle();w[0x1d4d]=config
    for i in range(10):
        x=2*i;w[0x3aa0+x]=i%2;w[0x3b19+x]=i*3+10;w[0x3ef8+x]=status;put(w,0x3ac8+x,0x1234);w[0x3add+x]=0x55
    before=w[0xbe],n.state.frame_count
    assert n.lib.magitek_battle_init_atb_rates(c.byref(n.state))==1
    factor=255-24*(config&7);assert w[0x3a90]==factor
    for i in range(10):
        x=2*i
        if i%2:
            v=30+i*3
            if i>=4:v=v*factor//256
            assert get(w,0x3ac8+x)==v*(rate+rate//2)//16 and w[0x3add+x]==rate
        else:assert get(w,0x3ac8+x)==0x1234 and w[0x3add+x]==0x55
    assert (w[0xbe],n.state.frame_count)==before

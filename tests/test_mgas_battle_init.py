"""INT-06D: native initialization prefix, UpdateDead and encounter handoffs.
Private captures are oracle observations, never production control inputs."""
import ctypes as c
import hashlib, json, os
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from test_mgas_victory import put,get
from test_mgas_encounter import setup,ready,Encounter,Hit
from test_gd130_hit import state,step,synthetic_rom

MASKS=[1,2,4,8,256,512,1024,2048,4096,8192]
SCOPE=[0x2f4e,0x2f4f,0x3a42,*range(0x3a74,0x3a7a)]

def init_masks(w):
    for i,m in enumerate(MASKS):put(w,0x3018+2*i,m)

def init_rom():
    r=bytearray(0x300000)
    for i,m in enumerate(MASKS):put(r,0x22602+2*i,m)
    for i,p in enumerate((0x208e,0x21ca,0x2306,0x2442)):put(r,0x22616+2*i,p)
    # evasion bonuses read by the equipment routine (C2:1105)
    for i,v in enumerate((0,10,20,30,40,50,-10,-20,-30,-40,-50)):put(r,0x21105+2*i,v&0xffff)
    # fixed formation 7, first two monsters present, one reserve, rest empty
    p=0xf6200+7*15;r[p+1]=3;r[p+2:p+8]=bytes([4,5,6,255,255,255]);r[p+14]=0x38
    for i in (4,5,6):
        q=0xf0000+32*i;r[q]=20;put(r,q+8,100+i);put(r,q+12,500+i)
    return r

def call_init(n,r):
    f=n.lib.magitek_battle_init_prefix;f.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t];f.restype=c.c_int
    return f(c.byref(n.state),bytes(r),len(r))

def update(n):
    return n.lib.magitek_battle_update_dead(c.byref(n.state))

def battle():
    n=MagitekNativeHost();n.state.mode=4;w=n.state.wram;init_masks(w);put(w,0x3408,0x3f0f)
    return n,w

@pytest.mark.parametrize('status',[0,1,2,4,8,16,32,64,128,255])
def test_status_mask(status):
    n,w=battle();w[0x3aa0]=w[0x3aa8]=1;w[0x3ee4]=w[0x3eec]=status
    assert update(n)==1
    assert get(w,0x3a78)==0x101
    alive=not(status&0xc2);assert get(w,0x3a74)==0x101*alive and w[0x3a76]==w[0x3a77]==alive

@pytest.mark.parametrize('blocked,forced,filter_,hostile,hidden,present,expected',[
 (0,0x101,0x3f0f,0,0,0,(0x101,0x101,0,1,1)),
 (0x101,0x101,0x3f0f,0,0,1,(0,0,0,0,0)),
 (0,0,0x100,0,0,1,(0x101,0x100,0,0,1)),
 (0,0,0x3f0f,1,0,1,(0x101,0x100,1,0,2)),
 (0,0,0x3f0f,0,1,1,(0x101,1,0,1,0)),
 (0,0x100,0x3f0f,0,1,1,(0x101,0x101,0,1,1)),
])
def test_overrides(blocked,forced,filter_,hostile,hidden,present,expected):
    n,w=battle();put(w,0x2f4c,blocked);put(w,0x2f4e,forced);put(w,0x3408,filter_);w[0x3a40]=hostile;w[0x3a3a]=hidden;w[0x3aa0]=w[0x3aa8]=present
    assert update(n)==1;assert (get(w,0x3a78),get(w,0x3a74),w[0x3a42],w[0x3a76],w[0x3a77])==expected
    assert get(w,0x2f4e)==forced&~blocked
    before=bytes(n.state);assert update(n)==1 and bytes(n.state)==before

def test_invalid_masks_atomic():
    n,w=battle();w[0x3018]=7;before=bytes(n.state);assert update(n)==-1 and bytes(n.state)==before

def test_prefix():
    n,w=battle();put(w,0x11e0,7);w[0x21e]=67;w[0x1dc9]=31;w[0x1860]=67;w[0x3a20]=123;w[0x2000]=123
    r=init_rom();assert call_init(n,r)==1
    assert get(w,0x3ed4)==7 and w[0xbe]==12 and w[0x3eb4]==31 and w[0x1860]==67
    assert w[0x3a20]==0 and w[0x2000]==255 and w[0x3ed8]==255
    assert [get(w,0x2001+2*i) for i in range(3)]==[4,5,6] and w[0x3a73]==7
    assert [w[0x3aa8+2*i] for i in range(6)]==[1,1,0,0,0,0]
    assert [get(w,0x3bfc+2*i) for i in range(3)]==[104,105,106]
    assert bytes(w[0x3018:0x3034])==bytes(r[0x22602:0x2261e])

@pytest.mark.parametrize('id,flag,corrupt,expected',[(576,0,0,-2),(0x1cf,0,0,-2),(7,1,0,-2),(7,0,1,-1)])
def test_prefix_refusal(id,flag,corrupt,expected):
    n,w=battle();put(w,0x11e0,id);w[0x1dd2]=flag;r=init_rom();r[0x22602]^=corrupt
    before=bytes(n.state);assert call_init(n,r)==expected and bytes(n.state)==before

def test_controller_prefix_and_refresh(setup):
    n,s,w,e,d,r,run=setup;assert run()==1
    r[0x22602:0x2261e]=init_rom()[0x22602:0x2261e];r[0xf6200+7*15:0xf6200+7*15+16]=init_rom()[0xf6200+7*15:0xf6200+7*15+16]
    assert run(3)==1 and e.phase==4
    before=bytes(s),bytes(e);assert run(3)==-1 and (bytes(s),bytes(e))==before
    assert run(1)==2 and e.phase==2
    put(w,0x3408,0x3f0f);w[0x3aa0]=1
    assert run(4)==2 and w[0x3a76]==1 and w[0x3a77]==2
    w[0x3ee4+8]=w[0x3ee4+10]=128
    assert run(4)==3 and w[0x3a77]==0

def test_controller_cleanup(setup,synthetic_rom):
    n,s,w,e,d,r,run=setup;ready(setup)
    actor,aw=state();assert step(actor,synthetic_rom)[0]==1
    w[:]=bytes(aw);init_masks(w);put(w,0x3408,0x3f0f)
    before=bytes(s),bytes(e);assert run(4)==-2 and (bytes(s),bytes(e))==before
    frame=s.frame_count;rng=w[0xbe];assert run(5)==2 and w[0x3aac]==1 and w[0x3a76]==w[0x3a77]==1
    assert s.frame_count==frame and w[0xbe]==rng
    before=bytes(s),bytes(e);assert run(5)==-2 and (bytes(s),bytes(e))==before

@pytest.mark.parametrize('formation_id',[0,1,7,100,255,383])
def test_real_fixed_formation(formation_id):
    from studio_import import read_rom
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path:pytest.skip('local verified ROM required')
    r=read_rom(Path(path));n,w=battle();put(w,0x11e0,formation_id)
    f=r[0xf6200+formation_id*15:0xf6200+formation_id*15+16]
    ids=[f[2+i]|(((f[14]>>i)&1)<<8) for i in range(6)]
    if any((v==511 and f[1]&(1<<i)) or (384<=v<511) for i,v in enumerate(ids)):
        before=bytes(n.state);assert call_init(n,r)==-2 and bytes(n.state)==before;return
    assert call_init(n,r)==1
    for i,v in enumerate(ids):
        if v==511:assert get(w,0x2001+2*i)==65535
        else:assert get(w,0x2001+2*i)==v and w[0x3aa8+2*i]==(f[1]>>i)&1

def test_real_update_dead_archived():
    from mg06b_victory_reference import raw_wram,CORE_SHA
    from studio_import import SHA
    bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
    if not (bank/'manifest.json').exists():pytest.skip('private R04 bank required')
    m=json.loads((bank/'manifest.json').read_text());assert m['core_sha256']==CORE_SHA and m['rom_sha256']==SHA and m['anchor_verified']
    cases=[]
    for f in m['fixtures']:
        if not f['save_state_path'].startswith('battle/'):continue
        data=(bank/f['save_state_path']).read_bytes();assert hashlib.sha256(data).hexdigest()==f['hashes']['save_state_path'];pre=raw_wram(data)
        assert hashlib.sha256(pre).hexdigest()==f['hashes']['wram']
        n=MagitekNativeHost();n.load_wram(pre);n.set_context(4,f['frame']);assert update(n)==1
        diff=[i for i in SCOPE if pre[i]!=n.state.wram[i]];cases.append((f['id'],diff))
        if diff:assert any(pre[0x3aa0+2*i]&64 for i in range(10)) and diff==[0x3a75,0x3a77]
    assert len(cases)==18 and sum(not d for _,d in cases)==13

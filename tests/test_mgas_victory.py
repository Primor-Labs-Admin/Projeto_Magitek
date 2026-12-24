"""Synthetic WRAM: C2:47ED end decision and C2:5D91 XP/gil projection.
No private ROM or emulator required. Not a full WinBattle replay.
"""
import ctypes as c
import pytest
from magitek.native_host import MagitekNativeHost

class Receipt(c.Structure):
    _fields_ = [(k,c.c_uint32) for k in ('total_exp','exp_per_survivor','gil_award','gil_before','gil_after')] + [(k,c.c_uint32*4) for k in ('exp_before','exp_award','exp_after')] + [(k,c.c_uint8) for k in ('survivors','cat_hood','applied')]

def put(w,p,v,n=2):
    w[p:p+n]=v.to_bytes(n,'little')

def get(w,p,n=2):
    return int.from_bytes(bytes(w[p:p+n]),'little')

@pytest.fixture
def battle():
    n=MagitekNativeHost(); n.state.mode=4
    w=n.state.wram
    w[0x3000:0x3010]=bytes([255])*16
    w[0x3a74]=5; w[0x3a76]=2
    for i in range(4):
        put(w,0x3018+2*i,1<<i); put(w,0x3010+2*i,37*i)
        w[0x3ed8+2*i]=i
        put(w,0x1611+37*i,1000*(i+1),3)
    put(w,0x1860,100,3)
    # Enemy wound/petrify/zombie qualify, whereas an escaped or merely
    # poisoned monster does not, regardless of remaining HP.
    for i,status in enumerate((128,64,2,4,0,0)):
        x=8+2*i; w[0x3ee4+x]=status
        put(w,0x3d84+x,(101,205,1,500,600,700)[i]); put(w,0x3d98+x,10*(i+1))
    n.lib.magitek_battle_check_end.argtypes=[c.c_void_p]
    n.lib.magitek_battle_check_end.restype=c.c_int
    n.lib.magitek_battle_win_rewards.argtypes=[c.c_void_p,c.POINTER(Receipt)]
    n.lib.magitek_battle_win_rewards.restype=c.c_int
    return n,w

def end(n): return n.lib.magitek_battle_check_end(c.byref(n.state))
def win(n,r): return n.lib.magitek_battle_win_rewards(c.byref(n.state),c.byref(r))

@pytest.mark.parametrize('changes,result',[
    ({},1),({0x3a77:1},0),({0x3a95:1},0),({0x3a74:0,0x3a95:1},0),
    ({0x1dd1:0x20,0x3a95:1},4),({0x3a74:0},2),
    ({0x3a74:0,0x3a8a:5,0x3a8d:5},5),({0x3a74:0,0x3a8a:1,0x3a8d:5},2),
    ({0x3a74:0,0x3a39:1},3),({0x3a74:0,0x3a39:1,0x3a8a:5,0x3a8d:5},5),
    ({0x3a97:255},13),({0x300b:4,0x11e4:1},11),({0x300b:4},1),({0x3003:0},12),
    ({0x11e0:0xd7,0x11e1:1},10),({0x11e0:0,0x11e1:2},10),({0x11e0:1,0x11e1:2},10),
    ({0x11e0:2,0x11e1:2},1),({0x11e0:0xd7,0x11e1:1,0x3ee0:1},1),
    ({0x3a6e:6},1),({0x3ee0:1,0x3a6e:3},-2),({0x3ee0:1,0x3a6e:14},-2),
])
def test_decision(battle,changes,result):
    n,w=battle
    for p,v in changes.items():w[p]=v
    before=bytes(n.state); assert end(n)==result; assert bytes(n.state)==before
    if result!=1:
        r=Receipt(); assert win(n,r)==0; assert bytes(n.state)==before and not r.applied

@pytest.mark.parametrize('event,result',[(2,3),(4,6),(6,7),(8,8),(10,9),(12,10)])
def test_special_precedes_timer_hidden(battle,event,result):
    n,w=battle;w[0x3ee0]=1;w[0x3a6e]=event;w[0x1dd1]=32;w[0x3a95]=1
    assert end(n)==result

@pytest.mark.parametrize('veldt', [0,2])
@pytest.mark.parametrize('flags0,flags2',[(0,0),(8,0),(16,16),(24,24),(0,8)])
def test_rewards(battle,veldt,flags0,flags2):
    n,w=battle;w[0x11e4]=veldt;w[0x3c59]=flags0;w[0x3c5d]=flags2
    w[0x3c5b]=24 # absent/dead character must not affect rewards
    r=Receipt();assert win(n,r)==1
    total=0 if veldt else 307; each=total//2; gil=60*(2 if (flags0|flags2)&16 else 1)
    assert (r.total_exp,r.exp_per_survivor,r.gil_award,r.survivors)==(total,each,gil,2)
    assert list(r.exp_award)==[each*(2 if flags0&8 else 1),0,each*(2 if flags2&8 else 1),0]
    assert get(w,0x1611,3)==1000+r.exp_award[0] and get(w,0x1611+74,3)==3000+r.exp_award[2]
    assert get(w,0x1611+37,3)==2000 and get(w,0x1860,3)==100+gil
    assert n.state.mode==4 and r.applied
    before=bytes(n.state); receipt=bytes(r);assert win(n,r)==0;assert bytes(n.state)==before and bytes(r)==receipt

@pytest.mark.parametrize('xp,gil',[(14999999,9999998),(15000000,9999999),(0,0)])
def test_caps(battle,xp,gil):
    n,w=battle;put(w,0x1611,xp,3);put(w,0x1860,gil,3);w[0x3c59]=24
    for i in range(6):
        x=8+2*i;w[0x3ee4+x]=128;put(w,0x3d84+x,65535);put(w,0x3d98+x,65535)
    r=Receipt();assert win(n,r)==1
    assert r.total_exp==393210 and r.exp_award[0]==393210 and r.gil_award==786420
    assert get(w,0x1611,3)==min(15000000,xp+393210)
    assert get(w,0x1860,3)==min(9999999,gil+786420)

@pytest.mark.parametrize('p,v,size',[(0x3a76,1,1),(0x3a74,0x85,1),(0x3018,3,2),(0x3014,0,2),(0x3014,1,2),(0x3014,592,2),(0x3edc,255,1),(0x1611,15000001,3),(0x1860,10000000,3)])
def test_invalid_atomic(battle,p,v,size):
    n,w=battle;put(w,p,v,size);r=Receipt();r.gil_award=999
    before=bytes(n.state);receipt=bytes(r);assert win(n,r)==-1;assert bytes(n.state)==before and bytes(r)==receipt

def test_invalid_context(battle):
    n,w=battle;n.state.mode=2;r=Receipt();assert end(n)==-1 and win(n,r)==-1
    assert n.lib.magitek_battle_check_end(None)==-1
    assert n.lib.magitek_battle_win_rewards(None,c.byref(r))==-1

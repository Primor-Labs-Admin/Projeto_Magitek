"""ROM/MGAS equivalence of native battle projections, not full SNES fidelity."""
import ctypes as c
import hashlib, struct
import pytest
from test_trs_assets import rom, pack
from magitek.native_host import MagitekNativeHost
from test_gd100_clock import put

@pytest.fixture
def pair():
    a,b=MagitekNativeHost(),MagitekNativeHost()
    a.state.mode=b.state.mode=4
    return a,b

def call(n, name, args, *values):
    f=getattr(n.lib,'magitek_battle_'+name);f.argtypes=args;f.restype=c.c_int
    return f(*values)
P=c.c_void_p; S=c.c_size_t; U=c.c_uint; B=c.c_uint8; W=c.c_uint16; D=c.c_char_p

def compare(pair,rom,pack,name,tail_types,tail):
    results=[call(n,name,[P,D,S]+tail_types,c.byref(n.state),data,len(data),*tail) for n,data in zip(pair,(rom,pack))]
    assert results[0]==results[1] and bytes(pair[0].state)==bytes(pair[1].state)
    return results[0]

def test_all_formations(pair,rom,pack):
    for i in range(576):assert compare(pair,rom,pack,'load_tables',[U],[i])==0

def test_all_monsters(pair,rom,pack):
    for i in range(384):assert compare(pair,rom,pack,'load_monster_stats',[U,U],[i%6,i])==0

@pytest.mark.parametrize('bound',[1,3,16,100,256])
def test_rng(pair,rom,pack,bound):
    for i in range(256):assert 0<=compare(pair,rom,pack,'random',[U],[bound])<bound

def test_ai_pointers_and_first_op(pair,rom,pack):
    for i in range(384):
        results=[]
        for n,data in zip(pair,(rom,pack)):
            o=W(65535);a=B(255)
            r=call(n,'ai_start',[D,S,U,c.POINTER(W)],data,len(data),i,c.byref(o))
            q=call(n,'ai_attack',[P,D,S,c.POINTER(W),c.POINTER(B)],c.byref(n.state),data,len(data),c.byref(o),c.byref(a)) if r==0 else None
            results.append((r,q,o.value,a.value))
        assert results[0]==results[1] and bytes(pair[0].state)==bytes(pair[1].state)

def test_ai_all_triplets(pair,rom,pack):
    # Compare every potential F0 with valid operands, independent of script reachability.
    block=rom[0xf8700:0xf8700+0x3950];count=0
    for i in range(len(block)-3):
        if block[i]!=0xf0 or any(x>=0xf0 and x!=0xfe for x in block[i+1:i+4]):continue
        results=[]
        for n,data in zip(pair,(rom,pack)):
            o=W(i);a=B();r=call(n,'ai_attack',[P,D,S,c.POINTER(W),c.POINTER(B)],c.byref(n.state),data,len(data),c.byref(o),c.byref(a));results.append((r,o.value,a.value))
        assert results[0]==results[1] and results[0][0] in (1,2) and bytes(pair[0].state)==bytes(pair[1].state);count+=1
    assert count>0

@pytest.mark.parametrize('cmd,attack,status',[(0,255,0),(0x1d,1,8)])
def test_player_prepare(pair,rom,pack,cmd,attack,status):
    for n in pair:
        w=n.state.wram;w[0x2bae:0x2bce]=bytes([255])*32;w[0x3184:0x3204]=bytes([255])*128
        w[0x32cc:0x32e0]=bytes([255])*20;w[0x3aa0]=0x8f;w[0x3aa8]=1
        w[0x3ee4]=status;w[0x3255]=0x80;w[0x322c]=255
        put(w,0x3bf4,50);put(w,0x3bfc,100);put(w,0x3a78,0x100)
        assert call(n,'player_submit',[P,U,B,B,W],c.byref(n.state),0,cmd,attack,0x100)==1
        assert call(n,'get_player_actions',[P],c.byref(n.state))==1
    assert compare(pair,rom,pack,'player_prepare',[],[])==1
    assert pair[0].state.wram[0x322c]==rom[0x2067b+cmd]

def test_missing_and_truncated(pair,rom,pack):
    n=pair[0];before=bytes(n.state)
    # Valid old MGAS without new tables: strip last three entries and relocate payload.
    count=struct.unpack_from('<I',pack,8)[0];entries=[];payload=bytearray()
    for i in range(count-3):
        t,j,o,l=struct.unpack_from('<IIII',pack,44+i*16);entries.append(struct.pack('<IIII',t,j,44+(count-3)*16+len(payload),l));payload+=pack[o:o+l]
    old=pack[:8]+struct.pack('<I',count-3)+pack[12:44]+b''.join(entries)+payload;old+=hashlib.sha256(old).digest()
    assert call(n,'player_prepare',[P,D,S],c.byref(n.state),old,len(old))==-1
    assert bytes(n.state)==before
    for bad in (pack[:-1],b''):
        assert call(n,'load_tables',[P,D,S,U],c.byref(n.state),bad,len(bad),0)==-1
        assert call(n,'random',[P,D,S,U],c.byref(n.state),bad,len(bad),3)==-1
        assert bytes(n.state)==before

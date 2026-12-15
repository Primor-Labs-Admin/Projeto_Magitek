"""INT-06B: native field suspension, special endings and explicit SRAM codec."""
import ctypes as c
import os
import pytest
from magitek.native_host import MagitekNativeHost, MagitekStateStruct
from test_mgas_victory import put, get
from test_mgas_victory_finish import Finish

def checksum(data):
    lo=hi=carry=0
    for byte in data:
        lo+=byte+carry;carry,lo=divmod(lo,256)
        hi+=carry;carry,hi=divmod(hi,256)
    return lo+256*hi

class Return(c.Structure):
    _fields_=[('field',MagitekStateStruct),('phase',c.c_uint32),('formation',c.c_uint16)]

@pytest.fixture
def field():
    n=MagitekNativeHost();l=n.lib;s=n.state;w=s.wram
    for name,args in [('magitek_battle_suspend_field',[c.c_void_p,c.POINTER(Return)]),('magitek_battle_special_end',[c.c_void_p,c.POINTER(Return)]),('magitek_battle_terminate',[c.c_void_p,c.POINTER(Return),c.POINTER(Finish)]),('magitek_save_slot_valid',[c.c_void_p,c.c_uint]),('magitek_save_slot_encode',[c.c_void_p,c.c_uint]),('magitek_save_slot_decode',[c.c_void_p,c.c_uint])]:
        f=getattr(l,name);f.argtypes=args;f.restype=c.c_int
    l.magitek_field_init(c.byref(s),39,30,37)
    w[0x56]=1;put(w,0x11e0,7);w[0x87f]=2;w[0xb2]=1;put(w,0xe5,0xca1234,3);w[0x867]=0x81;w[0x1850]=0x10;w[0x2200]=91
    return n,l,s,w,Return()

def suspend(f):
    n,l,s,w,r=f;assert l.magitek_battle_suspend_field(c.byref(s),c.byref(r))==1;assert s.mode==4 and r.phase==1
    w[0x3000:0x3010]=bytes([255])*16;w[0x3a74]=1;w[0x3a76]=1;w[0x33fa]=255;w[0x3ee2]=255
    for i in range(4):w[0x3ed8+2*i]=255
    for i in range(256):w[0x2686+5*i]=255
    for i in range(6):put(w,0x2001+2*i,511)
    put(w,0x3ed4,7)
    return r

def test_resume_actual_field(field):
    n,l,s,w,ctx=field;suspend(field)
    assert w[0x1850]==0x91 and w[0x1f68]==2 and w[0x744]==1
    w[0x0:0x100]=bytes([90])*256;w[0x800:0x1000]=bytes([90])*0x800;w[0x2200]=44
    put(w,0x1860,1234,3);w[0x1850]=0x92;w[0x1188]=9;w[0xe9f9]=2;w[0x890f]=10;s.frame_count=600;s.sram[3]=8;s.joypad=256
    receipt=Finish();receipt.applied=1
    for i in range(2):assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),c.byref(receipt))==0 and s.mode==4
    assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),c.byref(receipt))==1
    assert s.mode==2 and ctx.phase==3 and get(w,0x82)==39 and (w[0xaf],w[0xb0])==(30,37) and w[0x56]==0
    assert get(w,0xe5,3)==0xca1234 and w[0x2200]==91 and w[0x867]==0x92
    assert get(w,0x1860,3)==1234 and w[0x1188]==9 and s.sram[3]==8 and s.frame_count==602
    assert w[0x280]==10 and w[0x2e0]==246 and s.prev_joypad==s.joypad==256
    before=bytes(s);assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),c.byref(receipt))==-1 and bytes(s)==before

@pytest.mark.parametrize('offset,value',[(0x56,0),(0x84,1),(0x87f,4),(0x82,1),(0x803,1)])
def test_suspend_refusal(field,offset,value):
    n,l,s,w,ctx=field;w[offset]=value;before=bytes(s);old=bytes(ctx)
    assert l.magitek_battle_suspend_field(c.byref(s),c.byref(ctx))<0 and bytes(s)==before and bytes(ctx)==old

@pytest.mark.parametrize('event',[8,10,4])
def test_special_end(field,event):
    n,l,s,w,ctx=field;suspend(field);w[0x3ee0]=1;w[0x3a6e]=event;put(w,0x2001,31);put(w,0x2003,256);put(w,0x2005,0)
    if event==4:
        w[0x300b]=0;w[0x3ed8]=11;w[0x3ed9]=11;w[0x1600]=11;w[0x185b]=0x81;w[0x1edf]=0xff
    put(w,0x1860,400,3);w[0x1cf6]=200;w[0x3ee2]=0;w[0x3f31]=128
    assert l.magitek_battle_special_end(c.byref(s),c.byref(ctx))==1 and ctx.phase==2
    assert get(w,0x1860,3)==400 and w[0x1cf6]==100
    assert (w[0x1d2c],w[0x1d2f])==((0,0) if event==8 else (1,128))
    if event==4:assert w[0x185b]==0 and w[0x1edf]==0xf7
    assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),None)==1 and s.mode==2

@pytest.mark.parametrize('event',[2,6,12,14])
def test_special_unsupported_atomic(field,event):
    n,l,s,w,ctx=field;suspend(field);w[0x3ee0]=1;w[0x3a6e]=event;before=bytes(s);old=bytes(ctx)
    assert l.magitek_battle_special_end(c.byref(s),c.byref(ctx))==-2 and bytes(s)==before and bytes(ctx)==old

def test_termination_guards(field):
    n,l,s,w,ctx=field;suspend(field);r=Finish();before=bytes(s)
    assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),c.byref(r))==-1 and bytes(s)==before
    r.applied=1;w[0x11e0]=9;before=bytes(s);assert l.magitek_battle_terminate(c.byref(s),c.byref(ctx),c.byref(r))==-2 and bytes(s)==before

@pytest.mark.parametrize('slot',[1,2,3])
def test_save_slot_roundtrip(field,slot,tmp_path):
    n,l,s,w,ctx=field;w[0x56]=0;put(w,0x1860,65000,3);w[0x21b:0x21e]=bytes([1,2,3]);w[0x1188:0x11a0]=bytes(range(24));s.sram[:]=bytes([99])*8192
    before=bytes(s.sram);assert l.magitek_save_slot_encode(c.byref(s),slot)==1 and l.magitek_save_slot_valid(c.byref(s),slot)==1
    off=(slot-1)*2560;raw=bytes(s.sram[off:off+2560]);assert raw==bytes(w[0x1600:0x2000]);assert get(raw,0x9fe)==checksum(raw[:0x9fe])
    assert bytes(s.sram[:off])==before[:off] and bytes(s.sram[off+2560:0x1ff0])==before[off+2560:0x1ff0]
    assert w[0x1dc7]==1 and w[0x1863:0x1866]==[1,2,3] and s.sram[0x1ff0]==slot
    l.magitek_sram_store_file.argtypes=l.magitek_sram_read_file.argtypes=[c.c_void_p,c.c_char_p]
    path=os.fsencode(tmp_path/'slot.srm');assert l.magitek_sram_store_file(c.byref(s),path)==1
    other=MagitekNativeHost();assert l.magitek_sram_read_file(c.byref(other.state),path)==1
    assert l.magitek_save_slot_decode(c.byref(other.state),slot)==1 and bytes(other.state.wram[0x1600:0x2000])==raw
    assert bytes(other.state.wram[0x1188:0x11a0])==bytes(range(24))
    other.state.sram[off+5]^=1;old=bytes(other.state);assert l.magitek_save_slot_decode(c.byref(other.state),slot)==0 and bytes(other.state)==old

def test_no_autosave(field):
    n,l,s,w,ctx=field;suspend(field);before=bytes(s);assert l.magitek_save_slot_encode(c.byref(s),1)==-1 and bytes(s)==before


def test_checksum_overflow(field):
    n,l,s,w,ctx=field;w[0x56]=0;w[0x1600:0x1ffe]=bytes([255])*0x9fe
    assert l.magitek_save_slot_encode(c.byref(s),1)==1
    raw=bytes(s.sram[:0xa00]);assert get(raw,0x9fe)==checksum(raw[:0x9fe])
    assert get(raw,0x9fe)!=sum(raw[:0x9fe])%65536
    assert l.magitek_save_slot_valid(c.byref(s),1)==1

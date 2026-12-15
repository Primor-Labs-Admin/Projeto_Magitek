"""INT-06 ordinary victory projection, not a continuous battle or oracle replay."""
import ctypes as c
import os
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from test_mgas_victory import Receipt, put, get

class Tables(c.Structure):
    _fields_=[(k,c.c_uint8*n) for k,n in [('exp',196),('hp',98),('mp',98),('magic_points',512),('drops',1536),('rng',256),('items',7680),('espers',297),('natural',64),('skills',16)]]
class Finish(c.Structure):
    _fields_=[('applied',c.c_uint8),('magic_points',c.c_uint8),('levels',c.c_uint8*4),('drops',c.c_uint8*6),('quantities',c.c_uint8*6),('count',c.c_uint8)]

def api(n):
    for name,args in [('magitek_battle_win_rewards',[c.c_void_p,c.POINTER(Receipt)]),('magitek_battle_finish_victory',[c.c_void_p,c.POINTER(Tables),c.POINTER(Receipt),c.POINTER(Finish)]),('magitek_battle_return_field',[c.c_void_p,c.POINTER(Finish),c.c_int]),('magitek_victory_tables',[c.c_char_p,c.c_size_t,c.POINTER(Tables)])]:
        f=getattr(n.lib,name);f.argtypes=args;f.restype=c.c_int
    return n.lib

@pytest.fixture
def case():
    n=MagitekNativeHost();l=api(n);n.state.mode=4;w=n.state.wram;t=Tables()
    w[0x3000:0x3010]=bytes([255])*16;w[0x3a74]=1;w[0x3a76]=1;w[0x33fa]=255
    for i in range(4):
        put(w,0x3018+2*i,1<<i);put(w,0x3010+2*i,37*i);w[0x3ed8+2*i]=255
    w[0x3ed8]=1;w[0x1600]=1;w[0x1608]=1;w[0x161e:0x1625]=bytes([255])*7
    put(w,0x160b,0xc000|20);put(w,0x160f,10);put(w,0x3bf4,18);put(w,0x3c30,10);put(w,0x3c08,4);w[0x3ee4]=4;w[0x3ef9]=255
    for i in range(256):w[0x2686+5*i]=255
    for i in range(6):put(w,0x2001+2*i,511)
    put(w,0x2001,1);w[0x3eec]=128;put(w,0x3d8c,100);put(w,0x3da0,10)
    put(w,0x3ed4,7);t.magic_points[7]=3;t.drops[:]=bytes([255])*1536;t.drops[6]=23;t.drops[7]=24
    for i in range(98):put(t.exp,2*i,4);t.hp[i]=11;t.mp[i]=4
    t.rng[1]=32;t.rng[2]=0
    xp=Receipt();assert l.magitek_battle_win_rewards(c.byref(n.state),c.byref(xp))==1
    return n,l,w,t,xp,Finish()

def finish(case):
    n,l,w,t,xp,r=case;return l.magitek_battle_finish_victory(c.byref(n.state),c.byref(t),c.byref(xp),c.byref(r))

def test_levels_sync_items_field(case):
    n,l,w,t,xp,r=case;save=bytes(n.state.sram)
    assert finish(case)==1 and r.applied and r.magic_points==3 and r.levels[0]==3
    assert w[0x1608]==4 and get(w,0x160b)==0xc000|53 and get(w,0x160f)==22
    assert get(w,0x1611,3)==100 and get(w,0x1860,3)==10
    assert get(w,0x1609)==18 and get(w,0x160d)==4 and w[0x1614]==4 and w[0x1615]==192
    assert r.count==1 and r.drops[0]==24 and r.quantities[0]==1 and w[0x1869]==24 and w[0x1969]==1
    assert w[0xbe]==1 and w[0x1ddd]==128 and bytes(n.state.sram)==save
    before=bytes(n.state);assert finish(case)==0 and bytes(n.state)==before
    assert l.magitek_battle_return_field(c.byref(n.state),c.byref(r),0)==-1 and bytes(n.state)==before
    assert l.magitek_battle_return_field(c.byref(n.state),c.byref(r),1)==1 and n.state.mode==2

@pytest.mark.parametrize('xpval,level',[(0,1),(31,1),(32,2),(63,2),(64,3),(15000000,99)])
def test_thresholds(case,xpval,level):
    n,l,w,t,xp,r=case;put(w,0x1611,xpval,3);xp.exp_after[0]=xpval
    assert finish(case)==1 and w[0x1608]==level

@pytest.mark.parametrize('roll,item',[(0,23),(31,23),(32,24),(255,24)])
def test_drop_boundary(case,roll,item):
    n,l,w,t,xp,r=case;t.rng[1]=roll;assert finish(case)==1 and r.drops[0]==item

@pytest.mark.parametrize('initial,expected',[(0,15),(84,99),(85,255),(99,255),(255,255)])
def test_item_magic(case,initial,expected):
    n,l,w,t,xp,r=case;w[0x161f]=10;t.items[304]=7;t.items[303]=5;w[0x1a6e+54+7]=initial
    assert finish(case)==1 and w[0x1a6e+54+7]==expected

@pytest.mark.parametrize('bonus,hp,mp,stat',[(0,12,4,0),(2,16,4,0),(5,11,6,0),(6,22,4,0),(10,11,4,2),(16,11,4,0),(255,11,4,0)])
def test_esper_bonus(case,bonus,hp,mp,stat):
    n,l,w,t,xp,r=case;put(w,0x1611,32,3);xp.exp_after[0]=32;w[0x161e]=0;t.espers[10]=bonus;t.espers[1]=7;t.espers[0]=4
    assert finish(case)==1 and get(w,0x160b)==0xc000|(20+hp) and get(w,0x160f)==10+mp and w[0x161a]==stat
    assert w[0x1a6e+54+7]==12

@pytest.mark.parametrize('offset,value,code',[(0x3ebc,8,-2),(0x64da,1,-2),(0x33fa,0,-2),(0x3a84,1,-2),(0x300a,0,-2),(0x2f30,1,-2),(0x161f,102,-2),(0x1608,0,-1),(0x3a88,1,-1),(0x1600,4,-1),(0x2686,5,-1)])
def test_reject_atomic(case,offset,value,code):
    n,l,w,t,xp,r=case;w[offset]=value;before=bytes(n.state);receipt=bytes(r)
    assert finish(case)==code and bytes(n.state)==before and bytes(r)==receipt

def test_real_tables():
    from studio_import import read_rom
    from import_shared_assets import build_pack
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path:pytest.skip('private ROM required')
    rom=read_rom(Path(path));pack=build_pack(rom);n=MagitekNativeHost();l=api(n);a,b=Tables(),Tables()
    assert l.magitek_victory_tables(rom,len(rom),c.byref(a))==1
    assert l.magitek_victory_tables(pack,len(pack),c.byref(b))==1 and bytes(a)==bytes(b)
    assert get(a.exp,0)==4 and a.hp[0]==11 and a.mp[0]==4
    old=bytes(b);assert l.magitek_victory_tables(pack[:-1],len(pack)-1,c.byref(b))==-1 and bytes(b)==old


def test_temporary_character_property(case):
    n,l,w,t,xp,r=case;w[0x3ed8]=w[0x1600]=0x20
    assert finish(case)==1 and w[0x1608]==4 and get(w,0x1609)==18

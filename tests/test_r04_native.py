from pathlib import Path
import ctypes as C
import sys,json
import pytest
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT))
from magitek.native_host import MagitekNativeHost,MagitekStateStruct
from magitek.r04_observe import observe
from magitek.r04_compare import compare_snapshots

@pytest.fixture
def n():return MagitekNativeHost()
def ptr(n):return C.byref(n.state)
def write(w,p,v,size):w[p:p+size]=v.to_bytes(size,'little')
def rd(w,p,size):return int.from_bytes(bytes(w[p:p+size]),'little')
def test_abi(n):assert n.lib.magitek_abi_version()==4 and n.lib.magitek_state_size()==C.sizeof(MagitekStateStruct)
def test_reset_source_data(n):
 w=n.state.wram;assert bytes(w[:4])==b'\0\0\xff\xff';assert rd(w,0x1f64,2)==3;assert bytes(w[0x1fc0:0x1fc2])==b'\x08\x08';assert all(w[0x1600+37*i]==255 and w[0x161e+37*i]==255 for i in range(16));assert all(v==255 for v in w[0x1869:0x1969]);assert bytes(w[0x1ff3:0x1ff7])==b'\1'*4
@pytest.mark.parametrize('length',[0,8191,8193,131071,131073])
def test_strict_load(n,length):
 old=bytes(n.state.wram);b=(C.c_uint8*length)(); assert n.lib.magitek_load_wram(ptr(n),b,length)==-1;assert bytes(n.state.wram)==old
 if length!=8192:assert n.lib.magitek_load_sram(ptr(n),b,length)==-1

def test_exact_import(n):
 b=bytes((i%251 for i in range(131072)));n.load_wram(b);n.load_sram(b[:8192]);assert bytes(n.state.wram)==b and bytes(n.state.sram)==b[:8192]
def test_invalid_context(n):
 assert n.lib.magitek_set_context(ptr(n),5,1,0)==-1;assert n.lib.magitek_set_context(ptr(n),2,1,0x1000)==-1
 with pytest.raises(ValueError):n.step(('NOT_BUTTON',),1)
 with pytest.raises(ValueError):n.step((),-1)
def test_active_map_distinct(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);write(n.state.wram,0x1f64,0x9412,2);n.state.wram[0x1f66:0x1f69]=[9,7,3];assert n.snapshot()['maps']==19 and n.snapshot()['saved_map_word']==0x9412 and n.snapshot()['position']==(38,49)
@pytest.mark.parametrize('off,expected',[(0,0),(41,41),(47*41,47*41),(48*41,-1),(49*41,-1),(1,-1),(65535,-1)])
def test_object_offset(n,off,expected):
 write(n.state.wram,0x803,off,2);assert n.lib.magitek_party_object_offset(ptr(n))==expected

def test_fixed_coordinates(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);w=n.state.wram
 assert rd(w,0x869,3)==38*4096 and rd(w,0x86c,3)==49*4096
 assert n.lib.magitek_move_party_fixed(ptr(n),-256,512)==0;assert n.lib.magitek_refresh_party_tile(ptr(n))==0
 assert n.snapshot()['position']==(37,49) and rd(w,0x869,3)==38*4096-256

def test_fixed_wrap(n):
 write(n.state.wram,0x869,0,3);write(n.state.wram,0x86c,0xffffff,3);n.lib.magitek_move_party_fixed(ptr(n),-1,1);assert rd(n.state.wram,0x869,3)==0xffffff and rd(n.state.wram,0x86c,3)==0

def test_velocity_tables(n):
 mult=[1,2,4,8,16,32,16,8,4,2];rates=[(0,-64),(64,0),(0,64),(-64,0),(64,-64),(64,64),(-64,64),(-64,-64),(32,-64),(64,-32),(64,32),(32,64),(-32,64),(-64,32),(-64,-32),(-32,-64)];x=C.c_int16();y=C.c_int16()
 for i,m in enumerate(mult):
  for j,(a,b) in enumerate(rates,1):
   assert n.lib.magitek_object_velocity(i,j,C.byref(x),C.byref(y))==0 and (x.value,y.value)==(a*m,b*m)
 assert n.lib.magitek_object_velocity(10,1,C.byref(x),C.byref(y))==-1
 assert n.lib.magitek_object_velocity(1,0,C.byref(x),C.byref(y))==-1

def test_steps_carry_and_cap(n):
 w=n.state.wram;write(w,0x1866,65535,3);n.lib.magitek_inc_steps(ptr(n));assert rd(w,0x1866,3)==65536;write(w,0x1866,9999999,3);n.lib.magitek_inc_steps(ptr(n));assert rd(w,0x1866,3)==9999999

def test_field_rng(n):
 table=(C.c_uint8*256)(*reversed(range(256)));n.state.wram[0x1f6d]=255;n.state.wram[0xe0]=199;assert n.lib.magitek_field_rand(ptr(n),table,256)==255;assert n.state.wram[0x1f6d]==0;assert n.lib.magitek_field_rand(ptr(n),table,255)==-1;n.step((),5);assert n.state.wram[0x1f6d]==0 and n.state.wram[0xe0]==199

def test_character_record(n):
 w=n.state.wram;w[0x1600:0x1600+37]=range(37);out=(C.c_uint8*37)();assert n.lib.magitek_get_character(ptr(n),0,out,37)==0 and bytes(out)==bytes(range(37));assert n.lib.magitek_get_character(ptr(n),16,out,37)==-1;assert n.lib.magitek_get_character(ptr(n),0,out,36)==-1

def test_inventory_cap_and_take(n):
 l=n.lib;p=ptr(n);assert l.magitek_inventory_add(p,232,1)==0;assert l.magitek_inventory_add(p,232,150)==0;assert l.magitek_inventory_count(p,232)==99;assert l.magitek_inventory_take(p,232)==1 and l.magitek_inventory_count(p,232)==98
 for _ in range(98):assert l.magitek_inventory_take(p,232)==1
 assert l.magitek_inventory_take(p,232)==0 and n.state.wram[0x1869]==255

def test_inventory_sentinel_and_full(n):
 l=n.lib;p=ptr(n);assert l.magitek_inventory_add(p,255,1)==-1 and l.magitek_inventory_count(p,255)==0
 n.state.wram[0x1869:0x1969]=[1]*256;n.state.wram[0x1969:0x1a69]=[1]*256;assert l.magitek_inventory_add(p,2,1)==-1

def test_inventory_search_existing_first(n):
 n.state.wram[0x1869+255]=232;n.state.wram[0x1969+255]=5;assert n.lib.magitek_inventory_add(ptr(n),232,1)==0 and n.state.wram[0x1969+255]==6 and n.state.wram[0x1869]==255

def test_gil(n):
 p=ptr(n);l=n.lib;w=n.state.wram;write(w,0x1860,3000,3);assert l.magitek_give_gil(p,96)==0 and l.magitek_get_gil(p)==3096;assert l.magitek_take_gil(p,96)==1 and l.magitek_get_gil(p)==3000;assert l.magitek_take_gil(p,3001)==0 and l.magitek_get_gil(p)==3000 and w[0x1eb7]&64;assert l.magitek_take_gil(p,0)==1 and not(w[0x1eb7]&64)

def test_gil_original_wordwise_cap(n):
 w=n.state.wram;write(w,0x1860,9999998,3);n.lib.magitek_give_gil(ptr(n),3);assert n.lib.magitek_get_gil(ptr(n))==9999999
 write(w,0x1860,0x98ffff,3);n.lib.magitek_give_gil(ptr(n),1);assert n.lib.magitek_get_gil(ptr(n))==0x990000 # known cap comparison quirk

@pytest.mark.parametrize('damage',[0,1,40,255,256,9999,32768,65535])
def test_battle_modifiers(n,damage):
 for v in range(256):
  assert n.lib.magitek_damage_fraction(damage,v)==((damage*v>>8)+1)&0xffff
  assert n.lib.magitek_damage_variance(damage,v)==((damage*(v|0xe0)>>8)+1)&0xffff
  assert n.lib.magitek_damage_defense(damage,v)==((damage*(255-v)>>8)+1)&0xffff

def test_damage_accumulation(n):
 for a,b,c in [(0xffff,0,0),(0xffff,100,100),(9900,500,9999),(65000,1000,9999),(40,50,90)]:assert n.lib.magitek_damage_cap(a,b)==c

def test_field_prototype(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);n.step(('UP',),32);assert n.snapshot()['position']==(38,47);assert rd(n.state.wram,0x1866,3)==2
 n.step(('X',),1);assert n.snapshot()['mode']==3 and n.snapshot()['position'] is None;n.step(('B',),1);assert n.snapshot()['mode']==2

def test_lock_noevent(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);write(n.state.wram,0xe5,0xcc9b00,3);n.step(('UP',),32);assert n.snapshot()['position']==(38,49)
 n.step(('X',),1);assert n.snapshot()['mode']==2

def test_menu_disable_bit(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);n.state.wram[0x1eb8]=4;n.step(('X',),1);assert n.snapshot()['mode']==2

def test_observation_phase_gate(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);w=bytes(n.state.wram);assert observe(w,'field')['party_tile']==[38,49];assert 'party_tile' not in observe(w,'battle');assert observe(w,'boot')=={'phase':'boot'}
 with pytest.raises(ValueError):observe(w[:-1],'field')

def test_comparator_no_missing_success():
 assert compare_snapshots('x',{}, {})['status']=='incomplete';assert compare_snapshots('x',{'maps':19},{'maps':19},required_dimensions=('maps',))['status']=='match';assert compare_snapshots('x',{'maps':19},{'maps':39},required_dimensions=('maps',))['status']=='divergent'

@pytest.mark.parametrize('speed,frames',[(0,64),(1,32),(2,16),(3,8),(4,4),(5,2),(6,4),(7,8),(8,16),(9,32)])
def test_b01_tile_completion_after_release(n,speed,frames):
 n.lib.magitek_field_init(ptr(n),19,38,49);w=n.state.wram;w[0x875]=speed
 n.step(('UP',),1);n.step((),frames-1)
 assert rd(w,0x86c,3)==48*4096 and rd(w,0x873,2)==0 and rd(w,0x1866,3)==1
 n.step((),3);assert rd(w,0x86c,3)==48*4096

def test_b01_direction_change_waits_for_tile(n):
 n.lib.magitek_field_init(ptr(n),19,38,49);n.step(('UP',),4);n.step(('RIGHT',),12)
 assert n.snapshot()['position']==(38,48)
 n.step(('RIGHT',),16);assert n.snapshot()['position']==(39,48)

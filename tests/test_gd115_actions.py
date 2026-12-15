import ctypes as c
import os
from pathlib import Path
import pytest
from magitek.native_host import MagitekNativeHost
from studio_import import read_rom
from test_gd100_clock import Action,put,get

def setup():
 n=MagitekNativeHost();n.state.mode=4;w=n.state.wram
 w[0x2bae]=255;w[0x33f8]=w[0x3ee2]=255
 w[0x3406]=w[0x3407]=w[0x340a]=255
 w[0x3184:0x3204]=bytes([255])*128;w[0x32cc:0x32e0]=bytes([255])*20
 P=c.c_void_p;U=c.c_uint;B=c.c_uint8;H=c.c_uint16
 for name,args,ret in [
 ('magitek_battle_clock_menu_frame',[P],c.c_int),('magitek_battle_clock_prepare_frame',[P],c.c_int),
 ('magitek_battle_ring_push',[P,U,U],c.c_int),('magitek_battle_ring_pop',[P,U,c.POINTER(B)],c.c_int),
 ('magitek_battle_action_append',[P,U,B,B,H,H],c.c_int),('magitek_battle_action_read',[P,U,c.POINTER(Action),c.POINTER(H),c.c_int],c.c_int),
 ('magitek_battle_random',[P,c.c_char_p,c.c_size_t,U],c.c_int),('magitek_battle_ai_start',[c.c_char_p,c.c_size_t,U,c.POINTER(H)],c.c_int),
 ('magitek_battle_ai_attack',[P,c.c_char_p,c.c_size_t,c.POINTER(H),c.POINTER(B)],c.c_int),('magitek_battle_rand_target',[P,c.c_char_p,c.c_size_t,H,c.POINTER(H)],c.c_int),
 ('magitek_monster_physical_base',[B,B,B,c.c_int],H),('magitek_battle_apply_nonlethal',[P,U,H],c.c_int)]:
  f=getattr(n.lib,name);f.argtypes=args;f.restype=ret
 return n,w,c.byref(n.state)
@pytest.fixture(scope='module')
def rom():return read_rom(Path(os.environ['MAGITEK_TEST_ROM']))
@pytest.mark.parametrize('slot',range(4))
def test_player_ready(slot):
 n,w,s=setup();x=slot*2;w[0x3aa0+x]=3;w[0x3205+x]=128;w[0x3ab5+x]=4;put(w,0x3218+x,65530);put(w,0x3ac8+x,300);f=n.lib.magitek_battle_clock_menu_frame
 assert f(s)==0;assert f(s)==6;assert get(w,0x3218+x)==38;assert w[0x3aa0+x]==0x8f;assert w[0x322c+x]==255;assert w[0x3ab5+x]==0
 assert f(s)==0;assert f(s)==1;assert get(w,0x3218+x)==38
@pytest.mark.parametrize('slot',range(4,10))
def test_monster_prepare(slot):
 n,w,s=setup();x=slot*2;w[0x3aa0+x]=1;put(w,0x3218+x,65530);put(w,0x3ac8+x,300);f=n.lib.magitek_battle_clock_prepare_frame
 assert f(s)==0;assert f(s)==7;assert w[0x3aa0+x]==9 and w[0x3aa1+x]==1;assert get(w,0x3218+x)==38;assert w[0x322c+x]==0
 assert (w[0x3a64],w[0x3a65],w[0x3720])==(1,1,x);assert w[0x32cc+x]==127;assert w[0x3184+127]==127;assert w[0x351e]==0x1f
 assert f(s)==0;before=bytes(n.state);assert f(s)==5 and bytes(n.state)==before
@pytest.mark.parametrize('kind',range(3))
def test_ring_wrap(kind):
 n,w,s=setup();p=0x3a64+2*kind;w[p]=w[p+1]=255;out=c.c_uint8();l=n.lib
 assert l.magitek_battle_ring_push(s,kind,18)==0;assert w[p+1]==0
 assert l.magitek_battle_ring_pop(s,kind,c.byref(out))==1 and out.value==18;assert w[p]==0
 assert l.magitek_battle_ring_pop(s,kind,c.byref(out))==0
 w[p]=1;w[p+1]=0;before=bytes(n.state);assert l.magitek_battle_ring_push(s,kind,0)==-2 and bytes(n.state)==before
@pytest.mark.parametrize('kind',range(3))
def test_ring_invalid(kind):
 n,w,s=setup();p=0x3a64+kind*2;w[p+1]=2;w[0x3720+kind*256]=255;w[0x3721+kind*256]=3;v=c.c_uint8();before=bytes(n.state)
 assert n.lib.magitek_battle_ring_pop(s,kind,c.byref(v))==-1 and bytes(n.state)==before
 w[0x3721+kind*256]=6;assert n.lib.magitek_battle_ring_pop(s,kind,c.byref(v))==1 and v.value==6 and w[p]==2
@pytest.mark.parametrize('slot',[0,3,4,9])
def test_action_fifo(slot):
 n,w,s=setup();l=n.lib;a=Action();mp=c.c_uint16();w[0x371f]=0x77
 assert l.magitek_battle_action_append(s,slot,0,0xee,1,0)==127
 assert w[0x371f]==0x77
 assert l.magitek_battle_action_append(s,slot,2,5,0x100,9)==126
 before=bytes(n.state);assert l.magitek_battle_action_read(s,slot,c.byref(a),c.byref(mp),0)==1 and bytes(n.state)==before
 assert (a.actor,a.command,a.attack,a.targets,mp.value)==(slot,0,0xee,1,0)
 assert l.magitek_battle_action_read(s,slot,c.byref(a),c.byref(mp),1)==1;assert w[0x32cc+slot*2]==126
 assert l.magitek_battle_action_read(s,slot,c.byref(a),c.byref(mp),1)==1;assert (a.command,a.attack,a.targets,mp.value)==(2,5,0x100,9)
 assert l.magitek_battle_action_read(s,slot,c.byref(a),c.byref(mp),1)==0

def test_action_corrupt_full():
 n,w,s=setup();l=n.lib;w[0x32cc]=3;w[0x3187]=4;w[0x3188]=3;a=Action();mp=c.c_uint16();before=bytes(n.state)
 assert l.magitek_battle_action_append(s,0,0,0,0,0)==-1;assert l.magitek_battle_action_read(s,0,c.byref(a),c.byref(mp),1)==-1;assert bytes(n.state)==before
 w[0x3184:0x3204]=bytes(range(128));before=bytes(n.state);assert l.magitek_battle_action_append(s,0,0,0,0,0)==-2 and bytes(n.state)==before
@pytest.mark.parametrize('bound',[1,2,3,10,255,256])
def test_real_rng(rom,bound):
 n,w,s=setup();w[0xbe]=255
 for j in range(256):assert n.lib.magitek_battle_random(s,rom,len(rom),bound)==rom[0xfd00+j]*bound//256
 assert w[0xbe]==255

def test_real_ai_table(rom):
 n,w,s=setup();l=n.lib;off=c.c_uint16();attack=c.c_uint8();count=0
 for mid in range(384):
  p=int.from_bytes(rom[0xf8400+mid*2:0xf8402+mid*2],'little');rc=l.magitek_battle_ai_start(rom,len(rom),mid,c.byref(off))
  assert (rc==0)==(p<0x3950)
  if rc==0:assert off.value==p;count+=1
 assert count>0
 assert l.magitek_battle_ai_start(rom,len(rom),0,c.byref(off))==0;w[0xbe]=163;assert l.magitek_battle_ai_attack(s,rom,len(rom),c.byref(off),c.byref(attack))==1;assert attack.value==0xee and off.value==4 and w[0xbe]==164

def test_ai_unsupported_and_no_action(rom):
 n,w,s=setup();l=n.lib;off=c.c_uint16(4);a=c.c_uint8(99);before=bytes(n.state);assert l.magitek_battle_ai_attack(s,rom,len(rom),c.byref(off),c.byref(a))==0 and off.value==4 and a.value==99 and bytes(n.state)==before
 b=bytearray(rom);b[0xf8700:0xf8704]=bytes([0xf0,0xfe,0xfe,0xfe]);off.value=0;assert l.magitek_battle_ai_attack(s,bytes(b),len(b),c.byref(off),c.byref(a))==2 and a.value==0xfe
@pytest.mark.parametrize('mask',[0,1,7,0x400,0x3f00,0xffff])
def test_random_mask(rom,mask):
 n,w,s=setup();w[0xbe]=164;out=c.c_uint16();bits=[1<<i for i in range(16) if mask&(1<<i)]
 rc=n.lib.magitek_battle_rand_target(s,rom,len(rom),mask,c.byref(out));assert rc==(1 if mask else 0);assert out.value==(bits[rom[0xfd00+165]*len(bits)//256] if bits else 0);assert w[0xbe]==(165 if mask else 164)
@pytest.mark.parametrize('level,power,strength,scaled',[(5,16,62,0),(5,16,62,1),(1,255,255,0),(255,255,255,1),(0,0,0,0)])
def test_monster_base(level,power,strength,scaled):
 n,w,s=setup();p=power*4
 if scaled:p+=((p+p//2)//2)
 assert n.lib.magitek_monster_physical_base(level,power,strength,scaled)==((((p+strength)*level)&65535)*level>>8)

def test_nonlethal():
 n,w,s=setup();put(w,0x3bf4,32);assert n.lib.magitek_battle_apply_nonlethal(s,0,8)==0 and get(w,0x3bf4)==24
 before=bytes(n.state);assert n.lib.magitek_battle_apply_nonlethal(s,0,24)==-2 and bytes(n.state)==before

"""INT-06G: synthetic guards, scoped archived initialization observations."""
import ctypes as c
import json,os
from pathlib import Path
import pytest
from test_mgas_battle_init import battle,init_rom,init_masks
from test_mgas_init_props import call,init_party
from test_mgas_victory import get,put
from test_mgas_encounter import setup,ready
from mg06g_reference import compare,sha,raw_wram,read_rom,START_IDS

@pytest.mark.parametrize('order',range(6))
def test_magic_groups(order):
 n,w=battle();w[0x3ed8:0x3ee0]=b'\xff'*8;w[0x3ed8]=0;w[0x1d54]=order;w[0x1a6e:0x1a6e+54]=bytes(54)
 for i in (1,25,46):w[0x1a6e+i]=255
 assert n.lib.magitek_battle_init_master_magic(c.byref(n.state))==1
 groups=((46,1,25),(46,25,1),(1,25,46),(1,46,25),(25,46,1),(25,1,46))
 assert bytes(w[0x3034:0x303d])==bytes(x for a in groups[order] for x in (255,a,255))
 assert all(w[0x3084+a]==2+3*i for i,a in enumerate(groups[order]))

@pytest.mark.parametrize('relic,expected',[(0,9),(32,5),(64,1),(96,1)])
def test_actor_mp_cost(relic,expected):
 n,w=battle();r=init_rom();init_party(n,w,r);assert call(n,'init_party_props',r)==1;w[0x1a6e]=255;put(w,0x302c,0x208e);r[0x185000+30+11]=relic;r[0x46ac0]=65;r[0x46ac5]=9
 assert call(n,'init_actor_magic',r)==1;assert (w[0x2092],w[0x2094],w[0x2095])==(0,65,expected)

@pytest.mark.parametrize('cmd,status,weapon,morph,disable',[(2,8,0,0,True),(2,0,0,0,False),(7,0,2,0,False),(7,0,0,0,True),(11,0,128,0,False),(11,0,0,0,True),(3,0,0,15,True),(3,0,0,16,False),(255,0,0,0,True)])
def test_update_command(cmd,status,weapon,morph,disable):
 n,w=battle();r=init_rom();w[0x3aa0]=1;w[0x202e:0x203a]=bytes([cmd,3,1]+[255,255,0]*3);w[0x3ee5]=status;w[0x3ba4]=weapon;w[0x1cf6]=morph
 f=n.lib.magitek_battle_update_commands;f.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t,c.c_uint];f.restype=c.c_int
 assert f(c.byref(n.state),bytes(r),len(r),0)==1;assert w[0x202f]==(1|(128 if disable else 0)) and w[0x3a58]&1

def hit_setup(v,hp,pending=False):
 n,s,w,e,d,r,run=v;ready(v);init_masks(w);w[0x3a77]=1;w[0x2bae:0x2bce]=b'\xff'*32;w[0x3184:0x3204]=b'\xff'*128
 w[0x32cc:0x32e0]=b'\xff'*20;w[0x3aa0]=0x2b;w[0x3aa1]=1;w[0x3aa8]=1;w[0x322c]=255;w[0x3ee2]=255;w[0x3b18]=5;w[0x3b68]=20;w[0x3b2c]=60;w[0x3b7c]=150;w[0x3b5d]=255;w[0x3bc0]=50
 put(w,0x3bf4,100);put(w,0x3bfc,hp);put(w,0x3c24,200);put(w,0x3a78,0x100);put(w,0x3020,0x100);put(w,0x3324,65535);put(w,0x3270,65535);w[0xbe]=10;r[0xfd0b:0xfd0f]=bytes([0,0,100,255]);w[0x3a67]=1;w[0x3820]=0
 for x in (0,8):
  for a in (0x32b9,0x3359,0x336d,0x3395):w[a+x]=255
 w[0x3404]=255;w[0x3255]=255;w[0x2f2f]=1;put(w,0x3408,65535);w[0x202e:0x203a]=bytes([0,0,0]+[255,255,0]*3);w[0x341a]=255;put(w,0x33fe,0x100)
 f=n.lib.magitek_battle_action_append;f.argtypes=[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16];f.restype=c.c_int
 assert f(c.byref(s),0,0,255,0x100,0)==127
 if pending:
  w[0x340a]=255;assert f(c.byref(s),4,0,255,1,0)==126
 assert run(9)==3

@pytest.mark.parametrize('hp',[10,200])
def test_player_after_graphics_gate(setup,hp):
 hit_setup(setup,hp);n,s,w,e,d,r,run=setup;before=bytes(s),bytes(e);assert run(11)==-1 and run(2)==-2 and (bytes(s),bytes(e))==before
 assert run(10)==3 and e.phase==6;assert w[0x2f2f]==(0 if hp==10 else 1) and w[0x3a3a]==(1 if hp==10 else 0) and get(w,0x33fe)==0
 before=bytes(s),bytes(e);assert run()==-1 and run(2)==-1 and run(10)==-1 and (bytes(s),bytes(e))==before
 assert run(11)==(3 if hp==10 else 2) and e.phase==2 and w[0x3aa0]==3 and w[0x3219]==1 and not w[0x3204] and w[0x32e8]==0
 assert w[0x3a77]==(0 if hp==10 else 1)
 if hp==10:assert w[0x3aa8]==0x51 and w[0x3aa9]==128 and w[0x3219+8]==1

@pytest.mark.parametrize('offset,value',[(0x3271,0),(0x32d5,0),(0x3eed,1),(0x3404,0),(0x3a65,1),(0x3359,0)])
def test_player_after_rejects_unsupported(setup,offset,value):
 hit_setup(setup,10);n,s,w,e,d,r,run=setup;w[offset]=value;before=bytes(s),bytes(e);assert run(10)==-2 and (bytes(s),bytes(e))==before

@pytest.mark.parametrize('id',START_IDS)
def test_real_archived_equipment_magic(id):
 p=os.getenv('MAGITEK_TEST_ROM');bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
 if not p or not (bank/'manifest.json').exists():pytest.skip('private ROM and archived capture required')
 m=json.loads((bank/'manifest.json').read_text());f=next(x for x in m['fixtures'] if x['id']==id);d=(bank/f['save_state_path']).read_bytes();assert sha(d)==f['hashes']['save_state_path'];w=raw_wram(d);assert sha(w)==f['hashes']['wram'];compare(w,read_rom(Path(p)),f['frame'],id)

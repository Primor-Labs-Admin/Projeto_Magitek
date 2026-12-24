"""INT-06F: command/MP gate, inventory and bounded KO projections."""
import ctypes as c
import hashlib,json,os
from pathlib import Path
import pytest
from test_mgas_init_props import call,init_party
from test_mgas_battle_init import battle,init_rom
from test_mgas_victory import get,put
from test_mgas_encounter import setup,ready

@pytest.mark.parametrize('cmd,learned,esper,expected,mp',[(0,False,255,0,0),(2,False,255,255,0),(2,True,255,2,20),(2,False,0,2,20),(12,False,255,12,20),(1,True,255,1,0)])
def test_mp_gate(cmd,learned,esper,expected,mp):
 n,w=battle();r=init_rom();init_party(n,w,r);w[0x1616:0x161a]=bytes([cmd,255,255,255]);w[0x161e]=esper
 if learned:w[0x1a6e]=255
 r[0xffe01+2*cmd]=65;assert call(n,'init_party_props',r)==1;before=bytes(w[0x1600:0x1625]);assert call(n,'init_commands',r)==1
 assert w[0x202e]==expected and w[0x202f]==expected and w[0x2030]==(65 if expected!=255 else 0)
 assert get(w,0x3c30)==mp and get(w,0x3c08)==(10 if mp else 0) and bytes(w[0x1600:0x1625])==before

@pytest.mark.parametrize('actor,flag,cmd,expected',[(32,8,0,29),(32,8,3,255),(0,0,3,255),(0,0,17,255),(0,0,19,255)])
def test_command_filter(actor,flag,cmd,expected):
 n,w=battle();r=init_rom();init_party(n,w,r);w[0x1600]=actor;w[0x1614]=flag;w[0x1616:0x161a]=bytes([cmd,255,255,255]);w[0x161e]=255
 assert call(n,'init_party_props',r)==1 and call(n,'init_commands',r)==1;assert w[0x202e]==expected

@pytest.mark.parametrize('case',['badcmd','badptr','gogo','badesper'])
def test_command_atomic(case):
 n,w=battle();r=init_rom();init_party(n,w,r);assert call(n,'init_party_props',r)==1
 if case=='badcmd':w[0x1616]=127
 if case=='badptr':put(w,0x3010,1)
 if case=='gogo':w[0x3ed8]=w[0x1600]=12
 if case=='badesper':w[0x161e]=127
 old=bytes(n.state);assert call(n,'init_commands',r)==-2 and bytes(n.state)==old

@pytest.mark.parametrize('bit,old,new',[(4,0,22),(8,2,23),(16,13,14),(32,15,24),(64,5,6)])
def test_relic_commands(bit,old,new):
 n,w=battle();r=init_rom();init_party(n,w,r);w[0x1616:0x161a]=bytes([old,255,255,255]);w[0x161e]=0;r[0x185000+30+10]=bit
 assert call(n,'init_party_props',r)==1 and call(n,'init_commands',r)==1;assert w[0x202e]==new

@pytest.mark.parametrize('type_,flags,equip',[(0,0x40,255),(1,0x10,14),(2,0x00,255),(3,0x08,14),(4,0,255),(5,0,255),(6,0,14),(7,0,14)])
def test_inventory(type_,flags,equip):
 n,w=battle();r=init_rom();w[0x1869:0x1969]=b'\xff'*256;w[0x1969:0x1a69]=bytes(256);w[0x1869]=0xa3;w[0x1969]=4;w[0x2e74]=77;put(w,0x3a20,1)
 p=0x185000+30*0xa3;r[p]=type_|0x20;put(r,p+1,1);r[p+14]=65
 assert call(n,'init_inventory',r)==1
 assert tuple(w[0x2686:0x268b])==(0xa3,flags,65,4,equip)
 assert tuple(w[0x268b:0x2690])==(255,128,77,0,255) and w[0x3a9b]==1

@pytest.mark.parametrize('pending,hide,piranha,expected',[(255,0,0,0),(7,0,0,1),(7,32,0,0),(7,0,128,0)])
def test_dead_monsters(pending,hide,piranha,expected):
 n,w=battle();w[0x3a3a]=1;w[0x2f2f]=3;w[0x32d5]=pending;w[0x3f01]=hide;w[0x3e54]=piranha
 assert n.lib.magitek_battle_check_dead_monsters(c.byref(n.state))==1 and w[0x2f2f]==2+expected

@pytest.mark.parametrize('hp,retal,ok',[(10,65535,True),(25,65535,True),(10,0,False)])
def test_lethal_controller(setup,hp,retal,ok):
 n,s,w,e,d,r,run=setup;ready(setup);w[0x3a77]=1;w[0x2bae:0x2bce]=bytes([255])*32;w[0x3184:0x3204]=bytes([255])*128
 w[0x32cc:0x32e0]=bytes([255])*20;w[0x3aa0]=0x2b;w[0x3aa1]=1;w[0x3aa8]=1;w[0x322c]=255;w[0x3ee2]=255;w[0x3b18]=5;w[0x3b68]=20;w[0x3b2c]=60;w[0x3b7c]=150;w[0x3b5d]=255;w[0x3bc0]=50
 put(w,0x3bf4,100);put(w,0x3bfc,hp);put(w,0x3c24,200);put(w,0x3a78,0x100);put(w,0x3020,0x100);put(w,0x3324,65535);put(w,0x3270,retal);w[0xbe]=10;r[0xfd0b:0xfd0f]=bytes([0,0,100,255]);w[0x3a67]=1;w[0x3820]=0
 f=n.lib.magitek_battle_action_append;f.argtypes=[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16];f.restype=c.c_int
 assert f(c.byref(s),0,0,255,0x100,0)==127
 old=bytes(s),bytes(e);assert run(8)==-2 and (bytes(s),bytes(e))==old
 rc=run(9)
 if ok:
  assert rc==3 and get(w,0x3bfc)==0 and w[0x3eec]==128 and w[0x320c]==64 and get(w,0x3a56)==256
 else:assert rc==-2 and (bytes(s),bytes(e))==old

@pytest.mark.parametrize('id',['guard_battle_start','lobo_battle_start','third_guard_start','pincer_battle_start'])
def test_real_command_inventory(id):
 from studio_import import read_rom
 from mg06b_victory_reference import raw_wram
 from mg06e_init_reference import SCOPE
 p=os.getenv('MAGITEK_TEST_ROM');bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
 if not p or not (bank/'manifest.json').exists():pytest.skip('private ROM and archived capture required')
 r=read_rom(Path(p));m=json.loads((bank/'manifest.json').read_text());f=next(x for x in m['fixtures'] if x['id']==id);data=(bank/f['save_state_path']).read_bytes();assert hashlib.sha256(data).hexdigest()==f['hashes']['save_state_path'];w=raw_wram(data);assert hashlib.sha256(w).hexdigest()==f['hashes']['wram']
 n,_=battle();n.load_wram(w);s=n.state;s.wram[0x3ed8:0x3ee0]=b'\xff'*8;s.wram[0x3010:0x3018]=b'\xff'*8;s.wram[0x3a8d]=0
 assert call(n,'init_party_props',r)==1 and call(n,'init_commands',r)==1
 assert all(s.wram[a]==w[a] for a in SCOPE)
 assert all(s.wram[a]==w[a] for a in range(0x202e,0x2052) if (a-0x202e)%3!=1)
 # Original last right-hand equipped item supplies targeting seed.
 s.wram[0x2e74]=r[0x185000+30*s.wram[0x161f]+14];s.wram[0x2686:0x2b86]=b'\xff'*1280
 assert call(n,'init_inventory',r)==1 and bytes(s.wram[0x2686:0x2b86])==w[0x2686:0x2b86]

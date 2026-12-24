"""INT-06H synthetic boundaries and independent archived observations."""
import ctypes as c
import os,json
from pathlib import Path
import pytest
from test_mgas_battle_init import battle,init_rom
from test_mgas_init_props import init_party,call
from test_mgas_victory import put,get
from test_mgas_encounter import setup
from mg06h_reference import compare,sha,raw_wram,read_rom,START_IDS

@pytest.mark.parametrize('mp,imp,used',[(0,0,0),(9,0,0),(254,0,0),(255,0,0),(999,0,0),(50,32,0),(50,0,1),(50,32,1)])
def test_enabled_magic(mp,imp,used):
    n,w=battle();base=0x208e;put(w,0x302c,base);put(w,0x3c08,mp);w[0x3ee4]=imp;put(w,0x3f2e,used)
    records=[(i%54,0xa5,0, i*4%256) for i in range(79)];records[5]=(255,165,0,0);records[6]=(0x23,165,0,1)
    for i,rec in enumerate(records):w[base+4*i:base+4*i+4]=bytes(rec)
    assert n.lib.magitek_battle_update_enabled_magic(c.byref(n.state),0)==1
    limit=min(255,mp+1);assert w[0x3a4c]==limit
    for i,(id,old,target,cost) in enumerate(records):
        expected=(old>>1)|(128 if (i==0 and used) or id&128 or (imp and id!=0x23) or cost>=limit else 0)
        assert bytes(w[base+4*i:base+4*i+4])==bytes((id,expected,target,cost))

@pytest.mark.parametrize('actor,pointer,expected',[(0,0,-2),(4,0,1),(10,0,-1)])
def test_enabled_magic_guard(actor,pointer,expected):
    n,w=battle();put(w,0x302c,pointer);old=bytes(n.state)
    assert n.lib.magitek_battle_update_enabled_magic(c.byref(n.state),actor)==expected and bytes(n.state)==old

@pytest.mark.parametrize('signal',[6,12])
def test_integrated_lists(setup,signal):
    n,s,w,e,d,r,run=setup;assert run()==1;r[:]=init_rom();put(w,0x11e0,7);init_party(n,w,r)
    r[0xf8700:0xf8702]=b'\xff\xff';w[0x1869:0x1969]=b'\xff'*256;w[0x1869]=1;w[0x1969]=3;w[0x1a6e]=255;w[0x1616]=2;w[0x161e]=255;w[0x1161e:0x11620]=bytes([1,2]);r[0x46ac5]=4
    if signal==6:assert run(3)==1
    assert run(signal)==1 and e.phase==5
    assert get(w,0x3a20)==1 and w[0x2b86]==1 and w[0x2b9a]==2 and w[0x2b95]==1 and w[0x2ba9]==2
    assert w[0x2686]==1 and w[0x2689]==3 and 0 in w[0x3034:0x306a]
    old=bytes(s),bytes(e);assert run()==1 and (bytes(s),bytes(e))==old;assert run(12)==-1 and (bytes(s),bytes(e))==old
    assert run(1)==2

def test_integrated_atomic(setup):
    n,s,w,e,d,r,run=setup;assert run()==1;r[:]=init_rom();put(w,0x11e0,7);init_party(n,w,r);r[0xf8700:0xf8702]=b'\xff\xff';w[0x1d54]=7
    old=bytes(s),bytes(e);assert run(12)==-2 and (bytes(s),bytes(e))==old

def removal_state():
    n,w=battle();w[0x32cc:0x32e0]=b'\xff'*20;w[0x3184:0x3204]=b'\xff'*128;w[0x340a]=255;w[0x3aa8]=0x2d;w[0x3219+8]=0
    f=n.lib.magitek_battle_action_append;f.argtypes=[c.c_void_p,c.c_uint,c.c_uint8,c.c_uint8,c.c_uint16,c.c_uint16]
    assert f(c.byref(n.state),4,0,255,1,0)==127;assert f(c.byref(n.state),4,0,255,2,0)==126;assert f(c.byref(n.state),5,0,255,1,0)==125
    w[0x32cd+8]=124;w[0x3184+124]=124;w[0x3a64:0x3a66]=bytes([2,6]);w[0x3722:0x3726]=bytes([8,10,8,255]);w[0x3920]=8;w[0x3a69]=1
    return n,w

def test_remove_monster_actions():
    n,w=removal_state();assert n.lib.magitek_battle_remove_monster_actions(c.byref(n.state),4)==1
    assert w[0x32d4]==255 and w[0x3184+126]==w[0x3184+127]==255
    assert w[0x32d6]==125 and w[0x3184+125]==125 and w[0x32d5]==124 and w[0x3184+124]==124
    assert bytes(w[0x3722:0x3726])==bytes([255,10,255,255]) and w[0x3920]==8 and w[0x3a69]==1
    assert w[0x3219+8]==255 and w[0x3aa8]==1

@pytest.mark.parametrize('case',['shared','cycle','active','wrap','immediate','player'])
def test_remove_monster_atomic(case):
    n,w=removal_state();actor=4
    if case=='shared':w[0x32d6]=126
    if case=='cycle':w[0x3184+126]=127
    if case=='active':w[0x3aa8]|=64
    if case=='wrap':w[0x3a64]=250
    if case=='immediate':w[0x340a]=127
    if case=='player':actor=0
    old=bytes(n.state);assert n.lib.magitek_battle_remove_monster_actions(c.byref(n.state),actor)==-2 and bytes(n.state)==old

@pytest.mark.parametrize('id',START_IDS)
def test_real_archived_integrated_lists(id):
    p=os.getenv('MAGITEK_TEST_ROM');bank=Path(__file__).resolve().parents[1]/'fixtures/r04'
    if not p or not (bank/'manifest.json').exists():pytest.skip('private ROM and archived capture required')
    m=json.loads((bank/'manifest.json').read_text());f=next(x for x in m['fixtures'] if x['id']==id);d=(bank/f['save_state_path']).read_bytes();assert sha(d)==f['hashes']['save_state_path'];w=raw_wram(d);assert sha(w)==f['hashes']['wram']
    scopes=compare(w,read_rom(Path(p)),f['frame'],id)['scopes'];assert all(not x['mismatches'] for k,x in scopes.items() if k!='hands')
    # Only unused actor hand records may diverge from post-graphics capture.
    absent={0x2b86+20*h+5*i+j for h in range(2) for i in range(4) if w[0x3ed8+2*i]==255 for j in range(5)}
    assert {int(a,16) for a in scopes['hands']['mismatches']}<=absent

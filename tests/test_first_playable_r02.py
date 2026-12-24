"""R02: native battle integration, no fixtures used as runtime input."""
import os,ctypes as C
from pathlib import Path
import pytest
from demo.battle_lab import get,put,init_party,PARTY
from demo.first_playable_r02 import Game,read_rom

def test_little_endian_helpers():
    w=(C.c_uint8*8)();put(w,1,0x123456,3);assert get(w,1,3)==0x123456
    assert list(w)==[0,0x56,0x34,0x12,0,0,0,0]

def test_party_init_uses_rom_properties():
    rom=bytearray(0x300000);w=(C.c_uint8*0x20000)()
    for _,actor,_,_ in PARTY:
        a=0x2d7ca0+22*actor;rom[a:a+22]=bytes([20+actor,5]+list(range(2,22)))
    init_party(w,rom)
    for slot,actor,level,_ in PARTY:
        a=0x1600+37*slot;assert w[a]==actor and w[a+8]==level;assert get(w,a+9)==20+actor

def test_real_native_battle_round_trip():
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path:pytest.skip('local verified ROM required')
    g=Game(read_rom(Path(path)));before=g.fixed();b=g.lab
    assert b.start()
    for _ in range(12):b.presented()
    for _ in range(10000):
        if b.ready() or b.phase=='blocked':break
        b.tick()
    assert b.ready()==[2]
    assert not b.attack(0)
    g.key(51);g.key(13);assert g.targeting;g.key(8);assert not g.targeting;g.key(13);g.key(13)
    for _ in range(10000):
        if b.phase in ('victory','blocked'):break
        b.tick();b.presented()
    assert b.phase=='victory',b.message
    assert b.last_hit.damage==40 and b.last_hit.hp_before==27 and b.last_hit.hp_after==0
    assert b.e.xp.total_exp==37 and b.e.xp.gil_award==30
    assert b.return_field();assert g.fixed()==before and g.lib.magitek_get_gil(g.p)==30
    assert not b.return_field() # no duplicate rewards/return

import itertools
import pytest
from magitek.native_host import MagitekNativeHost

@pytest.fixture(scope='module')
def lib(): return MagitekNativeHost().lib

@pytest.mark.parametrize('direction,mask',[(1,8),(2,1),(3,4),(4,2)])
def test_direction_gate(lib,direction,mask):
    assert lib.magitek_can_enter_tile(3,mask,3,1,0,direction)==1
    assert lib.magitek_can_enter_tile(3,15^mask,3,1,0,direction)==0

@pytest.mark.parametrize('current,dest,z,occupied,expected',[
 (3,0xf7,1,0,0),(1,2,1,0,0),(2,1,2,0,0),(1,1,1,0,1),
 (2,2,2,0,1),(1,3,1,0,1),(3,4,1,0,0),(3,1,1,0,1),
 (4,2,1,0,0),(4,1,2,0,0),(4,1,1,0,1),(4,2,2,0,1),
 (1,1,1,1,0),(2,4,2,1,1),(1,4,1,1,0),(4,4,2,1,1),(4,4,1,1,0),
])
def test_tile_cases(lib,current,dest,z,occupied,expected):
    assert lib.magitek_can_enter_tile(current,15,dest,z,occupied,1)==expected

def test_invalid_direction(lib):
    for d in (0,5,255): assert lib.magitek_can_enter_tile(3,15,3,1,0,d)==-1

def test_speed_flags(lib):
    for flags,relic in itertools.product(range(256),repeat=2):
        assert lib.magitek_player_cardinal_speed(flags,relic)==(3 if not flags&2 and relic&32 else 2)

def test_bg_gate(lib):
    for a,b,c in itertools.product(range(8),repeat=3):
        assert lib.magitek_bg_movement_ready(a,b,c)==int(all(x in (0,5) for x in (a,b,c)))

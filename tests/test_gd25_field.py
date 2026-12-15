import os,sys,ctypes
from pathlib import Path
import pytest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from studio_field import *
@pytest.fixture(scope='module')
def rom():
    p=os.getenv('MAGITEK_TEST_ROM')
    if not p: pytest.skip('Private ROM not configured')
    return read_rom(p)
def test_records(rom):
    m=map_records(rom); assert len(m)==415
    assert [sum(len(x[k]) for x in m) for k in ('npcs','chests','short','long','events')]==[2193,286,1129,152,1164]
    assert all(len(bytes.fromhex(r['raw']))==9 for x in m for r in x['npcs'])
def test_trigger_boundaries():
    r=entrance(bytes([5,7,2,19,0,12,13]),True)
    assert all(trigger_at(r,x,7) for x in (5,6,7)); assert not trigger_at(r,8,7)
    r=entrance(bytes([5,7,130,19,0,12,13]),True)
    assert trigger_at(r,5,9) and not trigger_at(r,5,10)
def test_all_terrain(rom):
    assert all(len(terrain(rom,i))==512 for i in range(42))
def test_pose(rom):
    a=pose(rom,0,0,2); b=pose(rom,0,64,2)
    assert a.size==(16,32) and a.getbbox() and b.getbbox()
    assert a.crop((0,0,16,16)).transpose(Image.Transpose.FLIP_LEFT_RIGHT).tobytes()==b.crop((0,0,16,16)).tobytes()
    with pytest.raises(ValueError):pose(rom,0,63,2)
@pytest.mark.parametrize('mapid',[0x12,0x13,0x27])
@pytest.mark.parametrize('layer',[0,1])
def test_actual_layers(rom,mapid,layer):
    p=region(rom,0x2d8f00+mapid*33,33);im,tiles,w,h=render_layer(rom,p,layer)
    assert im.size==(w*16,h*16) and len(tiles)==w*h and im.getbbox()
def test_real_map_probe(rom):
    p=region(rom,0x2d8f00+19*33,33);_,tiles,w,h=render_layer(rom,p,0); prop=terrain(rom,p[4]);
    lib=ctypes.CDLL(str(Path(__file__).resolve().parents[1]/'native/build/libmagitek.so'))
    f=lib.magitek_probe_map_move; f.argtypes=[ctypes.c_char_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint8,ctypes.c_uint8,ctypes.c_uint8];f.restype=ctypes.c_int
    assert f(tiles,len(tiles),w,h,prop,len(prop),0,0,0,0,1)==0
    assert f(tiles,len(tiles),w,h,prop,len(prop),w,0,0,0,1)==-1
    results={f(tiles,len(tiles),w,h,prop,len(prop),x,y,0,0,d) for x in range(w) for y in range(h) for d in range(1,5)}
    assert results=={0,1}

def test_catalog_layouts(rom):
    cache={}; hits=0; failures=0
    for i in range(415):
        p=region(rom,0x2d8f00+33*i,33)
        try:
            data,w,h,idx=layer_layout(rom,p,0,cache)
        except ValueError:
            failures+=1
            continue
        assert len(data)==w*h
        hits+=1
    assert hits==390 and failures==25

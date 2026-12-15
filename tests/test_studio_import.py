import os, sys, json
from pathlib import Path
import pytest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from studio_import import decode_tile,decode_lzss,read_rom,extract, SHA

def test_4bpp_planes():
    b=bytearray(32);b[0]=128;b[1]=64;b[16]=32;b[17]=16
    assert decode_tile(b)[:8]==[1,2,4,8,0,0,0,0]
def test_bad_tile():
    with pytest.raises(ValueError): decode_tile(bytes(31))
def test_lzss_literals(): assert decode_lzss(bytes([6,0,7,65,66,67]))==b'ABC'
def test_lzss_overlap(): assert decode_lzss(bytes([6,0,1,65,0xde,7]))==b'AAAA'
def test_lzss_invalid():
    for x in [b'',b'\x08\x00',bytes([4,0,0,0])]:
        with pytest.raises(ValueError): decode_lzss(x)
def test_lzss_limit():
    with pytest.raises(ValueError): decode_lzss(bytes([6,0,7,65,66,67]),2)
def test_rom_reject(tmp_path):
    p=tmp_path/'bad.sfc';p.write_bytes(bytes(3145728))
    with pytest.raises(ValueError): read_rom(p)
def test_real_import(tmp_path):
    p=os.getenv('MAGITEK_TEST_ROM')
    if not p: pytest.skip('Private reference ROM not configured')
    data=extract(read_rom(p),tmp_path)
    assert data['rom_sha256']==SHA
    assert len(data['actors'])==23 and len(data['maps'])==415 and len(data['events'])==415
    assert data['actors'][0]['address']=='D50000' and data['actors'][0]['tiles']==181
    assert sum('image' in m for m in data['maps'])==390
    assert all((tmp_path/r['image']).is_file() for r in data['actors'])
    assert json.loads((tmp_path/'catalog.json').read_text())==data

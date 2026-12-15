import ctypes as c
import hashlib, os, struct
from pathlib import Path
import pytest
from studio_import import read_rom, SHA
from import_shared_assets import TABLES, build_pack

@pytest.fixture(scope='module')
def lib():
    l=c.CDLL(str(Path(__file__).resolve().parents[1]/'native/build/libmagitek.so'))
    l.magitek_sha256.argtypes=[c.c_char_p,c.c_size_t,c.c_void_p]
    l.magitek_rom_verify.argtypes=[c.c_char_p,c.c_size_t,c.POINTER(c.c_size_t)]
    l.magitek_assets_validate.argtypes=[c.c_char_p,c.c_size_t]
    l.magitek_asset_record.argtypes=[c.c_char_p,c.c_size_t,c.c_uint32,c.c_uint,c.c_void_p,c.c_size_t]
    l.magitek_asset_get.argtypes=[c.c_char_p,c.c_size_t,c.c_uint32,c.c_uint32,c.POINTER(c.c_size_t)];l.magitek_asset_get.restype=c.c_void_p
    return l

@pytest.fixture(scope='module')
def rom():
    p=os.getenv('MAGITEK_TEST_ROM')
    if not p: pytest.skip('MAGITEK_TEST_ROM required')
    return read_rom(Path(p))

@pytest.fixture(scope='module')
def pack(rom):return build_pack(rom)

@pytest.mark.parametrize('n',[0,1,3,55,56,63,64,65,127,128,129,1000000])
def test_hash(lib,n):
    data=(bytes(range(256))*((n+255)//256))[:n];o=(c.c_uint8*32)();assert lib.magitek_sha256(data,len(data),o)==0;assert bytes(o)==hashlib.sha256(data).digest()

@pytest.mark.parametrize('header',[False,True])
def test_rom_identity(lib,rom,header):
    data=(bytes(512) if header else b'')+rom;off=c.c_size_t(123);assert lib.magitek_rom_verify(data,len(data),c.byref(off))==1 and off.value==(512 if header else 0)
    b=bytearray(data);b[-1]^=1;off.value=123;assert lib.magitek_rom_verify(bytes(b),len(b),c.byref(off))==0 and off.value==123

@pytest.mark.parametrize('typ,label,offset,length',TABLES)
def test_section(lib,rom,pack,typ,label,offset,length):
    assert lib.magitek_assets_validate(pack,len(pack))==1
    n=c.c_size_t();p=lib.magitek_asset_get(pack,len(pack),typ,0,c.byref(n));assert p and n.value==length
    assert c.string_at(p,n.value)==rom[offset:offset+length]

@pytest.mark.parametrize('typ,count,stride,copy',[(1,576,15,16),(2,384,32,32),(3,576,4,4),(4,256,14,14),(5,256,30,30),(6,128,9,9),(7,415,33,33),(8,64,22,22),(9,256,1,1)])
def test_rows(lib,rom,pack,typ,count,stride,copy):
    offset=TABLES[typ-1][2];out=(c.c_uint8*copy)()
    for i in range(count):
        assert lib.magitek_asset_record(pack,len(pack),typ,i,out,copy)==1
        assert bytes(out)==rom[offset+i*stride:offset+i*stride+copy]
    old=bytes(out);assert lib.magitek_asset_record(pack,len(pack),typ,count,out,copy)==0 and bytes(out)==old
    assert lib.magitek_asset_record(pack,len(pack),typ,0,out,copy-1)==0 and bytes(out)==old

def rehash(b):return bytes(b[:-32])+hashlib.sha256(b[:-32]).digest()
@pytest.mark.parametrize('field,value',[(0,0),(4,2),(8,0),(8,65537),(12,0),(44,0),(52,0),(56,0),(56,0xffffffff),(60,1),(68,188),(68,189)])
def test_corruption(lib,pack,field,value):
    b=bytearray(pack);struct.pack_into('<I',b,field,value);b=rehash(b)
    assert lib.magitek_assets_validate(b,len(b))==0

def test_missing_and_digest(lib,pack):
    n=c.c_size_t(999);assert not lib.magitek_asset_get(pack,len(pack),99,0,c.byref(n)) and n.value==0
    b=bytearray(pack);b[-33]^=1;assert not lib.magitek_assets_validate(bytes(b),len(b));assert not lib.magitek_assets_validate(pack,len(pack)-1)

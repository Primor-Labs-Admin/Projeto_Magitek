import ctypes as c
from pathlib import Path
import os, sys
import pytest
pytestmark=pytest.mark.skipif(sys.platform!='linux',reason='Linux adapter only')

@pytest.fixture
def api():
    l=c.CDLL(str(Path(__file__).resolve().parents[1]/'native/build/libmagitek.so'))
    l.magitek_state_size.restype=c.c_size_t
    l.magitek_reset.argtypes=[c.c_void_p]
    l.magitek_load_sram.argtypes=[c.c_void_p,c.c_char_p,c.c_size_t]
    l.magitek_sram_read_file.argtypes=l.magitek_sram_store_file.argtypes=[c.c_void_p,c.c_char_p]
    return l

def state(api,data):
    s=c.create_string_buffer(api.magitek_state_size());api.magitek_reset(s);assert api.magitek_load_sram(s,data,len(data))==0;return s

def sram(s):return s.raw[131072:139264]

def test_roundtrip_and_backup(api,tmp_path):
    a=bytes([37])*8192;b=bytes([182])*8192;p=tmp_path/'game.srm';q=os.fsencode(p)
    x=state(api,a);y=state(api,b);assert api.magitek_sram_read_file(y,q)==0 and sram(y)==b
    assert api.magitek_sram_store_file(x,q)==1 and p.read_bytes()==a
    assert api.magitek_sram_store_file(y,q)==1 and p.read_bytes()==b and Path(str(p)+'.bak').read_bytes()==a
    assert api.magitek_sram_read_file(x,q)==1 and sram(x)==b
    assert Path(str(p)+'.lock').is_file()

@pytest.mark.parametrize('target',['active','backup'])
def test_corrupt_refused(api,tmp_path,target):
    p=tmp_path/'game.srm';bak=Path(str(p)+'.bak');old=b'X'*8192;bad=b'broken';p.write_bytes(bad if target=='active' else old);bak.write_bytes(bad if target=='backup' else old)
    s=state(api,b'Y'*8192);assert api.magitek_sram_store_file(s,os.fsencode(p))==0;assert p.read_bytes()==(bad if target=='active' else old);assert bak.read_bytes()==(bad if target=='backup' else old)
    if target=='active':assert api.magitek_sram_read_file(s,os.fsencode(p))==-1 and sram(s)==b'Y'*8192

@pytest.mark.parametrize('suffix',['','.bak','.lock'])
def test_symlink_refused(api,tmp_path,suffix):
    p=tmp_path/'game.srm';victim=tmp_path/'victim';victim.write_bytes(b'V'*8192);Path(str(p)+suffix).symlink_to(victim)
    s=state(api,b'Y'*8192);assert api.magitek_sram_store_file(s,os.fsencode(p))==0;assert victim.read_bytes()==b'V'*8192

def test_lock_and_relative(api,tmp_path):
    import fcntl
    p=tmp_path/'game.srm';q=os.fsencode(p);s=state(api,b'Q'*8192)
    with open(str(p)+'.lock','wb') as f:
        fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB);assert api.magitek_sram_store_file(s,q)==0;assert api.magitek_sram_read_file(s,q)==-1
    assert api.magitek_sram_store_file(s,q)==1
    assert api.magitek_sram_store_file(s,b'not-absolute.srm')==0

"""R01 frontend checks. No copyrighted material required for SDL surface test."""
from pathlib import Path
import os
import ctypes.util
import pytest
from PIL import Image
from demo.first_playable import SDL, Demo, W, H, read_rom

@pytest.mark.parametrize('color',[(255,32,1,255),(5,220,199,255)])
def test_sdl_surface_roundtrip(monkeypatch,color):
    if not ctypes.util.find_library('SDL2-2.0'):pytest.skip('SDL2 runtime absent')
    monkeypatch.setenv('SDL_VIDEODRIVER','dummy')
    s=SDL()
    try:
        im=Image.new('RGBA',(W,H),color)
        assert s.draw(im,True).tobytes()==im.tobytes()
    finally:s.close()

def test_reject_wrong_rom(tmp_path):
    p=tmp_path/'invalid.sfc';p.write_bytes(bytes(3145728))
    with pytest.raises(ValueError,match='ROM not FF3 USA 1.0'):read_rom(p)

def test_real_demo_movement_and_preview():
    path=os.getenv('MAGITEK_TEST_ROM')
    if not path:pytest.skip('local verified ROM required')
    d=Demo(read_rom(Path(path)));start=d.fixed()
    for _ in range(32):d.tick(('RIGHT',))
    assert d.fixed()==start
    for _ in range(32):d.tick(('UP',))
    assert d.fixed()==(start[0],start[1]-8192)
    state=bytes(d.state);d.inspect();assert len(d.monsters)==1 and d.monsters[0][0]==25
    assert bytes(d.state)==state;d.tick(('DOWN',));assert bytes(d.state)==state
    d.inspect();assert bytes(d.state)==state and d.formation is None

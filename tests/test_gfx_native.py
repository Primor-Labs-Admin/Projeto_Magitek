"""Testes do modulo nativo magitek_gfx. Sem ROM: padroes sinteticos e caso negativo.
Com ROM + dump privado (MAGITEK_TEST_ROM, MAGITEK_GFX_DUMP=pasta com fN_vram.bin): compara a decodificacao nativa
do tile na ROM com a decodificacao independente (Python) do mesmo tile na VRAM do emulador."""
import ctypes, os, subprocess, zipfile, glob, re
from pathlib import Path
import pytest
ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "native" / "build" / "libmagitek.so"
@pytest.fixture(scope="module")
def lib():
    subprocess.run(["make", "-C", str(ROOT / "native")], check=True, capture_output=True)
    L = ctypes.CDLL(str(LIB))
    L.magitek_gfx_tile4.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_char_p]
    L.magitek_gfx_tile2.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_char_p]
    L.magitek_gfx_bgr555_to_rgba.restype = ctypes.c_uint32; L.magitek_gfx_bgr555_to_rgba.argtypes = [ctypes.c_uint16]
    L.magitek_gfx_hirom_to_file.argtypes = [ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
    return L
def ref4(b):
    o = bytearray(64)
    for r in range(8):
        for x in range(8):
            s = 7 - x; o[r*8+x] = ((b[2*r] >> s) & 1) | (((b[2*r+1] >> s) & 1) << 1) | (((b[16+2*r] >> s) & 1) << 2) | (((b[17+2*r] >> s) & 1) << 3)
    return bytes(o)
def test_tile4_planes(lib):
    b = bytearray(32); b[0] = 0x80; b[1] = 0x00; b[16] = 0x80; b[17] = 0x80   # pixel (0,0): planes 0,2,3 -> 1+4+8 = 13
    out = ctypes.create_string_buffer(64); assert lib.magitek_gfx_tile4(bytes(b), 32, 0, out) == 1
    assert out.raw[0] == 13 and out.raw[1:64] == bytes(63) and out.raw == ref4(b)
def test_tile2(lib):
    out = ctypes.create_string_buffer(64); assert lib.magitek_gfx_tile2(bytes([0xFF, 0x00] + [0]*14), 16, 0, out) == 1
    assert out.raw[:8] == bytes([1]*8) and out.raw[8:] == bytes(56)
def test_out_of_range_refused(lib):
    out = ctypes.create_string_buffer(64)
    assert lib.magitek_gfx_tile4(bytes(31), 31, 0, out) == 0          # controle negativo
    assert lib.magitek_gfx_tile4(bytes(64), 64, 40, out) == 0
def test_color_and_hirom(lib):
    assert lib.magitek_gfx_bgr555_to_rgba(0x7FFF) == 0xFFFFFFFF and lib.magitek_gfx_bgr555_to_rgba(0x001F) == 0xFF0000FF
    f = ctypes.c_uint32(); assert lib.magitek_gfx_hirom_to_file(0xD64080, ctypes.byref(f)) == 1 and f.value == 0x164080
    assert lib.magitek_gfx_hirom_to_file(0x7E0000, ctypes.byref(f)) == 0
@pytest.mark.skipif(not (os.environ.get("MAGITEK_TEST_ROM") and os.environ.get("MAGITEK_GFX_DUMP")), reason="precisa de ROM e dump privados")
def test_rom_tiles_equal_emulator_vram(lib):
    p = Path(os.environ["MAGITEK_TEST_ROM"]); rom = p.read_bytes() if p.suffix != ".zip" else zipfile.ZipFile(p).read([n for n in zipfile.ZipFile(p).namelist() if n.endswith(".sfc")][0])
    rom = rom[512:] if len(rom) == 3145728 + 512 else rom
    checked = 0
    for vp in glob.glob(os.environ["MAGITEK_GFX_DUMP"] + "/f*_vram.bin")[:4]:
        v = open(vp, "rb").read()
        for t in range(2048):
            k = v[t*32:t*32+32]
            if len(set(k)) <= 4: continue
            j = rom.find(k)
            if j < 0 or j % 2: continue
            out = ctypes.create_string_buffer(64); assert lib.magitek_gfx_tile4(rom, len(rom), j, out) == 1
            assert out.raw == ref4(k); checked += 1
            if checked >= 300: return
    assert checked > 0

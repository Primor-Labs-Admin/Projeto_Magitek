"""Testes do modulo nativo magitek_ai (roteiros de IA dos inimigos, lidos da ROM do usuario).
Sem ROM: ROM sintetica minima + casos negativos. Com ROM e rastro privado (MAGITEK_TEST_ROM, MAGITEK_AI_TRACE=leituras.log
gerado por tools/ai_read_trace.c): confere que cada leitura real do CPU dentro da area de roteiros bate com os bytes da ROM e
cai no roteiro de um inimigo presente, e que um controle negativo (inimigos sorteados que nao estavam presentes) quase nao acerta."""
import ctypes, os, re, random, subprocess
from pathlib import Path
import pytest
ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "native" / "build" / "libmagitek.so"
class Scripts(ctypes.Structure):
    _fields_ = [("main_off", ctypes.c_uint32), ("main_len", ctypes.c_uint32), ("counter_off", ctypes.c_uint32), ("counter_len", ctypes.c_uint32)]
@pytest.fixture(scope="module")
def lib():
    subprocess.run(["make", "-C", str(ROOT / "native")], check=True, capture_output=True)
    L = ctypes.CDLL(str(LIB))
    L.magitek_ai_tables_match.argtypes = [ctypes.c_char_p, ctypes.c_size_t]
    L.magitek_ai_scripts_of.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.POINTER(Scripts)]
    L.magitek_ai_attacks_of.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_char_p, ctypes.c_uint]
    L.magitek_ai_attack_name.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_char_p, ctypes.c_size_t]
    return L
def fake_rom(scripts):
    """ROM sintetica: tabela em 0xF8400, roteiros em 0xF8700. scripts: dict id -> bytes (principal+contra-ataque)."""
    rom = bytearray(0x300000); off = 0
    for i in range(384): rom[0xF8400+2*i:0xF8400+2*i+2] = (0).to_bytes(2, "little")
    for i, b in scripts.items():
        rom[0xF8400+2*i:0xF8400+2*i+2] = off.to_bytes(2, "little"); rom[0xF8700+off:0xF8700+off+len(b)] = b; off += len(b)
    return bytes(rom)
def test_synthetic_script_spans_and_attacks(lib):
    rom = fake_rom({0: bytes([0xF0, 0xEE, 0xEE, 0xEF, 0xFF, 0xFF]),
                    1: bytes([0xFC, 0x0F, 0x44, 0x07, 0xF0, 0xD0, 0xFE, 0xFE, 0xFD, 0xB5, 0xFF, 0xFF])})
    s = Scripts(); assert lib.magitek_ai_scripts_of(rom, len(rom), 0, ctypes.byref(s)) == 1
    assert (s.main_off, s.main_len, s.counter_len) == (0xF8700, 5, 1)
    out = ctypes.create_string_buffer(8); n = lib.magitek_ai_attacks_of(rom, len(rom), 0, out, 8)
    assert out.raw[:n] == bytes([0xEE, 0xEF])                      # duplicados e FE/FD fora
    n = lib.magitek_ai_attacks_of(rom, len(rom), 1, out, 8); assert out.raw[:n] == bytes([0xD0, 0xB5])
def test_negative_cases(lib):
    rom = fake_rom({0: bytes([0xF0, 0xEE, 0xEE, 0xEF, 0xFF, 0xFF])}); s = Scripts()
    assert lib.magitek_ai_scripts_of(rom, len(rom), 384, ctypes.byref(s)) == 0          # id fora da faixa
    assert lib.magitek_ai_scripts_of(rom, 0xF8702, 0, ctypes.byref(s)) == 0               # ROM truncada
    unterminated = fake_rom({0: bytes([0xF0, 0xEE, 0xEE, 0xEF])})                          # sem FF: nao pode inventar fim
    assert lib.magitek_ai_scripts_of(unterminated[:0xF8704], 0xF8704, 0, ctypes.byref(s)) == 0
    nm = ctypes.create_string_buffer(16); assert lib.magitek_ai_attack_name(rom, len(rom), 0x10, nm, 16) == 0
def test_queue_names(lib):
    lib.magitek_ai_queue_name.restype = ctypes.c_char_p; lib.magitek_ai_queue_code.argtypes = [ctypes.c_uint8]
    assert lib.magitek_ai_queue_name(0x20) == b"change_formation" and lib.magitek_ai_queue_code(0xF2) == 0x20
    assert lib.magitek_ai_queue_name(0x99) == b"unknown" and lib.magitek_ai_queue_code(0xF0) == 0   # controle negativo
def test_attack_name_decoding(lib):
    rom = bytearray(0x300000); txt = bytes([0x81, 0x9A, 0xAD, 0xAD, 0xA5, 0x9E, 0xFF]) + bytes(3)   # "Battle" pelo alfabeto do FF6
    rom[0x26F7B9+10*(0xEE-0x51):0x26F7B9+10*(0xEE-0x51)+10] = txt
    nm = ctypes.create_string_buffer(16); assert lib.magitek_ai_attack_name(bytes(rom), len(rom), 0xEE, nm, 16) == 1
    assert nm.value == b"Battle"
@pytest.mark.skipif(not (os.environ.get("MAGITEK_TEST_ROM") and os.environ.get("MAGITEK_AI_TRACE")), reason="precisa de ROM e rastro privados")
def test_rom_scripts_match_cpu_reads(lib):
    rom = Path(os.environ["MAGITEK_TEST_ROM"]).read_bytes()
    assert lib.magitek_ai_tables_match(rom, len(rom)) == 1                       # tabelas do interpretador do jogo
    assert lib.magitek_ai_tables_match(rom[:0x021DB0], 0x021DB0) == 0           # controle negativo: ROM curta
    spans = {}
    for i in range(384):
        s = Scripts(); assert lib.magitek_ai_scripts_of(rom, len(rom), i, ctypes.byref(s)) == 1       # os 384 decodificam com 2 FF
        assert rom[s.main_off+s.main_len-1] == 0xFF and rom[s.counter_off+s.counter_len-1] == 0xFF
        spans[i] = (s.main_off, s.counter_off+s.counter_len)
    cur = set(); runs = []
    for line in open(os.environ["MAGITEK_AI_TRACE"]):
        m = re.match(r"(\d+) ENEMIES(.*)", line)
        if m: cur = {int(x.split("=")[1]) for x in m.group(2).split()}; continue
        m = re.match(r"(\d+) @([0-9a-f]{4}): (.*)", line.rstrip("\n"))
        if not m or int(m.group(2), 16) < 0x8700: continue
        bs = bytes(int(x, 16) for x in m.group(3).split()); a = 0xF0000 + int(m.group(2), 16)
        assert rom[a:a+len(bs)] == bs                                       # o que o CPU leu e' exatamente a ROM
        runs.append((a, len(bs), frozenset(cur)))
    assert len(runs) > 500                                                  # contagem > 0 de verdade
    inside = lambda i, a, n: spans[i][0] <= a and a + n <= spans[i][1]
    hit = sum(1 for a, n, en in runs if any(inside(i, a, n) for i in en))
    random.seed(1); neg = sum(1 for a, n, en in runs if any(inside(i, a, n) for i in random.sample([x for x in range(384) if x not in en], max(1, len(en)))))
    assert hit > 400 and neg == 0, (hit, neg, len(runs))
    assert list(rom[0x021DAF:0x021DAF+16]) == [4, 2, 4, 3, 4, 4, 4, 2, 3, 4, 4, 3, 4, 1, 1, 1]   # tabela de tamanhos do proprio jogo

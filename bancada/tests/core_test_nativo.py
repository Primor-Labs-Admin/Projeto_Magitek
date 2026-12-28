"""As mesmas provas de core_test.mjs no nucleo nativo (libbench.so), sem wasm nem navegador, mais a do FastROM ($420D).
Uso: python3 -I bancada/tests/core_test_nativo.py LIB ROM [ESTADO.state|ponto.zip com FastROM ligado]"""
import ctypes as C, hashlib, os, sys, zipfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../tools"))
from bancada_replay import Core
lib, rom = sys.argv[1], open(sys.argv[2], "rb").read()
sha = lambda b: hashlib.sha256(b).hexdigest()
fails = 0
def ok(c, m):
    global fails; print("OK   " if c else "FALHA", m); fails += not c
def run(k, n, m=0):
    for _ in range(n): k.frame(m)
A = Core(lib, rom); A.reset(); run(A, 600)
px = A.pixels(); ok(any(v not in (0, 255) for v in px), "imagem com conteudo no quadro 600")
ok(len(A.sram()) == 8192, "save do cartucho tem 8192 bytes")
st = A.state(); ok(len(st) > 200000, "estado instantaneo: %d bytes" % len(st))
run(A, 120, 1 << 8); w1 = sha(A.wram())
ok(A.load_state(st) == 1, "estado carregado de volta"); run(A, 120, 1 << 8); ok(sha(A.wram()) == w1, "120 quadros depois de recarregar: WRAM identica")
B = Core(lib, rom); B.reset(); ok(B.load_state(st) == 1, "estado carregado em nucleo novo"); run(B, 120, 1 << 8); ok(sha(B.wram()) == w1, "nucleo novo chega a mesma WRAM")
D = Core(lib, rom); D.reset(); fake = bytes((i * 7) & 255 for i in range(8192))
ok(D.load_sram(fake) == 1 and D.sram() == fake, "save de 8 KB: ida e volta"); ok(D.load_sram(bytes(100)) == 0, "save de tamanho errado recusado"); ok(D.load_state(bytes(500)) == 0, "estado invalido recusado")
if len(sys.argv) > 3:
    # FastROM: o mesmo estado tem de seguir igual num nucleo que ja tinha FastROM e num que acabou de ligar
    b = zipfile.ZipFile(sys.argv[3]).read("estado.state") if sys.argv[3].endswith(".zip") else open(sys.argv[3], "rb").read()
    E = Core(lib, rom); E.reset(); run(E, 3000); E.load_state(b); run(E, 600); e = E.state()
    F = Core(lib, rom); F.reset(); F.load_state(b); run(F, 600); f = F.state()
    ok(e == f, "FastROM: estado em nucleo novo = em nucleo que ja o tinha ligado (%d bytes diferentes)" % sum(x != y for x, y in zip(e, f)))
sys.exit(fails > 0)

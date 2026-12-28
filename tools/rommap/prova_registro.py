"""Prova que o registro nao muda a emulacao. Uso: prova_registro.py LIB_ORIGINAL LIB_REG ROM PONTO_A.zip PONTO_B.zip [MAX_QUADROS]
Roda as mesmas entradas (as do ponto B depois do ponto A) no nucleo original, no de registro desligado e no ligado;
compara o estado inteiro do console (CPU, WRAM, VRAM, som, save) a cada 1000 quadros e no fim."""
import ctypes as C, hashlib, json, sys, time, zipfile, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from bancada_replay import Core
orig, reg, rom, a, b = sys.argv[1:6]; rom = open(rom, "rb").read()
za, zb = zipfile.ZipFile(a), zipfile.ZipFile(b); la, lb = json.loads(za.read("log.json")), json.loads(zb.read("log.json"))
def masc(l): return [m for m, n in l for _ in range(n)]
ma, mb = masc(la), masc(lb); assert mb[:len(ma)] == ma, "A nao e prefixo de B"; m = mb[len(ma):][:int(sys.argv[6]) if len(sys.argv) > 6 else None]
st = za.read("estado.state"); res = {}
for nome, lib, on in (("original", orig, None), ("registro desligado", reg, 0), ("registro ligado", reg, 1)):
    k = Core(lib, rom); k.reset(); k.load_state(st)
    if on is not None: k.l.reg_ligado(on)
    h = []; t = time.time()
    for i, x in enumerate(m):
        k.frame(x)
        if i % 1000 == 999: h.append(hashlib.sha256(k.state()).hexdigest())
    h.append(hashlib.sha256(k.state()).hexdigest()); res[nome] = h
    print("%-20s %d quadros %.0f q/s fim %s" % (nome, len(m), len(m) / (time.time() - t), h[-1][:16]), flush=True)
ok = len({tuple(v) for v in res.values()}) == 1
print("IGUAIS nos %d pontos de comparacao" % len(h) if ok else "DIFERENTES"); sys.exit(not ok)

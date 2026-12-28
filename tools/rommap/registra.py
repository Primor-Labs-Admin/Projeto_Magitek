"""Passa gravacoes e pontos do jogador pelo nucleo com registro e soma o uso da ROM.
Uso: registra.py LIB_REG ROM PASTA_PONTOS PASTA_SAIDA [--parte I/N] [--lista]
Cada ponto traz o estado do console e a gravacao inteira. A arvore de pontos (B estende A) da trechos: o estado de A e as entradas
que levam a B. Os trechos cobrem cada quadro jogado uma vez. Se um trecho nao refizer o ponto B, o que rodou ainda e execucao real
da ROM num nucleo sem modificacao de memoria; o relatorio marca 'refaz: false'. Saida: PASTA/NOME.npz-like (.reg) e trechos.jsonl."""
import argparse, ctypes as C, json, os, sys, time, zipfile, zlib
AQ = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(AQ, "..")); sys.path.insert(0, AQ)
from bancada_replay import Core
TAM = [("uso", 0x300000 * 2), ("quem", 0x300000 * 4), ("par", (1 << 21) * 8), ("ram", 0x20000), ("aram", 0x10000)]
class Reg(Core):
    def __init__(s, lib, rom):
        super().__init__(lib, rom); s.l.reg_p.restype = C.c_void_p; s.l.bench_skip(1); s.l.bench_run_n.argtypes = [C.c_uint32, C.c_int]
    def liga(s, v): s.l.reg_ligado(v)
    def zera(s): s.l.reg_zera()
    def n(s, m, n): s.l.bench_run_n(m, n)
    def despeja(s, f):
        with zipfile.ZipFile(f + ".tmp", "w", zipfile.ZIP_DEFLATED, compresslevel=3) as z:
            for i, (nome, t) in enumerate(TAM): z.writestr(nome, C.string_at(s.l.reg_p(i), t))
        os.replace(f + ".tmp", f)
def estende(a, b):
    k = len(a); return len(b) >= k and b[:k - 1] == a[:-1] and b[k - 1][0] == a[-1][0] and b[k - 1][1] >= a[-1][1]
def trechos(pasta):
    P = []
    for f in sorted(os.listdir(pasta)):
        if not f.endswith(".zip"): continue
        l = json.loads(zipfile.ZipFile(os.path.join(pasta, f)).read("log.json")); P.append((sum(n for _, n in l), f, l))
    P.sort(key=lambda t: (t[0], t[1])); o = []
    for i, (n, f, l) in enumerate(P):
        pai = next((q for q in reversed(P[:i]) if q[0] < n and estende(q[2], l)), None)
        if any(q[0] == n and q[2] == l for q in P[:i]): continue
        r = l
        if pai:
            k = len(pai[2]); r = ([[l[k - 1][0], l[k - 1][1] - pai[2][-1][1]]] if l[k - 1][1] > pai[2][-1][1] else []) + l[k:]
        o.append((n - (pai[0] if pai else 0), pai[1] if pai else None, f, r))
    return o
if __name__ == "__main__":
    ap = argparse.ArgumentParser(); [ap.add_argument(x) for x in ("lib", "rom", "pontos", "saida")]; ap.add_argument("--parte", default="0/1"); ap.add_argument("--lista", action="store_true")
    a = ap.parse_args(); T = trechos(a.pontos)
    print(len(T), "trechos,", sum(t[0] for t in T), "quadros; maiores:", sorted(((t[0], t[1], t[2]) for t in T), reverse=True)[:6], flush=True)
    if a.lista: sys.exit()
    i, n = map(int, a.parte.split("/")); cargas = [0] * n; meus = []
    for t in sorted(T, key=lambda t: -t[0]):
        j = cargas.index(min(cargas)); cargas[j] += t[0]
        if j == i: meus.append(t)
    os.makedirs(a.saida, exist_ok=True); rom = open(a.rom, "rb").read(); k = Reg(a.lib, rom); t0 = time.time(); q = 0
    jl = os.path.join(a.saida, "trechos-%d.jsonl" % i)
    for tam, pai, f, r in sorted(meus, key=lambda t: (t[1] is not None, t[0])):   # o comeco do jogo primeiro
        zf = zipfile.ZipFile(os.path.join(a.pontos, f)); sai = os.path.join(a.saida, f[:-4] + ".reg")
        if os.path.exists(sai): continue
        k.liga(0); k.zera(); k.reset(); 
        if pai: assert k.load_state(zipfile.ZipFile(os.path.join(a.pontos, pai)).read("estado.state")) == 1
        else: assert k.load_sram(zf.read("inicio.srm")) == 1
        k.liga(1)
        for m, c in r: k.n(m, c)
        k.liga(0); s = k.state(); b = zf.read("estado.state"); d = sum(x != y for x, y in zip(s, b)); k.despeja(sai); q += tam
        open(jl, "a").write(json.dumps({"de": pai, "ate": f, "quadros": tam, "bytes_diferentes": d, "refaz": d < 64, "pares": C.c_uint32.in_dll(k.l, "reg_npar").value}) + "\n")
        print("%s q=%d dif=%d  %.0f q/s" % (f, q, d, q / (time.time() - t0)), flush=True)
    print("FIM", flush=True)

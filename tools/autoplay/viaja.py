"""Viajante: joga sozinho no jogo em C, a partir de pontos da historia, procurando travadas, quedas e telas presas.

Uso:  viaja.py LIB ROM SAIDA.jsonl [--quadros N] [--processos P] [--semente S] [--ajuda] [PONTO.state|SAVE.srm|novo ...]
      LIB: make -C jogo build/jogador.so

Anda por portas, gatilhos, pessoas e baus que ainda nao visitou, passa as conversas, luta e entra nos menus. Com --ajuda, a
equipe volta ao PV cheio e, depois de um tempo de luta, os inimigos ficam com 1 de PV, para a viagem ir longe: serve para
exercitar o programa, nao para provar que alguem joga assim. Cada ponto roda num processo proprio, com os botoes gravados."""
import argparse, ctypes as C, heapq, json, multiprocessing, os, random, signal, sys, time, zlib
from collections import Counter

BTN = ["B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R"]
M = {b: 1 << i for i, b in enumerate(BTN)}; M[""] = 0
LADOS = {"UP": (0, -1, 8, 4), "DOWN": (0, 1, 4, 8), "LEFT": (-1, 0, 2, 1), "RIGHT": (1, 0, 1, 2)}
CAMPO, LUTA, MENU, MUNDO = 0xC0, 0xC1, 0xC3, 0xEE
PARADO = 60 * 60 * 4            # quadros sem nada mudar para chamar de tela presa


class Fim(Exception): pass


class Viagem:
    def __init__(self, lib, rom, ponto, quadros, sorte, ajuda):
        L = self.l = C.CDLL(lib); self.R = rom; self.max = quadros; self.s = random.Random(sorte); self.ajuda = ajuda
        L.bench_alloc.restype = C.c_void_p; L.bench_alloc.argtypes = [C.c_uint32]; L.bench_run_n.argtypes = [C.c_uint32, C.c_int]
        for f in ("bench_load_rom", "bench_load_sram", "bench_state_load"): getattr(L, f).argtypes = [C.c_void_p, C.c_uint32]
        for f in ("bench_wram", "bench_pixels"): getattr(L, f).restype = C.c_void_p
        assert self.da(L.bench_load_rom, rom) == 1, "ROM recusada"
        self.abriu = True
        if ponto != "novo":
            d = open(ponto, "rb").read()
            self.abriu = self.da(L.bench_state_load if len(d) > 100000 else L.bench_load_sram, d) == 1
        self.m = (C.c_uint8 * 0x20000).from_address(L.bench_wram()); L.bench_skip(1)
        self.q = 0; self.visto = Counter(); self.barrado = Counter(); self.mapas = Counter(); self.lutas = Counter(); self.eventos = set()
        self.modulos = Counter(); self.sinal = None; self.desde = 0; self.botoes = []; self.inicio_luta = None; self.mortes = 0; self.presas = []
        self.nao_passa = set()

    def da(self, f, b): p = self.l.bench_alloc(len(b)); C.memmove(p, b, len(b)); return f(p, len(b))
    def b(self, a): return self.m[a]
    def w(self, a): return self.m[a] | self.m[a + 1] << 8
    def rom16(self, a): return self.R[a] | self.R[a + 1] << 8
    def modulo(self): return self.l.bench_module()
    def mapa(self): return self.w(0x1F64) & 0x1FF
    def evento(self): return self.b(0xE5) | self.w(0xE6) << 8
    def livre(self): return self.modulo() == CAMPO and self.evento() == 0xCA0000
    def lugar(self): return (self.b(0xE0), self.b(0xE2)) if self.modulo() == MUNDO else (self.b(0xAF), self.b(0xB0))

    def anda(self, b, n):
        """n quadros com os botoes b; anota o que foi visto"""
        v = M[b] if isinstance(b, str) else b
        while n > 0:
            k = min(n, 8); n -= k
            signal.alarm(30); self.l.bench_run_n(v, k); signal.alarm(0)      # um quadro que nao volta derruba o processo
            if self.botoes and self.botoes[-1][0] == v: self.botoes[-1][1] += k
            else: self.botoes.append([v, k])
            self.q += k
            mod = self.modulo(); self.modulos["%02X" % mod] += k
            if mod in (CAMPO, MUNDO): self.mapas[self.mapa()] += k
            if mod == CAMPO and self.evento() != 0xCA0000: self.eventos.add(self.evento())
            sinal = (mod, self.mapa(), self.lugar() if mod in (CAMPO, MUNDO) else None, self.evento() if mod == CAMPO else None,
                     self.inicio_luta if mod == LUTA else None, (self.w(0x34), self.w(0x38)) if self.voando(mod) else None)
            if sinal != self.sinal: self.sinal = sinal; self.desde = self.q
            elif self.q - self.desde > PARADO: self.presa()
            if mod == LUTA: self.luta_por_dentro()
            elif self.inicio_luta is not None: self.inicio_luta = None
            if self.q >= self.max: raise Fim

    def voando(self, mod): return mod == MUNDO and self.lugar() == (0, 0)   # na nave o lugar a pe fica em zero; o do voo esta em $34 e $38

    def presa(self):
        self.presas.append(dict(quadro=self.q, onde=repr(self.sinal))); raise Fim

    def luta_por_dentro(self):
        if self.inicio_luta is None:
            self.inicio_luta = self.q; self.contou = False
        t = self.q - self.inicio_luta
        if not self.contou and t > 240: self.contou = True; self.lutas[self.w(0x11E0)] += 1
        if not self.ajuda or t < 300: return
        for i in range(4):
            x = self.w(0x3C1C + 2 * i)
            if 0 < x < 10000 and self.w(0x3BF4 + 2 * i): self.m[0x3BF4 + 2 * i], self.m[0x3BF5 + 2 * i] = x & 255, x >> 8
        if t > 900:
            for i in range(6):
                if t > 5400: self.m[0x3EEC + 2 * i] &= 0xEF                  # Vanish: golpe comum nunca acerta
                if self.w(0x3BFC + 2 * i) > 1: self.m[0x3BFC + 2 * i], self.m[0x3BFD + 2 * i] = 1, 0

    # ---- tabelas da ROM
    def alvos(self, m):
        out = []
        for base, tam in ((0x1FBB00, 6), (0x2DF480, 7), (0x40000, 5), (0x41A10, 9)):
            for o in range(base + self.rom16(base + 2 * m), base + self.rom16(base + 2 * m + 2), tam):
                if tam == 9: out.append((self.R[o + 4] & 0x7F, self.R[o + 5] & 0x3F, 1)); continue
                x, y = self.R[o], self.R[o + 1]
                n = (self.R[o + 2] & 0x7F) + 1 if tam == 7 else 1
                for k in ({0, n // 2, n - 1} if tam == 7 else {0}): out.append((x, y + k, 0) if tam == 7 and self.R[o + 2] & 0x80 else (x + k, y, 0))
        a, z = self.rom16(0x2D82F4 + 2 * m), self.rom16(0x2D82F4 + 2 * m + 2)
        return out + [(self.R[o], self.R[o + 1], 1) for o in range(0x2D8634 + a, 0x2D8634 + z, 5)]

    # ---- caminhos
    def piso(self, x, y): t = self.m[0x10000 + (y << 8) + x]; return self.m[0x7600 + t], self.m[0x7700 + t]
    def vizinhos(self, c):
        x, y = c; a, la = self.piso(x, y)
        for bit, dy in ((0x40, -1), (0x80, 1)):                              # escadas em diagonal
            for d, dx in (("RIGHT", 1), ("LEFT", -1)):
                ny = y + dy * dx
                if not (0 <= x + dx < 256 and 0 <= ny < 256): continue
                p = self.piso(x + dx, ny)[0]
                if (a & bit and a & 7 != 7) or (p & bit and p & 7 != 7 and self.piso(x + dx, y)[0] & 7 == 7): yield d, (x + dx, ny)
        for d, (dx, dy, sai, entra) in LADOS.items():
            nx, ny = x + dx, y + dy
            if not (0 <= nx < 256 and 0 <= ny < 256): continue
            p, lp = self.piso(nx, ny)
            if p & 7 == 7 or not la & sai or not lp & entra: continue
            if a & 4 or p & 4 or not a & 3 or not p & 3 or a & p & 3: yield d, (nx, ny)

    def caminhos(self, s, mundo=False):
        """tudo o que se alcanca a partir de s: {lugar: (anterior, botao)}"""
        m = self.mapa(); veio = {s: None}; custo = {s: 0}; fila = [(0, s)]
        while fila:
            c0, c = heapq.heappop(fila)
            if c0 > custo[c] or c0 > 400: continue
            viz = self.vizinhos(c) if not mundo else ((d, ((c[0] + v[0]) & 255, (c[1] + v[1]) & 255)) for d, v in LADOS.items())
            for d, n in viz:
                if mundo and (self.m[0x10000 + (n[1] << 8) + n[0]]) in self.nao_passa: continue
                k = c0 + 1 + 40 * self.barrado[(m, c, d)]
                if k < custo.get(n, 1 << 30): custo[n] = k; veio[n] = (c, d); heapq.heappush(fila, (k, n))
        return veio, custo

    def passo(self, d):
        p, m, mod = self.lugar(), self.mapa(), self.modulo()
        for _ in range(5):
            self.anda(d, 8)
            if self.lugar() != p or self.mapa() != m or self.modulo() != mod: return True
            if mod == CAMPO and not self.livre(): return True
        self.barrado[(m, p, d)] += 1
        return False

    def vai(self, alvo, mundo):
        m, mod = self.mapa(), self.modulo(); x, y, tipo = alvo; self.visto[(m, x, y)] += 1; batidas = 0
        for _ in range(250):
            if self.mapa() != m or self.modulo() != mod or (mod == CAMPO and not self.livre()): return
            s = self.lugar()
            veio, _c = self.caminhos(s, mundo)
            fins = [(x, y)] if not tipo else [(x, y + 1), (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 2)]
            fins = [f for f in fins if f in veio]
            if not fins: self.visto[(m, x, y)] += 3; self.a_toa(3); return
            f = fins[0]
            if f == s: break
            rota = []; c = f
            while veio[c]: rota.append(veio[c][1]); c = veio[c][0]
            for d in rota[::-1][:12]:
                p = self.lugar()
                if not self.passo(d):
                    batidas += 1
                    if mundo:
                        dx, dy = LADOS[d][:2]; self.anda("", 60)
                        if self.modulo() == mod and self.lugar() == p: self.nao_passa.add(self.m[0x10000 + ((p[1] + dy & 255) << 8) + (p[0] + dx & 255)])
                    if batidas > 6: self.a_toa(3); return                    # alguem no caminho
                    break
                if self.mapa() != m or self.modulo() != mod or (mod == CAMPO and not self.livre()): return
        if tipo:
            s = self.lugar()
            d = "UP" if s[1] > y else "DOWN" if s[1] < y else "LEFT" if s[0] > x else "RIGHT"
            self.anda(d, 4); self.anda("", 4)
        self.anda("A", 4); self.anda("", 24)

    def a_toa(self, n):
        for _ in range(n): self.anda(self.s.choice(("UP", "DOWN", "LEFT", "RIGHT")), 16 * self.s.randint(1, 6)); self.anda("A", 4); self.anda("", 8)

    def joga(self):
        while True:
            mod = self.modulo()
            if mod == CAMPO and self.livre():
                if self.s.random() < 0.02: self.passeia_menu(); continue
                m = self.mapa(); al = self.alvos(m)
                veio, custo = self.caminhos(self.lugar())
                perto = [a for a in al if (a[0], a[1]) in veio or (a[2] and any((a[0] + dx, a[1] + dy) in veio for dx, dy in ((0, 1), (0, 2), (1, 0), (-1, 0), (0, -1))))]
                if perto:
                    menos = min(self.visto[(m, a[0], a[1])] for a in perto)
                    self.vai(self.s.choice([a for a in perto if self.visto[(m, a[0], a[1])] == menos]), False)
                    if self.s.random() < 0.1: self.a_toa(2)
                else: self.a_toa(4)
            elif mod == CAMPO:
                self.anda("A", 4); self.anda("", self.s.choice((4, 8, 20)))
                r = self.s.random()                                          # perguntas, e cenas em que se anda
                if r < 0.10: self.anda("DOWN", 6)
                elif r < 0.15: self.anda(self.s.choice(("UP", "LEFT", "RIGHT")), 32)
            elif mod == LUTA and self.inicio_luta is not None and self.q - self.inicio_luta > 5400 and self.s.random() < 0.05:
                for b in ("B", "B", "B"): self.anda(b, 4); self.anda("", 20)  # luta longa: larga a lista em que se perdeu e so ataca
                self.m[0x890F + (self.b(0x62CA) & 3)] = 0
                for _ in range(3): self.anda("A", 4); self.anda("", 30)
            elif mod == LUTA:
                self.anda("A", 4); self.anda("", 8)
                r = self.s.random(); t = self.q - (self.inicio_luta or self.q)
                if r < 0.06: self.anda(self.s.choice(("DOWN", "UP", "LEFT", "RIGHT")), 4)
                elif r < 0.10: self.anda("B", 4)
                elif r < 0.13: self.anda("X", 4)
                if t > 60 * 60 * 5 and r > 0.7: self.anda(M["L"] | M["R"], 120)
            elif mod == MENU: self.menu()
            elif self.voando(mod):                                           # voa para algum lado e tenta pousar
                self.anda(M["A"] | M[self.s.choice(("LEFT", "RIGHT", "UP"))], 16 * self.s.randint(1, 8)); self.anda("A", 60)
                self.anda("B", 8); self.anda("", 90)
            elif mod == MUNDO:
                m = self.mapa(); al = [a for a in self.alvos(m) if a[2] == 0] or [(128, 128, 0)]; s = self.lugar()
                al.sort(key=lambda a: (self.visto[(m, a[0], a[1])], abs(a[0] - s[0]) + abs(a[1] - s[1])))
                self.vai(self.s.choice(al[:3]), True)
                if self.s.random() < 0.3: self.a_toa(3)
            else: self.anda("A", 4); self.anda("", 12)

    def passeia_menu(self):
        self.anda("X", 4); self.anda("", 60)
        for _ in range(self.s.randint(4, 25)): self.anda(self.s.choice(("A", "A", "DOWN", "UP", "RIGHT", "LEFT", "B", "Y", "L", "R")), 4); self.anda("", 12)
    def menu(self):
        if self.b(0x26) in (0x2D, 0x2E):                                     # formar os grupos: pega e poe ate o START ser aceito
            if self.b(0x26) == 0x2D and self.s.random() < 0.15: self.anda("START", 4); self.anda("", 40); return
            for _ in range(4): self.anda("UP" if self.b(0x26) == 0x2D else "DOWN", 4); self.anda("", 10)   # de cima, para um grupo embaixo
            lado = self.s.choice(("RIGHT", "LEFT"))
            for _ in range(self.s.randint(0, 9)): self.anda(lado, 4); self.anda("", 10)
            self.anda("A", 4); self.anda("", 20)
            return
        r = self.s.random(); self.anda("B" if r < 0.5 else "START" if r < 0.65 else "A" if r < 0.9 else self.s.choice(("DOWN", "UP", "RIGHT", "LEFT")), 4); self.anda("", 14)


def um(a):
    lib, rom, ponto, quadros, sorte, ajuda, cano, foto = a
    v = Viagem(lib, open(rom, "rb").read(), ponto, quadros, sorte, ajuda); t = time.time()
    if not v.abriu: cano.send(dict(abriu=False)); return
    try: v.joga()
    except Fim: pass
    if v.presas and foto:
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")); import bancada_replay
        v.l.bench_skip(0); v.l.bench_run_n(0, 1); bancada_replay.write_png(foto, C.string_at(v.l.bench_pixels(), 256 * 224 * 4))
    cano.send(dict(abriu=True, quadros=v.q, segundos=round(time.time() - t), mapas={str(k): n for k, n in v.mapas.items()}, eventos=sorted(v.eventos), lutas={str(k): n for k, n in v.lutas.items()},
                   modulos=dict(v.modulos), presas=v.presas, wram="%08X" % zlib.crc32(bytes(v.m)), botoes=v.botoes if v.presas else None))


def main():
    p = argparse.ArgumentParser(); p.add_argument("lib"); p.add_argument("rom"); p.add_argument("saida"); p.add_argument("pontos", nargs="+")
    p.add_argument("--quadros", type=int, default=36000); p.add_argument("--processos", type=int, default=os.cpu_count()); p.add_argument("--semente", type=int, default=1)
    p.add_argument("--ajuda", action="store_true"); p.add_argument("--fotos", help="pasta para a imagem das telas presas (tem arte do jogo)")
    a = p.parse_args(); ctx = multiprocessing.get_context("spawn"); fila = list(a.pontos); vivos = []; quadros = 0; ruins = 0
    mapas, eventos, lutas = set(), set(), set()
    with open(a.saida, "a") as f:
        while fila or vivos:
            while fila and len(vivos) < a.processos:
                q = fila.pop(0); nome = os.path.basename(q).rsplit(".", 1)[0]; le, da = ctx.Pipe(False)
                x = ctx.Process(target=um, args=((a.lib, a.rom, q, a.quadros, "%d %s" % (a.semente, nome), a.ajuda, da, a.fotos and "%s/%s.png" % (a.fotos, nome)),))
                x.start(); da.close(); vivos.append((x, le, nome))
            for v in vivos[:]:
                x, le, nome = v
                if not le.poll(0.05): continue
                try: r = le.recv()
                except EOFError: r = None
                x.join(); vivos.remove(v)
                if r is None: r = dict(abriu=True, caiu=x.exitcode)          # -14: um quadro que nunca acabou; -11: queda
                r["ponto"] = nome; r["semente"] = a.semente; f.write(json.dumps(r) + "\n"); f.flush()
                quadros += r.get("quadros", 0); mapas |= set(r.get("mapas", ())); eventos |= set(r.get("eventos", ())); lutas |= set(r.get("lutas", ()))
                if "caiu" in r or r.get("presas"): ruins += 1; print(nome, "CAIU %s" % r["caiu"] if "caiu" in r else r["presas"], flush=True)
                elif not r["abriu"]: print(nome, "nao abre", flush=True)
    print("%.1f horas de jogo, %d mapas, %d passos de cena, %d lutas diferentes, %d pontos com queda ou tela presa" % (quadros / 216000, len(mapas), len(eventos), len(lutas), ruins))


if __name__ == "__main__": main()

"""Exercita partes do jogo por INJECAO DE ESTADO (escreve na WRAM de uma copia do nucleo). Nunca usa o jogo real nem pontos
gravaveis: parte de um ponto em disco, roda e joga fora. Tudo que sai daqui e marcado 'I' (injetado), separado do jogo real 'R'.
Uso: injeta.py LIB_REG ROM PONTO.zip PASTA_SAIDA SUITE [--parte I/N] [--max SEGUNDOS]
Metodo comum: um evento de poucos bytes na WRAM ($115C, livre) executado pelo proprio interpretador de eventos do jogo."""
import argparse, ctypes as C, json, os, random, subprocess, sys, tempfile, time, zipfile
AQ = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQ); sys.path.insert(0, os.path.join(AQ, ".."))
from registra import Reg, TAM
from bancada_replay import BTN
b = {n: 1 << i for i, n in enumerate(BTN)}
ap = argparse.ArgumentParser(); [ap.add_argument(x) for x in ("lib", "rom", "ponto", "saida", "suite")]; ap.add_argument("--parte", default="0/1"); ap.add_argument("--estatico", required=True); ap.add_argument("--max", type=float, default=1e9)
a = ap.parse_args(); ROM = open(a.rom, "rb").read(); pi, pn = map(int, a.parte.split("/")); rnd = random.Random(pi * 1000 + 7)
K = Reg(a.lib, ROM); K.reset(); BASE = zipfile.ZipFile(a.ponto).read("estado.state"); assert K.load_state(BASE) == 1
W = (C.c_uint8 * 0x20000).from_address(K.l.bench_wram()); os.makedirs(a.saida, exist_ok=True); LOG = open(os.path.join(a.saida, "%s-%d.jsonl" % (a.suite, pi)), "a"); T0 = time.time(); Q = [0]
def r16(x): return W[x] | W[x + 1] << 8
def w16(x, v): W[x] = v & 255; W[x + 1] = v >> 8 & 255
def roda(n, m=0): K.n(m, n); Q[0] += n
def livre(): return W[0xE5] == 0 and W[0xE6] == 0 and W[0xE7] == 0xCA and W[0x84] == 0 and W[0x59] == 0
def aperta(k, n=3, s=5): roda(n, b[k]); roda(s)
def martela(n, ks=("A",), at=None):
    """aperta os botoes em rodizio por n quadros, ou ate at()"""
    f = 0; i = 0
    while f < n:
        aperta(ks[i % len(ks)]); f += 8; i += 1
        if at and at(): return True
    return False
def aleat(n, pesos, at=None):
    ks = [k for k, p in pesos.items() for _ in range(p)]; f = 0
    while f < n:
        k = rnd.choice(ks); d = rnd.choice((2, 3, 4, 8)); roda(d, b[k]); roda(4); f += d + 4
        if at and at(): return True
    return False
def salto(end):
    """dispara o evento em 'end' (24 bits), como C0 CheckEventTriggers"""
    y = r16(0x803); w16(0xE5, end & 0xFFFF); W[0xE7] = end >> 16; w16(0x5F4, end & 0xFFFF); W[0x5F6] = end >> 16
    for x in (0x871, 0x873): w16(x + y, 0)
    W[0x87E + y] = 0; W[0x78E] = 1; w16(0x594, 0); W[0x596] = 0xCA; W[0x5C7] = 1; w16(0xE8, 3); W[0x87D + y] = W[0x87C + y]; W[0x87C + y] = 4
def evento(*bs):
    for i, v in enumerate(list(bs) + [0xFE]): W[0x115C + i] = v
    salto(0x00115C)
_so = os.path.join(tempfile.mkdtemp(), "soma.so"); subprocess.run(["cc", "-O3", "-shared", "-fPIC", "-o", _so, os.path.join(AQ, "soma.c")], check=True); CS = C.CDLL(_so)
EST = open(a.estatico, "rb").read(); COPIA = [C.create_string_buffer(t) for _, t in TAM]; RUIM = [0, 0]
def fecha():
    """termina um caso: se executou onde nao ha instrucao (travou por estado impossivel), desfaz tudo que ele registrou"""
    n = CS.sujo(C.c_void_p(K.l.reg_p(0)), EST, 0x300000); RUIM[0] += 1
    if n: RUIM[1] += 1; anota(descartado=n); [C.memmove(K.l.reg_p(i), c, len(c)) for i, c in enumerate(COPIA)]
    else: [C.memmove(c, K.l.reg_p(i), len(c)) for i, c in enumerate(COPIA)]
def volta(s=BASE): fecha(); K.load_state(s)
def guarda(): return K.state()
def mapa(m, x=20, y=20, fl=0): evento(0x6B, m & 255, (m >> 8) | 0x20, x, y, fl)
def anota(**d): LOG.write(json.dumps(d) + "\n"); LOG.flush()
def meus(l): return [x for i, x in enumerate(l) if i % pn == pi]
def tempo(): return time.time() - T0 > a.max
def ptr(o): return ROM[o] | ROM[o + 1] << 8
def tudo_libera():
    """todos os personagens, magias, itens, tecnicas; so para exercitar menus e comandos"""
    for i in range(256): W[0x1869 + i] = i if i != 255 else 255; W[0x1969 + i] = 99 if i != 255 else 0
    for i in range(54 * 12): W[0x1A6E + i] = 100
    for i in range(0x1CF6, 0x1D28): W[i] = 255
    for i in (0x1A69, 0x1A6A, 0x1A6B): W[i] = 255
    W[0x1A6C] = 7; w16(0x1860, 0xFFFF); W[0x1862] = 0x70
    for c in range(14):
        p = 0x1600 + 37 * c; w16(p + 9, 9999); w16(p + 11, 9999); w16(p + 13, 999); w16(p + 15, 999); w16(p + 0x14, 0)
def grupo(ids):
    """personagens no grupo ativo (so os dados; os objetos sao refeitos ao carregar um mapa)"""
    pt = W[0x1A6D] & 7 or 1
    for c in range(16):
        v = 0 if c not in ids else 0xC0 | (ids.index(c) << 3) | pt; W[0x1850 + c] = v; W[0x867 + 41 * c] = v
    for i in range(4): w16(0x7FB + 2 * i, 41 * ids[i] if i < len(ids) else 0x7D9)
    w16(0x803, 41 * ids[0])
S = {}
def suite(f): S[f.__name__] = f; return f

@suite
def mapas():
    """carrega cada um dos 415 mapas pelo comando 6B e anda um pouco"""
    for m in meus(range(415)):
        volta(); mapa(m, 20, 20, 0); roda(260); ok = (r16(0x1F64) & 511) == m
        for k in ("DOWN", "LEFT", "UP", "RIGHT"): roda(24, b[k]); roda(4)
        martela(80); anota(mapa=m, ok=ok, livre=livre())
        if tempo(): break

def entradas(m):
    """enderecos de evento do mapa m: entrada, gatilhos e NPCs"""
    e = []; o = 0x11FA00 + 3 * m; e.append(ROM[o] | ROM[o + 1] << 8 | ROM[o + 2] << 16)
    for q in range(ptr(0x40000 + 2 * m), ptr(0x40002 + 2 * m), 5): e.append(int.from_bytes(ROM[0x40002 + q:0x40005 + q], "little"))
    for q in range(ptr(0x41A10 + 2 * m), ptr(0x41A12 + 2 * m), 9): e.append(int.from_bytes(ROM[0x41A10 + q:0x41A13 + q], "little") & 0x3FFFF)
    return [0xCA0000 + x for x in dict.fromkeys(e) if x < 0x2E600]
def eventos(): 
    feito = set(); L = []
    for m in range(3, 415):
        for e in entradas(m):
            if e not in feito: feito.add(e); L.append((m, e))
    return L
def corre_evento(e, lim, sel=0):
    """roda o evento e com A; batalhas sao cortadas zerando os inimigos"""
    salto(e); roda(2); f = 0
    while f < lim:
        if sel: aperta("DOWN", 2, 2)
        aperta("A", 3, 3); f += 6 + 4 * bool(sel)
        if f % 60 < 10 and em_batalha(): roda(330); vence(); f += 200
        if livre(): return True
    return False
def em_batalha():
    pc = K.l.reg_pcx(); return pc >> 16 in (0xC1, 0xC2)
def vence():
    for i in range(6): 
        if r16(0x3C24 + 2 * i): w16(0x3BFC + 2 * i, 0); W[0x3EEC + 2 * i] |= 0x80
    martela(900, ("A",), lambda: not em_batalha())
@suite
def eventos_mapa():
    """dispara cada evento de NPC, gatilho e entrada de mapa, no proprio mapa, com as marcas do ponto e invertidas"""
    L = meus(eventos()); ult = None; n = 0
    for m, e in L:
        if ult != m:
            volta(); mapa(m); roda(200); martela(120, ("A",), livre); ult = m; st = guarda()
        for v in range(3):
            volta(st)
            if v:
                for i in range(0x1E80, 0x1EE0): W[i] = 0 if v == 1 else 255
                W[0x1EB6] = 1; W[0x1EB7] = 0 if v == 1 else W[0x1EB7] & 0x7F
            fim = corre_evento(e, 900, v == 2)
            anota(mapa=m, evento="%06X" % e, variante=v, fim=fim)
        n += 1
        if tempo(): anota(parou=n, de=len(L)); break
@suite
def eventos_sorte():
    """todos os eventos de novo, com as marcas de historia sorteadas; --parte I/N muda a semente, nao divide"""
    ult = None
    for m, e in eventos():
        if ult != m: volta(); mapa(m); roda(200); martela(120, ("A",), livre); ult = m; st = guarda()
        volta(st); d = rnd.choice((0.2, 0.5, 0.8))
        for i in range(0x1E80, 0x1EE0): W[i] = sum((rnd.random() < d) << k for k in range(8))
        W[0x1EB7] &= 0x7F; anota(mapa=m, evento="%06X" % e, fim=corre_evento(e, 1200, rnd.random() < 0.5))
        if tempo(): break
@suite
def dialogos():
    """mostra cada um dos dialogos pelo comando 4B"""
    N = 3084
    for d in meus(range(N)):
        volta(); evento(0x4B, d & 255, d >> 8); fim = martela(1500, ("A",), livre); anota(dialogo=d, fim=fim)
        if tempo(): break
@suite
def sons():
    """cada musica (F0) e cada efeito (F4)"""
    for s in meus(range(85)):
        volta(); evento(0xF0, s); roda(500); anota(musica=s, tocando=W[0x1301])
    for s in meus(range(256)):
        volta(); evento(0xF4, s); roda(40)
@suite
def cenas():
    """cenas de abertura, continente flutuante, ruina, trem, final"""
    L = [(0xA9,), (0xAA,), (0xA8,), (0xAD,), (0xAE,), (0xBF,), (0xBB,)]
    for c in meus(L):
        volta(); evento(*c); q = 0
        while q < 9000 and not livre(): roda(60); q += 60
        anota(cena="%02X" % c[0], arg=c[1:], fim=livre(), quadros=q)
@suite
def final():
    """a batalha final e o final inteiro"""
    for nome, e in meus([("batalha final", 0xCA057D), ("final", 0xCA1379)]):   # pelos eventos do proprio jogo
        volta(); tudo_libera(); W[0x1EDE] = W[0x1EDF] = 255; salto(e); q = p0 = 0; igual = 0
        while q < 200000 and igual < 40:
            if e == 0xCA057D and em_batalha(): roda(400); vence(); q += 1300
            else: martela(600); q += 600
            x = (r16(0xE5), W[0xE7], K.l.reg_pcx()); igual = igual + 1 if x == p0 else 0; p0 = x; anota(evento=nome, q=q, mapa=r16(0x1F64) & 511, ponteiro="%02X%04X" % (x[1], x[0]), pc="%06X" % x[2])
def batalha(f, fundo=0x3F, msk=0):
    """batalha com a formacao f: comando 4D e troca de $11E0 durante o efeito de entrada"""
    evento(0x4D, 0, fundo); roda(10); w16(0x11E0, f)   # o efeito de entrada dura 32 quadros

@suite
def formacoes():
    """as 576 formacoes, com varios fundos; luta de verdade por ~900 quadros e depois vitoria forcada"""
    for f in meus(range(576)):
        volta(); batalha(f, f % 56); roda(330); ids = [r16(0x2001 + 2 * i) for i in range(6)]
        aleat(900, {"A": 8, "DOWN": 2, "RIGHT": 1, "X": 1, "B": 1}); vence(); anota(formacao=f, monstros=ids, fim=livre())
        if tempo(): break
def tela_cmd(c, l):
    for i, v in enumerate(l): W[0x1616 + 37 * c + i] = v
@suite
def comandos():
    """cada comando de batalha nas maos de cada personagem, com todas as magias/itens/tecnicas"""
    for rod in range(400):
        volta(); tudo_libera(); g = rnd.sample(range(14), 4)
        evento(*[x for c in g for x in (0x40, c, c, 0x37, c, c)]); roda(20); grupo(g); mapa(3, 20, 20); roda(200); martela(100, ("B",), livre)
        op = [x for x in range(30) if x != 0x15]
        for i, c in enumerate(g):
            tela_cmd(c, [rnd.choice(op) for _ in range(4)] if rod % 2 else [(rod // 2 * 16 + i * 4 + j) % 30 for j in range(4)])
            for k in (0x1623, 0x1624): W[k + 37 * c] = rnd.choice(range(0xB0, 0xE7))
            W[0x161F + 37 * c] = rnd.randrange(0, 0x5A); W[0x161E + 37 * c] = rnd.randrange(27)
        f = rnd.randrange(400); batalha(f, rnd.randrange(56)); roda(330)
        for _ in range(8):
            for i in range(4): w16(0x3BF4 + 2 * i, max(1, r16(0x3C1C + 2 * i))); w16(0x3C08 + 2 * i, 999)
            for i in range(6):
                if 0 < r16(0x3BFC + 2 * i) < 65535: w16(0x3BFC + 2 * i, r16(0x3C24 + 2 * i))
            aleat(600, {"A": 9, "DOWN": 3, "RIGHT": 2, "UP": 1, "LEFT": 1, "Y": 1, "X": 1, "B": 1, "L": 1, "R": 1})
        vence(); anota(rodada=rod, grupo=g, cmds=[[W[0x1616 + 37 * c + j] for j in range(4)] for c in g], formacao=f)
        if tempo(): break
MENU = {"A": 8, "DOWN": 4, "UP": 2, "RIGHT": 3, "LEFT": 1, "B": 3, "L": 1, "R": 1, "X": 1, "Y": 1, "START": 1, "SELECT": 1}
@suite
def menus():
    """menu principal ao acaso, lojas, nome, grupo, coliseu"""
    for s in meus(range(128)):
        volta(); tudo_libera(); evento(0x9B, s); roda(90); aleat(400, MENU); anota(loja=s)
    for c in meus(range(14)):
        volta(); evento(0x98, c); roda(90); aleat(500, MENU)
    for n in meus(range(1, 4)):
        volta(); tudo_libera(); evento(0x99, n, 0, 0); roda(90); aleat(1500, MENU)
    for r in range(4000):
        volta(); tudo_libera(); W[0x1D4E] = W[0x1D4E] & 0xF0 | r % 8; g = rnd.sample(range(14), 4); evento(*[x for c in g for x in (0x40, c, c, 0x37, c, c)]); roda(20); grupo(g); mapa(3); roda(160); martela(60, ("B",), livre)
        aperta("X", 4, 60)
        for _ in range(rnd.randrange(8)): aperta("DOWN", 3, 6)
        aperta("A", 3, 30); aleat(1800, MENU); anota(menu=r)
        if tempo(): break
def rom_com(ps):
    r = bytearray(ROM)
    for o, v in ps: r[o:o + len(v)] = v
    K.liga(0); K._give(K.l.bench_load_rom, bytes(r)); global W; W = (C.c_uint8 * 0x20000).from_address(K.l.bench_wram()); K.reset(); K.liga(1)
@suite
def sprites():
    """cada grafico de personagem/objeto (comando 37) no lider, nas 64 poses; e os retratos (E7)"""
    for g in meus(range(165)):
        volta()
        evento(0x37, 0x31, g); roda(12)
        for k in range(64): evento(0x31, 0x82, k, 0xFF, 0xB4, 1); roda(12)
        anota(sprite=g, livre=livre())
    for c in meus(range(16)):
        volta(); evento(0xE7, c); roda(60); anota(retrato=c)
def com_roteiro(bs):
    """COPIA da ROM em que todos os monstros usam o mesmo roteiro de IA, gravado no lugar do roteiro 0"""
    p0 = ptr(0xF8400); rom_com([(0xF8400, bytes([p0 & 255, p0 >> 8]) * 384), (0xF8700 + p0, bytes(bs))]); volta()
def imortal():
    """todos com PV no maximo"""
    for i in range(10):
        if 0 < r16(0x3BF4 + 2 * i) < 65535:
            if i > 3: w16(0x3C1C + 2 * i, 60000)
            w16(0x3BF4 + 2 * i, r16(0x3C1C + 2 * i))
@suite
def ataques():
    """cada um dos 256 ataques usado por um monstro (roteiro 'ataque N')"""
    for n in meus(range(256)):
        com_roteiro([n, 0xFF, 0xFF]); batalha((37 * n) % 300, n % 56); roda(330)
        for _ in range(3): imortal(); roda(400)
        anota(ataque=n, luta=em_batalha())
        if tempo(): break
@suite
def falas():
    """falas (F3) e eventos (F7) de batalha pedidos por roteiro de IA"""
    for n in meus(range(0, 256, 2)):
        com_roteiro([0xF3, n, 0, 0xF3, n + 1, 0, 0xFE, 0xFF, 0xFF]); batalha(1); roda(330)
        for _ in range(12): imortal(); martela(80)
        anota(falas=[n, n + 1], luta=em_batalha())
    for n in meus(range(34)):
        com_roteiro([0xF7, n, 0xFE, 0xFF, 0xFF]); batalha(1); roda(330)
        for _ in range(24): imortal(); martela(80)
        anota(evento_batalha=n, luta=em_batalha())
@suite
def coliseu():
    for i in meus(range(256)):
        volta(); tudo_libera(); W[0x1869] = i; W[0x1969] = 9; evento(0x9A, 0xAF); roda(90); martela(600); aleat(300, {"A": 1}); lt = em_batalha(); vence(); anota(item=i, luta=lt)
        if tempo(): break
@suite
def mundo():
    """mapas-mundi com cada veiculo, andando/voando ao acaso"""
    for r in range(400):
        volta(); m = r % 3; v = (r // 3) % 3; mapa(m, rnd.randrange(20, 230), rnd.randrange(20, 230), v); roda(300)
        ok = K.l.reg_pcx() >> 16
        aleat(1800, {"A": 4, "UP": 3, "LEFT": 3, "RIGHT": 3, "DOWN": 2, "B": 1, "Y": 1, "L": 1, "R": 1, "X": 1, "START": 1, "SELECT": 1})
        if em_batalha(): vence()
        anota(mundo=m, veiculo=v, banco="%02X" % ok)
        if tempo(): break
K.liga(1); S[a.suite](); fecha(); K.liga(0); K.despeja(os.path.join(a.saida, "I_%s-%d.reg" % (a.suite, pi)))
print(a.suite, a.parte, Q[0], "quadros", round(time.time() - T0), "s; casos", RUIM[0], "descartados", RUIM[1], flush=True)

"""O som (banco C5), a ultima tela (banco E5) e as telas compactadas (7E:5000): casos sorteados e enderecos."""
import ctypes

SOM = [0xC50131, 0xC50146, 0xC50171, 0xC50180, 0xC5031C, 0xC50374, 0xC503EA, 0xC505A6, 0xC50608, 0xC5061F, 0xC50640, 0xC506A9]
FIM = [0xE5F98E, 0xE5FA16, 0xE5FA28, 0xE5FA57, 0xE5FA6B, 0xE5FAEB, 0xE5FB6B, 0xE5FBEB, 0xE5FC6B, 0xE5FC88, 0xE5FCA5, 0xE5FCC2, 0xE5FCDF]


def par(w, e, v): w[e], w[e + 1] = v & 255, v >> 8 & 255


def rd(m, e): return m[e] | m[e + 1] << 8


def instrumento(rom, i):
    """Tamanho do instrumento i (a partir de 1)."""
    p = 0x053C5F + 3 * (i - 1); return rd(rom, (rom[p] | rom[p + 1] << 8 | rom[p + 2] << 16) - 0xC00000)


def pedido(k):
    """Um pedido ao som com a memoria dele num estado possivel: instrumentos carregados, em ordem, as vezes quase cheia."""
    w, r, rom = k.w, k.r, k.rom; w[0x1300:0x1500] = bytes(0x200); total = rom[0x053C5E]
    w[0x1300] = r.choice((0x10, 0x10, 0x10, 0x11, 0x14, 0x15, 0x30 + r.randrange(16), 0x12, 0x18, 0x28, 0x81, 0x82, 0xF0, 0xF1, 0xF2, 0xFC, r.randrange(256)))
    w[0x1301] = r.choice((r.randrange(total), r.randrange(total), r.randrange(total), total, 0x54, r.randrange(256), rom[0x0506F9 + r.randrange(4)]))
    if w[0x1300] == 0xF0 and r.random() < .5: w[0x1301] = 0xF0
    w[0x1302:0x1304] = r.randbytes(2); w[0x1305] = r.choice((0xFF, 0x53, w[0x1301], r.randrange(total), r.randrange(total))); w[0x1304] = 0x10; w[0x1306:0x130C] = r.randbytes(6)
    w[0x131E] = r.randrange(0x80); w[0x13F0] = 5; w[0x13F2] = 0xF5 - 8 * r.randrange(16); w[0x13F3] = r.choice((0, 0, 1))
    lugar, n = rd(rom, 0x051EC7) + 0x4800, 0; par(w, 0x13A0, lugar)
    ids = list(range(1, 64)); r.shuffle(ids)
    if r.random() < .5: ids = [i for i in dict.fromkeys(rd(rom, 0x053F95 + 32 * r.randrange(total) + 2 * j) for _ in range(4) for j in range(16)) if i]
    if r.random() < .1: ids = sorted(range(1, 64), key=lambda i: instrumento(rom, i)); w[0x1300] = 0x10
    for i in ids[:r.choice((0, 5, 12, 32, 32))]:
        t = instrumento(rom, i)
        if lugar + t >= rd(w, 0x13F1): break
        par(w, 0x1320 + 2 * n, i); par(w, 0x1360 + 2 * n, t); lugar += t; n += 1; par(w, 0x13A0 + 2 * n, lugar)
        if n == 32: break


def estrelas(k):
    """O fim: a musica chama as letras, depois as palavras, e acaba."""
    r = k.r; a, b, c = (r.randrange(1, 30) for _ in range(3)); k.w[0x503] = r.choice((0, 0, r.randrange(256)))
    k.roteiro = (0x100,) * a + (0x101,) * (55 + b) + (0x102,) * (150 + c) + (2,) * 4


def tela(k):
    """Uma tela compactada, as vezes pulada com o botao A."""
    r = k.r; k.lib.mg_c1_extra_load((ctypes.c_uint8 * len(k.w)).from_buffer(k.w), k.rom); k.roteiro = [0] * r.choice((r.randrange(4, 60), r.randrange(300, 900)))
    if r.random() < .5: k.roteiro += [r.choice((0x80, 0xC0))] * 3
    k.roteiro += [0] * 4


def registra(K):
    K.rotina(0xC50000, "start", "wr", prep=lambda k: k.porta.__setitem__(0, 0), larg="80", db=0, vezes=4, passos=8000000, cobre={0xC50034: [(0xC50034, "80")]})
    K.rotina(0xC50004, "command", "wr", larg="80", db=0, prep=pedido, passos=8000000, cobre={e: [(e, "80")] for e in SOM})
    K.rotina(0xE5F400, "open", "wr", larg="80", db=0, prep=estrelas, vezes=6, passos=200000000, cobre={e: [(e, "80")] for e in FIM})
    for e, c2, func in ((0xF05000, 0xC26803, "title"), (0xF05003, 0xC26800, "credits"), (0xF05006, 0xC26806, "island"), (0xF05009, 0xC26809, "ruin")):
        K.rotina(e, func, "wr", larg="80", db=0, prep=tela, vezes=12, passos=300000000)
        K.rotina(c2, "screen_" + func, "wr", larg="80", db=0, vezes=1, passos=300000000)

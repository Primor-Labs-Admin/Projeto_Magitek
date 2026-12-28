"""Mapa-mundi (banco EE) para o conferidor: cargas, camera, chao, objetos, roteiro, cenas e lacos."""
import re
import rotinas_movimento
from pathlib import Path
from rotinas_campo import le, par
from rotinas_telas import com

CABECALHO = (Path(__file__).resolve().parents[2] / "native/include/magitek_ee.h").read_text()


def assinatura(func):
    """As letras dos argumentos que o cabecalho em C mostra."""
    m = re.search(rf"(\w+) mg_ee_{func}\(([^)]*)\);", CABECALHO)
    return m[1], "".join("w" if "*w" in a else "r" if "*rom" in a else "" for a in m[2].split(","))


def mundo(k):
    """Um instante possivel do mapa-mundi: lugar, direcao, altura e luz dentro do que o jogo usa."""
    r, w = k.r, k.w; w[0x1F64] = r.choice((0, 0, 1, 1, 2)); w[0x1F65] = r.randrange(256) & 0x7E; w[0x20] = r.randrange(1, 5) if w[0x1F64] != 2 else 4; w[0x21] = 0; w[0x25] = 0; w[0x24] = 0
    par(w, 0x33, r.randrange(256) << 8 | r.randrange(256)); par(w, 0x34, r.randrange(4096)); par(w, 0x37, r.randrange(65536)); par(w, 0x38, r.randrange(4096)); par(w, 0x7B, 0x80); par(w, 0x7D, r.choice((0xD0, 0x70, 0x100)))
    par(w, 0x73, r.choice((0, 90, 180, 270, r.randrange(360), r.randrange(360)))); par(w, 0x75, r.randrange(360)); w[0x72] = r.randrange(256); par(w, 0x26, r.choice((0, 0x400, r.randrange(0x800)))); par(w, 0x83, r.randrange(-40, 41)); par(w, 0x85, r.choice((0x92, r.randrange(0x40, 0xE0))))
    par(w, 0x87, min(0xE0, le(w, 0x85) + r.randrange(20))); par(w, 0x2F, r.randrange(0x4000)); par(w, 0x8B, r.randrange(0x2000, 0xB000)); par(w, 0x8D, r.randrange(0x1000, 0x9000)); par(w, 0x8F, r.choice((0xFEFF, 0xFFFF, 0xFF00))); par(w, 0x91, r.randrange(0x2000, 0xB000)); par(w, 0x93, 0x20)
    w[0x22], w[0x23] = r.randrange(16), r.randrange(16); w[0xCA], w[0xCB] = r.randrange(25), 0; w[0xF5] &= 1; w[0xF6] = r.randrange(4)
    par(w, 0x1505, 0xA6B7); w[0x1507] = 0xEE; par(w, 0x1501, 0xA509); w[0x1500] = w[0x1504] = 0x5C; w[0x1503] = 0xEE


def olhar(k):
    """Horizonte alem da ultima linha, e lente que cresce para baixo ou para cima."""
    mundo(k); r, w = k.r, k.w
    if r.random() < .2: par(w, 0x87, r.randrange(0xE1, 0x140))
    if r.random() < .2: par(w, 0x8D, r.randrange(0x4000, 0x9000)); par(w, 0x8F, r.randrange(0x1000, 0x4000))


def pronto(k):
    """Com os desenhos dos objetos na memoria e as dez casas ocupadas por desenhos que existem."""
    mundo(k); r, w, rom = k.r, k.w, k.rom; w[0x93D0:0x94A8] = rom[0x2E573E:0x2E5816]; w[0x95D0:0xA9A6] = rom[0x2E5816:0x2E6BEC]; cheias = 0
    for i in range(10):
        n = r.choice((0, 0, r.randrange(1, 108))) if cheias < 5 else 0; cheias += n > 0
        par(w, 0xB5D0 + 8 * i, n); par(w, 0xB5D2 + 8 * i, r.choice((r.randrange(256), r.randrange(-60, 330)))); par(w, 0xB5D4 + 8 * i, r.randrange(256))


POUCOS = (0, 0, 1, 2, 3, 4, 5, 9)
def tarefa(n, **fixos):
    """Uma tarefa em andamento, com contadores e lugares da tela por onde ela passa."""
    def f(k):
        pronto(k); r, w = k.r, k.w; w[0xCA:0xD2] = bytes(8); par(w, 0xCA, n); par(w, 0xCC, r.choice((0, 4)))
        w[0xF7] = r.randrange(128); w[0xF3] = r.choice((0x10, 0x20, 0x40)); w[0x1EB7] = r.randrange(256); w[0x1F62], w[0x1F63] = (le(w, 0x34) // 16 + r.randrange(-9, 10)) & 255, (le(w, 0x38) // 16 + r.randrange(-9, 5)) & 255
        w[0x11FC] = r.randrange(8); w[0x1F6D] = r.randrange(256); w[0xE7] = r.randrange(256); w[0xE8] = r.randrange(256)
        par(w, 0x29, r.choice((0, 0x100, 0xFF00, r.randrange(-0x200, 0x200)))); par(w, 0x2D, r.choice((0, 0x100, 0xFF00, r.randrange(-0x200, 0x200))))
        for e in range(0xB650, 0xB660, 2): par(w, e, r.choice(POUCOS) if r.random() < .5 else r.randrange(65536))
        for i in range(16):
            e = 0xB660 + 8 * i; w[e] = r.randrange(7); w[e + 1] = w[e + 2] = r.randrange(1, 5)
        par(w, 0xB65C, r.choice((0, 0x28))); w[0xB65B] = r.choice((1, 1, r.randrange(256))); w[0xB650] = r.randrange(4) if n in (3, 5) else w[0xB650]
        if n in (6, 7, 8, 9, 10, 18, 19):
            for e in range(0xB660, 0xB670, 2): par(w, e, r.choice(POUCOS))
            par(w, 0xB660, r.choice((0x78, 0x80, 0xFFFC, r.randrange(-8, 0xF8)))); par(w, 0xB662, r.randrange(0x640))
        for e, v in fixos.items(): v = v(r) if callable(v) else v; par(w, int(e[1:], 16), v)
    return f


def chegada(k):
    """O momento em que o campo passa a vez ao mapa-mundi, ou a volta de uma luta com a pagina guardada."""
    r, w = k.r, k.w; rotinas_movimento.veneno(k); andar(k); w[0x0A00:0x0B00] = w[0:0x100]; w[0x1A6D] = r.randrange(1, 4); par(w, 0x5A, r.randrange(16)); w[0x205] = r.choice((0, 0, 0, 2))
    w[0x11FB] = r.randrange(16); w[0x11FC] = r.randrange(8); w[0x11FA] = r.randrange(4); par(w, 0x11F6, r.choice((0, 1, 2, 4, 8, 0x40, 0x42, r.randrange(256)))); w[0x1F64] = r.randrange(2)
    if k.t["func"] in ("load", "load_again"): w[0x1F64] = r.randrange(3); w[0x1F65] &= 0xFE
    par(w, 0x11F2, r.choice((0, 0x8000 | r.randrange(360)))); w[0x11FD:0x1200] = r.choice((b"\0\0\0", b"\0\0\x0a", b"\0\0\xca", b"\x10\x20\x0a")); w[0x25] = 0; w[0xEC] = 0; par(w, 0xB666, 0); par(w, 0xB668, r.randrange(3))
    for i in range(16): w[0x1850 + i] = r.choice((0x40 | w[0x1A6D] | r.randrange(4) << 3, r.randrange(256)))


CASOS = {
    "takeoff": dict(xB664=lambda r: r.choice((1, 2, 5)), xB668=lambda r: r.choice((3, 0x0E, 0x0F, 0x10, 0x11, 0x13, 0x14)), xB662=lambda r: r.choice((0, 0xF, 0x10, 0x640, r.randrange(0x640))), xB660=lambda r: r.choice((0, 0x7700, r.randrange(0x7800)))),
    "jump": dict(xF7=lambda r: r.randrange(128),xB66C=lambda r: r.choice((0, 9, 0x10, 0x1F, 0x20, 0x28, 0x30, r.randrange(0x60))), xB660=lambda r: r.choice((0xEE, 0xED, r.randrange(0xF0))), xB668=lambda r: r.choice((0, 0xB7, 0xB8, r.randrange(0xC0))), xB662=lambda r: r.randrange(4)),
    "leaving": dict(xB65C=lambda r: r.choice((0, 0xB2, 0xB4, 2 * r.randrange(0x5B)))),
}


def passos_(k): mundo(k); w = k.w; w[0x1866:0x1869] = k.r.choice((9999999, 9999998, 0xFFFF, 0xFF, k.r.randrange(9999999))).to_bytes(3, "little")


def portas(tabela, tam):
    """Em cima de uma das portas (ou cenas) do mapa em que esta, ou em outro lugar."""
    def f(k):
        mundo(k); r, w, rom = k.r, k.w, k.rom; w[0xF4] = w[0x1F64]; ini, fim = le(rom, tabela + 2 * w[0xF4]), le(rom, tabela + 2 * w[0xF4] + 2)
        if ini < fim and r.random() < .8: p = tabela + r.randrange(ini, fim, tam); w[0xE0], w[0xE2] = rom[p], rom[p + 1]
    return f


def pouso(k): mundo(k); w = k.w; w[0xC2], w[0xC3] = k.r.randrange(256), k.r.choice((0, 0x20, 0x40, 0x80, k.r.randrange(256))); w[0xE7] = k.r.randrange(256)


ROTEIRO = 0x0D0000
def ordem(ordens, a_pe=False):
    """Um roteiro sorteado, posto num trecho da ROM que o mapa-mundi nao usa. Na nave as ordens abaixo de 80 encerram o quadro; a pe, os passos de 80 a AB."""
    def f(k):
        import ctypes as C
        controles(k); r, w = k.r, k.w; ini = r.randrange(0x40); passo = (lambda: r.randrange(0x80, 0xAC)) if a_pe else (lambda: r.choice((0, 1, 0x7F, r.randrange(0x80))))
        d = bytearray(passo() for _ in range(0x400)); op = r.choice(ordens); vai = bytes((r.randrange(0x80), 2, 3))
        if 0x80 + 0x2C * a_pe <= op < 0xC0:           # condicoes: numero do bit e o valor que ele precisa ter
            n = (op & 7) + 1; resto = b"".join((r.randrange(0x700) | r.choice((0, 0x8000))).to_bytes(2, "little") for _ in range(n)) + vai
        elif 0xC1 <= op < 0xC7 and not a_pe: resto = r.randrange(360).to_bytes(2, "little")
        elif op in (0xC8, 0xC9): resto = r.randrange(0x700).to_bytes(2, "little")
        elif op in (0xD2, 0xD3): resto = r.randrange(0x400).to_bytes(2, "little") + r.randbytes(3)
        elif op == 0xD4 and a_pe: resto = vai
        elif op == 0xD5 and a_pe: resto = bytes((r.choice((w[0xF6], r.randrange(4))),)) + vai[:2] + b"\xCD"
        elif op == 0xE0: resto = bytes((r.randrange(1, 9),))
        else: resto = b""
        d[ini:ini + 1 + len(resto)] = bytes((op,)) + resto; C.memmove(C.cast(C.c_char_p(k.rom), C.c_void_p).value + ROTEIRO, bytes(d), len(d))
        par(w, 0xEA, ROTEIRO & 0xFFFF); w[0xEC] = 0xC0 + (ROTEIRO >> 16); par(w, 0xED, ini); w[0xE7] = (w[0xE7] | 1) & 0xFB; w[0xEF] = r.choice((0, 0, 1, 2, r.randrange(256))); w[0xF1] = r.randrange(1, 16)
        if (0x80 <= op < 0xA0 if a_pe else op < 0x80) or op == 0xE0:
            if r.random() < .5: w[0xF0] = op; w[0xE7] |= 4
        if op in (0xFD, 0xFE) and a_pe and r.random() < .9:                 # a nave atras do grupo, ja no meio do caminho
            w[0xF0] = op; w[0xE7] |= 4; par(w, 0xF1, r.choice((0x6400, 0x6410, 0x641F, 0x6420, 0x8BE0, 0x8BDF, 0x8C00, r.randrange(0x6400, 0x8C00))))
            for i in range(4): w[0xB660 + 6 * i:0xB666 + 6 * i] = bytes((r.randrange(0x60, 0x90), r.randrange(0x40, 0xB0), r.randrange(4), r.randrange(256), r.randrange(0x10, 0x80), r.randrange(2)))
    return f


BOTAO = (0x80, 0x40, 0x20, 0x10, 0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100)
def controles(k):
    """O que esta apertado agora e o que acabou de ser apertado."""
    tarefa(k.r.randrange(1, 5))(k); r, w = k.r, k.w; agora = 0
    for _ in range(r.randrange(4)): agora |= r.choice(BOTAO)
    for lados in (0x300, 0xC00):                      # a cruz nao aperta dois lados opostos
        if agora & lados == lados: agora &= ~lados
    if r.random() < .15: agora = r.choice((0x220, 0x110)); par(w, 0x73, r.choice((0, 1, 358, 359, 180)))
    par(w, 0x04, agora); par(w, 0x06, r.randrange(65536)); par(w, 0x08, agora & r.choice((0xFFFF, 0, r.randrange(65536)))); par(w, 0x31, r.choice((0, agora))); w[0x60:0x62] = bytes((r.choice((0, 0x30, 0x80, 0x10)), r.choice((0, 1, 2, 4, 8, 0x80, 0x85))))
    par(w, 0x26, r.choice((0, 0x40, 0x3C0, 0x400, 0x7C0, 0x800, r.randrange(0x900)))); par(w, 0x29, r.choice((0, 0x10, 0xFFF0, 0x100, 0xFF00, 0x1F0, 0xFE10, r.randrange(-0x210, 0x210)))); w[0x2B] = 0xFF if w[0x2A] & 0x80 else 0; par(w, 0x2D, r.choice((0, 0x20, 0xFFE0, 0x100, 0xFF00, r.randrange(-0x210, 0x210)))); par(w, 0x2F, r.choice((0, 0x10, 0x2FF0, 0x3000, r.randrange(0x4000))))
    par(w, 0x19, 0); w[0x1E] = r.choice((0, 0, 1, 2, r.randrange(256))); w[0xE7] = r.randrange(256); w[0xE8] = r.choice((0, 8, r.randrange(256))); w[0xE9] = r.randrange(256); par(w, 0x11F6, r.randrange(256)); w[0xC2], w[0xC3] = r.randrange(256), r.randrange(256); par(w, 0xF4, r.choice((0, 1, 0x200, r.randrange(1024))))
    if r.random() < .3: w[0xE0], w[0xE2] = w[0x1F62], w[0x1F63]; w[0xE8] &= 0xFE; w[0xE9] |= 4; w[0x1EB7] |= 2; w[0x08] |= 0x80; w[0x04] |= 0x80
    w[0xDF] = w[0xE1] = 0; w[0xF3] = r.choice((0x10, 0x20)); w[0x1EB9] = r.randrange(256); w[0x1DD2] = r.randrange(256); w[0x1F6D] = r.randrange(256)


def tumulo(k):
    """Voando no ceu do mundo em ruinas, em cima (ou perto) de um dos dois lugares guardados em $0B00."""
    controles(k); r, w = k.r, k.w; a, b = le(w, 0x34) >> 6 & 0xFF, le(w, 0x38) >> 6 & 0xFF; w[0x1F64] = 1; w[0x1DD2] &= 0xFE; w[0x04] |= 0x80; w[0x0B00:0x0B08] = bytes(8)
    for i in range(2): par(w, 0xB00 + 4 * i, r.choice((a, a, r.randrange(64)))); par(w, 0xB02 + 4 * i, r.choice((b, b, r.randrange(64))))


def andar(k):
    r, w = k.r, k.w; rotinas_movimento.veneno(k); w[0x1A6D] = r.randrange(1, 4); controles(k); ordem((0x10, 0x23, 0x7F, 0xC1, 0xE0, 0xD9), False)(k) if k.t["func"] == "ride_frame" else ordem((0x80, 0x91, 0xA3, 0xE0, 0xD9, 0xFF), True)(k)
    if r.random() < .15: w[r.choice((0xDF, 0xE1))] = r.choice((0x10, 0x80, 0xF0))
    w[0xE7] = w[0xE7] & ~1 | r.choice((0, 0, 1)); w[0x1EB9] |= r.choice((0, 0x20))


def dois(k): w = k.w; w[0x1E80:0x1F60] = k.r.choice((bytes(224), b"\xFF" * 224, k.r.randbytes(224))); w[0x1F64] = k.r.randrange(2); return w
def circulo(k): mundo(k); r, w = k.r, k.w; par(w, 0x58, r.randrange(256)); par(w, 0x5A, r.randrange(1, 0xE0)); par(w, 0x5C, r.choice((0, 2, 0x380, 0x382))); par(w, 0x5E, r.choice((0, 1, 0xFF, r.randrange(256))))
def raio(k):
    mundo(k); r, w = k.r, k.w; par(w, 0x60, r.randrange(2)); w[0x5B] = r.choice((0xDF, r.randrange(1, 0xE0))); w[0x59] = r.randrange(w[0x5B]); w[0x58], w[0x5A] = r.randrange(256), r.randrange(256)


def video(k):
    mundo(k); r, w = k.r, k.w; w[0xF7] = r.randrange(128); w[0x11FB] = r.randrange(16); w[0xE8] = r.choice((0, 0, 0x20, 0x80, 0xA0)); w[0xFE] = r.randrange(2); w[0x24] = r.randrange(2); w[0x021B:0x021F] = bytes((r.randrange(100), r.randrange(60), r.randrange(60), r.randrange(60)))
    par(w, 0x44, r.choice((0x8000, r.randrange(0x4000)))); par(w, 0x46, r.choice((0x8000, r.randrange(0x4000)))); w[0xE9] = r.randrange(256); w[0x60:0x68] = r.randbytes(8)


def compactado(k): mundo(k); w = k.w; p = 0x2EB200 + 3 * k.r.choice((3, 4, 5, 6, 7, 10, 11, 13, 14, 22, 25, 26)); w[0xD2:0xD5] = k.rom[p:p + 3]; par(w, 0xD5, 0x2000); w[0xD7] = 0x7E


def corais(k):
    import ctypes as C
    k.lib.mg_ee_unpack_to((C.c_uint8 * len(k.w)).from_buffer(k.w), k.rom, 0xB215, 0xA000); return k.w


def canal(k):
    """No canal submarino: trecho, posicao dentro dele, balanco e as ordens que o trecho pode trazer."""
    chegada(k); r, w, m = k.r, k.w, 0x10000; par(w, 0x34, 5 * r.randrange(48)); par(w, 0x36, r.choice((0, 0x20, r.randrange(64)))); par(w, 0x64, le(w, 0x34)); par(w, 0x58, r.choice((0, 0x20)))
    par(w, 0x3B, r.choice((0, 0x59, 0x5A, 0xB4, 0x10E, 0x167, r.randrange(360)))); par(w, 0x73, r.choice((0, 1, r.randrange(256))) | r.randrange(256) << 8); w[0x2C] = r.choice((0, 0xFF)); par(w, 0x29, r.randrange(-900, 900)); w[0x2B] = 255 * (w[0x2A] >> 7)
    w[0xF0] = r.choice((0, 0, r.randrange(1, 0x80), r.randrange(0x80, 0xC0), 0xE0, 0xE1, 0xE2, 0xFF, 0xD0, 0xE8, 0xF0, 0xF1, 0xF2, 0xF3)); w[0x1F6D] = r.randrange(256); w[0x11F6] = r.choice((0, 0x80)); w[0x1DD1] = r.randrange(256); par(w, 0x19, r.choice((0, 0, 1))); w[0x23] = r.choice((0, 3, 15))
    for i in range(0x20): w[m + 0xBF8 + i] = r.randrange(256)
    for i in range(0x40): w[m + 0xB38 + i] = r.randrange(256); w[m + 0xB78 + i] = r.randrange(256); w[m + 0xBB8 + i] = r.randrange(256); w[m + 0xC18 + i] = r.randrange(6)
    w[m + 0x800:m + 0xAB8] = k.rom[0x18DD00:0x18DFB8]
    for i in range(0x1E0, 0x600, 4): par(w, m + i, r.choice((0, 0x2020 + r.randrange(0x38) + 256 * r.randrange(0x38)))); par(w, m + i + 2, r.randrange(28) * 0x18)
    if k.t["func"] == "trench_frame":
        com_ordem = [i for i in range(2, 51) if k.rom[0x2E2EF6 + 5 * i]]; par(w, 0x34, 5 * (r.choice(com_ordem) - r.randrange(3) if r.random() < .8 else r.randrange(48))); par(w, 0x36, r.choice((0, 0x20))); w[0x11F6] = 0; w[0xE7] = r.randrange(2); aberto(k, "trench", r.choice((0, 0, 31, 32, r.randrange(64)))); w[0x11F6] = r.choice((0, 0x80)); par(w, 0x19, r.choice((0, 0, 1))); w[0x22], w[0x23] = r.choice(((15, 0), (15, 7), (15, 15), (0, 7))); w[0x1DD1] = r.randrange(256)
    if k.t["func"] in ("trench_frame", "trench_start", "load_trench"): par(w, 0x1501, 0xA94D); par(w, 0x1505, 0xAA35)
    if k.t["func"] == "load_trench": w[0x11F6] |= r.choice((0, 2)); w[0x0A00:0x0B00] = w[0:0x100]
    w[0x24] = 0; w[0xFA] = r.randrange(2); w[0xFE] = 0


def aberto(k, qual, passos=0):
    """O mapa-mundi como o proprio C o deixa ao chegar (a carga e conferida a parte)."""
    import ctypes as C
    k.w[0x11F6] &= 0xEE; k.lib.mg_hw_set_hook(None, None); m = (C.c_uint8 * len(k.w)).from_buffer(k.w); getattr(k.lib, "mg_ee_load_" + qual)(m, k.rom)
    for _ in range(passos): k.lib.mg_ee_trench_step(m, k.rom)
    del m; k.lib.mg_hw_set_hook(*k.gancho)


def voo(k): chegada(k); k.w[0x1F65] = 0; aberto(k, "ship"); k.w[0x23] = 0; par(k.w, 0x73, k.r.randrange(360)); k.w[0xE9] = k.r.choice((0, 8))
def voo_claro(k): voo(k); k.w[0x22], k.w[0x23] = k.r.choice(((0, 3), (0, 0), (15, 15), (7, 12), (15, 0), (15, 4)))
def cena_do_roteiro(ordem_):
    def f(k): voo(k); a = bytes(k.w[0x20:0x100]); ordem((ordem_,))(k); b = bytes(k.w[0xEA:0xEF]); k.w[0x20:0x100] = a; k.w[0xEA:0xEF] = b; k.w[0xE7] = 1; k.w[0x1F65] = 0; k.w[0x25] = 0
    return f
def raios(k): voo(k); w, rom = k.w, k.rom; w[0xB660:0xB6CC] = rom[0x2E100E:0x2E107A]; par(w, 0xB650, k.r.randrange(2)); [par(w, 0xB66A + 12 * i, k.r.choice((0, 0, 5))) or par(w, 0xB664 + 12 * i, k.r.randrange(0x100, 0x8000)) for i in range(9)]
def saida(k):
    chegada(k); r, w = k.r, k.w; w[0x19] = r.choice((0xFF, 0xFF, 4)); w[0x20] = 1; par(w, 0xF4, r.choice((0, 1, 2, 3, r.randrange(0x400))) | r.randrange(64) << 10); w[0x11F6] &= 0xEF


def manete(k):
    """Botoes possiveis: a cruz nao aperta dois lados opostos ao mesmo tempo."""
    r = k.r; k.pad = [r.choice((0, 0x100, 0x200, 0x400, 0x800, 0x500, 0x600, 0x900, 0xA00)) | r.choice((0, 0, 0x80, 0x8000, 0x4000, 0x30, 0x10, 0x20, r.randrange(65536) & 0xF0F0)), 0]
def quadro(k):
    """Um quadro inteiro da nave, do chocobo ou do fundo do mar, a partir de uma chegada de verdade."""
    manete(k); r = k.r; chegada(k); w = k.w; qual = r.choice(("ship", "ship", "chocobo", "undersea")); w[0x1F64] = 2 if qual == "undersea" else r.randrange(2); w[0x1F65] = 0; aberto(k, qual); a = bytes(w[0xCA:0xD2]), w[0x20], bytes(w[0x44:0x48]), bytes(w[0x83:0x95]); controles(k); ordem((0x10, 0x23, 0x7F, 0xE0, 0xD9, 0xD2, 0xCA))(k)
    w[0xCA:0xD2], w[0x20], w[0x44:0x48], w[0x83:0x95] = a; v = r.randrange(-31, 32); par(w, 0x83, v); par(w, 0x85, 0x92); par(w, 0x87, 0x92 + r.randrange(16))
    w[0xE7] = w[0xE7] & 0xFE | r.choice((0, 0, 0, 1)); w[0x19] = r.choice((0, 0, 0, 0, 1, 4, 5, 0xFF)); w[0x11F6] = w[0x11F6] & 0xED | 2 * (r.random() < .1); w[0x1DD1] = r.randrange(256); w[0x1F64] = 2 if qual == "undersea" else w[0x1F64] & 1; w[0x1F65] = 0; w[0x25] = 0; w[0x23] = r.choice((0, 1, 3)) if w[0x19] else 5; w[0x22] = 15
def quadro_a_pe(k):
    manete(k); r = k.r; chegada(k); w = k.w; w[0x1F64] = r.randrange(2); w[0x1F65] = 0; aberto(k, "walking"); g = bytes(w[0x44:0x48]); lugar = bytes(w[0x34:0x3C]), bytes(w[0xDF:0xE3]); controles(k); w[0x44:0x48] = g; w[0x34:0x3C], w[0xDF:0xE3] = lugar; ordem((0x80, 0x91, 0xA3, 0xE0, 0xD9, 0xFF), True)(k); w[0xCA:0xD2] = b"\3\0\4\0\0\0\0\0"; w[0x20] = r.choice((3, 3, 4))
    w[0xE7] = w[0xE7] & 0xFE | r.choice((0, 0, 0, 1)); w[0x19] = r.choice((0, 0, 0, 0, 1, 0xFF)); w[0xE8] = r.choice((0, 8, 0x10, 0x40, 1, 9)); w[0x11F6] &= 0xED; w[0x1DD1] = r.randrange(256); w[0x1F64] &= 1; w[0x1F65] = 0; w[0x25] = 0; w[0x1EB9] |= r.choice((0, 0x20)); w[0x23] = r.choice((0, 1, 3)) if w[0x19] or w[0xE8] else 5; w[0x22] = 15


FIM = {0x0122: 0, 0x0395: 0, 0x04FD: 0, 0xFFFF: 1, 0x83F6: 2, 0x8422: 3, 0x8C48: 4}


def registra(K):
    def E(end, func, prep=mundo, larg="80", **o):
        tipo, args = assinatura(func)
        if tipo == "unsigned" and "ret" not in o: o.update(ret=K.C.c_uint, saida=lambda q: FIM.get(q.pc, 99))
        K.rotina(0xEE0000 + end, func, args, larg=larg, prep=prep, db=0, **o)
    E(0x0569, "lines_flying", vezes=20); E(0x065F, "lines_walking", vezes=20); E(0x1930, "lines_glow", vezes=20); E(0x073D, "tilts_build", vezes=20); E(0x077A, "sky_colors", vezes=5); E(0x079E, "sky_clear", vezes=5); E(0x1864, "mosaic_step")
    E(0x174E, "move"); E(0x3363, "ground_edges"); E(0x358B, "ground_edges_small"); E(0x34D5, "ground_all", vezes=50); E(0x36FA, "ground_all_small", vezes=50); E(0x37B6, "horizon_lines"); E(0x3888, "haze"); E(0x39FF, "sky_edge"); E(0x3A80, "view_turned", olhar, vezes=300); E(0x3E51, "view_straight", olhar, vezes=300)
    E(0x3F4F, "ground_art", vezes=20); E(0x3FC4, "haze_start", vezes=20); E(0x4015, "pieces_hide", vezes=20); E(0x4032, "sizes_flying", vezes=20); E(0x4074, "sizes_trench", vezes=20); E(0x40BE, "sizes_walking", vezes=20); E(0x40F0, "pieces_hide_rest", vezes=20); E(0x4118, "things_clear", vezes=20)
    E(0x412D, "minimap_show"); E(0x418F, "minimap_hide"); E(0x41B5, "minimap_dot"); E(0x426C, "minimap_dot_hide"); E(0x427C, "things_draw", pronto); E(0x4302, "things_draw_clipped", pronto); E(0x5711, "shapes_load", vezes=50)
    for n, (end, func) in enumerate(((0x440F, "airship"), (0x4606, "chocobo"), (0x468E, "walker"), (0x4A04, "arrow"), (0x4B57, "swimmer"), (0x4BBA, "landing"), (0x4C5B, "descend"), (0x4CC2, "ascend"), (0x4D34, "takeoff"), (0x4DE8, "jump"), (0x4F16, "nobody"),
                                     (0x4A8D, "falcon_start"), (0x4AD4, "falcon"), (0x4F26, "smoking_start"), (0x4F69, "smoking"), (0x51C1, "storm_start"), (0x5211, "storm"), (0x5354, "esper_start"), (0x5394, "esper"), (0x50D6, "leaving"), (0x53DC, "fumes_start"),
                                     (0x540D, "fumes"), (0x552F, "falling_start"), (0x5584, "falling")), 1): E(end, "task_" + func, tarefa(n, **CASOS.get(func, {})), larg="00")
    E(0x43BD, "tasks", lambda k: tarefa(k.r.randrange(1, 25))(k)); E(0x47E3, "person_pose", tarefa(3), larg="88"); E(0x47F3, "person_draw", tarefa(3), larg="88")
    fixo = com(mundo, x=lambda k: k.r.choice((0, 1, 2, 0xFFFF, 0xFFFE)), y=lambda k: k.r.choice((0, 1, 2, 0xFFFF, 0xFFFE)))
    um = dict(ret=K.C.c_uint, saida=K.A16)
    K.rotina(0xEE21D7, "ground_near", "wrou", larg="00", prep=fixo, db=0, **um); E(0x1CB5, "ground_ahead", larg="00", **um); E(0x1CEF, "step_back", larg="00"); E(0x1B9A, "slide", larg="00"); E(0x1C56, "settle_height"); E(0x1C80, "settle_heading"); E(0x20B3, "count_step", passos_)
    E(0x20DF, "doors", portas(0x1FBB00, 6)); E(0x216C, "triggers", portas(0x040000, 5)); E(0x936E, "land", pouso)
    E(0x7084, "ship_script", ordem((0x10, 0x23, 0x7F, 0x80, 0x83, 0xB7, 0xB8, 0xBB, 0xBF, *range(0xC0, 0xE1), 0xFF))); E(0x78FB, "walk_script", ordem((0, 5, 0x7F, *range(0x80, 0x100), 0xD4, 0xD5, *range(0x80, 0xA0)), True))
    E(0x7084, "ship_script", ordem((0xE0, 0xD3, 0xDE))); E(0x78FB, "walk_script", ordem((0xE0, 0xD3, 0xD5, 0xC4, 0xFD, 0xFE, 0xFE), True))
    E(0x6BEC, "ride_controls", controles); E(0x6BEC, "ride_controls", tumulo, vezes=60); E(0x75D3, "ride_script_controls", controles); E(0x1EAD, "walk_controls", controles)
    E(0x1998, "ride_frame", andar); E(0x1D0E, "walk_frame", andar)
    carga = dict(vezes=12, passos=80000000)
    E(0x8FAF, "console_setup", vezes=20); E(0x90B2, "page_save", vezes=20); E(0x90FC, "page_restore", vezes=20); E(0x908C, "field_keep", vezes=20); E(0x909F, "field_restore", vezes=20); E(0x9AF1, "sea_colors", vezes=50); E(0x942F, "map_changes", com(mundo, w=dois), vezes=100)
    E(0xAD42, "colors_fetch", vezes=20); E(0xAD80, "send_sky", vezes=5); E(0xADA8, "send_sky_map", vezes=5); E(0xADD0, "send_pieces", vezes=5); E(0xADF8, "send_plain", vezes=5); E(0xAE29, "send_trench_lines", vezes=20); E(0xAE75, "water_start", vezes=20); E(0xAAAD, "water")
    E(0xAC18, "circle_widths"); E(0xACA1, "circle", circulo); E(0x165F, "ray", raio); E(0x15C7, "shades_split", vezes=50); E(0x1608, "shades_scale", com(mundo, w=lambda k: (k.lib.mg_ee_shades_split((K.C.c_uint8 * len(k.w)).from_buffer(k.w)), k.w)[1]), vezes=50)
    E(0xA509, "video_flying", video); E(0xA728, "video_walking", video); E(0xAB4D, "video_opening", video); E(0xA94D, "video_trench", video); E(0xA6B7, "line_flying", vezes=5); E(0xA707, "line_ending", vezes=5); E(0xAA35, "line_trench", video)
    E(0x8422, "load_ship", chegada, **{**carga, "vezes": 40}); E(0x86CC, "load_chocobo", chegada, sorte="b", **carga); E(0x89E0, "load_walking", chegada, **carga); E(0x8D48, "load_undersea", chegada, **carga); E(0x83F6, "load_again", chegada, **{**carga, "vezes": 40}); E(0x8399, "load", chegada, **{**carga, "vezes": 40})
    cena = dict(vezes=3, passos=400000000)
    E(0xA476, "unpack", compactado, vezes=30, passos=20000000)
    E(0x0000, "load", chegada, **carga); E(0x0012, "load_trench", canal, **carga); E(0x0015, "opening", chegada, **cena)
    E(0x8C48, "load_trench", canal, **carga); E(0x9A05, "trench_art", com(mundo, w=corais), vezes=3); E(0x25F5, "trench_stretch", canal); E(0x2326, "trench_step", canal, vezes=2000); E(0x9F14, "trench_draw", canal, vezes=100, passos=20000000); E(0x04B1, "trench_start", canal, vezes=20)
    E(0x0018, "ship_start", chegada, **carga); E(0x0251, "walk_start", chegada, vezes=100, passos=80000000); E(0x2208, "zoom_out", chegada, vezes=20, passos=80000000)
    for end, func in ((0x94D4, "board"), (0x9543, "swing_up"), (0x9653, "swing_down"), (0x9776, "set_down"), (0x97FE, "dismount")): E(end, func, voo_claro if func == "swing_up" else voo, vezes=6, passos=400000000)
    for end, func in ((0x91D2, "leave_ship"), (0x9284, "leave_walk"), (0x931A, "leave_trench"), (0x9335, "leave_beaten")): E(end, func, saida, vezes=200, passos=400000000)
    E(0x07C3, "scene_ending", voo, vezes=1, passos=2000000000); E(0x0B30, "scene_spin", voo, **cena); E(0x0C71, "scene_smoking", voo, **cena); E(0x0DBC, "scene_glide", voo, **cena); E(0x0EAB, "light_open", voo_claro, **{**cena, "vezes": 12}); E(0x7574, "light_open", voo_claro, **{**cena, "vezes": 4}); E(0x10A4, "light_frame", raios, vezes=100, passos=80000000)
    E(0x1186, "scene_split", voo, **cena); E(0x1378, "scene_chase", voo, **cena); E(0x8ED4, "opening", chegada, **cena)
    for n in (0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE): E(0x7084, "ship_script", cena_do_roteiro(n), vezes=1, passos=2000000000)
    E(0x0122, "ship_frame", quadro, vezes=400, passos=80000000); E(0x0395, "foot_frame", quadro_a_pe, vezes=400, passos=80000000); E(0x04FD, "trench_frame", canal, vezes=200, passos=80000000)
    for end, func in ((0x1978, "view_straight"), (0x1980, "view_turned"), (0x1988, "circle_widths"), (0x1990, "field_keep"), (0x1994, "field_restore"), (0x0003, "view_straight"), (0x0006, "view_turned"), (0x0009, "field_keep"), (0x000C, "field_restore"), (0x000F, "circle_widths")): E(end, func, vezes=20)

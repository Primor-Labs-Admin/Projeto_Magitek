"""Mapa do campo (banco C0) para o conferidor: carga do cenario, desenho das camadas e camera."""
from rotinas_campo import OBJ, campo, le, par
from rotinas_telas import com

ALTO = 0x10000                                       # banco 7F


def mapa(k):
    """Tres camadas com casas sorteadas, a camera em qualquer lugar."""
    campo(k); r, w = k.r, k.w
    for i in range(3): w[0x86 + 2 * i], w[0x87 + 2 * i] = r.choice((15, 31, 63, 127)), r.choice((15, 31, 63)); par(w, 0x58B + 2 * i, 0x4800 + 0x800 * i + r.choice((0, 0x400)))
    for i in range(6): par(w, 0x73 + 2 * i, r.choice((0, 0x100, 0xFF00, r.randrange(65536)))); par(w, 0x547 + 2 * i, r.choice((0, 0x10, 0xFFF0)))
    for e in range(0x585, 0x58B): w[e] = r.choice((0, 1, 1, 2))
    for e in range(0x55A, 0x55D): w[e] = r.choice((0, 1, 2, 3, 4, 5))
    w[0x5A] = r.randrange(8); w[0x522] = r.randrange(256); w[0x565] = r.randrange(8)


def do_jogo(k):
    """O cabecalho de um dos mapas do jogo."""
    mapa(k); r, w = k.r, k.w; m = r.randrange(3, 415); par(w, 0x82, m); a = 0x2D8F00 + 33 * m; w[0x520:0x541] = k.rom[a:a + 33]
    if r.random() < .3: w[0x52D:0x531] = bytes(4)          # camadas vazias


def conjunto(k): mapa(k); k.a = k.v = k.r.randrange(82); k.y = k.x = k.r.choice((0, 0x1000, 0x1800, 0x2000))


def linhas(k):
    mapa(k); r, w = k.r, k.w; w[0x1ED8] = r.randrange(256); w[0x46] = r.randrange(256); w[0x521] = r.randrange(256); w[0x565] = r.randrange(8)
    for i in range(27): par(w, 0x7D63 + 3 * i, r.choice((0x8CA3, r.randrange(65536))))


def tela_pronta(k):
    """Um quadro qualquer: pedidos de linha e coluna, texto, animacoes e clarao, tudo com valores possiveis."""
    from rotinas_desenho import povo
    from rotinas_janelas import fundo_andando
    fundo_andando(k); r, w = k.r, k.w; guarda = bytes(w[0x10B7:0x1127]); povo(k); w[0x10B7:0x1127] = guarda
    for i in range(24): par(w, 0x10F7 + 2 * i, r.choice((0x7B0, OBJ * r.randrange(48))))
    for i in range(3): par(w, 0x58B + 2 * i, 0x4800 + 0x800 * i)
    for e in range(0x585, 0x58B): w[e] = r.choice((0, 1, 2, 2))
    for e in range(0x55A, 0x55D): w[e] = r.choice((0, 0, 1, 2, 3))
    w[0x4A] = r.choice((0x10, 0x90)); w[0x4C] = r.randrange(256); w[0xCC] = r.randrange(10); w[0x582] = r.randrange(3); w[0x521] = r.randrange(256); w[0x526] = r.randrange(256); w[0x11F0] = r.choice((0, 15)); par(w, 0x796, r.randrange(0x1000)); w[0x77B] = w[0x781] = 0
    w[0x1D4E] = r.randrange(256) & 0xBF; w[0x218:0x230] = bytes(24); w[0x45] = r.randrange(256); w[0x55] = 0


def lugar(k):
    """Entrar em um mapa do jogo, vindo de outro ou voltando do menu."""
    do_jogo(k); r, w = k.r, k.w; par(w, 0x1F64, le(w, 0x82)); w[0x58] = r.choice((0, 0, 1)); w[0x11FA] = r.choice((0, 0x20, 0x40, 0x80)); w[0xE5:0xE8] = b"\0\0\xca"; par(w, 0xE8, 0); par(w, 0x1127, 0); w[0x78F] = r.randrange(33); w[0x1F66], w[0x1F67] = r.randrange(8, 24), r.randrange(8, 24)
    w[0x520:0x541] = k.rom[0x2D8F00 + 33 * le(w, 0x82):][:33]; w[0x1D4E] = r.randrange(8)


def quadro_inteiro(k):
    """O laco do campo do comeco ao fim de um quadro, com o mapa, a gente e os efeitos em qualquer estado possivel."""
    from rotinas_janelas import anima
    from rotinas_movimento import quadro
    r = k.r; anima(k); cores = bytes(k.w[0x10E7:0x10F7]), k.w[0x53A]; tela_pronta(k); g = {a: bytes(k.w[a:b]) for a, b in ((0x10B7, 0x10E7), (0x10F7, 0x1127), (0x7800, 0x7B00), (0x520, 0x541))}
    quadro(k); w = k.w
    for a, v in g.items(): w[a:a + len(v)] = v
    w[0x10E7:0x10F7], w[0x53A] = cores; w[0x46], w[0x55] = r.randrange(256), 0; w[0x4A] = r.choice((0, 0, 0x10, 0x90)); w[0x567] = 0; w[0x11F1] = 0; w[0x56] = 1 if r.random() < .05 else 0; w[0x78A] = 0x80; w[0x57] = r.choice((0, 0, 1)); w[0x525] = r.choice((0, 0x80)); w[0xCC] = 0; w[0x582] = 0
    for i in range(3): par(w, 0x58B + 2 * i, 0x4800 + 0x800 * i); w[0x88 + 2 * i], w[0x89 + 2 * i] = r.choice((15, 31, 63, 127)), r.choice((15, 31, 63))
    for e in range(0x585, 0x58B): w[e] = r.choice((0, 0, 1, 2))
    for i in range(6): par(w, 0x547 + 2 * i, r.choice((0, 0, 0x10, 0xFFF0)))
    for i in range(4): w[0x1189 + 6 * i:0x118E + 6 * i] = r.choice((b"\0" * 5, r.randbytes(5)))
    w[0x74A] = r.choice((0, r.randrange(256))); w[0x77B] = r.choice((0, 0, 0x80 | r.randrange(32))); w[0x77C] = 2 * r.randrange(64); w[0x781] = r.choice((0, 0, 1)); par(w, 0x77F, 41 * r.randrange(48)); w[0x11F0] = 0; w[0x1D4E] = r.randrange(8); w[0x218:0x230] = bytes(24); w[0x1DDD:0x1E1D] = b"\1" * 64
    w[0x799 + 98:0x79B + 98] = b"\0\0"; w[0x1188] = r.randrange(256)


def niveis(k):
    """Os saves guardam niveis de 1 a 99, nunca acima do nivel de quem perdeu a luta."""
    for i in range(16):
        n = k.w[0x1608 + 37 * i] = k.r.randrange(1, 100)
        for o in (0, 0xA00, 0x1400): k.sram[o + 8 + 37 * i] = k.r.randrange(1, n + 1)
    for o in (0, 0xA00, 0x1400): par(k.sram, o + 0x9FE, sum(k.sram[o:o + 0x9FE]))


def perdeu(k):
    from rotinas_menu import salvo
    campo(k); g = bytes(k.w); salvo(k); s = bytes(k.sram); k.w[:] = g; k.sram[:] = s; r, w = k.r, k.w; w[0x21F] = r.randrange(4)
    for i in range(16): w[0x1600 + 37 * i] = r.choice((i, i, 0xFF))
    niveis(k)


def perdeu_ou_menu(menu):
    """O quadro inteiro, com a luta perdida ou com o botao do menu apertado."""
    def f(k):
        from rotinas_menu import salvo
        from rotinas_telas import visita
        if menu: visita((0,), 6)(k); roteiro = k.roteiro
        else:
            salvo(k)
            for o in (0, 0xA00, 0x1400): par(k.sram, o + 0x9A6, OBJ * k.r.randrange(16)); par(k.sram, o + 0x9FE, sum(k.sram[o:o + 0x9FE]))   # quem vai na frente
        s = bytes(k.sram); g = bytes(k.w[0x1600:0x2000]); quadro_inteiro(k); w = k.w; w[0x1600:0x1E00] = g[:0x800]; k.sram[:] = s
        w[0x21F] = k.r.randrange(4); w[0x78A] = 0x80
        if menu:
            for i in range(16): w[0x867 + OBJ * i] = w[0x1850 + i]                 # o menu precisa de alguem no grupo
            par(w, 0xDA, OBJ * k.r.randrange(16)); w[0x59] = k.r.choice((0, 1, 1, 1)); w[0x4A] = 0; k.roteiro = (roteiro if k.r.random() < .3 else [0x80, 0] * 40) + [0x8000, 0, 0x8000, 0, 0x1000, 0] * 20; w[0x1869:0x1969] = bytes((k.r.choice((0xF7, 0xFD)),)) * 256; w[0x1EB7] = k.r.choice((0, 0x80)); w[0x521] = k.r.randrange(256)
        else: w[0x11F1] = 1; niveis(k)
    return f


def registra(K):
    def R(e, f, args="w", prep=mapa, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=com(prep, a=0), db=0, **o)
    def L(f, *es, **o):                              # a mesma funcao em C serve as camadas
        for i, e in enumerate(es): K.rotina(0xC00000 | e, f, "wk", larg="80", db=0, k=i, prep=com(mapa, a=0), **o)
    L("map_row", 0x2154, 0x22CF, 0x244E); L("map_row_down", 0x215D, 0x22D8, 0x2457); L("map_column", 0x2210, 0x238B, 0x2559); L("map_row_send", 0x2A47, 0x2ACA, 0x2B4D, vezes=100); L("map_column_send", 0x2A78, 0x2AFB, 0x2B7E, vezes=100)
    L("map_redraw", 0x1F08, 0x1FC2, 0x2081); L("map_flip", 0x3F5E, 0x3F7E, 0x3F9E, vezes=100)
    for b in (0, 1):
        for i, e in enumerate(((0x1CF3, 0x1D5F, 0x1DCB), (0x1D24, 0x1D90, 0x1DFC))[b]): K.rotina(0xC00000 | e, "map_half_send", "wxk", larg="80", db=0, k=b, prep=com(mapa, a=0, x=i), vezes=100)
    R(0x3FBA, "map_flip_all", vezes=100); R(0x1E37, "map_redraw_send"); R(0x2102, "map_edges"); R(0x185C, "map_draw", vezes=300); R(0x2BD0, "map_move")
    R(0x1CAD, "map_header", "wr", do_jogo, vezes=400); grande = dict(vezes=60, passos=20000000)
    for e, f in ((0x1CCE, "map_floor"), (0x265C, "map_colors"), (0x268D, "map_tiles"), (0x275F, "map_tiles_top"), (0x27DA, "map_cells"), (0x2DE6, "window_tiles")): R(e, f, "wr", do_jogo, **grande)
    R(0x2883, "map_grids", "wr", com(do_jogo, w=lambda k: ([k.w.__setitem__(e, k.r.choice((k.w[e], 0x0F, 0x1F, 0x3F, 0x7F))) for e in (0x86, 0x88, 0x8A)], k.w)[1]), **grande)
    K.rotina(0xC026D8, "map_tiles_send", "wruv", larg="80", db=0, prep=conjunto, vezes=300)
    for e, f, args in ((0x35FE, "window_load", "wr"), (0x3821, "lists_setup", "wr"), (0x396B, "lists_screens", "wr"), (0x39A8, "lists_special", "w"), (0x3A05, "lists_layers", "w"), (0x3A28, "lists_layers_fill", "w"), (0x3B9B, "lists_light", "w"),
                       (0x3BFF, "lists_light_fill", "w"), (0x3C33, "lists_color", "w"), (0x3C50, "lists_color_fill", "wr"), (0x3D9F, "lists_mixing", "w"), (0x3DBC, "lists_mixing_fill", "w"), (0x3EE7, "lists_mosaic", "w"), (0x4007, "lists_noise", "wr"),
                       (0x4032, "lists_scroll", "wr")): R(e, f, args, linhas, vezes=60)
    R(0x42B6, "scroll_lists", "wr", linhas)
    R(0x0262, "late_line", prep=tela_pronta); R(0x0182, "vblank", "wr", tela_pronta)
    R(0xC0EF, "battle_flash", "wr", com(tela_pronta, w=lambda k: (k.w.__setitem__(0x78A, k.r.choice((0, 0x40, 0x80, 0xC0))), k.w)[1]), vezes=40)
    R(0xC13E, "battle", "wr", com(tela_pronta, w=lambda k: (k.w.__setitem__(0x78A, 0x80), k.w)[1])); R(0x0397, "world", prep=com(tela_pronta, w=lambda k: (k.w.__setitem__(slice(0xE5, 0xE8), k.r.choice((b"\0\0\xca", b"\1\0\xca", b"\0\0\xcb"))), k.w.__setitem__(slice(0x11FD, 0x1200), b"\0\0\xca"), k.w)[2]))
    R(0x0019, "power_on", "wr", vezes=20); R(0xFF00, "power_on", "wr", vezes=20); R(0x007F, "map_again", vezes=20)
    ponte = com(tela_pronta, w=lambda k: (k.w.__setitem__(slice(0x1500, 0x1508), b"\x5c\x82\x01\xc0\x5c\x62\x02\xc0"), k.w)[1])
    R(0xFF10, "vblank", "wr", ponte, vezes=60); R(0xFF14, "late_line", prep=ponte, vezes=60)
    R(0xBEBC, "map_load", "wr", lugar, vezes=60, passos=60000000)
    R(0x00AA, "field_frame", "wr", lambda k: (quadro_inteiro if k.r.random() < .96 else perdeu_ou_menu(False))(k), passos=60000000); R(0xC4B3, "game_over", "wr", perdeu)
    R(0xC62B, "menu_visit", "wr", perdeu_ou_menu(True), vezes=100, passos=60000000)

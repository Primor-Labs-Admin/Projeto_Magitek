"""Batalha na tela (banco C1) para o conferidor: contas, copias para o video, listas por linha e preparo da luta."""
from rotinas_campo import le, par
from rotinas_telas import com


def luta(k):
    """$00 vale zero, os pedidos de cada quadro ora existem, ora nao, e os numeros sao os possiveis."""
    r, w = k.r, k.w; w[0] = w[1] = 0
    for e in (0x7B95, 0x7B96, 0x7B97, 0x8000, 0x7BBB, 0x7B15, 0x7B21, 0x60A7, 0x60A8, 0x6316, 0x64BB, 0x62BD, 0x62AB, 0x628A, 0xE9ED, 0xEC0F, 0xE9EC, 0x6281, 0x93, 0x94, 0x95, 0x96, 0x97, 0x62A9, 0x62C1, 0x6283, 0x6197, 0x6198, 0x628D, 0xE9EF):
        w[e] = r.choice((0, 0, 1, 1, 2))
    w[0x09] = r.choice((0x10, 0x10, r.randrange(256))); w[0x64B8] = r.choice((0, 1, 2, 3)); w[0x64B9] = r.randrange(9); w[0x62AA] = r.randrange(9)
    for i in range(3): w[0x800C + i] = r.choice((0, 0x80)) | r.choice((3, 4, 5, 6, 8, r.randrange(12)))
    w[0x7BAD] = r.choice((0xFF, 0, 1, 2, 3)); w[0x62C8] = r.randrange(4); w[0x62C9] = r.randrange(4); w[0x201F] = r.randrange(4); w[0xECB8] = r.choice((0x0F, 0x2C, 0x2E, 0x37, r.randrange(56)))
    for i in range(4): w[0x4001 + i] = r.choice((0xFF, i, r.randrange(5)))
    for i in range(4): w[0x64D6 + i] = r.choice((0xFF, r.randrange(4)))
    w[0x62CA] = r.randrange(4); w[0x62CB] = 0
    for i in range(6): par(w, 0x80C3 + 2 * i, 8 * r.randrange(16)); par(w, 0x80CF + 2 * i, 8 * r.randrange(16)); w[0x812F + 2 * i], w[0x8130 + 2 * i] = r.randrange(17), r.randrange(17)
    for i in range(24): w[0x7A86 + i] = r.choice((0xFF, r.randrange(6)))
    par(w, 0x11E0, r.choice((0x23F, r.randrange(576))))
    if r.random() < .5: w[0x201D] = r.randrange(16); w[0x61AC] = w[0x2F47] = 0xFF
    if r.random() < .2: par(w, 0x7AD0, le(w, 0x7AD4))


def algarismos(k):
    luta(k); r, w = k.r, k.w; w[0x68] = r.choice((0, 0x54, 0xB4)); w[0x12] = r.randrange(0x98); par(w, 0x14, r.randrange(1, 65536)); w[0x16] = r.randrange(3)
    if r.random() < .5: w[0x16], w[0x12] = 0, r.randrange(4); par(w, 0x14, r.choice((100, 1000, 10000)))
    for i in range(3): w[0x69 + i] = r.choice((w[0x68], r.randrange(256)))


def onda(k):
    luta(k); r, w = k.r, k.w; par(w, 0x1C, 4 * r.randrange(1, 64)); k.x = r.choice((0xE7BF, 0xE9BF, r.randrange(0x4000, 0xFE00))); w[0x22] = r.randrange(2); w[0x24] = r.randrange(256)


def numeros(k):
    luta(k); r = k.r; k.x, k.y = r.randrange(65536), r.randrange(65536); k.v = r.choice((0, 1, 0x80, r.randrange(256)))


def poucas(k): numeros(k); k.y = k.r.randrange(1, 300)


def formacao(k):
    """Seis inimigos do jogo, ou menos, em um dos tipos de formacao."""
    luta(k); r, w = k.r, k.w; w[0x2000] = r.randrange(13); w[0x201E] = w[0x61AB] = w[0xE9E6] = w[0x6191] = 0xFF; w[0x24] = r.randrange(64); w[0x8258] = k.v = r.randrange(6)
    for i in range(6):
        par(w, 0x2001 + 2 * i, 0xFFFF if r.random() < .2 else 0x106 if r.random() < .05 else r.randrange(416)); par(w, 0x8117 + 2 * i, r.choice((0xFFFF, r.randrange(4), r.randrange(800)))); par(w, 0x8123 + 2 * i, 0xFFFF); w[0x62C2 + i] = r.choice((0, 0, 0, 1))
        w[0x812F + 2 * i], w[0x8130 + 2 * i] = r.randrange(1, 17), r.randrange(1, 17); w[0x80DB + 2 * i] = 2 * r.randrange(3)


def desenho(k):
    """Um inimigo ja escolhido, com a forma preparada pelo proprio C (conferido a parte)."""
    formacao(k); r, w = k.r, k.w; n = r.randrange(416); par(w, 0x10, n)
    import ctypes as C
    m = (C.c_uint8 * len(w)).from_buffer(w); k.lib.mg_c1_foe_prepare_alone.argtypes = k.lib.mg_c1_foe_shape.argtypes = [C.c_void_p, C.c_char_p]
    k.lib.mg_c1_foe_prepare_alone(m, k.rom); k.lib.mg_c1_foe_shape(m, k.rom)
    del m; k.x = k.y = 0x20 * r.randrange(256)


def recorte(k):
    formacao(k); r, w = k.r, k.w; w[0x10], w[0x12], w[0x14], w[0x16] = r.randrange(1, 17), r.randrange(1, 17), r.randrange(32), r.randrange(0x13); k.x = 2 * r.randrange(6)


def bonecos(k):
    """Listas de pecas curtas em todos os enderecos possiveis e objetos ligados ou nao."""
    luta(k); r, w = k.r, k.w; w[0x71] = r.randrange(64); w[0x60AA] = r.randrange(2); w[0x7B0D] = r.choice((0x80, 1, 2, 3, 4)); w[0x62D1] = r.randrange(2); w[0x7B] = r.randrange(10)
    for t in (0xC3E4, 0xC424):
        for i in range(32):
            a = le(k.rom, 0x20000 + t + 2 * i)
            if 0x2000 <= a < 0xFF00: w[a + 4 * r.randrange(1, 9)] = 0xFF
    k.x = 0x10 * r.randrange(84)
    for x in range(0, 0x600, 16): w[0x64DE + x] = r.choice((0, 1, 1)); w[0x64E7 + x] = r.choice((0, 0, 1)); w[0x64E3 + x] = r.randrange(32); w[0x6F86 + x] = r.choice((0, 0, r.randrange(256))); par(w, 0x64DF + x, r.choice((r.randrange(256), 0x100, 0xFFF0))); par(w, 0x64E1 + x, r.choice((r.randrange(224), 0xFFF0, 0x100)))
    for i in range(512): w[0xA17F + i], w[0xA77F + i] = i >> 4, 1 << 2 * (i >> 2 & 3)
    for i in range(10): w[0x6142 + i] = r.randrange(10)


def saltos(k):
    bonecos(k); r, w = k.r, k.w; quem = [0, 1, 2, 3, 4, 5, 0x80, 0x81, 0x82, 0x83]; k.v = w[0x3A] = r.choice(quem); w[0x7B3E] = r.choice((0, 1, 1)); k.x = r.randrange(4)
    if r.random() < .8: w[0x201D] = w[0x61AC] = w[0x201E] = w[0x61AB] = 0xFF
    for i in range(4): w[0x631A + i] = r.choice((0, 0x80, 1, 0x81)); w[0x631E + i] = r.randrange(10); w[0x6322 + i] = r.choice((0x40, r.randrange(64)))
    for i in range(10): w[0x7B3F + i] = r.choice((0, 0x80, 1, 0x81)); w[0x7B49 + i] = r.choice((0x40, r.randrange(64)))


def rastro(k): bonecos(k); w = k.w; w[0x71] = k.r.randrange(2, 100); w[0x62D3] = k.r.randrange(4); w[0x62D4] = k.r.choice((0, 1, 1)); w[0x62D5] = k.r.choice((0, 1, 3)); k.v = k.r.choice((w[0x62D3], k.r.randrange(256)))


def aliados(k):
    """Quatro aliados com estados, poses e lugares sorteados."""
    bonecos(k); r, w = k.r, k.w; w[0x98] = r.randrange(256); w[0x0E] = r.randrange(256); w[0x7B78] = r.randrange(256); k.v = r.choice((r.randrange(4), r.randrange(256)))
    for e in (0x7B69, 0x7B6A, 0x64BA, 0xE9EF, 0x629A, 0x2F4B, 0x2F45): w[e] = r.choice((0, 0, 1))
    if r.random() < .3: w[0x7B69] = 1
    w[0x64D4] = r.randrange(16); w[0x1EA0] = r.randrange(256); w[0x2F47] = r.choice((0, r.randrange(16)))
    for i in range(4):
        x = 32 * i; w[0x61CD + x] = r.choice((0, 0, 0, 2, 2 * r.randrange(1, 16))); w[0x61CE + x] = r.choice((0, 0, 1)); w[0x61CF + x] = r.randrange(7); w[0x7B70 + i] = r.choice((0, 1)); w[0x2EAE + x] = r.choice((0x0E, r.randrange(22))); w[0x7B6C + i] = r.choice((w[0x2EAE + x], r.randrange(22), 0x0F, 0x12)); w[0x2EC6 + x] = r.choice((1, 0xFF))
        for a in (0x2EBD, 0x2EC1):
            for j in range(4): w[a + x + j] = r.choice((0, 0, 0, 1 << r.randrange(8), r.randrange(256)))
        w[0x61C3 + x] = r.choice((0x14, 0x44, 0x30, r.randrange(0x60))); w[0x61C4 + x] = r.choice((w[0x61C3 + x], 0)); w[0x61C0 + x] = r.choice((0, r.randrange(48))); w[0x61C1 + x] = r.choice((0, 0, r.randrange(1, 0x60))); w[0x61BF + x] = r.randrange(48); w[0x61BB + x] = r.choice((0, 5)); w[0x61D1 + x] = r.choice((0, 0, 1)); w[0x61D0 + x] = r.choice((0, 1))
        w[0x62A0 + i] = r.choice((0, 0, 0, 1)); w[0x62A5 + i] = r.choice((0, 0, 0, 1)); w[0x202A + i] = r.choice((0xFF, 0)); w[0x64CC + i] = r.randrange(4); par(w, 0xE9D2 + 2 * i, r.randrange(0, 0x8000, 2)); par(w, 0x61CB + x, r.choice((le(w, 0x61C9 + x), 0)))
        for a in (0x61B7, 0x61B9): par(w, a + x, r.choice((r.randrange(256), 0xFFF0, r.randrange(65536))))
        for a in (0x61C5, 0x61C7, 0x61D2, 0x61D4): par(w, a + x, r.choice((0, 0, r.randrange(16), 0xFFF8)))
    if r.random() < .3: w[0x2F45], w[0x2F47], w[0x629A] = 1, 0, 0; [w.__setitem__(slice(0x2EC1 + 32 * i, 0x2EC5 + 32 * i), bytes(4)) for i in range(4)]
    w[0x3A] = r.choice((0, r.randrange(256))); w[0x3C] = r.randrange(4); w[0x37] = r.randrange(0x30); k.x = k.y = 32 * r.randrange(4)
    if r.random() < .1: w[0xECB8] = 0x21


def linhas_do_rosto(k): aliados(k); r = k.r; par(k.w, 0x3C, r.choice((0x2000, 0x4000, 0x6000))); k.x, k.y = 0x20 * r.randrange(0x200), 0x20 * r.randrange(0x300, 0x500)


def personagem(k): aliados(k); k.v = k.r.choice((0xFF, k.r.randrange(24), 14)); k.w[0x10] = k.r.randrange(4); k.x = 0x2000 * k.r.randrange(4)


def cores(k):
    luta(k); r, w = k.r, k.w; k.a = r.randrange(65536); par(w, 0x2C, r.randrange(32)); par(w, 0x7B83, r.choice((0x1C, 0, 4 * r.randrange(8)))); par(w, 0x2E, le(w, 0x2C) << 5); par(w, 0x30, le(w, 0x2C) << 10)
    w[0x2F34] = r.randrange(256)


def fora(k):
    """Um inimigo desenhado com bonecos: a lista de pecas de verdade, de uma formacao do jogo."""
    formacao(k); w, r = k.w, k.r
    import ctypes as C
    m = (C.c_uint8 * len(w)).from_buffer(w); k.lib.mg_c1_foe_pieces_build.argtypes = [C.c_void_p, C.c_char_p]; k.lib.mg_c1_foe_pieces_build(m, k.rom); del m
    w[0x88D2] = r.choice([i for i in range(6) if w[0x88B9 + i]] or [0]); w[0x88B9 + w[0x88D2]] = max(1, w[0x88B9 + w[0x88D2]]); w[0x60] = r.randrange(100); w[0x61] = 0
    for i in range(512): w[0xA17F + i], w[0xA37F + i], w[0xA57F + i] = i >> 4, 2 << 2 * (i >> 2 & 3), 3 << 2 * (i >> 2 & 3)
    for i in range(6): par(w, 0x80C3 + 2 * i, r.choice((r.randrange(256), 0xFFF0, 0xF0))); par(w, 0x80CF + 2 * i, r.choice((r.randrange(160), 0xFFF0, 0xF0)))


def quadro(k):
    """Um quadro inteiro: aliados, inimigos, cursores, janelas e relogios, tudo ligado ou desligado ao acaso."""
    fora(k); alvos, pecas = bytes(k.w[0x8000:0x8260]), k.w[0x88D2]; caixas = bytes(k.w[0x8259:0x88C0]); aliados(k); r, w = k.r, k.w; w[0x8000:0x8260] = alvos; w[0x8259:0x88C0] = caixas; w[0x88D2] = pecas
    w[0x2000] %= 13
    for i in range(6): w[0x88B9 + i] = max(1, w[0x88B9 + i])
    w[0x71] = r.randrange(2, 8); w[0x60] = 0
    for i in range(512): w[0xA17F + i], w[0xA37F + i], w[0xA57F + i], w[0xA77F + i] = i >> 4, 2 << 2 * (i >> 2 & 3), 3 << 2 * (i >> 2 & 3), 1 << 2 * (i >> 2 & 3)
    for e in (0x201D, 0x61AC, 0x61AD, 0x6193, 0x201E, 0x61AB, 0x60AB, 0xE9E6, 0x6191): w[e] = r.choice((0xFF, 0xFF, 0xFF, r.randrange(256)))
    w[0x92] = w[0x201E] & w[0x61AB] & 63; w[0x619C] = r.choice((0, 0, 15)); w[0x619D] = r.choice((0, 0, 63)); w[0x62D3] = r.randrange(4); w[0x62D4] = r.choice((0, 0, 1)); w[0x62AF] = r.choice((0, 0, r.randrange(64)))
    for e in (0x62B0, 0x62BD, 0x62BE, 0x632F, 0x7B0C, 0x7B67, 0x62B5, 0x62B6, 0x62B9, 0x62BA, 0x7BAF, 0x7BB5, 0x7BD1, 0x7BDD, 0x7BBB, 0x7BEE, 0x7BEB, 0x7BDB, 0xE9F6, 0x7BA9, 0x7B81, 0x629B, 0x7B9C, 0x9A, 0x62AB): w[e] = r.choice((0, 0, 1))
    w[0x7BDC] = w[0x9B] = 0; w[0x7B0E], w[0x7B0F] = r.randrange(1, 5), r.randrange(1, 5); w[0x7B68] = r.randrange(4); w[0x62B7] = r.choice((1, 1, 2, r.randrange(1, 32))); w[0x62B8] = r.randrange(16)
    k.v = r.randrange(4) | 0x80
    w[0x62BB], w[0x62BC] = r.choice(((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)), (0, 0)))
    ordem = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]; r.shuffle(ordem)
    for i in range(10): w[0x7A49 + 4 * i] = ordem[i] if r.random() < .9 else 0xFF; w[0x7A21 + 4 * i] = ordem[i]
    for a in (0x8064, 0x8070, 0x8088, 0x8094, 0x8034, 0x803C):
        for i in range(0, 12 if a & 0xF0 in (0x60, 0x70, 0x80, 0x90) else 8, 2): w[a + i] = r.choice((0, 0, 0, 1))
    for i in range(0, 12, 2): w[0x807B + i] = r.choice((0, 1)); w[0x809F + i] = r.choice((0, 1))
    w[0x7B7D], w[0x7B7E], w[0x7B7F] = r.choice((0, r.randrange(256))), r.randrange(256), r.choice((0, 1))
    for i in range(0, 16, 4): w[0x88E3 + i] = r.choice((0, 1))
    par(w, 0x7BB1, r.randrange(0x100)); par(w, 0x7BB3, r.randrange(0x60)); w[0x7BD6] = r.choice((1, 6)); w[0x7BE6] = r.choice((1, 6)); par(w, 0x7BD7, 16 * r.randrange(24)); par(w, 0x7BD9, 16 * r.randrange(24))
    par(w, 0x7BEC, r.randrange(0x400)); par(w, 0x7BE9, r.randrange(0x4000, 0x5000)); par(w, 0x7BE7, r.randrange(0x4000, 0x5000)); [par(w, 0x7BDE + i, r.randrange(0x4000, 0x7000)) for i in range(0, 8, 2)]
    w[0x6285] = r.choice((0, 0x80, r.randrange(256))); w[0x7B9D] = r.choice((0xFF, 0, 1, 2, 3)); w[0xE9F7] = 2 * r.randrange(1, 40); w[0xE9F8] = 2 * r.randrange(40); w[0xE9F9] = r.randrange(16)
    w[0x0A] = r.choice((0x30, r.randrange(256))); w[0xECEF] = r.choice((0, 0x40)); w[0x628F] = r.choice((0, r.randrange(60))); par(w, 0x1189, r.choice((0, r.randrange(65536)))); w[0x201] = r.randrange(4)
    w[0xECB8] = r.choice((7, 0x0D, 0x0F, 0x1F, 0x21, 0x2C, 0x2E, 0x36, r.randrange(56))); w[0xE9DB] = r.randrange(16)
    for i in range(4): w[0x202A + i] = r.choice((0, r.randrange(1, 100)))
    if r.random() < .5: w[0x2EC2 + 32 * w[0x7B68]] |= 4
    for i in range(4): w[0x1188 + 6 * i] = r.choice((0, 0x10, 0x20, 0x80)); k.c = r.randrange(2)
    par(w, 0x2C, r.choice((0, r.randrange(65536)))); par(w, 0x2E, r.choice((0, 60, r.randrange(1, 32768)))); k.x = 16 * r.randrange(24)


def textos(k):
    """Janela e listas: aliados na ordem da tela, itens, magias e nomes possiveis."""
    luta(k); r, w = k.r, k.w; nada = lambda n: r.choice((0xFF, r.randrange(n), r.randrange(n), r.randrange(n)))
    for i in range(4): w[0x64D6 + i] = r.choice((0xFF, r.randrange(4), r.randrange(4), r.randrange(4))); par(w, 0x200D + 2 * i, r.choice((0xFFFF, r.randrange(384)))); w[0x619E + i], w[0x2022 + i] = r.choice((0xFF, r.randrange(256))), r.choice((0xFF, r.randrange(256))); w[0x2026 + i] = r.choice((0, r.randrange(256))); w[0x890F + i] = r.randrange(5); w[0x2E6E + i] = r.choice((0, 1))
    for i in range(4):
        w[0x2EAE + 32 * i] = r.choice((0, r.randrange(14))); par(w, 0x2EBD + 32 * i, r.choice((0, 1 << r.randrange(16)))); par(w, 0x2EBF + 32 * i, r.choice((0, 1, 0x100, 1 << r.randrange(16))))
        for f in (0x2EB5, 0x2EB7, 0x2EB9, 0x2EBB): par(w, f + 32 * i, r.choice((r.randrange(10), r.randrange(100), r.randrange(1000), r.randrange(10000))))
    w[0x2021] = r.randrange(2); w[0x2F2E] = r.choice((0, 0, 1)); w[0x890C] = r.randrange(2); w[0x890D] = nada(255); w[0x890E] = r.randrange(256); w[0x10] = r.choice((0, 0, 1))
    for i in range(256): w[0x2686 + 5 * i] = nada(255); w[0x2689 + 5 * i] = r.choice((0, 1, 99, r.randrange(100)))
    for i in range(4): w[0x4005 + 3 * i] = nada(255); w[0x4006 + 3 * i] = r.choice((0, r.randrange(100)))
    k.v = r.randrange(4)


def letras(k):
    """Um roteiro de texto com todos os codigos, em janela ($56D5) e em lista ($5755)."""
    textos(k); r, w = k.r, k.w
    for ini, codigos in ((0x56D5, (1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 6, 19, 31)), (0x5755, (1, 2, 3, 4, 5, 6, 14, 15, 17, 18, 22, 23, 24, 25, 26, 7, 21))):
        t = []
        for _ in range(r.randrange(1, 9)):
            c = r.choice(codigos); arg = r.choice((0xFF, r.randrange(256), r.randrange(0x60)))
            if ini == 0x56D5: arg = {5: r.randrange(1, 12), 7: r.randrange(7), 8: r.randrange(7), 9: r.randrange(7), 10: r.randrange(7), 11: r.randrange(4)}.get(c, arg)
            elif c == 5: arg = r.randrange(1, 12)
            if (c, ini) in ((1, 0x56D5), (6, 0x56D5), (19, 0x56D5), (31, 0x56D5), (1, 0x5755), (7, 0x5755), (21, 0x5755)): t.append(c)
            else: t += [c, arg]
            if r.random() < .5: t.append(r.randrange(0x20, 0x100))
        w[ini:ini + len(t) + 1] = bytes(t + [0])
    par(w, 0x88D7, 0x56D5); par(w, 0x88D9, 0x5855); w[0x88DB] = r.choice((0x20, 0x10, 7)); w[0x88DC] = 0x21; par(w, 0x88DD, 0x5755); par(w, 0x88DF, 0x5E4D); w[0x88E1] = 0x20; w[0x88E2] = r.choice((0x21, 0x29))


def cardapio(k):
    """Um quadro do menu: controle, cursores, listas, itens, maos e alvos possiveis."""
    textos(k); r, w = k.r, k.w; n = w[0x62CA]; vez = lambda *v: r.choice(v)
    w[0x04] = vez(0, 0, 0x80, 0x80, 0x10, 0x20, 0x30, 0x40, r.randrange(256)); w[0x05] = vez(0, 1, 2, 4, 8, 1, 2, 4, 8, 0x40, r.randrange(256)); w[0x06] = vez(0, 0x10, 0x20, 0x30); w[0x09] = vez(0, 0, 0x80, 1, 2); par(w, 0x0A, vez(0, r.randrange(65536), 1 << r.randrange(16))); w[0x0E] = r.randrange(8)
    w[0x7BCB] = vez(0, 0, 0, 0, 0, 0, 1); w[0x7B80] = r.randrange(256); w[0x7BC2] = r.randrange(64); w[0x7BF0] = vez(0, 1)
    for i in range(7): w[0x7BC3 + i] = vez(0, 1, 2, 3)
    w[0x7BA5] = vez(0, 0x80, 0x81, 0x82, 0x83); w[0x7BA6] = r.randrange(5); w[0x7BA8] = vez(0, 1, 2, 3); w[0x7AFD] = r.randrange(5); w[0x7B9E] = r.randrange(5); w[0x7BA4] = vez(0x20, 0x40); w[0x7BA3] = 64 * min(w[0x7B9E], 3)
    par(w, 0x7B9F, 3 * r.randrange(1 + 64 * min(w[0x7B9E], 3))); par(w, 0x7BA1, 320 * min(w[0x7B9E], 3))
    for topo, ultimo in ((0x8913, 0x17), (0x891F, 0x14), (0x892B, 0x7C), (0x8953, 0xFB), (0x895F, 0), (0x8947, 0xFB)):
        for i in range(4): w[topo + i] = vez(0, 0, ultimo, r.randrange(ultimo + 1)) if ultimo else 0
    for a in (0x8917, 0x892F, 0x8937, 0x893F, 0x8963, 0x894B, 0x8923, 0x8957):
        for i in range(4): w[a + i] = r.randrange(2)
    for a in (0x891B, 0x8927, 0x8933, 0x893B, 0x8943, 0x8967, 0x894F, 0x895B):
        for i in range(4): w[a + i] = vez(0, 3, r.randrange(4))
    for i in range(4): w[0x890F + i] = r.randrange(4); w[0x62CC + i] = vez(0, 0, 0, 1); w[0x6286 + i] = vez(0, 0, 1); w[0x2EAE + 32 * i] = vez(0, 1, 5)
    w[0x7AE8] = vez(0, 0, 1); w[0x7AE9] = vez(0, 0, 1); w[0x7A1E] = r.randrange(2); w[0x7A83] = r.randrange(64); w[0x7A85] = r.randrange(256); w[0x2F47] = vez(0, r.randrange(256)); w[0x2F49] = vez(0, 4)
    w[0x7A84] = vez(0, 1, 2, 3, 4, 8, 9, 0x0C, 0x10, 0x21, 0x29, 0x40, 0x41, 0x43, 0x48, 0x4C, 0x61, 0x69, 0x6A, 0x80, 0x81, r.randrange(256))
    k.v = n
    # alvos: quatro lados, so com quem esta de pe
    for a in (0x201D, 0x61AC, 0x61AD, 0x6193): w[a] = vez(0xFF, 0xFF, 0xFF, r.randrange(256))
    w[0x92] = r.randrange(64); vivos = w[0x201D] & w[0x61AC] & w[0x61AD] & w[0x6193] & 15
    if not vivos: w[0x201D] = w[0x61AC] = w[0x61AD] = w[0x6193] = vivos = 15
    for lado, (a, quem) in enumerate(((0x7A86, w[0x92]), (0x7A8C, vivos), (0x7A92, w[0x92]), (0x7A98, vivos))):
        todos = [i for i in range(6) if quem >> i & 1]; r.shuffle(todos); w[0x7B79 + lado] = 0
        if lado == 3 and r.random() < .5: todos = []
        lugares = r.sample(range(4 if lado & 1 else 6), len(todos))
        for i in range(6): w[a + i] = 0xFF
        for i, x in zip(lugares, todos): w[a + i] = x; w[0x7B79 + lado] |= 1 << x
    for i in range(0x7A9E, 0x7ACE): w[i] = vez(0xFF, r.randrange(6), r.randrange(6))
    w[0x7ACE] = r.randrange(4); w[0x7ACF] = r.randrange(4 if w[0x7ACE] & 1 else 6); w[0x7B7D] = vez(0, r.randrange(16)); w[0x7B7E] = vez(0, r.randrange(64)); w[0x62B1] = vez(0, 0, 1); w[0x62B2] = vez(1, 2, r.randrange(256)); w[0x62B4] = vez(0, 0, 1); w[0x62B3] = r.randrange(256)
    for i in range(6): par(w, 0x800F + 2 * i, r.randrange(256)); par(w, 0x801B + 2 * i, vez(8, 40, 80, r.randrange(160)))
    for t in (0x202E, 0x205E):
        for i in range(16): w[t + 3 * i] = vez(r.randrange(30), 1, 2, r.randrange(30)); w[t + 1 + 3 * i] = vez(0, 0, 0x80); w[t + 2 + 3 * i] = vez(1, 2, 0x43, r.randrange(256))
        for i in range(4): w[t + 1 + k.rom[0x14B5B + i] + 3 * r.randrange(4)] = 0
    # itens e maos
    for i in range(256): w[0x2687 + 5 * i] = r.randrange(256); w[0x268A + 5 * i] = vez(0, 0, r.randrange(16)); w[0x2686 + 5 * i] = vez(0xFF, r.randrange(24), r.randrange(24), r.randrange(256))
    cheio = r.random() < .1
    if cheio: w[0x2686:0x2B86] = bytes(b if i % 5 or b != 0xFF else 7 for i, b in enumerate(w[0x2686:0x2B86]))
    for a in (0x2B86, 0x2B9A):
        for i in range(4): w[a + 5 * i:a + 5 * i + 5] = bytes((vez(0xFF, r.randrange(24), w[0x2686]), r.randrange(256), r.randrange(256), vez(0, 1, 2, 99), r.randrange(256)))
    w[0x7B00] = r.randrange(3); w[0x7B02] = r.randrange(2); mao = k.rom[0x14B67 + n]; linha = w[0x8947 + n] + w[0x894F + n] & 255
    par(w, 0x7B03, mao if w[0x7B00] else 5 * vez(linha, r.randrange(256))); par(w, 0x7B05, mao); w[0x2BB0 + 8 * (w[0x7B80] & 3)] = vez(w[0x2686], r.randrange(256)); w[0x7A85] = vez(w[0x7A85], w[0x2686 + 5 * r.randrange(256)])
    for a in (0x4005, 0x208E, 0x216A): w[a:a + 0x300 if a == 0x4005 else a + 200] = bytes(r.choice((0xFF, r.randrange(256))) for _ in range(0x300 if a == 0x4005 else 200))
    w[0x2020] = r.randrange(8); w[0x7B82] = vez(32 * (w[0x2020] + 1) - 1 & 255, r.randrange(32 * (w[0x2020] + 1)))
    for i in range(3): w[0x7B8C + i] = 4 * r.randrange(64) if r.random() < .5 else 16 * r.randrange(16) + 4 & 255; w[0x7B8F + i] = r.randrange(2)
    w[0x7B92] = r.randrange(2); w[0x7B93] = w[0x7B92] & r.randrange(2); w[0x7B94] = w[0x7B93] & r.randrange(2); w[0x6179] = r.randrange(256); w[0x617B] = vez(0xFF, r.randrange(7)); w[0x617C] = vez(0xFF, r.randrange(7), 0x80 | r.randrange(7)); w[0x617D] = vez(0, 4)
    w[0x7B83] = vez(0, 4, 0x1C, 0x80); w[0x6268] = vez(0, 0, 0x80); w[0x6269] = vez(0, 0, 0x80); w[0xE9E4] = vez(1, r.randrange(256))
    if r.random() < .5: par(w, 0xE9E2, le(w, 0x0A))
    w[0x36], w[0x37], w[0x39] = r.randrange(2), r.randrange(4), r.randrange(2)
    golpe = 0x47A40 + k.rom[0x16F88 + r.randrange(8)]
    for i in range(32): w[0xE9FE + i] = r.randrange(256)
    if r.random() < .6:
        for i in range(10): par(w, 0xE9FE + 2 * i, le(k.rom, 0x16F6A + 2 * k.rom[golpe + i]))
    w[0x1D4E] = vez(0, 0x40)


def parado(k):
    """Tudo o que um quadro da batalha usa, com o menu em qualquer estado."""
    quadro(k); cardapio(k); r, w = k.r, k.w; vez = lambda *v: r.choice(v); w[0x46] = w[0x47] = 0
    for i in range(4): w[0x4001 + i] = vez(0xFF, i, 0)
    for e in (0xE9F1, 0x7BF0, 0x628B, 0x7BCA, 0x7BBB, 0x7BCC, 0x7B98, 0x7B9C): w[e] = vez(0, 0, 0, 1)
    w[0x7BCC] = r.randrange(3); w[0x7B99] = r.randrange(8); w[0x7B9A] = r.randrange(4); w[0x64DB] = r.randrange(16); w[0xE9EF] = 1; w[0xE9DB] = r.randrange(16); w[0x7BAF] = r.randrange(2)
    for i in range(8): x = 0x602D + 5 * r.randrange(8); w[x:x + 5] = bytes((vez(0xFF, r.randrange(24), r.randrange(256)), r.randrange(256), r.randrange(256), r.randrange(1, 100), r.randrange(256)))
    w[0x606C] = w[0x607D - 5] = 0xFF
    w[0x021E], w[0x021D], w[0x021C], w[0x021B] = vez(0x3B, 0x3C, 5), vez(0x3B, 5), vez(0x3B, 5), vez(0x63, 5)
    for i in range(16): w[0xEBFF + i] = w[0x200D + i]
    if r.random() < .5: w[0xEBFF + r.randrange(16)] ^= 1
    w[0x7F5F] = 0; w[0x62AB] = r.randrange(2); w[0xE9F9] = r.randrange(16); w[0x201] = r.randrange(4)


def inteiro(k):
    """O mesmo, sem poder pausar: na pausa os quadros nao soltam quem espera."""
    parado(k); k.w[0x62AB] = 0; k.w[0x628A] = 1; k.w[0x7BC2] = 0; k.w[0x7BF1] = 1 + k.r.randrange(0x2C); k.w[0x7BF2:0x7C00] = bytes(14); k.w[0x7BC3:0x7BCA] = bytes(7); k.w[0x220:0x224] = b"\x12\x34\x56\x06"
    for e in (0x7BDE, 0x7BE0, 0x7BE2, 0x7BE4, 0x7BE7, 0x7BE9): par(k.w, e, k.r.randrange(0x5100, 0x5500))


def fala(k):
    """Uma fala curta com todos os codigos."""
    inteiro(k); r, w = k.r, k.w; t = []
    for _ in range(r.randrange(1, 4)):
        c = r.choice((1, 2, 4, 6, 7, 12, 14, 15, 16, 17, 18, 19, 20, 28, 31, 3, 8)); arg = r.choice((0xFF, r.randrange(256), r.randrange(0x36, 0x51)))
        if c in (2, 6): arg = r.randrange(1, 4)
        if c == 18: arg = r.randrange(4)
        t += [c, arg] if c in (2, 6, 12, 14, 15, 18) else [c]
        if r.random() < .5: t.append(r.randrange(0x80, 0x100))
    nome = 18 in t
    w[0x5F00:0x5F00 + len(t) + 1] = bytes(t + [0]); w[0x88D7:0x88DA] = bytes((0, 0x5F, 0x7E)); w[0x48:0x4C] = bytes((0, 0x5F, 0x7E, r.randrange(2)))
    for i in range(16): x = 0x1600 + 37 * i; w[x] = i; w[x + 2:x + 8] = bytes(r.choice((0xFF, r.randrange(0x80, 0xC0))) for _ in range(6))
    w[0x7A] = r.randrange(200); w[0x62AC] = r.choice((1, 1, 1, 0)); w[0x2F38] = r.randrange(4) if nome or r.random() < .5 else r.randrange(256); w[0x2F35] = r.choice((0xFF, r.randrange(256), r.randrange(0x60))); w[0x2F37] = w[0x2F3A] = w[0x2F3D] = w[0x2F40] = r.randrange(16)
    if r.random() < .5: w[0x2F36] = w[0x2F37] = 0
    for i in range(4): w[0x2EAF + 32 * i:0x2EB5 + 32 * i] = bytes(r.choice((0xFF, r.randrange(0x80, 0xC0))) for _ in range(6))
    w[0xE9C1], w[0xE9C2], w[0xE9C3] = r.randrange(5), r.randrange(3), r.choice((0, 0x80, 0x80)); par(w, 0xE9BF, r.choice((0x5800, 0x5A00, 0x5C00, 0x5E00))); w[0x64D5] = r.randrange(2)
    k.v = r.randrange(0x80, 0x100); w[0x8000] = 0; k.roteiro = [r.choice((0, 0x80)) for _ in range(9)] + [0x80, 0, 0x80, 0]; w[0x7BC2] = w[0x7BF0] = w[0x7BF1] = w[0x7BCA] = w[0x1D4F] = 0; w[0x1D54] &= 7; w[0x4001:0x4005] = b"\xFF" * 4


def codigo(k):
    """Um codigo so, com o que vem depois dele."""
    fala(k); k.v = k.r.choice((0, 1, 2, 3, 4, 5, 6, 7, 12, 14, 15, 16, 17, 18, 18, 18, 19, 20, 28, 29, 30, 31))
    if k.v == 18: k.w[0x5F01] = k.r.randrange(4); k.w[0x2F38] = k.r.randrange(4)


def entrada(k):
    """O que a batalha recebe do campo: formacao, cenario, convidados, controles e cursores lembrados."""
    aliados(k); r, w = k.r, k.w; vez = lambda *v: r.choice(v)
    w[0x201F] = r.randrange(4); par(w, 0xECB8, r.randrange(56)); w[0x64BA] = vez(0, 0, 1); w[0x2F47] = r.randrange(16); par(w, 0x11E0, vez(0x23E, 0x23F, r.randrange(576), r.randrange(576)))
    if r.random() < .1: w[0xECB8] = 0x2C
    for i in range(4): par(w, 0x6246 + 4 * i, vez(0xFFFF, 2 * r.randrange(128))); par(w, 0x6248 + 4 * i, 2 * r.randrange(100)); w[0x2EC5 + 32 * i] = vez(0, 1, 0x40); w[0x2EC6 + 32 * i] = vez(r.randrange(16), 0x2F, r.randrange(256)); w[0x2EAE + 32 * i] = vez(0xFF, r.randrange(22))
    if r.random() < .3:
        for i in range(4): w[0x2EAE + 32 * i] = r.randrange(22)
    w[0x2F49] = vez(0, 0x80); w[0x2F4A] = r.randrange(32); w[0x2F4B] = r.randrange(256); w[0x11E4] = vez(0, 8); w[0x1D54] = r.randrange(256); w[0x1D4F] = r.randrange(256); k.x = 24 * r.randrange(32)
    ponto = k.rom[0x10FD04 + k.x] & 0x3F
    if r.random() < .5: w[0x2EC6 + 32 * r.randrange(4)] = ponto
    for i in range(4):
        w[0x2DC + i] = vez(w[0x2EC6 + 32 * r.randrange(4)], r.randrange(16))
        if r.random() < .6: w[0x2E0 + i] = -sum(w[0x280 + i + y] for y in range(0, 0x60, 4)) & 255


def cenario(k):
    """Um desenho ou mapa de cenario, com ou sem espera de quadros."""
    inteiro(k); r, w = k.r, k.w; w[0xE9DC], w[0xE9DD], w[0xE9DE] = r.choice(((0, 0, 0), (0, 1, 0), (1, 0, 0), (1, 1, 1))); w[0x8000] = 0; mapa = k.t["end"] == 0xC11C7B
    k.x = 6 * r.randrange(56) + (r.randrange(3, 5) if mapa else r.randrange(3)); k.y = r.choice((0x1000, 0x1800, 0x4800, 0x6000, 0x6400))


def do_cenario(k): formacao(k); k.x = 2 * k.r.randrange(6); par(k.w, 0x2001 + k.x, k.r.choice((0x106, 0x106, 0x106, 0x105)))
def volta(k): k.y = k.r.randrange(16); k.w[0] = k.w[1] = 0


def fichas(rom, x):
    """A ficha de 14 bytes de um golpe em D0:7FB2 so vale se os desenhos existem."""
    return all(n == 0xFFFF or ((n & 0x7FFF) < 650 and rom[0x14D000 + 6 * (n & 0x7FFF)] & 63) for n in (rom[x + i] | rom[x + i + 1] << 8 for i in (0, 2, 4, 12)))


def golpe(k):
    """Uma acao da luta: $76 aponta para ela, $78 para quem faz e quem recebe."""
    fala(k); r, w = k.r, k.w; vez = lambda *v: r.choice(v); uns = lambda n: vez(0, 1 << r.randrange(n), r.randrange(1 << n))
    par(w, 0x76, 0x2D6E + 4 * r.randrange(8)); par(w, 0x78, 0x2C6E + 16 * r.randrange(8)); a, p = w[0x76] | w[0x77] << 8, w[0x78] | w[0x79] << 8
    w[a + 1] = r.randrange(256); w[a + 2] = vez(0, 0, 1); w[a + 3] = r.randrange(256); w[0x1D4D] = r.randrange(256); w[0x1D55], w[0x1D56] = r.randrange(256), r.randrange(128)
    if k.t["end"] == 0xC197A7: w[a + 1] = r.randrange(6); w[a + 2] = r.randrange((256, 256, 27, 256, 8, 32)[w[a + 1]])
    for q in (0x2C6E, p):
        inimigo = r.random() < .5; w[q] = r.randrange(128) | 128 * inimigo; w[q + 1] = r.randrange(4, 10) if inimigo else r.randrange(4); w[q + 2], w[q + 3] = vez((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)), (0, 0))
        for i in range(10, 14): w[q + i] = vez(0, 0, r.randrange(256))
        w[q + 14], w[q + 15] = vez((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)))
    w[0x613D], w[0x613E] = vez((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)), (0, 0)); w[0x62D0] = vez(0, 1); w[0x62C0] = vez(0, 0, 1); w[0x629E] = vez(0, 1); w[0x60AE] = vez(0, 0, 1); w[0x628A] = vez(0, 1); w[0xE9F5] = vez(0, 0, 1)
    for i in range(6): w[0x80F3 + 2 * i] = r.randrange(256); w[0x617E + 2 * i] = r.randrange(2)
    for i in range(4): w[0x7B10 + i] = vez(0, 1)
    for i in range(160): w[0x2BCE + i] = vez(0xFF, r.randrange(256), r.randrange(256))
    for i in range(80): par(w, 0x2BCE + 2 * i, vez(0xFFFF, r.randrange(10), r.randrange(100), r.randrange(1000), r.randrange(10000)) | vez(0, 0, 0x8000, 0x4000))
    w[0x7B3D] = r.randrange(8); w[0x631A:0x631E] = bytes(4)
    if k.t["end"] == 0xC19609:
        w[0x7B3F:0x7B67] = bytes(40)
        for i in range(4): w[0x2EAE + 32 * i] = r.randrange(14); w[0x2EC0 + 32 * i] &= 0xDF
    for i in range(10): w[0x7A49 + 4 * i] = w[0x7A21 + 4 * i] = i
    if k.t["end"] == 0xC19835: w[a + 2] = 0
    if k.t["end"] == 0xC19728: w[a + 1] %= 128
    if k.t["end"] in (0xC19855, 0xC19719, 0xC19835): w[0x2F38] = r.randrange(4)
    while 1:
        k.v = r.randrange(256); base = vez(0, 0, 0xF50, 0x1022)
        if fichas(k.rom, 0x107FB2 + 14 * k.v + base): break
    par(w, 0x1E, base); k.y = k.x = 0


def ficha(k):
    """Uma ficha de desenho ja escolhida, com poucos quadros."""
    golpe(k); r, w = k.r, k.w; w[0x28], w[0x29] = r.choice(((0, 0), (0x10, 0x40)))
    while 1:
        k.x = r.randrange(650); s = k.rom[0x14D000 + 6 * k.x:0x14D006 + 6 * k.x]
        if s[0] & 63: break
    w[0x7AEA:0x7AF0] = s; w[0x12] = 0xD1; par(w, 0x14, 0xCE3F); par(w, 0x1C, 0xD8BF); k.v = r.randrange(256)


def pecas(k): ficha(k); k.x = k.w[0x7AEA] | k.w[0x7AEB] << 8


def registra(K):
    def R(e, f, args="w", prep=luta, larg="80", db=0x7E, **o): K.rotina(0xC10000 | e, f, args, larg=larg, prep=com(prep, a=0), db=db, **o)
    alto = dict(larg="00"); c8 = dict(ret=K.U, saida=K.A8)
    R(0x0024, "ready_first", **c8); R(0x01BD, "colors_keep"); R(0x0286, "ready_pack"); R(0x02B2, "ready_rename", ret=K.U, saida=K.CY)
    R(0x02FA, "lines_window", "wr"); R(0x0347, "lines_color", "wr"); R(0x0373, "lines_light", "wr"); R(0x03A2, "lines_setup", "wr"); R(0x03E2, "lines_terrain"); R(0x03FB, "lines_choose", "wr")
    R(0x0469, "window_send", "wr"); R(0x04CA, "menu_send", "wr"); R(0x050C, "count_draw", "wr"); R(0x05A1, "effect_layers_send", "wr"); R(0x0640, "tiles_send"); R(0x0659, "places_update"); R(0x07A3, "sprites_front_clear")
    R(0x07EA, "lines_scroll"); R(0x0996, "sound_pause", ret=K.U, saida=K.CY); R(0x0A16, "frame_send", "wr")
    R(0x0D5C, "waves_build", "wr", vezes=200); R(0x0D7D, "waves_row_all", "wro", onda, vezes=1000); R(0x0D8B, "waves_row_sparse", "wrov", onda, vezes=1000); R(0x0D91, "waves_row", "wrov", onda, vezes=1000)
    R(0x0DF3, "allies_status"); R(0x0E67, "allies_status_keep"); R(0x0E86, "formation_load", "wr"); R(0x0F00, "lines_clear"); R(0x0F1F, "allies_order", "wr"); R(0x0F8F, "allies_float", "wr"); R(0x0FB6, "allies_clear")
    R(0x1442, "places_clear"); R(0x145A, "cursor_foes_left"); R(0x1467, "cursor_foes_right"); R(0x1474, "cursor_allies"); R(0x1481, "places_normal"); R(0x149A, "places_back"); R(0x14D7, "places_pincer"); R(0x1533, "places_side")
    R(0x1588, "places_setup", "wr"); R(0x1607, "targets_order", "wr"); R(0x1752, "targets_sort")
    R(0x17A5, "video_blank", "ou", poucas); R(0x192F, "video_fill_with", "wou", poucas); R(0x1946, "video_clear", "uo", numeros)
    for i, e in enumerate((0x1916, 0x191F, 0x1928)): R(e, "video_fill", "wouk", poucas, k=i)
    R(0x17BD, "sound_turn"); R(0x17C6, "sound_no"); R(0x17CF, "sound_move"); R(0x17D8, "sound_ready"); R(0x17EF, "sound_ask", "wv", numeros); R(0x1800, "sound_step", prep=com(luta, w=lambda k: ([k.w.__setitem__(e, 0) for e in (0xE9ED, 0xE9EC, 0x6281, 0x93, 0x94, 0x95, 0x96) if k.r.random() < .6], k.w)[1]))
    R(0x185B, "random", "wr", **c8); R(0x1867, "multiply_8x16", **alto); R(0x1889, "multiply_16x16"); R(0x18B0, "multiply_turn", "wc"); R(0x18D9, "multiply"); R(0x18F4, "multiply_wide", **alto)
    R(0x196F, "video_queue"); R(0x1A09, "bit", "rv", lambda k: (luta(k), setattr(k, "v", k.r.randrange(8))), **c8); R(0x1A0F, "bit_index", "v", numeros, **c8)
    R(0x1A2B, "video_send", "wvou", numeros); R(0x1A51, "video_send_column", "wvo", numeros); R(0x1A8F, "digits_trim", prep=algarismos); R(0x1ABF, "digits_8", "wr", algarismos); R(0x1AFC, "digit_next", prep=algarismos); R(0x1B2B, "digits_4", "wo", numeros)
    R(0x6C02, "sine", "wr", onda, larg="01", db=0, ret=K.W, saida=K.A16)
    # magitek_c1b.c
    R(0x1E2F, "unpack_target"); R(0x1E3C, "foes_hidden"); R(0x287A, "foes_hidden_keep"); R(0x1FED, "foe_map_blank"); R(0x1FF6, "foe_map_clear"); R(0x1F36, "foe_clip", prep=recorte); R(0x1F83, "foe_map_draw", "wo", recorte)
    R(0x1E95, "foes_draw", "wr", formacao); R(0x1E6B, "foes_draw_some", "wrv", formacao); R(0x1E63, "foes_draw_only", "wrv", formacao); R(0x1E79, "foes_draw_all", "wr", formacao)
    R(0x2020, "canvas_clear", vezes=100); R(0x202F, "foe_center", "wr", com(formacao, w=lambda k: (k.w.__setitem__(0x81A7, k.r.randrange(6)), k.w)[1])); R(0x205A, "foe_prepare", "wrv", formacao); R(0x210B, "foe_art_base"); R(0x24F5, "foe_prepare_alone", "wr", com(formacao, w=lambda k: (par(k.w, 0x10, k.r.randrange(416)), k.w)[1]))
    R(0x215F, "foe_shape", "wr", desenho); R(0x24E5, "foe_shape_alone", "wr", desenho); R(0x211F, "foe_size", "wr", desenho); R(0x2209, "shape_next", prep=desenho, ret=K.U, saida=K.CY)
    R(0x22A5, "foe_unpack", "wr", desenho, vezes=1000); R(0x236F, "foe_unpack_map", "wru", com(desenho, y=0xC500), vezes=1000); R(0x22DD, "foes_colors", "wr", formacao); R(0x25D1, "canvas_send")
    R(0x26AA, "object_draw", "wro", bonecos); R(0x2608, "objects_back", "wro", bonecos); R(0x2669, "objects_front", "wro", bonecos); R(0x25E1, "objects_owned_back", "wro", bonecos); R(0x2642, "objects_owned_front", "wro", bonecos)
    R(0x2A27, "ally_step", "wrv", bonecos); R(0x2A4A, "ally_trail", "wv", rastro)
    R(0x2BFC, "target_place", "wr", saltos, ret=K.U, saida=K.CY); R(0x2CC2, "hit_number", "wro", saltos); R(0x2C67, "hit_numbers", "wrv", saltos); R(0x2B2A, "target_numbers", "wrv", saltos)
    # magitek_c1c.c
    R(0x2DD3, "ally_colors", "wr", aliados); R(0x2EB5, "color_change", "wruv", com(aliados, v=5)); R(0x2EC3, "color_state", "wruv", com(aliados, v=lambda k: k.r.randrange(8))); R(0x2F0D, "color_pair", "wruv", com(aliados, v=lambda k: k.r.randrange(3))); R(0x3E4D, "cursor_colors", "wr")
    R(0x2F24, "ally_notice", "wo", aliados); R(0x3071, "ally_pose", "wo", aliados); R(0x3050, "ally_art_keep", "wr", aliados, vezes=200); R(0x3106, "ally_art_shadow", "wr", aliados, vezes=300); R(0x3157, "ally_art_change", "wrvy", com(personagem, y=lambda k: k.r.randrange(4)), vezes=300)
    R(0x3D43, "ally_art_load", "wrvo", personagem, vezes=500); R(0x2F79, "ally_check", "wr", aliados)
    R(0x3747, "pose_whole", "wr", aliados); [R(e, "pose_mixed", "wrk", aliados, k=i) for i, e in enumerate((0x379A, 0x37E7, 0x3834, 0x3881))]; R(0x38D2, "pose_part_mixed", "wuo", linhas_do_rosto, larg="00", db=0x7F, ret=K.U, saida=lambda q: q.x); R(0x36E2, "pose_load", "wrv", com(aliados, v=lambda k: k.r.randrange(4))); R(0x36A2, "poses_update", "wr", aliados)
    R(0x3175, "ally_shadow", "wrv", aliados); R(0x31EF, "armor_send", "wrv", aliados); R(0x326B, "armor_sway", "wr", com(aliados, w=lambda k: (k.w.__setitem__(0x32, k.r.randrange(4)), k.w)[1])); R(0x329F, "armor_draw", "wrv", com(aliados, w=lambda k: (k.w.__setitem__(0x71, max(2, k.w[0x71])), k.w)[1])); R(0x33A3, "ally_notice_draw", "wrv", aliados); R(0x34A5, "ally_lift", "wro", aliados); R(0x34DB, "ally_draw", "wrv", aliados)
    R(0x3935, "foe_sprites", "wr", fora); R(0x3E72, "foe_pieces_build", "wr", formacao); R(0x3A87, "ally_slant", prep=aliados, ret=K.U, saida=lambda q: q.x); R(0x3A26, "allies_slant", prep=aliados)
    R(0x4010, "wallpaper_find", "wr", cores, ret=K.U, saida=lambda q: q.x); R(0x403F, "menu_art_send", "wr", cores, vezes=300); R(0x40FE, "text_colors", "wr"); R(0x411E, "text_colors_clear"); R(0x4286, "text_colors_fade", "wr", cores)
    for e, f, ret in ((0x417E, "tint_lighter", 1), (0x4202, "tint_darker", 1)): K.rotina(0xC10000 | e, f, "wa", larg="00", prep=cores, ret=K.W, saida=K.A16)
    K.rotina(0xC141E4, "tint_prepare", "w", larg="00", prep=cores)
    # magitek_c1d.c
    R(0xB3CE, "roulette", "wr", quadro); R(0xB517, "cursors_setup"); R(0xB540, "cursors_draw", "wr", quadro); R(0xB684, "cursors_place", "w", quadro, larg="88")
    R(0x276C, "scene_draw", "wr", quadro, vezes=1500); R(0x2869, "layers_draw_some", "wr", quadro, vezes=1000); R(0x2897, "layers_draw", "wr", quadro, vezes=1000); R(0x27C2, "foe_layer", "wr", quadro); R(0x297F, "ally_layer", "wrv", quadro, **c8); R(0x2D92, "ally_image", "wr", quadro)
    R(0x5AD1, "window_row", "wo", quadro, larg="00"); R(0x5B14, "window_open", prep=quadro); R(0x5A5C, "window_close", prep=quadro); R(0x5D99, "status_update", prep=quadro); R(0x0B73, "clocks_step", prep=quadro); R(0x1B85, "pad_read", "wr", quadro)
    def G(e, f, args="w", larg="80", **o): K.rotina(0xC20000 | e, f, args, larg=larg, prep=com(quadro, a=0), **o)
    G(0xA88F, "ground_send", "wr"); G(0xAB8A, "status_send"); G(0xB8A4, "curtain_step"); G(0xB8F3, "divide", "wc"); G(0xB925, "clock_draw"); G(0xB258, "ground_animate", "wr", larg="00", cobre={0xC20000 | e: [(0xC20000 | e, "00")] for e in (0xB13D, 0xB14E, 0xB170, 0xB1AD, 0xB1B8, 0xB1C3, 0xB1E1, 0xB218)}); G(0xB41A, "facing_keep"); G(0xBF53, "doom_numbers", "wr")
    K.rotina(0xC2BF8E, "doom_number", "wrv", larg="80", prep=com(quadro, v=lambda k: k.r.randrange(4), x=lambda k: k.v, a=0))
    # magitek_c1e.c
    linha = lambda n: com(textos, v=lambda k: k.r.randrange(n))
    R(0x66B1, "text", "wr", letras); R(0x63AB, "list_text", "wr", letras); R(0x4E5A, "text_load", "wrv", linha(34)); R(0x4B1D, "text_show", "wrv", linha(34)); R(0x4E07, "list_setup")
    R(0x4B2B, "ally_row", prep=textos, ret=K.U, saida=K.X8); R(0x4B3E, "ally_row_show", "wr", textos); R(0x4A97, "gauges_keep", "wv", textos, **c8); [R(e, "gauges_show", "wrk", textos, k=i) for i, e in enumerate((0x4ABC, 0x4ACA, 0x4ADB, 0x4AEC))]; [R(e, "status_row_show", "wrk", textos, k=i) for i, e in enumerate((0x4AFD, 0x4B04, 0x4B0D, 0x4B16))]
    R(0x4A68, "status_rows_show", "wr", textos); R(0x4587, "status_first", "wo", com(textos, x=lambda k: 32 * k.v), **c8); R(0x45C3, "status_names_show", "wr", textos); K.rotina(0xC14B6B, "dim", "v", K.U, K.A8, larg="80", prep=com(textos, a=0, v=lambda k: k.r.randrange(256))); R(0x4B73, "item_dim", "wv", com(textos, v=lambda k: k.r.choice((0, k.r.randrange(256)))), **c8)
    R(0x4BBA, "row_hands", "wr", textos); R(0x4BF7, "row_throw", "wrv", textos); R(0x4C27, "row_tool", "wrv", textos); R(0x4C6B, "row_item", "wrv", linha(256)); R(0x4CE2, "row_rage", "wrv", linha(128)); R(0x4D08, "row_lore", "wrv", linha(12)); R(0x4D2E, "row_armor", "wrv", textos); R(0x4D76, "row_dance", "wrv", linha(27)); R(0x4DB5, "row_magic", "wrv", linha(27)); R(0x4E1E, "row_esper", "wr", textos)
    R(0x468F, "menu_map_blank"); R(0x4692, "menu_map_fill", "wu"); R(0x48F2, "menu_map_double"); R(0x520B, "frames_clear"); R(0x4704, "window_part", "wrv", linha(8)); R(0x5335, "slots_map"); R(0x5A17, "list_blank")
    R(0x53A0, "frame_menu", "wrv", linha(15)); R(0x5397, "frame_dim", "wrv", linha(15)); R(0x538C, "frame_other", "wrv", linha(15)); R(0x5373, "frames_send", "wrv", linha(9)); R(0x5245, "frames_keep", "wr", vezes=100); R(0x529C, "frames_setup", "wr", vezes=100)
    R(0x50FB, "window_start", "wrv", linha(28)); R(0x5165, "window_text_start", "wrv", linha(10)); R(0x4E9F, "window_command", "wr", textos); R(0x4F77, "window_opening_wait"); R(0x4F7A, "window_opening"); R(0x4F89, "window_closing_wait"); R(0x4F8C, "window_closing"); R(0x50E9, "window_next"); R(0x50CE, "window_opened", prep=quadro); R(0x50DD, "window_closed", prep=quadro); R(0x523D, "window_slots")
    R(0x46A5, "scroll_copy"); R(0x500C, "scroll_reset"); R(0x4FD3, "lines_slide", "wou"); R(0x4EC2, "lines_shade", "wv", com(textos, v=lambda k: k.r.randrange(256))); [R(e, "window_step", "wrk", textos, k=i) for i, e in ((4, 0x4FF3), (6, 0x50AD), (7, 0x5088), (8, 0x50B6), (9, 0x4FB7), (10, 0x4FC4), (11, 0x5098), (13, 0x4F9B), (14, 0x4FA8))]
    # magitek_c1f.c
    M = lambda e, f, args="w", prep=cardapio, **o: R(e, f, args, prep, **o)
    for i, e in ((0, 0x5A40), (1, 0x5A41), (2, 0x5A4A), (4, 0x59D6), (5, 0x7A92), (6, 0x59AE), (7, 0x56A0), (8, 0x7F08), (9, 0x5769), (10, 0x887D), (11, 0x5645), (12, 0x8D98), (13, 0x57A0), (14, 0x8145), (15, 0x5685), (16, 0x565B), (18, 0x56F2), (19, 0x5669), (20, 0x56E9), (21, 0x571F), (22, 0x82B3), (23, 0x5C91), (24, 0x5CF7), (25, 0x58ED), (26, 0x56FB), (27, 0x8308), (28, 0x5927), (29, 0x5704), (30, 0x84C6), (31, 0x5958), (32, 0x570D), (33, 0x85B4), (34, 0x5631), (35, 0x567C), (36, 0x7E73), (37, 0x563B), (38, 0x5673), (39, 0x7E05), (40, 0x5983), (41, 0x5716), (42, 0x8625), (43, 0x5875), (44, 0x56E0), (45, 0x86B5), (46, 0x58B1), (47, 0x5697), (48, 0x879D), (49, 0x8D3E), (50, 0x55C9), (51, 0x56D7), (52, 0x56B5), (53, 0x561B), (54, 0x5628), (55, 0x7D25), (56, 0x6D90), (57, 0x4268), (58, 0x42C8), (59, 0x5755), (60, 0x575F), (61, 0x6FF8), (62, 0x5B4C), (63, 0x55B0)): M(e, "menu_state", "wrk", k=i, cobre={43: {0xC1583A: [0xC1583A]}, 46: {0xC15836: [0xC15836]}}.get(i, ()))
    M(0x5524, "menu_step", "wr"); M(0x5A4A, "menu_next"); M(0x5A2C, "menu_queue", "wrv", com(cardapio, v=lambda k: k.r.randrange(20)))
    M(0x5729, "rows_next", "wr", ret=K.U, saida=K.CY); M(0x8269, "row_send_scroll", "wr"); M(0x7795, "target_start", "wrk", k=0x38)
    c16 = dict(ret=K.W, saida=lambda q: q.x)
    M(0x83F7, "dance_at", "wr", **c16); M(0x8414, "magic_at", "wr", **c16); M(0x8438, "rage_at", **c16); M(0x8454, "tool_at", **c16); M(0x8470, "throw_at", **c16); M(0x8491, "armor_at", **c16); M(0x849E, "lore_at", **c16); M(0x89BE, "item_at", "wy", com(cardapio, y=lambda k: k.w[0x62CA]), **c16); M(0x84AB, "command_at", "wrc", **c16)
    M(0x829B, "esper_none", "wr", ret=K.U, saida=K.CY); M(0x898F, "list_bar", "wv", com(cardapio, v=lambda k: k.r.randrange(256))); M(0x80DB, "grid_move")
    topo = lambda n: com(cardapio, v=lambda k: k.r.randrange(n))
    for i, (e, f, n) in enumerate(((0x8228, 0x8246, 24), (0x83B6, 0x83D4, 21), (0x8573, 0x8591, 125), (0x875C, 0x877A, 252), (0x883C, 0x885A, 252), (0x8CE9, 0x8D11, 252))): M(e, "scroll_down", "wrvk", topo(n), k=i); M(f, "scroll_up", "wrvk", topo(n), k=i)
    M(0x8D76, "items_redraw"); M(0x89D5, "hands_refuse", ret=K.U, saida=K.CY); M(0x8A24, "item_choose", "wry", com(cardapio, y=lambda k: k.w[0x62CA]), ret=K.U, saida=K.CY); M(0x8E51, "hand_choose", "wr", ret=K.U, saida=K.CY)
    M(0x8F76, "item_to_hand", "wrk", k=0); M(0x903D, "item_to_hand", "wrk", k=1); M(0x6D56, "order_at", ret=K.U, saida=lambda q: q.y); M(0x7CA9, "order_clear", ret=K.U, saida=lambda q: q.y); M(0x7096, "order_write", "wr")
    for i, e in enumerate((0x7258, 0x7292, 0x72CE, 0x7308)): M(e, "target_nearest", "wrk", k=i)
    M(0x7384, "target_vertical", "wrk", k=0); M(0x73D6, "target_vertical", "wrk", k=1); M(0x7733, "target_sideways", "wrk", k=0); M(0x774A, "target_sideways", "wrk", k=1)
    M(0x6F90, "buttons_match", "wr", **c8); K.rotina(0xC2B4A3, "reels_result", "w", K.U, K.A8, larg="80", prep=com(cardapio, a=0, w=lambda k: ([k.w.__setitem__(0x36 + i, k.r.choice((0, 0, 1, 2, 3))) for i in range(3)], k.w)[1]))
    for i in range(16): M(0x7910 + 6 * i, "target_first", "wrk", ret=K.U, saida=lambda q: q.a & 255 | (q.x & 255) << 8 | q.c << 16, k=i)
    # magitek_c1g.c
    N = lambda e, f, args="wr", prep=inteiro, **o: R(e, f, args, prep, **o)
    lento = dict(vezes=300, passos=30000000)
    N(0x0BA7, "video_interrupt", prep=parado, vezes=2000); N(0x1A24, "frame_wait", vezes=300); N(0x022A, "frame", vezes=1500); N(0x9BB6, "frames", "wrv", com(inteiro, v=lambda k: k.r.randrange(4)), vezes=200); N(0x2CA, "turn_next"); N(0x44A2, "turn_open"); N(0x4445, "prizes_take", "w")
    N(0x43E2, "turn_close", vezes=1000); N(0x0187, "names_show", **lento); N(0x0197, "names_update", vezes=600); N(0x4721, "text_queue", "wrvu", com(inteiro, v=lambda k: k.r.randrange(4), y=0x5855), vezes=600); N(0x4759, "frames_open", vezes=600)
    linha4 = com(inteiro, x=lambda k: k.r.randrange(4), v=0x29); N(0x4791, "row_paint", "wrxv", linha4); N(0x4780, "rows_paint", "wrxv", linha4); N(0x47AC, "commands_draw", vezes=1000); N(0x4872, "gauge_open", vezes=600); N(0x48A4, "side_open", "wrk", k=0, vezes=600); N(0x48CB, "side_open", "wrk", k=1, vezes=600)
    [N(e, "text_show", "wrk", k=i) for e, i in ((0x4A61, 0), (0x4A8F, 1), (0x4B23, 2), (0x4B4B, 7), (0x4B53, 3))]
    N(0x4504, "window_frame", vezes=2000); [N(e, "window_state", "wrk", k=i, vezes=1000) for i, e in ((3, 0x4637), (5, 0x466B), (23, 0x4F07), (24, 0x4F46), (25, 0x4F18), (31, 0x50C8), (37, 0x4EDA), (38, 0x4EF2), (39, 0x503E), (40, 0x5062), (41, 0x5220), (42, 0x5235), (43, 0x45FE), (44, 0x4571))]
    N(0x44BE, "status_step", cobre={0xC144FD: [0xC144FD]}); K.rotina(0xC2BF53, "doom_step", "wr", larg="80", prep=com(inteiro, a=0)); K.rotina(0xC2B41A, "facing_pack", "w", larg="80", prep=com(inteiro, a=0)); K.rotina(0xC2B442, "colors_faded", "w", larg="80", prep=com(inteiro, a=0, w=lambda k: (par(k.w, 0x18, 0x20), par(k.w, 0x1A, 0x20 + 2 * k.r.randrange(1, 60)), k.w)[2]))
    copia = com(inteiro, v=0x7E, x=0xE33F, y=0x5800, w=lambda k: (par(k.w, 0x10, k.r.choice((0x80, 0x400, 0x500, 0x1000, 0x380))), k.w)[1]); N(0x198D, "video_copy", "wrvou", copia, **lento); N(0x4034, "wallpaper_send", **lento)
    N(0x5DBB, "balloon_clear", "w"); N(0x639B, "balloon_copy", prep=fala, **lento); N(0x5E02, "balloon_send", prep=fala, **lento); N(0x5E1C, "balloon_frame", prep=fala, **lento); N(0x5E32, "balloon_hold", "wrv", com(fala, v=lambda k: k.r.randrange(4)), **lento)
    N(0x6111, "balloon_letter", "wrv", fala, **lento); N(0x5DD5, "balloon_text", prep=fala, vezes=1500, passos=30000000)
    N(0x994C, "balloon_map_clear", "w"); N(0x43AC, "balloon_map_send", "wru", com(fala, y=0x7C40), **lento); N(0x4395, "balloon_map_row", "wrou", com(fala, x=0x3140, y=0x7C40), **lento); N(0x434B, "balloon_map_blank", prep=fala, **lento); N(0x436D, "balloon_map", prep=fala, **lento)
    N(0x99AC, "balloon_colors", "w"); N(0x42E4, "balloon_setup", prep=fala, vezes=60, passos=30000000); N(0x43B9, "balloon_letters_back", prep=fala, vezes=60, passos=30000000); N(0x4312, "balloon_open", prep=fala, vezes=60, passos=30000000); N(0x43CC, "balloon_close", prep=fala, vezes=60, passos=30000000)
    N(0x5E4F, "balloon_code", "wrv", codigo, vezes=1500, passos=30000000)
    # magitek_c1h.c
    D = lambda e, f, args="w", prep=entrada, **o: K.rotina(0xC20000 | e, f, args, larg="80", prep=com(prep, a=0), **o)
    R(0x1CF5, "ground_art", "wrou", cenario, vezes=200, passos=30000000); R(0x1C7B, "ground_map", "wrou", cenario, vezes=200, passos=30000000); R(0x1DAF, "ground_load", "wr", entrada, vezes=200); R(0x257C, "foes_load", "wr", formacao, vezes=300, passos=30000000)
    D(0xB532, "foe_from_ground", "wro", do_cenario, vezes=300); D(0xAFA3, "sprite_bits", "wr", vezes=100); R(0x3ABE, "allies_load", "wr", entrada, vezes=600); R(0x3D27, "allies_setup", "wr", entrada, vezes=600)
    D(0xBE6E, "guests_place", "wro"); D(0xBD43, "battle_rules", "wr"); R(0x0FE0, "battle_clear", "wr", entrada); D(0xB652, "memory_load"); D(0xB60D, "memory_save"); D(0xB6F7, "scroll_build", vezes=200); R(0x0F17, "scroll_setup", vezes=200)
    R(0x4906, "reel_send", "wrou", com(textos, x=lambda k: 32 * k.r.randrange(3), y=0x6C09), ret=K.U, saida=lambda q: q.x); R(0x496B, "menu_maps_setup", "wr", textos, vezes=600); R(0x4A01, "texts_setup", "wr", textos, vezes=600)
    R(0x6D0C, "sums_build", "wr", vezes=100); R(0x6B47, "turns_clear", prep=volta); R(0x6B5F, "turn_angle", "wuv", volta); R(0x6B70, "turn_size", "wuv", volta); R(0x6B99, "turn_sine", "wrv", volta, ret=K.B, saida=K.A8); R(0x6B81, "turn_x", "wru", volta, ret=K.B, saida=K.A8); R(0x6B8D, "turn_y", "wru", volta, ret=K.B, saida=K.A8)
    R(0x957C, "order_sort", prep=com(aliados, w=lambda k: (k.w.__setitem__(0x7B0C, k.r.choice((0, 0, 1))), [par(k.w, 0x8043 + 2 * i, k.r.choice((k.r.randrange(256), 40, k.r.randrange(65536)))) for i in range(10)], k.w)[2]))
    # magitek_c1i.c
    X = lambda e, f, args="wr", prep=golpe, vezes=200, **o: R(e, f, args, prep, vezes=vezes, passos=60000000, **o)
    X(0x1BD1, "ground_change_under", "wrv", com(golpe, v=lambda k: k.r.choice((0xFF, *range(56))))); X(0x1BDC, "ground_change", "wrv", com(golpe, v=lambda k: k.r.choice((0xFF, *range(56))))); X(0x1BDF, "ground_change_half", "wrv", com(golpe, v=lambda k: k.r.choice((0xFF, *range(56)))))
    K.rotina(0xC1FC6E, "dark_setup", "w", larg="00"); K.rotina(0xC1FC99, "dark_color", "wa", ret=K.U, saida=K.A16, larg="00", prep=lambda k: [par(k.w, 0x22 + 2 * i, k.r.randrange(32) << 5 * i) for i in range(3)])
    R(0xEB53, "colors_dark", prep=lambda k: (par(k.w, 0x10, 2 * k.r.randrange(0xC0)), par(k.w, 0x12, k.r.randrange(1, 65)))); R(0x94E5, "colors_save"); R(0x94C0, "foes_dark_step"); R(0x94F4, "foes_colors_keep"); R(0x9503, "foes_colors_back"); R(0x925E, "allies_priority", "wv")
    R(0xC23C, "lines_shift_all", "wv"); R(0x926B, "lines_shift_two"); X(0x91DC, "figures_fade_out", vezes=20); X(0x920C, "figures_fade_in", vezes=20)
    X(0x9BD7, "blow_colors", "wrv"); X(0x9C6B, "blow_colors_menu", "wrv"); X(0x9C26, "blow_colors_ground", "wrv"); X(0x9C10, "blow_colors_own", "wrv")
    X(0x1F26, "foe_map_send"); X(0x1E59, "foe_map_empty"); X(0xB0F9, "foe_map_send_other"); R(0x9629, "banner_shade"); R(0x9673, "figures_behind"); R(0xC38A, "figures_front"); R(0x965F, "banner_shade_off"); X(0x98C4, "banner_open", "wrv", com(golpe, v=lambda k: k.r.randrange(11, 13)))
    X(0x999C, "banner_map_send"); X(0x9961, "banner_map_name"); X(0x9980, "banner_map_line"); X(0x9917, "banner_close"); X(0x980F, "banner_open_line"); R(0x9887, "banner_center"); X(0x98A7, "banner_wait"); X(0x98FE, "battle_text_find")
    D(0xBB46, "name_esper_blow", "wr", golpe, vezes=1000); D(0xBB1C, "name_dance", "wr", golpe, vezes=1000)
    X(0x97A7, "act_name", vezes=100); X(0x9855, "act_notice", vezes=100); R(0x9695, "balloon_start"); X(0x9719, "act_speech", vezes=60); X(0x9835, "act_notice_slow", vezes=60); X(0x9728, "act_foe_name", vezes=100)
    R(0xA487, "damage_clear"); X(0xA5FA, "damage_load"); X(0x9609, "act_damage", vezes=60)
    X(0xAB67, "targets_take", "w"); X(0xAAAD, "part_owner", "w", ret=K.B, saida=K.A8, vezes=1000); X(0xBC89, "actor_find", "w", vezes=1000); X(0xBCA6, "target_find", "w", vezes=1000); X(0x9F1C, "mirror_actor", "w", vezes=1000); X(0x9F12, "mirror_target", "w", vezes=1000); X(0xA771, "allies_marked", "w", vezes=1000)
    X(0xA18B, "sheet_find", "wro", ficha); X(0xA1B1, "sheet_tiles_sprites", "wro", pecas); X(0xA1E0, "sheet_tiles_back", "wro", pecas); X(0xA1CF, "sheet_tiles_front", "wro", pecas); X(0xA0C6, "sheet_sprites", prep=ficha); X(0xA0B5, "blow_sprites", prep=ficha); X(0xA080, "common_sprites", "wrv", com(golpe, v=lambda k: k.r.randrange(6))); X(0xA0AC, "common_sprites_both")
    R(0x9ECA, "map_back_clear"); R(0x9EEE, "map_front_clear"); X(0x9F61, "blow_maps_back", "wrv", ficha); X(0x9F4A, "blow_maps_front", prep=ficha); X(0x9E3A, "blow_middle_back", "w", ficha); X(0x9E80, "blow_middle_front", "w", ficha); R(0x9C9E, "objects_clear"); X(0x9CB3, "blow_load", "wrv", vezes=300)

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
    luta(k); r, w = k.r, k.w; w[0x68] = r.choice((0, 0x54, 0xB4)); w[0x12] = r.randrange(0x98); par(w, 0x14, r.randrange(256, 65536)); w[0x16] = r.randrange(3)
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


def baloes(k, nome=False):
    """Os nomes do grupo e os valores que uma fala usa."""
    r, w = k.r, k.w
    for i in range(16): x = 0x1600 + 37 * i; w[x] = i; w[x + 2:x + 8] = bytes(r.choice((0xFF, r.randrange(0x80, 0xC0))) for _ in range(6))
    w[0x7A] = r.randrange(200); w[0x62AC] = r.choice((1, 1, 1, 0)); w[0x2F38] = r.randrange(4) if nome or r.random() < .5 else r.randrange(256); w[0x2F35] = r.choice((0xFF, r.randrange(256), r.randrange(0x60))); w[0x2F37] = w[0x2F3A] = w[0x2F3D] = w[0x2F40] = r.randrange(16)
    if r.random() < .5: w[0x2F36] = w[0x2F37] = 0
    for i in range(4): w[0x2EAF + 32 * i:0x2EB5 + 32 * i] = bytes(r.choice((0xFF, r.randrange(0x80, 0xC0))) for _ in range(6))
    w[0xE9C1], w[0xE9C2], w[0xE9C3] = r.randrange(5), r.randrange(3), r.choice((0, 0x80, 0x80)); par(w, 0xE9BF, r.choice((0x5800, 0x5A00, 0x5C00, 0x5E00))); w[0x64D5] = r.randrange(2)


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
    baloes(k, nome)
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
    return all(n == 0xFFFF or ((n & 0x7FFF) < 650 and rom[0x14D000 + 6 * (n & 0x7FFF)] & 63) for n in (rom[x + i] | rom[x + i + 1] << 8 for i in (0, 2, 4, 11)))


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


def peca(k):
    """Uma peca de golpe no meio do roteiro: $5B aponta para um trecho dos roteiros, $7AF6 para a peca."""
    luta(k); r, w = k.r, k.w; a = 16 * r.randrange(80); par(w, 0x7AF6, a); w[0x5D] = 0xD0; w[0x18] = r.randrange(3)
    quem = lambda: r.choice((r.randrange(4), 0x84 + r.randrange(6)))
    w[0x6A38 + a], w[0x6A39 + a], w[0x6A36 + a] = quem(), quem(), r.randrange(40); w[0x6F87 + a] = r.choice((0, 0x40, 0x40, 1)); w[0x6F88 + a] = r.randrange(2)
    for e in (0x6F7E, 0x6F80, 0x6F82, 0x6F84, 0x6A3A, 0x6A3C): par(w, e + a, r.choice((r.randrange(256), r.randrange(256), r.randrange(65520, 65800) & 65535)))
    for e in (0x74D9, 0x74DC, 0x74CE, 0x74D0): par(w, e + a, r.choice((r.randrange(256), r.randrange(65536), r.randrange(300))))
    for i in range(4): w[0x7B10 + i] = r.randrange(2); w[0x61AE + i] = r.choice((0, 1, 1, 2)); [par(w, e + 32 * i, r.randrange(-20, 280) & 65535) for e in (0x61B7, 0x61B9, 0x61C5, 0x61C7, 0x61D4)]
    w[0x7AF9] = 0; w[0x60AF] = r.choice((1, 5, 15, 16, 255)); w[0x64BA] = r.randrange(2); w[0xEBFA] = r.randrange(2); w[0x6F8B + a] = r.choice((0, 1, r.randrange(256))); w[0x6F8D + a] = r.choice((1, 1, r.randrange(256))); w[0x6F8C + a] = r.randrange(16)
    for i in range(16): w[0x6085 + i] = r.choice((0, 0, r.randrange(16)))
    if r.random() < .3:
        for x in range(0, 0x550, 16): w[0x6A2E + x] = 0
    w[0x961B] = r.randrange(9); w[0x9613] = r.choice((0, r.randrange(256), r.randrange(256))); w[0x9614], w[0x9615] = r.randrange(256), r.choice((r.randrange(256), r.randrange(128))); par(w, 0x26, r.randrange(1, 256)); w[0x25] = 0
    while 1:
        o = r.randrange(0x100, 0xFF00); c = k.rom[0x100000 + o:0x100000 + o + 4]
        if k.t["end"] in (0xC1F1E5, 0xC1F21D) and c[0] & 15 < 2 or k.t["end"] in (0xC1DD42, 0xC1DD8D, 0xC1E15D, 0xC1E1B3) and not c[0]: continue
        break
    par(w, 0x5B, o)
    if k.t["end"] == 0xC1F94E: w[0x10] = r.randrange(256)
    if k.t["end"] == 0xC2DA6D: w[0x6154], w[0x6156] = r.randrange(256), r.randrange(128); [w.__setitem__(0x615B + i, 128 + r.randrange(-127, 128)) for i in range(6)]


def na_peca(k): peca(k); k.x = le(k.w, 0x7AF6)


def proprio(k):
    """Um comando proprio de um golpe: os contadores que ele usa tem valores possiveis."""
    r, w = k.r, k.w
    if k.t["end"] in (0xC1CBD1, 0xC1D6E5, 0xC2C194):                          # estes esperam alguns quadros
        golpe(k); a = 16 * r.randrange(80); par(w, 0x7AF6, a); w[0x5D] = 0xD0; w[0x6A39 + a] = r.choice((0x84, 0x85, 0x89, r.randrange(4)))
    else: peca(k)
    k.y = 1
    for i in range(10): w[0x7A21 + 4 * i] = r.choice((i, r.randrange(10)))
    par(w, 0xE9D0, r.randrange(1, 151)); par(w, 0x0E, r.randrange(65536)); w[0xEBFB:0xEC0B] = bytes(r.randrange(8) for _ in range(16)); w[0x616A] &= 15; par(w, 0xECB6, 2 * r.randrange(6)); w[0x64DD] = 0
    for i in range(6): par(w, 0x8027 + 2 * i, r.randrange(256))
    for i in range(4): par(w, 0x8043 + 2 * i, r.randrange(256)); w[0x2EC6 + 32 * i] = r.randrange(14)
    for e in (0x44F5, 0x4475):
        for x in range(0, 128, 4): par(w, e + x, r.choice((0, r.randrange(65536))))
    fim = k.t["end"]; a = le(w, 0x7AF6)
    if fim in (0xC2C171,): w[0xE9ED] = 0
    while 1:
        o = r.randrange(0x100, 0xFF00); c = k.rom[0x100000 + o:0x100000 + o + 6]
        if fim == 0xC1CD12 and c[1] > 0x4C or fim == 0xC1CA65 and not c[2] or fim in (0xC2C0B9, 0xC2C136, 0xC2C2B7) and c[1] > 20 or fim == 0xC2C194 and c[1] > 55 or fim == 0xC2C136 and c[2] > 13: continue
        break
    par(w, 0x5B, o); k.v = r.choice((*range(10), 0x84, 0x86))
    if fim in (0xC1CC3F, 0xC1D6BD):                                           # estes redesenham o aliado
        for i in range(4): w[0x2EAE + 32 * i] = r.randrange(22); w[0x7B6C + i] = r.randrange(22)
    if fim == 0xC1D7C4: par(w, 0x74DC + a, r.randrange(400)); par(w, 0x74D9 + a, r.randrange(400))


def partida(k):
    """As oitenta pecas de um golpe ja montadas, uma formacao que existe e os alvos do golpe."""
    golpe(k); r, w = k.r, k.w; vez = lambda *v: r.choice(v); w[0x2000] = r.randrange(13)
    for i in range(6): par(w, 0x2001 + 2 * i, vez(0xFFFF, r.randrange(416), r.randrange(416))); w[0x62C2 + i] = vez(0, 0, 0, 1); w[0x812F + 2 * i], w[0x8130 + 2 * i] = r.randrange(1, 17), r.randrange(1, 17); w[0x80DB + 2 * i] = 2 * r.randrange(3); par(w, 0x8027 + 2 * i, r.randrange(256)); par(w, 0x80C3 + 2 * i, 8 * r.randrange(16)); par(w, 0x80CF + 2 * i, 8 * r.randrange(16))
    for i in range(4): par(w, 0x8043 + 2 * i, r.randrange(256)); w[0x2EC6 + 32 * i] = vez(13, r.randrange(14))
    alvo = vez((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)), (r.randrange(16), r.randrange(64)), (0, r.randrange(64)))
    w[0x613D], w[0x613E] = alvo; p = le(w, 0x78); w[p + 14], w[p + 15] = alvo
    for e in (0x607E, 0x6080): w[e], w[e + 1] = vez((0, 0), alvo, (r.randrange(16), r.randrange(64)))
    for x in range(0, 0x550, 16): w[0x6A2E + x] = r.randrange(2); w[0x6A38 + x], w[0x6A39 + x] = vez(r.randrange(4), 0x84 + r.randrange(6)), vez(r.randrange(4), 0x84 + r.randrange(6))
    w[0xE9E7] = r.randrange(5); w[0x961B] = r.randrange(9); w[0x26] = r.randrange(16); w[0x25] = 0; k.v = r.randrange(16); w[0x99] = w[0x2F47] = 0                 # ninguem do outro lado: o lugar 5 e mesmo de um inimigo
    if not (w[0x201D] & w[0x61AC] & w[0x61AD] & 15): w[0x201D] = w[0x61AC] = w[0x61AD] = 0xFF
    if not (w[0x201E] & w[0x61AB] & w[0xE9E6] & w[0x6191] & 63): w[0x201E] = w[0x61AB] = w[0xE9E6] = w[0x6191] = 0xFF        # sem ninguem de pe em lado nenhum o original procura para sempre
    w[0x92] = w[0x201E] & w[0x61AB] & 63
    vivo = next(i for i in range(4) if (w[0x201D] & w[0x61AC] & w[0x61AD]) >> i & 1); w[0x6193] |= 1 << vivo; w[0x2EBD + 32 * vivo] &= 0x7F       # e sem ninguem vivo a roleta de alvos nao para
    papel(k, k.t["k"])


def papel(k, n):
    """Alguns preparos so existem com um inimigo no papel principal."""
    r, w = k.r, k.w; p = le(w, 0x78)
    if n == 0x2F: i = r.randrange(6); w[(le(w, 0x76) + 3) & 65535] = i; par(w, 0x2001 + 2 * i, r.randrange(416))
    if n in (0x06, 0x62):
        i = r.randrange(6); w[0x2C6E], w[0x2C6F] = 0x80, 4 + i; w[p], w[p + 1], w[p + 14], w[p + 15] = 0x80, 4 + i, 0, 1 << i; w[0x613D], w[0x613E] = 0, 1 << i; w[0x62D1] = 0
        w[p + 2], w[p + 3] = 0, 1 << i


def montado(k):
    """Um golpe do jogo ja carregado (pelo proprio C, conferido a parte), com quem acerta e quem erra."""
    partida(k); r, w = k.r, k.w; p = le(w, 0x78); import ctypes as C
    for i in range(6): w[0x80F3 + 2 * i] = r.randrange(4)
    w[p + 2], w[p + 3] = w[0x613D], w[0x613E]
    for q in (4, 6): w[p + q], w[p + q + 1] = r.choice(((0, 0), (w[p + 2], w[p + 3]), (w[p + 2] & r.randrange(16), w[p + 3] & r.randrange(64))))
    for i in range(10, 14): w[p + i] = r.choice((0, 0, 0, 3, r.randrange(4)))
    if r.random() < .8: w[0x62D0] = w[0x62D1] = 0
    par(w, 0x6082, 0); w[0xE9EE] = w[0x60AA] = w[0x60AC] = w[0x60AD] = w[0x99] = w[0x62B0] = 0; w[0x7B0E] = w[0x7B0F] = 1
    while 1:
        base = 14 * (r.randrange(150) if r.random() < .5 else 0); v = r.randrange(256)       # 406 fichas ao todo
        if fichas(k.rom, 0x107FB2 + 14 * v + base): break
    par(w, 0x1E, base); m = (C.c_uint8 * len(w)).from_buffer(w); f = k.lib.mg_c1_blow_load; f.argtypes = [C.c_void_p, C.c_char_p, C.c_uint8]; f(m, k.rom, v); del m
    if le(w, 0x6273) == 0x11D: w[p + 2] |= 1; w[p + 4], w[p + 5] = w[p + 2], w[p + 3]; w[p + 6] = w[p + 7] = w[p + 10] = 0        # neste as pecas esperam a onda do fundo, que some quando ninguem e atingido
    papel(k, w[0x627D] & 0x7F); vivo = 32 * r.randrange(4)                    # sem ninguem de pe em lado nenhum o cursor procura para sempre
    w[0x2EBD + vivo:0x2EC5 + vivo] = bytes(8); w[0x201D] = w[0x61AC] = w[0x61AD] = 0xFF


def abertura(k):
    """A luta por comecar: a formacao, o cenario e os aliados que as regras ja prepararam, e o resto zerado como o original zera."""
    entrada(k); r, w = k.r, k.w; quem = r.sample(range(14), 4); w[0x26] = 0; par(w, 0x11E2, r.choice((0x35, r.randrange(55), r.randrange(55)))); n = r.choice((0x1D7, 0x1E5, r.randrange(512), r.randrange(512), r.randrange(512)))
    while 1:                                         # so as formacoes com alguem, e os inimigos que o jogo guarda para elas
        f = k.rom[0xF6200 + 15 * n:][:15]; ids = [f[2 + i] | (f[14] >> i & 1) << 8 if f[1] >> i & 1 else 0xFFFF for i in range(6)]
        if f[1] & 63 and all(i == 0xFFFF or i < 384 for i in ids): break
        n = r.randrange(512)
    par(w, 0x11E0, n)
    w[0x201D] = r.randrange(1, 16); w[0x201E] = f[1] & 63; w[0x2F44] = r.choice((0, 0, r.randrange(63))); w[0x2F48] = r.randrange(9); w[0x2F49] = r.choice((0, 2, 0x80)); w[0x2F2F] = w[0x201E]
    for i in range(6): par(w, 0x2001 + 2 * i, ids[i])
    for i in range(4): w[0x2EAE + 32 * i] = w[0x2EC6 + 32 * i] = quem[i] if w[0x201D] >> i & 1 else 0xFF; w[0x2EBD + 32 * i:0x2EC5 + 32 * i] = bytes(8)
    for a, b in ((0, 0x9C), (0x3000, 0x4000), (0x6178, 0x8D13), (0x7E00, 0x8000)): w[a:b] = bytes(b - a)       # no 3000 ficam os relogios das regras: aqui todos parados


ABERTAS = []


def abre_lutas(k):
    """Sessenta lutas de verdade ja abertas na tela, sempre as mesmas: o comeco escrito em C (conferido a parte) prepara a memoria."""
    import copy, ctypes as C, random
    k = copy.copy(k); k.r = random.Random("lutas abertas"); f = k.lib.mg_c1_battle_open; f.argtypes = [C.c_void_p, C.c_char_p]
    while len(ABERTAS) < 60:
        k.zera(); k.w = bytearray(k.r.randbytes(0x20000)); abertura(k); k.w[0x1D4F] = 0; k.w[0x1D54] &= 7
        for i in range(4): k.w[0x2EBD + 32 * i:0x2EC5 + 32 * i] = bytes(8)
        m = (C.c_uint8 * len(k.w)).from_buffer(k.w); f(m, k.rom); del m
        ABERTAS.append(bytes(k.w))
    k.zera()


def aberta(k):
    """Uma luta de verdade ja aberta na tela."""
    if not ABERTAS: abre_lutas(k)
    k.w[:] = k.r.choice(ABERTAS); r, w = k.r, k.w; w[0x46] = w[0x47] = 0; w[0xE9EF] = 1; w[0x0E] = r.randrange(256); w[0x98] = r.randrange(256); w[0x1D4D] = r.randrange(256); w[0x7B78] = r.randrange(256)
    w[0x62A4] = r.choice((0, 0, 1)); w[0x628A] = 1; w[0x220:0x224] = b"\x12\x34\x56\x06"; w[0x4001:0x4005] = b"\xFF" * 4; k.roteiro = [r.choice((0, 0x80)) for _ in range(9)] + [0x80, 0, 0x80, 0]          # sem poder pausar
    baloes(k)


def presentes(k):
    """Os alvos sorteados passam a ser gente que esta na luta."""
    w = k.w; p = 0x2C6E; al = [i for i in range(4) if (w[0x201D] & w[0x61AC]) >> i & 1] or [0]; ini = [i for i in range(6) if (w[0x201E] & w[0x61AB]) >> i & 1] or [0]
    leva = lambda m, l: sum({1 << l[i % len(l)] for i in range(8) if m >> i & 1})
    for q in (2, 4, 6): w[p + q], w[p + q + 1] = leva(w[p + q], al), leva(w[p + q + 1], ini)
    w[p + 6] &= ~w[p + 4]; w[p + 7] &= ~w[p + 5]
    quem = lambda v: 4 + ini[(v - 4) % len(ini)] if v >= 4 else al[v % len(al)]
    w[p + 1] = quem(w[p + 1]); w[p + 8] = (quem(w[p + 8] & 0x7F) | (w[p + 8] & 0x80)) * any(w[p + 2:p + 6])
    for i in range(4): w[p + 10 + i] *= i in al


def acao(k, comando=None):
    """Uma acao inteira por fazer: quem age, em quem, quem foi atingido e quem se pos na frente."""
    if comando is None: comando = k.r.randrange(0x27)
    aberta(k); r, w = k.r, k.w; a, p = 0x2D6E, 0x2C6E; par(w, 0x76, a); par(w, 0x78, p)
    w[0x62D0] = w[0x62D1] = w[0x62C0] = w[0x890B] = w[0xE9EE] = w[0x60AE] = w[0x60AA] = w[0x60AC] = w[0x60AD] = w[0x99] = 0; w[0x7B0E] = w[0x7B0F] = 1; par(w, 0x6080, 0); par(w, 0x6082, 0)
    foi = r.random() < .35; w[p] = r.choice((0, 0, 0x10, 0x20, r.randrange(128))) | 128 * foi; w[p + 1] = r.randrange(4, 10) if foi else r.randrange(4)
    w[p + 2], w[p + 3] = r.choice(((1 << r.randrange(4), 0), (0, 1 << r.randrange(6)), (0, 1 << r.randrange(6)), (0, 1 + r.randrange(63)), (1 + r.randrange(15), 0)))
    w[p + 4], w[p + 5] = r.choice(((0, 0), (w[p + 2], w[p + 3]), (w[p + 2], w[p + 3]), (w[p + 2] & r.randrange(16), w[p + 3] & r.randrange(64)))); w[p + 6], w[p + 7] = r.choice(((0, 0), (0, 0), (1 << r.randrange(4), 0), (0, 1 << r.randrange(6)))); w[p + 8] = r.choice((r.randrange(4), 0x84 + r.randrange(6))); w[p + 9] = 0
    for i in range(10, 14): w[p + i] = r.choice((0, 0, 0, r.randrange(8)))
    for i in range(6): w[0x618B + i] = r.choice((0, 1)); w[0x617E + 2 * i] = r.randrange(2)
    w[a] = 6; w[a + 1] = comando; w[a + 3] = r.randrange(93)
    while 1:
        w[a + 2] = r.randrange(8 if w[a + 1] in (7, 9, 10) else 256)
        if fichas(k.rom, 0x107FB2 + 14 * w[a + 2] + {7: 0x4A6, 9: 0x11F0, 10: 0x516}.get(w[a + 1], 0)): break
    if comando == 0x13: w[a + 3] = r.choice((0xFF, r.randrange(56), r.randrange(56))); w[0xECB8] = r.randrange(56)
    if 0x36 <= w[a + 2] <= 0x50: w[p + 4], w[p + 5] = w[p + 2], w[p + 3]; w[p + 6] = w[p + 7] = 0; w[p + 10:p + 14] = bytes(4)        # um esper acerta todos: ha pecas que esperam a de quem foi atingido
    if comando == 1: w[a + 2] = r.randrange(0xE0, 0xFF)
    if comando == 0x1C: w[p + 2], w[p + 3] = 0, 1 << r.randrange(6); w[p + 4], w[p + 5] = 0, w[p + 3] * r.randrange(2); w[p + 6], w[p + 7] = 0, w[p + 3] ^ w[p + 5]
    if comando == 0x0D: w[a + 3] = i = r.randrange(6); par(w, 0x2001 + 2 * i, r.randrange(416))
    for i in range(4): w[p + 4] &= 255 ^ (1 << i if w[p + 10 + i] else 0)      # quem aparou nao foi atingido
    if r.random() < .1 and comando != 0x24: w[p + 2:p + 14] = bytes(12)                          # ninguem para atingir
    if k.t["func"] == "spell" and r.random() < .05 and any(w[p + 2:p + 14]): w[a + 2] = 0xF9
    if w[a + 2] == 0xF9: w[p] &= 254                 # as tres investidas usam uma arma da tabela comum
    if k.t["func"] == "act_pose": w[a + 1] = r.choice((0x16, 0x16, 0xFF, r.randrange(0x27)))
    if comando == 8: w[p] &= 254                     # a arma arremessada e sempre da tabela comum
    if comando == 0 and w[p] & 1 or comando == 6 and w[p] & 1: w[a + 3] = r.randrange(35)
    if r.random() < .3:                              # os casos raros de alguns comandos
        if comando == 0 and foi: i = r.randrange(4); w[p] &= 254; w[p + 2], w[p + 3] = 1 << i, 0; w[p + 4:p + 8] = bytes(4); w[p + 6] = r.randrange(2) << i; w[p + 10 + i] = r.randrange(1, 8) * (w[p + 6] == 0); w[a + 3] = r.choice([v for v in range(93) if k.rom[0x2CE405 + 8 * v] & 127 == 1])
        if comando == 7: w[a + 2] = 3; w[0x60AE] = 1
        if comando == 8: w[a + 2] = r.choice([v for v in range(93) if k.rom[0x110041 + v] & 128])
        if comando == 0x24: w[p] &= 127; w[p + 1] &= 3; w[p + 2:p + 14] = bytes(12); w[0x2EC6 + 32 * r.randrange(4)] = r.choice((13, 0, 0xFF))
    if comando == 7:                                 # so aliados usam as espadas; as de quatro golpes esperam a de quem foi atingido
        w[p] &= 127; w[p + 1] &= 3
        if w[a + 2] in (3, 6): w[p + 4], w[p + 5] = w[p + 2], w[p + 3]; w[p + 6] = w[p + 7] = 0; w[p + 10:p + 14] = bytes(4)
    w[0x64DE:0x7A1E] = bytes(0x1540)                 # a luta apaga as pecas antes de cada comando
    presentes(k); w[0x632E] = r.randrange(4); w[0x618A] = w[0x6196] = 0


def ficha_pronta(k):
    """Qualquer das 406 fichas de golpe, ja carregada pelo proprio C (conferido a parte)."""
    import ctypes as C
    acao(k); r, w = k.r, k.w; n = r.randrange(406); v = min(n, r.randrange(256)); par(w, 0x1E, 14 * (n - v))
    m = (C.c_uint8 * len(w)).from_buffer(w); f = k.lib.mg_c1_blow_load; f.argtypes = [C.c_void_p, C.c_char_p, C.c_uint8]; f(m, k.rom, v); del m; p = 0x2C6E
    if not w[p + 2] | w[p + 3]: w[p + 2] = 1; presentes(k)                    # sem alvo nenhum varios roteiros esperam para sempre
    if le(w, 0x6273) == 0x11D: w[p + 4], w[p + 5] = w[p + 2], w[p + 3]; w[p + 6] = w[p + 7] = 0; w[p + 10:p + 14] = bytes(4)
    papel(k, w[0x627D] & 0x7F)


def arma(k):
    """Uma arma ja escolhida, sem os desenhos."""
    acao(k, 0); r, w = k.r, k.w; w[0x618A] = r.randrange(2);  par(w, 0x7AF6, 16 * r.randrange(38)); w[0x7AF4] = 128 * r.randrange(2); k.v = r.randrange(35 if w[0x618A] else 93); w[0x6270] = r.randrange(5) | r.choice((0, 128)); w[0x10] = r.choice((r.randrange(4), 0x84 + r.randrange(6))); w[0x11] = 0


def grupo(k):
    """Cada um dos dez com o seu alvo, ou nenhum; so entre quem esta na luta."""
    acao(k); r, w = k.r, k.w; p = 0x2C6E; um = k.t["func"] == "act_volley"
    ha = [i for i in range(4) if (w[0x201D] & w[0x61AC]) >> i & 1] + [4 + i for i in range(6) if (w[0x201E] & w[0x61AB]) >> i & 1] or [0]
    for i in range(10): w[p + i] = r.choice(ha) if i in ha and r.random() < .5 else 0xFF
    w[p + r.choice(ha)] = r.choice(ha); quem = sum(1 << i for i in ha if r.random() < .5) or 1 << r.choice(ha); w[p + 14], w[p + 15] = quem & 15, quem >> 4
    if um and w[p + 1] == 0xFF: w[p + 1] = r.choice(ha)      # a segunda posicao diz tambem quem age
    if k.t["func"] == "crowd_first":
        w[0x62D0] = r.choice((0, 0, 1))
        if r.random() < .2: w[p:p + 10] = b"\xFF" * 10


def cena(k):
    """Inimigos que entram e saem, com a formacao da partida."""
    acao(k, 0); r, w = k.r, k.w; a = 0x2D6E; f = k.t["func"]; masc = lambda: r.choice((1 << r.randrange(6), 1 + r.randrange(63)))
    w[a + 1] = r.randrange(18) if f != "act_scene" else r.randrange(14)
    w[a + 2], w[a + 3] = r.choice(((0, masc()), (masc(), 0), (masc(), masc())))
    w[0x201E] = r.randrange(64); w[0x61AB] = r.choice((0xFF, r.randrange(64))); w[0x2F2F] = r.choice((w[0x201E], r.randrange(64))); w[0x6191] = 0xFF; w[0x628C] = r.choice((0, 1)); w[0x6282] = r.choice((0, 0, 1)); w[0x2F44] = r.randrange(64); w[0x2F54] = r.randrange(64); w[0x2F48] = r.randrange(16)
    w[0xE9FA], w[0xE9FC] = r.randrange(64), r.randrange(64); w[0xE9F9] = r.randrange(16); w[0xE9ED] = 0
    if f == "act_scene" and r.random() < .2: w[a + 1] = 9; w[a + 3] = r.randrange(256)
    if f == "act_formation": w[a + 1] = r.choice((0, 1, 2, 0x0D, 0x0E, 0x81)); w[0xECB8] = r.randrange(55)
    if f in ("ground_fall", "act_formation"): w[0xECB8] = r.choice((0x35, r.choice([i for i in range(55) if i not in (6, 0x1E, 0x2B)])))      # os que andam sozinhos nao caem
    if f == "scene_blow": par(w, 0x1E, 14 * r.choice([v for v in range(256) if fichas(k.rom, 0x107FB2 + 14 * v)]))
    ha = sum(1 << i for i in range(6) if le(w, 0x2001 + 2 * i) != 0xFFFF); w[a + 3] = (w[a + 3] & ha or ha) * (w[a + 3] > 0 or f == "act_formation"); w[0x64BA] = r.choice((0, 0, 1))        # so entra ou sai quem tem desenho
    if f not in ("act_scene", "act_formation"): w[a + 2] &= ha
    for e in (0x201E, 0x61AB, 0x2F2F, 0xE9FA, 0xE9FC, 0x2F44, 0x2F54): w[e] &= ha


def roteiros(rom, qual):
    """Onde ha o comando `qual` nos roteiros de dialogo da luta."""
    onde, tam = set(), {0: 2, 1: 2, 13: 4, 18: 49, 19: 2, 20: 2, **{i: 4 for i in range(3, 13)}}
    for i in range(33):
        p = le(rom, 0x109800 + 2 * i)
        while rom[0x100000 + p] != 0xFF:
            if rom[0x100000 + p] == qual: onde.add(p)
            p += tam.get(rom[0x100000 + p], 1)
    return sorted(onde)


def conversa(k):
    cena(k); r, w = k.r, k.w; w[0x2D6F] = k.v = k.t["k"] if k.t["k"] is not None else r.randrange(33)
    quem = r.sample(range(14), 4)
    if k.t["func"][:5] == "talk_": quem[r.randrange(4)] = k.rom[0x100001 + r.choice(roteiros(k.rom, 0x14))] & 127
    for i in range(4): w[0x2EC6 + 32 * i] = quem[i]; w[0x2EAE + 32 * i] = r.choice((quem[i], quem[i], 0xFF)); w[0x64D6 + i] = r.choice((i, 0xFF)); w[0x2EC7 + 32 * i] = r.choice((0, 0, 1))
    w[0x91] = 0xD0; par(w, 0x8F, r.choice(roteiros(k.rom, 0x14 if k.t["func"] == "talk_names" else 0x13))); w[0x6192] = r.randrange(16); w[0x628D] = r.choice((0, 1))


def vitoria(k):
    """Um pedido das regras a tela, com o menu fechado ou recem-aberto pelo proprio C (conferido a parte)."""
    import ctypes as C
    acao(k, 0); r, w = k.r, k.w; w[0x2F49] = r.choice((0, 0, 0, 2)); w[0x11E4] = r.choice((0, 8)); w[0x2F4B] = r.choice((0, 128)); w[0x6284] = r.choice((0, 1)); w[0xE9F9] = r.randrange(16); w[0x628B] = r.choice((0, 0, 1)); w[0x64DA] = r.randrange(256) & 0xF7
    for e in (0x7BCA, 0x7BCB, 0x7BCC, 0x7BF0, 0x7BC2, 0xE9F1): w[e] = 0
    if r.random() < .5:
        w[0x64DA] = w[0x64DB] = 0; w[0x4001 + w[0x62CA]] = 0; m = (C.c_uint8 * len(w)).from_buffer(w); f = k.lib.mg_c1_turn_open; f.argtypes = [C.c_void_p, C.c_char_p]; f(m, k.rom); del m
    w[0x10] = r.choice((w[0x62CA], w[0x62CA] | 128, r.randrange(256)))


def pergunta(k):
    """Um dos catorze pedidos das regras, cada um com a tela no estado em que costuma vir."""
    v = k.r.randrange(14); k.v = v
    if v == 0: abertura(k)
    elif v == 4: acao(k, k.r.randrange(0x27)); k.w[0x2D72] = 0xFF
    else: vitoria(k)
    k.v = v | k.r.choice((0, 0x80)); k.w[0xB1] = k.r.choice((0, 0x80))


def balao_no_menu(k):
    """Um balao pedido com o menu ainda aberto."""
    vitoria(k) if k.r.random() < .5 else fala(k)
    k.w[0x64D5] = k.r.choice((0, 0, 1))


def lista_longa(k):
    """Uma lista cujo texto atravessa a pagina de 256 bytes."""
    letras(k); w = k.w
    if k.r.random() < .5: t = bytes(w[0x5755:0x5780]); a = 0x5800 - k.r.randrange(1, 12); w[a:a + len(t)] = t; par(w, 0x88DD, a)


def pronto(k): acao(k); k.x = k.r.choice([x for x in (0xF6C, 0x1626, 0xF50, 0x1022, 0xF88, 0xF96)])
def listado(k):
    """Um golpe da lista curta; o do Umaro so parte de um aliado com alvo."""
    v = k.r.randrange(0x3A)
    while 1:
        acao(k); p = 0x2C6E; k.v = v
        if v == 0x25 and not any(k.w[p + 2:p + 4]): continue         # desenhar pede alguem para olhar
        if v != 0x36 or k.w[p] < 128 and k.w[p + 1] < 4 and any(k.w[p + 4:p + 6]): return


gesto = listado
def numero(k): acao(k); r, w = k.r, k.w; par(w, 0x2D70, r.choice((0xFFFF, 0, r.randrange(10), r.randrange(100), r.randrange(1000), r.randrange(10000), r.randrange(65536)))); w[0x2D6F] = r.randrange(10); [w.__setitem__(0x631A + i, r.randrange(2)) or w.__setitem__(0x631E + i, r.randrange(10)) for i in range(4)]


def uma_peca(k):
    montado(k); r, w = k.r, k.w; k.x = 16 * r.randrange(85); par(w, 0x7AF6, k.x); w[0x613F] = r.randrange(10); w[0x6140] = w[0x10] = r.choice((r.randrange(4), 0x84 + r.randrange(6))); w[0x12] = r.choice((r.randrange(4), 0x84 + r.randrange(6)))
    w[0x24] = r.randrange(256); w[0x25] = r.randrange(4); par(w, 0x22, 0x4000 + r.randrange(0x4000)); w[0x1C] = r.randrange(1, 9); w[0x1A] = 1
    if k.t["func"] == "piece_alone": w[0x26] = 0xD0
    if k.t["func"] in ("point_end", "point_start"): w[0x24] = 0xD0; par(w, 0x7B22, r.randrange(256)); par(w, 0x7B24, r.randrange(256))


def inimigo_so(k): partida(k); k.v = 0x84 + k.r.randrange(6)
def grande(k): partida(k); k.x = 2 * k.r.randrange(416); par(k.w, 0x6169, k.x)
def pontos(k): partida(k); k.w[0x14] = k.r.randrange(1, 64); k.x = k.r.randrange(0x2000, 0xB000); k.v = 0x7E
def alvo_so(k): partida(k); k.x = 0x180 + k.r.randrange(0x1D)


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
    R(0x3175, "ally_shadow", "wrv", aliados); R(0x31EF, "armor_send", "wrv", aliados); R(0x326B, "armor_sway", "wr", com(aliados, w=lambda k: (k.w.__setitem__(0x32, k.r.randrange(4)), k.w)[1])); R(0x329F, "armor_draw", "wrv", com(aliados, w=lambda k: (k.w.__setitem__(0x71, max(2, k.w[0x71])), k.w)[1])); R(0x33A3, "ally_notice_draw", "wrv", com(aliados, w=lambda k: ([k.w.__setitem__(0x61CF + 32 * i, k.r.randrange(8)) for i in range(4)], k.w)[1])); R(0x34A5, "ally_lift", "wro", aliados); R(0x34DB, "ally_draw", "wrv", aliados)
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
    R(0x66B1, "text", "wr", letras); R(0x63AB, "list_text", "wr", lista_longa); R(0x4E5A, "text_load", "wrv", linha(34)); R(0x4B1D, "text_show", "wrv", linha(34)); R(0x4E07, "list_setup")
    R(0x4B2B, "ally_row", prep=textos, ret=K.U, saida=K.X8); R(0x4B3E, "ally_row_show", "wr", textos); R(0x4A97, "gauges_keep", "wv", textos, **c8); [R(e, "gauges_show", "wrk", textos, k=i) for i, e in enumerate((0x4ABC, 0x4ACA, 0x4ADB, 0x4AEC))]; [R(e, "status_row_show", "wrk", textos, k=i) for i, e in enumerate((0x4AFD, 0x4B04, 0x4B0D, 0x4B16))]
    R(0x4A68, "status_rows_show", "wr", textos); R(0x4587, "status_first", "wo", com(textos, x=lambda k: 32 * k.v), **c8); R(0x45C3, "status_names_show", "wr", textos); K.rotina(0xC14B6B, "dim", "v", K.U, K.A8, larg="80", prep=com(textos, a=0, v=lambda k: k.r.randrange(256))); R(0x4B73, "item_dim", "wv", com(textos, v=lambda k: k.r.choice((0, k.r.randrange(256)))), **c8)
    R(0x4BBA, "row_hands", "wr", textos); R(0x4BF7, "row_throw", "wrv", textos); R(0x4C27, "row_tool", "wrv", textos); R(0x4C6B, "row_item", "wrv", linha(256)); R(0x4CE2, "row_rage", "wrv", linha(128)); R(0x4D08, "row_lore", "wrv", linha(12)); R(0x4D2E, "row_armor", "wrv", textos); R(0x4D76, "row_dance", "wrv", linha(27)); R(0x4DB5, "row_magic", "wrv", linha(27)); R(0x4E1E, "row_esper", "wr", textos)
    R(0x468F, "menu_map_blank"); R(0x4692, "menu_map_fill", "wu"); R(0x48F2, "menu_map_double"); R(0x520B, "frames_clear"); R(0x4704, "window_part", "wrv", linha(8)); R(0x5335, "slots_map"); R(0x5A17, "list_blank")
    R(0x53A0, "frame_menu", "wrv", linha(15)); R(0x5397, "frame_dim", "wrv", linha(15)); R(0x538C, "frame_other", "wrv", linha(15)); R(0x5373, "frames_send", "wrv", linha(9)); R(0x5245, "frames_keep", "wr", vezes=100); R(0x529C, "frames_setup", "wr", vezes=100)
    R(0x50FB, "window_start", "wrv", linha(28)); R(0x5165, "window_text_start", "wrv", linha(10)); R(0x4E9F, "window_command", "wr", textos); R(0x4F77, "window_opening_wait"); R(0x4F7A, "window_opening"); R(0x4F89, "window_closing_wait"); R(0x4F8C, "window_closing"); R(0x50E9, "window_next"); R(0x50CE, "window_opened", prep=quadro); R(0x50DD, "window_closed", prep=quadro); R(0x523D, "window_slots")
    R(0x46A5, "scroll_copy"); R(0x500C, "scroll_reset"); R(0x4FD3, "lines_slide", "wou"); R(0x4EC2, "lines_shade", "wv", com(textos, v=lambda k: k.r.randrange(256))); [R(e, "window_step", "wrk", textos, k=i) for i, e in ((4, 0x4FF3), (6, 0x50AD), (7, 0x5088), (8, 0x50B6), (9, 0x4FB7), (10, 0x4FC4), (11, 0x5098), (13, 0x4F9B), (14, 0x4FA8))]
    # magitek_c1f.c
    M = lambda e, f, args="w", prep=cardapio, **o: R(e, f, args, prep, **o)
    for i, e in ((0, 0x5A40), (1, 0x5A41), (2, 0x5A4A), (4, 0x59D6), (5, 0x7A92), (6, 0x59AE), (7, 0x56A0), (8, 0x7F08), (9, 0x5769), (10, 0x887D), (11, 0x5645), (12, 0x8D98), (13, 0x57A0), (14, 0x8145), (15, 0x5685), (16, 0x565B), (18, 0x56F2), (19, 0x5669), (20, 0x56E9), (21, 0x571F), (22, 0x82B3), (23, 0x5C91), (24, 0x5CF7), (25, 0x58ED), (26, 0x56FB), (27, 0x8308), (28, 0x5927), (29, 0x5704), (30, 0x84C6), (31, 0x5958), (32, 0x570D), (33, 0x85B4), (34, 0x5631), (35, 0x567C), (36, 0x7E73), (37, 0x563B), (38, 0x5673), (39, 0x7E05), (40, 0x5983), (41, 0x5716), (42, 0x8625), (43, 0x5875), (44, 0x56E0), (45, 0x86B5), (46, 0x58B1), (47, 0x5697), (48, 0x879D), (49, 0x8D3E), (50, 0x55C9), (51, 0x56D7), (52, 0x56B5), (53, 0x561B), (54, 0x5628), (55, 0x7D25), (56, 0x6D90), (57, 0x4268), (58, 0x42C8), (59, 0x5755), (60, 0x575F), (61, 0x6FF8), (62, 0x5B4C), (63, 0x55B0), (64, 0x55BA), (65, 0x911C)): M(e, "menu_state", "wrk", k=i, cobre={43: {0xC1583A: [0xC1583A]}, 46: {0xC15836: [0xC15836]}}.get(i, ()))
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
    N(0x0BA7, "video_interrupt", prep=com(parado, w=lambda k: (k.w.__setitem__(0x46, k.r.random() < .05), k.w)[1]), vezes=2000); N(0x1A24, "frame_wait", vezes=300); N(0x022A, "frame", vezes=1500); N(0x9BB6, "frames", "wrv", com(inteiro, v=lambda k: k.r.randrange(4)), vezes=200); N(0x2CA, "turn_next"); N(0x44A2, "turn_open"); N(0x4445, "prizes_take", "w")
    N(0x43E2, "turn_close", vezes=1000); N(0x0187, "names_show", **lento); N(0x0197, "names_update", vezes=600); N(0x4721, "text_queue", "wrvu", com(inteiro, v=lambda k: k.r.randrange(4), y=0x5855), vezes=600); N(0x4759, "frames_open", vezes=600)
    linha4 = com(inteiro, x=lambda k: k.r.randrange(4), v=0x29); N(0x4791, "row_paint", "wrxv", linha4); N(0x4780, "rows_paint", "wrxv", linha4); N(0x47AC, "commands_draw", vezes=1000); N(0x4872, "gauge_open", vezes=600); N(0x48A4, "side_open", "wrk", k=0, vezes=600); N(0x48CB, "side_open", "wrk", k=1, vezes=600)
    [N(e, "text_show", "wrk", k=i) for e, i in ((0x4A61, 0), (0x4A8F, 1), (0x4B23, 2), (0x4B4B, 7), (0x4B53, 3))]
    N(0x4504, "window_frame", vezes=2000); [N(e, "window_state", "wrk", k=i, vezes=1000) for i, e in ((3, 0x4637), (5, 0x466B), (23, 0x4F07), (24, 0x4F46), (25, 0x4F18), (31, 0x50C8), (37, 0x4EDA), (38, 0x4EF2), (39, 0x503E), (40, 0x5062), (41, 0x5220), (42, 0x5235), (43, 0x45FE), (44, 0x4571))]
    N(0x44BE, "status_step", cobre={0xC144FD: [0xC144FD]}); K.rotina(0xC2BF53, "doom_step", "wr", larg="80", prep=com(inteiro, a=0)); K.rotina(0xC2B41A, "facing_pack", "w", larg="80", prep=com(inteiro, a=0)); K.rotina(0xC2B442, "colors_faded", "w", larg="80", prep=com(inteiro, a=0, w=lambda k: (par(k.w, 0x18, 0x20), par(k.w, 0x1A, 0x20 + 2 * k.r.randrange(1, 60)), k.w)[2]))
    copia = com(inteiro, v=0x7E, x=0xE33F, y=0x5800, w=lambda k: (par(k.w, 0x10, k.r.choice((0x80, 0x400, 0x500, 0x1000, 0x380))), k.w)[1]); N(0x198D, "video_copy", "wrvou", copia, **lento); N(0x4034, "wallpaper_send", **lento)
    N(0x5DBB, "balloon_clear", "w"); N(0x639B, "balloon_copy", prep=fala, **lento); N(0x5E02, "balloon_send", prep=fala, **lento); N(0x5E1C, "balloon_frame", prep=fala, **lento); N(0x5E32, "balloon_hold", "wrv", com(fala, v=lambda k: k.r.randrange(4)), **lento)
    N(0x6111, "balloon_letter", "wrv", fala, **lento); N(0x5DD5, "balloon_text", prep=fala, vezes=1500, passos=30000000)
    N(0x994C, "balloon_map_clear", "w"); N(0x43AC, "balloon_map_send", "wru", com(fala, y=0x7C40), **lento); N(0x4395, "balloon_map_row", "wrou", com(fala, x=0x3140, y=0x7C40), **lento); N(0x434B, "balloon_map_blank", prep=fala, **lento); N(0x436D, "balloon_map", prep=fala, **lento)
    N(0x99AC, "balloon_colors", "w"); N(0x42E4, "balloon_setup", prep=fala, vezes=60, passos=30000000); N(0x43B9, "balloon_letters_back", prep=fala, vezes=60, passos=30000000); N(0x4312, "balloon_open", prep=lambda k: balao_no_menu(k), vezes=60, passos=30000000); N(0x43CC, "balloon_close", prep=fala, vezes=60, passos=30000000)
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
    # magitek_c1j.c: os comandos do roteiro das pecas
    for e, f in (
        (0xDAE4, "sound"), (0xDAF9, "pose"), (0xDB23, "go"), (0xDB31, "go_mirror"), (0xDB64, "go_from"), (0xDB6C, "go_to"), (0xDB8F, "chase"), (0xDC55, "layer"), (0xDC66, "go_frame"), (0xDC81, "mosaic"), (0xDC9B, "shake"),
        (0xDCD9, "orbit_flat"), (0xDCDF, "orbit"), (0xDD42, "foe_back"), (0xDD8D, "foe_jump"), (0xE15D, "ally_jump"), (0xE1B3, "ally_back"), (0xE25A, "line_own"), (0xE286, "line"), (0xE2C0, "show_target"), (0xE328, "show_actor"),
        (0xE3A0, "triangle_move"), (0xE3EC, "triangle_end"), (0xE401, "triangle_start"), (0xE416, "triangle_set"), (0xE43A, "triangle"), (0xE4A2, "triangle_down"), (0xE509, "skip_absent"), (0xE528, "spiral"),
        (0xE5C5, "target_priority"), (0xE5F0, "ally_priority"), (0xE5F9, "ally_orbit"), (0xE68D, "sway"), (0xE6CD, "quake"), (0xE707, "foe_flip"), (0xE722, "lines_shift"), (0xE73D, "order"), (0xE746, "all_priority"),
        (0xE779, "trail"), (0xE798, "ally_shade"), (0xE7B1, "ally_side"), (0xE830, "chase_ally"), (0xE8FB, "go_count"), (0xE99F, "middle"), (0xE9EB, "release"), (0xEA05, "along_past"), (0xEA76, "return"), (0xEA85, "call"),
        (0xEA98, "blend"), (0xEAA1, "map_flip"), (0xEBB2, "ground_lighter"), (0xEBBB, "ground_darker"), (0xEBC4, "ground_light"), (0xEBDA, "ground_dark"), (0xEBF0, "blow_lighter"), (0xEBF9, "blow_darker"), (0xEC02, "blow_light"),
        (0xEC24, "blow_dark"), (0xEC46, "letters_darker"), (0xEC4F, "letters_lighter"), (0xEC58, "letters_light"), (0xEC6E, "letters_dark"), (0xEC84, "foes_lighter"), (0xEC8D, "foes_darker"), (0xEC96, "foes_light"),
        (0xECAC, "foes_dark"), (0xECC2, "sprites_darker"), (0xECCB, "sprites_lighter"), (0xECD4, "sprites_light"), (0xECEA, "sprites_dark"), (0xED00, "allies_lighter"), (0xED09, "allies_darker"), (0xED12, "allies_light"),
        (0xED4C, "allies_dark"), (0xED86, "waves"), (0xEE9C, "waves_set"), (0xEFA3, "layers_on"), (0xEFC8, "circle_move_side"), (0xF02F, "circle_end"), (0xF044, "circle_ally"), (0xF073, "circle_start"), (0xF088, "circle"),
        (0xF094, "circle_move"), (0xF0EC, "circle_set"), (0xF1E5, "colors_up"), (0xF21D, "colors_down"), (0xF255, "layer_bits"), (0xF263, "move_from"), (0xF27A, "hide_from"), (0xF2A2, "move_to"), (0xF2B6, "flip_side"),
        (0xF2E1, "flip"), (0xF2F1, "still"), (0xF30F, "hide"), (0xF31A, "hide_to"), (0xF33F, "target_pose"), (0xF347, "ally_pose"), (0xF377, "move"), (0xF476, "move_target"), (0xF491, "move_actor"), (0xF71D, "move_row"),
        (0xF7B3, "wait"), (0xF7BC, "loop"), (0xF7CF, "loop_targets"), (0xF7E6, "loop_art"), (0xF7FC, "loop_alive"), (0xF82F, "loop_end"), (0xF84B, "loop_end_art"), (0xF86D, "end_set"), (0xF89D, "at_start"),
        (0xF8B4, "start_other"), (0xF8E0, "aim_random"), (0xF980, "aim_back"), (0xF9E6, "aim"), (0xFA3D, "along_at"), (0xFA4B, "ally_go"), (0xFA90, "ally_come"), (0xFADB, "along_go"), (0xFB63, "boomerang"), (0xFBA8, "art"),
        (0xFBD7, "boomerang_aim"), (0xFC37, "priority"), (0xFC40, "flip_target"),
    ): R(e, "piece_" + f, "wr", peca, vezes=1000, passos=20000000, cobre={0xC1C873: [(0xC10000 | e, "80")]} | ({0xC1DDD9: [(0xC1DDD9, "80")]} if f in ("foe_back", "foe_jump") else {}))
    R(0x6C67, "polar", "wrv", com(peca, a=lambda k: k.v)); R(0x6C91, "aim", "wr", peca); R(0xD868, "wave", "wrv", com(peca, a=lambda k: k.v)); R(0xEB35, "colors_light", prep=lambda k: (par(k.w, 0x10, 2 * k.r.randrange(0xC0)), par(k.w, 0x12, k.r.randrange(1, 65))))
    K.rotina(0xC1FD00, "light_color", "wa", ret=K.U, saida=K.A16, larg="00", prep=lambda k: [par(k.w, 0x22 + 2 * i, k.r.randrange(32) << 5 * i) for i in range(3)])
    R(0xDEFE, "line_away", prep=na_peca); R(0xDFA0, "line_toward", prep=na_peca); R(0xE1FC, "line_ends", prep=peca); R(0xE7BA, "turn_amount", prep=na_peca); R(0xE7E8, "ally_aim", "wr", peca); R(0xF9A2, "piece_ends_near", prep=peca); R(0xF94E, "point_near", prep=peca, ret=K.B, saida=K.A8)
    for e, f in ((0xDCC8, "points_between"), (0xD8B1, "cut_clear")): K.rotina(0xC20000 | e, f, "w", larg="80", prep=com(peca, a=0))
    for e, f, a in ((0xD8DD, "cut_circle", "wr"), (0xDA6D, "cut_triangle", "w")): K.rotina(0xC20000 | e, f, a, larg="80", prep=com(peca, a=0), vezes=1000)
    # magitek_c1k.c: os comandos proprios de cada golpe
    for e, f in (
        (0xC9A5, "sound_hold"), (0xC9A9, "foe_behind"), (0xC9C1, "ground_still"), (0xC9C9, "at_target"), (0xC9F7, "sound_marked"), (0xCA09, "sound_middle"), (0xCA0F, "sound"), (0xCA24, "colors_ground_flash"), (0xCA29, "foe_back"),
        (0xCA38, "foe_up"), (0xCA3D, "foes_shift"), (0xCA61, "sprites_tone_zero"), (0xCA65, "sprites_darker"), (0xCA9D, "foes_hide"), (0xCAA1, "target_flip"), (0xCAB8, "skip_present"), (0xCABD, "skip_last"),
        (0xCAC2, "allies_left"), (0xCAC7, "allies_right"), (0xCACC, "sides_swap"), (0xCAD1, "swap_ends"), (0xCAD6, "lines_fan"), (0xCADB, "target_catch"), (0xCAE0, "target_drop"), (0xCAE5, "ride_near"), (0xCB1D, "art_ally"),
        (0xCB34, "colors_allies_back"), (0xCB43, "front_lines_flat"), (0xCB48, "skip_side"), (0xCB4D, "art_send"), (0xCB51, "quake_grow"), (0xCB56, "ground_hold"), (0xCB5A, "map_clear"), (0xCB5D, "jump_alone"), (0xCB61, "drift"),
        (0xCB6A, "pause_less"), (0xCB74, "target_mark"), (0xCBAC, "foot_down"), (0xCBB1, "foot_up"), (0xCBB6, "below_actor"), (0xCBC1, "below_target"), (0xCBD1, "summon"), (0xCBD6, "colors_summon_other"), (0xCBDB, "move_zero"),
        (0xCBE0, "colors_foes_random"), (0xCBE5, "screen_small"), (0xCBF5, "ride_x"), (0xCC1A, "ride_y"), (0xCC3F, "actor_status"), (0xCC93, "bands_middle"), (0xCC98, "turn_shrink"), (0xCCDF, "bob"), (0xCD03, "rain_clear"),
        (0xCD08, "rain_start"), (0xCD0D, "rain_step"), (0xCD12, "shutter"), (0xCD17, "circle_kind"), (0xCD1F, "port_window_front"), (0xCD28, "back_noise"), (0xCD72, "lines_fall"), (0xCDC4, "target_row"),
        (0xCDDF, "target_row_step"), (0xCE29, "drift_small"), (0xCE62, "flash"), (0xCE9A, "front_noise"), (0xCEF0, "at_actor"), (0xCF15, "art_first"), (0xCF1C, "from_triangle"), (0xCF45, "triangle_here"),
        (0xCF6A, "allies_present"), (0xCF7F, "colors_blow_random"), (0xCF8D, "foe_gone"), (0xCFAA, "mosaic"), (0xCFB9, "window_kind"), (0xCFC0, "port_window"), (0xCFCC, "copy_last"), (0xD00B, "lines_rise"), (0xD064, "port_turn"),
        (0xD06D, "turn_add"), (0xD0D3, "screen_mode"), (0xD0E0, "wait_wall"), (0xD126, "lines_kind"), (0xD12E, "chase_start"), (0xD18A, "target_colors_back"), (0xD1B0, "target_colors"), (0xD1DE, "bands_level"),
        (0xD1E6, "bands_blue"), (0xD24D, "screen_front"), (0xD256, "bands_none"), (0xD267, "foes_colors_same"), (0xD27A, "foes_colors_other"), (0xD28D, "colors_allies_copy"), (0xD2CC, "bands_rainbow_other"),
        (0xD2D2, "bands_rainbow"), (0xD33E, "go_flip"), (0xD361, "swing_small"), (0xD365, "swing"), (0xD38E, "colors_actor"), (0xD3AF, "aim_near"), (0xD3E4, "at"), (0xD423, "go_side"), (0xD43C, "colors_ground"),
        (0xD444, "colors_menu"), (0xD44C, "colors_blow"), (0xD454, "foes_dark_kind"), (0xD45C, "allies_priority"), (0xD48B, "foes_dark_wait"), (0xD493, "foes_dark_on"), (0xD49B, "front_lines_zero"), (0xD4AD, "back_lines_zero"),
        (0xD4BE, "back_lines_up"), (0xD4F2, "back_lines_fold"), (0xD54E, "hide_back"), (0xD56B, "front_lines_up"), (0xD59F, "front_lines_fold"), (0xD5FC, "lines_circle"), (0xD62E, "rise"), (0xD677, "colors_summon"),
        (0xD68E, "keep_zero"), (0xD698, "circle_here"), (0xD6BD, "target_status"), (0xD6E5, "target_imp"), (0xD727, "angle_random"), (0xD734, "angle_zero"), (0xD73E, "at_end"), (0xD753, "follow_first"), (0xD779, "aim_side"),
        (0xD79D, "foe_place"), (0xD7C4, "far_end"), (0xD7E3, "orbit_open"), (0xD82B, "orbit_eight"), (0xD879, "behind"), (0xD8EB, "along"), (0xD8F2, "spiral_center"), (0xD907, "spiral_start"), (0xD938, "orbit_start"),
        (0xD96E, "angles_random"), (0xD981, "side_keep"), (0xD995, "side_back"), (0xD9A9, "ally_home"), (0xD9BE, "end_ally"),
    ): X(e, "own_" + f, "wr", proprio, vezes=30 if f in ("summon", "target_imp") else 1000, cobre={0xC1C9A5: [(0xC10000 | e, "80")]})
    for e, f in (
        (0xC0B0, "magitek"), (0xC0B9, "person_mark"), (0xC0F2, "escape_no"), (0xC0F8, "ground_still"), (0xC115, "colors"), (0xC136, "person_art"), (0xC171, "music"), (0xC194, "ground"), (0xC1B3, "pose_ride"),
        (0xC1D6, "end_shift"), (0xC247, "pose_walk"), (0xC26A, "place"), (0xC2B7, "end_person"), (0xC303, "end_kept"), (0xC31E, "place_keep"), (0xC339, "place_back"), (0xC362, "settle"), (0xC39B, "face"),
    ): K.rotina(0xC20000 | e, "scene_" + f, "wr", larg="80", prep=com(proprio, a=0), vezes=10 if f == "ground" else 1000, passos=60000000, cobre={0xC2C0B0: [(0xC20000 | e, "80")]})
    R(0xC3FA, "figures_below", "wv", com(proprio, a=lambda k: k.v)); X(0x2469, "summon_load", "wr", vezes=20); X(0xBACA, "ground_fade_to", "wrv", com(golpe, v=lambda k: k.r.randrange(56)), vezes=10); R(0xD405, "battle_side", "w", proprio, ret=K.B, saida=K.A8); K.rotina(0xC2C0D2, "person_find", "wv", ret=K.B, saida=K.A8, larg="80", prep=com(proprio, a=lambda k: k.v))
    # magitek_c1l.c
    C = lambda e, f, args='w', prep=partida, **o: K.rotina(0xC20000 | e, f, args, larg='80', prep=com(prep, a=o.pop('a', 0)), passos=60000000, **o)
    for e, n in (
        (0xF836, 0x00), (0xF820, 0x01), (0xF82B, 0x02), (0xF7EF, 0x03), (0xF436, 0x04), (0xF812, 0x05), (0xF305, 0x06), (0xF2BF, 0x08), (0xF49C, 0x09), (0xF489, 0x0A), (0xF809, 0x0B), (0xF46B, 0x0C),
        (0xE9D6, 0x0D), (0xF7C7, 0x0E), (0xF741, 0x0F), (0xF6ED, 0x11), (0xF4CA, 0x12), (0xF7A1, 0x13), (0xF630, 0x14), (0xF58D, 0x15), (0xF763, 0x16), (0xF6D5, 0x17), (0xF6A4, 0x18), (0xF77D, 0x19),
        (0xF418, 0x1A), (0xF839, 0x1B), (0xF63E, 0x1C), (0xF8CA, 0x1D), (0xF392, 0x1E), (0xF35D, 0x1F), (0xF3B5, 0x20), (0xF60D, 0x21), (0xF5C1, 0x22), (0xF5A1, 0x23), (0xF2B9, 0x24), (0xF6C4, 0x25),
        (0xF83C, 0x26), (0xF847, 0x27), (0xF65B, 0x28), (0xF351, 0x29), (0xF3E9, 0x2A), (0xF795, 0x2B), (0xF3D9, 0x2C), (0xF59E, 0x2D), (0xF5F8, 0x2E), (0xF5D2, 0x2F), (0xF5A4, 0x30), (0xF3FB, 0x31),
        (0xF299, 0x32), (0xF289, 0x33), (0xF27B, 0x34), (0xF25D, 0x35), (0xF241, 0x36), (0xF231, 0x37), (0xF221, 0x38), (0xF211, 0x39), (0xF1FA, 0x3A), (0xF195, 0x3B), (0xF16B, 0x3C), (0xF14D, 0x3D),
        (0xF129, 0x3E), (0xF119, 0x3F), (0xF109, 0x40), (0xF0F9, 0x41), (0xF0DD, 0x42), (0xF0C1, 0x43), (0xF08E, 0x44), (0xF070, 0x45), (0xF020, 0x46), (0xF00F, 0x47), (0xEFFE, 0x48), (0xEFE3, 0x49),
        (0xEFD2, 0x4A), (0xEF7B, 0x4B), (0xEF67, 0x4C), (0xEF59, 0x4D), (0xEF4B, 0x4E), (0xEF48, 0x4F), (0xEF1F, 0x50), (0xEF1C, 0x51), (0xEF0A, 0x52), (0xEEF6, 0x53), (0xEEDE, 0x54), (0xEEBD, 0x55),
        (0xEEAC, 0x56), (0xEEA7, 0x57), (0xEE99, 0x58), (0xEE30, 0x59), (0xEE8D, 0x5A), (0xEE76, 0x5B), (0xEE0C, 0x5C), (0xEDFD, 0x5D), (0xEDF5, 0x5E), (0xEDAC, 0x5F), (0xEDA3, 0x60), (0xED8E, 0x61),
        (0xED6E, 0x62), (0xECF6, 0x63), (0xED62, 0x64), (0xEC52, 0x65), (0xEC4B, 0x66), (0xEC43, 0x67), (0xEC36, 0x68), (0xEC29, 0x69), (0xEC1C, 0x6A), (0xEBFE, 0x6B), (0xEBEE, 0x6C), (0xEBE1, 0x6D),
        (0xEBC2, 0x6E), (0xEBBC, 0x6F), (0xEB97, 0x70), (0xEB91, 0x71), (0xEB2C, 0x72), (0xEB87, 0x73), (0xEB4F, 0x74), (0xEB35, 0x75), (0xEB1D, 0x76), (0xEACB, 0x77), (0xEABD, 0x78), (0xEAA7, 0x79),
        (0xEA88, 0x7A), (0xEA71, 0x7B), (0xEA65, 0x7C), (0xEA43, 0x7D), (0xE9D7, 0x7E),
    ): C(e, 'start', 'wrk', k=n, vezes=250)
    X(0xAAA5, "target_now", "w", partida, vezes=1000)
    C(0xE8D0, "start", "wrv", com(partida, v=lambda k: 0xFF), a=0xFF, vezes=20)
    C(0xC027, "art_dots", "wvo", pontos, vezes=40, a=lambda k: k.v)
    C(0xFA4F, "cut_open"); C(0xFA70, "art_colors_back", "wr", grande); C(0xFA87, "art_colors_sprites", "wr", grande); C(0xF098, "pieces_from_target"); C(0xF1CA, "pieces_last_copy"); C(0xF02D, "turning_clear", vezes=40)
    C(0xF322, "foe_alone", "wrv", inimigo_so, vezes=40, a=lambda k: k.v); C(0xF66F, "pieces_spread_fit", "wrv", a=lambda k: k.v)
    for e, f in ((0x2400, "turning"), (0x240A, "turning_wide"), (0x2452, "back"), (0x2480, "sprites"), (0x24D1, "whole")): X(e, "art_" + f, "wro", alvo_so, vezes=29)
    X(0xC3A7, "figures_below_line", "wo", numeros); X(0xC3F1, "figures_below_target", "w", partida); X(0xB07E, "foe_map_other_empty", "wr", partida); R(0xB10D, "map_other_clear", "wru", partida)
    # magitek_c1m.c
    X(0xB399, "piece_clear", "w", uma_peca); X(0xC48E, "point_end", "wro", uma_peca, vezes=1000); X(0xC499, "point_start", "wro", uma_peca, vezes=1000); X(0xB2A4, "piece_build", "wr", uma_peca, vezes=1000)
    X(0xB23E, "pieces_target", "wro", uma_peca, vezes=1000); X(0xB208, "piece_actor", "wro", uma_peca, vezes=1000); X(0xAAEA, "pieces_layers", "wr", montado, vezes=1000); X(0xAE2F, "pieces_trim", "w", montado, vezes=1000)
    X(0xB13C, "blow_screen", "wr", montado, vezes=100); X(0xAC6B, "blow_build", "wr", montado, vezes=1000); X(0xB085, "blow_finish", "wr", montado, vezes=300); X(0xAF5A, "foes_dissolve", "wr", montado, vezes=20)
    R(0xB05F, "waves_slope", prep=numeros); R(0xB02D, "foe_colors_fade"); K.rotina(0xC1AC5B, "blow", "wr", larg="80", prep=com(ficha_pronta, a=0), vezes=1000, passos=200000000)
    # magitek_c1n.c
    L = lambda e, f, args="wr", prep=acao, vezes=200, **o: X(e, f, args, prep, vezes=vezes, **o)
    R(0xAB43, "blow_ready"); X(0xB1C4, "piece_alone", "wro", uma_peca, vezes=1000); X(0xBCBF, "spots_keep", "w", arma, vezes=1000); X(0xBD0B, "spots_back", "w", arma, vezes=1000); X(0xBD5A, "guards_place", "wr", arma, vezes=1000)
    L(0x9AA2, "actor_face", vezes=1000); L(0x99C3, "allies_return"); X(0x9D95, "weapon_load", "wrv", arma, vezes=300); X(0xC269, "weapon_kind", "wr", arma, vezes=1000); X(0xC3F5, "target_below", "w", arma, vezes=1000)
    R(0xAAC3, "crowd_first", "w", grupo); L(0x956E, "act_skip_part", "w"); L(0xAB76, "act_stand", "w"); L(0xA4B3, "act_number", prep=numero, vezes=1000); L(0xAC35, "maps_clear_send", vezes=20)
    G = lambda e, f, args="wr", prep=acao, vezes=100, **o: K.rotina(0xC10000 | e, f, args, larg="80", prep=com(prep, a=0), vezes=vezes, passos=600000000, **o)
    G(0xAB9F, "cast_glow"); G(0xABEB, "spell"); G(0xBECD, "swing", prep=lambda k: acao(k, 0)); G(0xB7F5, "blow_sheet", "wro", pronto); G(0xB890, "blow_list", "wrv", listado); G(0xB8A4, "gesture", "wrv", gesto); G(0xBBF7, "act_lands", ret=K.U, saida=K.CY)
    G(0x9147, "act_pose"); G(0xA79B, "act_crowd", prep=grupo); G(0xA98F, "act_volley", prep=grupo); G(0xB760, "act_command", vezes=300)
    for i, e, f in ((0x01, 0xBC41, "command_item"), (0x03, 0xBBE7, "command_morph"), (0x04, 0xBBDC, "command_revert"), (0x05, 0xBB87, "command_steal"), (0x06, 0xBBA5, "command_mug"), (0x07, 0xB98D, "command_sword"), (0x08, 0xB9C5, "command_throw"), (0x09, 0xBC13, "command_tool"), (0x0A, 0xB91A, "command_blitz"), (0x0B, 0xBAAA, "command_runic"), (0x0C, 0xB8E5, "command_lore"), (0x0D, 0xB9E8, "command_sketch"), (0x0E, 0xBB54, "command_control"), (0x0F, 0xB900, "command_slot"), (0x10, 0xBB2B, "command_rage"), (0x11, 0xBB76, "command_leap"), (0x13, 0xBB12, "command_dance"), (0x14, 0xB80A, "command_row"), (0x16, 0xB9F7, "command_jump"), (0x18, 0xBBED, "command_coins"), (0x1A, 0xBB62, "command_health"), (0x1B, 0xBB49, "command_shock"), (0x1C, 0xBA9C, "command_possess"), (0x1D, 0xB7C3, "command_magitek"), (0x20, 0xBB0A, "command_pose_38"), (0x21, 0xB7F1, "command_quake"), (0x22, 0xB7E9, "command_gesture_29"), (0x23, 0xBA8E, "command_gesture_35"), (0x24, 0xBA5F, "command_umaro"), (0x25, 0xBAB7, "command_gesture_37"), (0x26, 0xB955, "command_reels")):
        G(e, f, prep=lambda k, i=i: acao(k, i))
    G(0xB86B, "actor_out", "w"); G(0xBC35, "actor_begin")
    # magitek_c1o.c
    for e, f, a in ((0xC2E806, "foes_exchange", "w"), (0xC2E88E, "foes_flicker", "wr"), (0xC2E668, "foes_scene", "wr"), (0xC2E63D, "act_scene", "wr"), (0xC2A96B, "foes_rise", "wr")): K.rotina(e, f, a, larg="80", prep=com(cena, a=0), vezes=20 if f == "foes_rise" else 200, passos=600000000)
    for e, f, a in ((0xC19124, "show_begin", "w"), (0xC19137, "show_end", "wr"), (0xC1FF47, "scene_begin", "w"), (0xC1FF55, "scene_play", "wr"), (0xC1B884, "scene_blow", "wr"), (0xC125C1, "foes_send", "wr"), (0xC19275, "ground_fall", "wr"), (0xC19329, "act_formation", "wr"), (0xC1939C, "act_foes", "wr"), (0xC193E3, "foes_change", "wr"), (0xC101FB, "fight_frame", "wr"), (0xC10076, "allies_reset", "wr")): G(e & 0xFFFF, f, a, cena, vezes=20 if f == "ground_fall" else 100)
    G(0xFD67, "act_talk", prep=conversa)
    for e, f in ((0xC2BAE2, "talk_absent"), (0xC2BA4B, "talk_names")): K.rotina(e, f, "wr", larg="80", prep=com(conversa, a=0, y=1), db=0x7E, vezes=1000)
    G(0x9512, "acts_show", prep=lambda k: (acao(k, k.r.randrange(0x27)), k.w.__setitem__(0x2D72, 0xFF), k.w.__setitem__(0x628C, k.r.randrange(2))))
    # magitek_c1p.c
    K.rotina(0xC2D3D5, "console_setup", "w", larg="80", prep=com(acao, a=0), vezes=200); G(0x102A, "battle_open", prep=abertura, vezes=60); G(0x01EC, "ask_open", prep=abertura, vezes=60)
    G(0x0257, "ask_turn", "w", vitoria); G(0x024C, "ask_turn_drop", "w", vitoria); G(0x01CC, "ask_prize", "w", vitoria); G(0x0171, "ask_commands", prep=vitoria); G(0x0105, "menu_wait", prep=vitoria); G(0x0117, "ask_win", prep=vitoria); G(0x00AF, "ask_close", prep=vitoria); G(0x002D, "ask_change", prep=vitoria); G(0x0050, "ask_fade", prep=vitoria)
    G(0x0000, "ask", "wrv", pergunta, vezes=300); K.rotina(0xC26411, "ask_from_rules", "wrv", larg="80", prep=com(pergunta, a=lambda k: k.v), vezes=300, passos=600000000); K.rotina(0xC26828, "extra_load", "wr", vezes=5)
    # as mesmas rotinas vistas dos outros bancos
    X(0x24A5, "art_paced", "wro", alvo_so, vezes=29); X(0x24A9, "art_paced", "wro", alvo_so, vezes=29); G(0x25BD, "foes_send", prep=cena, vezes=20); X(0xAC67, "blow_build", "wr", montado, vezes=300); X(0xB1C0, "piece_alone", "wro", uma_peca, vezes=300)

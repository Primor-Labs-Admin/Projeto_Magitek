"""Rotinas das telas do menu (Item, Skills, Equip, Relic, Status...) comparadas com a ROM.

Mesmos sorteios de rotinas_menu.py, mais o que cada tela garante: lista com inicio
e fim, inventario com itens, personagem com equipamento que existe."""
from rotinas_menu import FICHA, TAM, par, rd, tela, tarefas, tarefa, grade, numero, casa, grupo_dedo, magia, salvo, config


def com(prep, **v):
    def f(k):
        prep(k)
        for l, x in v.items(): setattr(k, l, x(k) if callable(x) else x)
    return f

# codigo original de cada estado do menu (tabela em C3:01DB)
TABELA = (0x1D71, 0x1D7E, 0x1D8B, 0x1D94, 0x1A8A, 0x1DA4, 0x1DE8, 0x1AD6, 0x1EF7, 0x1B5B, 0x1FF4, 0x1C46, 0x21F5, 0x1C7D, 0x22C5, 0x240C,
          0x2453, 0x24A9, 0x2537, 0x1CA0, 0x2540, 0x1CE3, 0x259D, 0x25F4, 0x2741, 0x2779, 0x27E2, 0x288A, 0x28AA, 0x28BA, 0x28D3, 0x259D,
          0x1D03, 0x29C2, 0x1D51, 0x2A2A, 0xB466, 0xB49B, 0xB4BD, 0xB505, 0xB60E, 0xB616, 0xB676, 0xB752, 0x70E7, 0x7168, 0x720C, 0x7AE5,
          0x7B25, 0x7B25, 0x7B25, 0x2977, 0x293A, 0x1BB8, 0x9621, 0x1EB5, 0x1C32, 0x2966, 0x2A65, 0x2AAE, 0x2D1C, 0x2D78, 0x298E, 0xB437,
          0xB437, 0xB437, 0x631D, 0x633F, 0x7D1C, 0x7D1C, 0x7D1C, 0x42C2, 0x42DF, 0x46AD, 0x46AD, 0x46AD, 0x46CA, 0x58CE, 0xB437, 0xB437,
          0x3A00, 0x3A21, 0x1A0A, 0x19FB, 0x1A19, 0x9884, 0x98CF, 0x990F, 0x9E4B, 0x9EB8, 0x9FFD, 0xA097, 0xA10A, 0x652D, 0x89E6, 0x656C,
          0x65E8, 0x65E8, 0x4338, 0x4376, 0x8983, 0x36E7, 0x79FF, 0x79F0, 0x7A0E, 0x7A87, 0x63A7, 0x22B4, 0x9FB1, 0x1C1A, 0x1C26, 0x8A84,
          0x8A96, 0xACAA, 0xACDC, 0xA9F8, 0xAA25, 0xADB7, 0xAE0F, 0x1B35, 0xAD8A, 0x9E7D, 0x9E8B, 0x0000, 0x0000, 0x7131, 0x1BE5, 0x1BF3)
ARMAS, ESCUDOS, ELMOS, ROUPAS, RELIQUIAS, USO = range(6)
CLASSE = {1: ARMAS, 3: ESCUDOS, 4: ELMOS, 2: ROUPAS, 5: RELIQUIAS, 6: USO}
_itens = {}


def itens(rom):
    if not _itens:
        for c in range(6): _itens[c] = []
        for i in range(255):
            c = CLASSE.get(rom[0x185000 + 30 * i] & 7)
            if c is not None: _itens[c].append(i)
    return _itens


def ficha(k):
    """Alguem de verdade na tela ($28), com itens que existem, e casas de tarefa livres."""
    tarefas(k, 0x20); w, r = k.w, k.r; I = itens(k.rom)
    ids = r.sample(range(16), 4)
    for i in range(4): w[0x69 + i] = ids[i]; par(w, 0x6D + 2 * i, FICHA + TAM * ids[i])
    for i in r.sample(range(4), r.randrange(4)):
        if i != w[0x28]: w[0x69 + i] = 255; par(w, 0x6D + 2 * i, 0)
    for i in range(16):
        s = FICHA + TAM * i
        w[s] = i if i < 14 else r.randrange(14)
        w[s + 8] = r.randrange(1, 100)
        for j, c in enumerate((r.choice((ARMAS, ARMAS, ESCUDOS)), r.choice((ARMAS, ESCUDOS)), ELMOS, ROUPAS, RELIQUIAS, RELIQUIAS)): w[s + 0x1F + j] = 255 if r.random() < .25 else r.choice(I[c])
        for j in range(4): w[s + 0x16 + j] = r.choice((255, 0, 1, 2, 3, 7, 11, 0x11, 0x12, 0x13, r.randrange(0x20)))
        w[s + 0x1E] = r.choice((255, r.randrange(27)))
    s = rd(w, 0x6D + 2 * w[0x28]); par(w, 0x67, s)
    w[0x1D54] = w[0x1D54] & 0xF8 | r.randrange(6)
    w[0xC9] = r.randrange(16); w[0x2A] = r.randrange(6)
    for i in range(256):
        w[0x1869 + i] = r.choice((255, r.randrange(256), r.choice(I[r.randrange(6)]))); w[0x1969 + i] = r.choice((1, 2, 99, r.randrange(1, 100)))
    if r.random() < .5: w[0x11D8] = r.choice((0, 8, 0x10, 0x18, 0x20, 0x28))
    w[0x46] = r.choice((0, 6, r.randrange(256))); par(w, 0x9E89, 0x3849 + 2 * r.randrange(0x3000))
    lista(k)


def lista(k):
    """Cursor dentro de uma lista que rola: $4A primeira linha, $5C ultima, $5A linhas na tela."""
    w, r = k.w, k.r
    w[0x5A], w[0x5B], w[0x5C] = r.choice((8, 9, 10, 13)), r.choice((1, 2)), r.randrange(1, 120)
    w[0x4A] = r.choice((0, w[0x5C], r.randrange(w[0x5C] + 1))); w[0x49] = r.randrange(16)
    w[0x53], w[0x54] = w[0x5B], w[0x5A]; w[0x4D], w[0x4E] = r.randrange(w[0x53]), r.randrange(w[0x54]); w[0x51] = w[0x52] = 0
    w[0x4F], w[0x50] = w[0x4D], (w[0x4E] + w[0x4A]) & 255
    w[0x4B] = (w[0x50] * w[0x5B] + w[0x4D]) & 255
    w[0xE5], w[0xE6] = r.randrange(200), 2 * r.randrange(16)
    if r.random() < .5: par(w, 0x20, 0)
    w[0x0A] = r.choice((0, 0x10, 0x20, r.randrange(256))); w[0x0B] = r.choice((0, 1, 2, 4, 8, r.randrange(256)))
    w[0x08], w[0x09] = r.choice((0, 0x80, 0x10, 0x20)), r.choice((0, 0x80))
    w[0x5F] = r.randrange(4)


def casas(k):
    """Lista de casas do inventario em 7E:9D8A, contada em 7E:9D89."""
    ficha(k); w, r = k.w, k.r; n = r.choice((0, 1, 2, 8, 9, 10, 11, r.randrange(40)))
    w[0x9D89] = n; w[0x9D8A:0x9D93] = b"\xff" * 9
    for i, c in enumerate(r.sample(range(255), n)): w[0x9D8A + i] = c
    if n:
        w[0x4B] = r.randrange(n); w[0xE5] = r.randrange(n)
        for i in range(n):
            if w[0x1869 + w[0x9D8A + i]] == 255: w[0x1869 + w[0x9D8A + i]] = r.randrange(255)


def nomes(n):
    """Lista em 7E:9D89 com numeros menores que n, ou casas vazias."""
    def f(k):
        ficha(k); w, r = k.w, k.r
        for i in range(256): w[0x9D89 + i] = 255 if r.random() < .2 else r.randrange(n)
        for i in range(8): w[0xAB8D + i] = 255 if r.random() < .3 else r.randrange(54)
        w[0x5B] = 1 if n == 24 else 2; w[0x4A] = r.randrange(max(1, n // w[0x5B] - 7))
        w[0x99], w[0x4B] = r.randrange(n), r.randrange(n); w[0xE5] = r.randrange(54)
    return f


LISTAS = ((255, 1, 10), (54, 2, 8), (24, 1, 8), (255, 2, 8), (27, 2, 8), (255, 1, 9))   # quantos nomes, colunas e linhas na tela


def rola(k):
    """Uma das seis listas ($2A), parada em uma linha que existe."""
    w, r = k.w, k.r; t = r.randrange(6); n, col, lin = LISTAS[t]; nomes(n)(k)
    if t == 5: casas(k); n = max(w[0x9D89], 10)
    w[0x2A], w[0x5B], w[0x5A] = t, col, lin; w[0x5C] = max(1, (n + col - 1) // col - lin)
    w[0x4A] = r.choice((0, w[0x5C], r.randrange(w[0x5C] + 1))); w[0x50] = (w[0x4E] + w[0x4A]) & 255


def cheias(k):
    casas(k)
    if not k.w[0x9D89]: k.w[0x9D89] = 1; k.w[0x9D8A] = k.r.randrange(255)


def mostra(k):
    """Descricao larga em andamento: codigos em $9E89 ou texto apontado por $E7/$EB."""
    ficha(k)


def relogios(k):
    """Os quatro relogios do jogo, muitas vezes no fim da contagem."""
    tela(k)
    for i in range(4): k.w[0x1188 + 6 * i] = k.r.choice((0, 0x10, 0x20, 0x30, 0x80, k.r.randrange(256))); par(k.w, 0x1189 + 6 * i, k.r.choice((0, 0, 1, 256, k.r.randrange(65536))))


def pads(k):
    """Leitura do controle: relogios de repeticao pequenos."""
    tela(k); w, r = k.w, k.r
    for e in (0x225, 0x226, 0x227, 0x228): w[e] = r.choice((0, 1, 2, r.randrange(256)))
    for e in range(0x220, 0x224): w[e] = r.randrange(256)
    w[0x0C], w[0x0D] = r.choice((0, k.pad[0] & 255, r.randrange(256))), r.choice((0, k.pad[0] >> 8, r.randrange(256)))
    if r.random() < .3: par(w, 0xE0, rd(w, 6) & 0xFFF0)
    w[0x201] = r.randrange(4)
    if r.random() < .4: w[6] = 0x80


def quadro(k):
    """Um quadro do menu: copias pendentes pequenas e possiveis."""
    ficha(k); w, r = k.w, k.r; k.pad = [r.choice((0, 0x80, 0x100, r.randrange(65536))), 0]
    if r.random() < .5: par(w, 0x20, r.choice((0, 1, 2)))
    if r.random() < .5: w[0x46] &= 0xDF


def nomeacao(k):
    """Tela de nome aberta para a ficha apontada por $201."""
    ficha(k); w, r = k.w, k.r; s = FICHA + TAM * r.randrange(14)
    for i in range(16): w[FICHA + TAM * i + 1] = r.randrange(0x17)
    par(w, 0x201, s); par(w, 0x67, s); w[0x4A] = 0; w[0x4B] = r.randrange(70); w[0x28] = r.choice((0, 5, r.randrange(6)))
    n = r.choice((0, 5, 6, r.randrange(7))); w[s + 2:s + 8] = bytes(r.randrange(0x80, 0xC0) for _ in range(n)) + b"\xff" * (6 - n)


def grade_de(k, e, desce=False):
    """Cursor em uma casa que existe na grade do endereco `e`."""
    w, r = k.w, k.r; g = k.rom[0x30000 + e:0x30000 + e + 5]
    w[0x59], w[0x53], w[0x54], w[0x51], w[0x52] = g[0], g[3], g[4], 0, 0
    w[0x4D], w[0x4E] = r.randrange(g[3]), r.randrange(g[4]); w[0x4F], w[0x50] = w[0x4D], w[0x4E]
    w[0x4B] = w[0x4D] * g[4] + w[0x4E] if desce else w[0x4E] * g[3] + w[0x4D]


def grupos(k):
    """Escolha de grupos em andamento: cada personagem em uma casa so, e o dedo em uma delas."""
    ficha(k); w, r = k.w, k.r; n = r.choice((1, 2, 3)); casas_ = [255] * 0xA0
    w[0x201] = n | (0x80 if r.random() < .3 else 0); w[0x200] = r.choice((4, 4, r.randrange(10))); w[0x99] = r.choice((0, 0, r.randrange(max(1, n - 2)))); w[0x5D] = w[0x99]
    if r.random() < .5: par(w, 0x202, 0)
    for i in range(16): w[FICHA + TAM * i + 1] = r.randrange(0x16)
    ordem = r.sample(range(14), 14); soltos = ordem[:r.randrange(15)]; livres = [255] * 16
    for a, b in zip(r.sample(range(16), len(soltos)), soltos): livres[a] = b
    vagas = [(g, i) for g in range(n) for i in range(4)]; r.shuffle(vagas)
    casas_[:16] = livres; w[0x1850:0x1860] = bytes(r.choice((0, 0x20)) for _ in range(16))
    for q in soltos: w[0x1850 + q] |= 0x40
    por = {}
    for q, (g, i) in zip(ordem[len(soltos):], vagas):
        casas_[16 + 4 * g + i] = q; w[0x1850 + q] |= 0x40 | i << 3 | g + 1; por.setdefault(g, []).append((i, q))
    for g in range(n):
        for j, (i, q) in enumerate(sorted(por.get(g, []), key=lambda t: t[1])): casas_[0x30 + 16 * g + j] = q; casas_[0x38 + 16 * g + i] = q
    w[0x9D89:0x9E29] = bytes(casas_)
    w[0x9E51:0x9E51 + 0x2C] = bytes(16) + bytes((i // 4 + 1 if i < 4 * n else 0) for i in range(28))
    for i in range(0x2C): w[0xAC8D + i] = 255 if r.random() < .2 else 0
    def casa_():
        if r.random() < .5: return r.randrange(16), 0, 0
        g = r.randrange(n); return 4 * (g - w[0x99] if g >= w[0x99] else 0) + r.randrange(4), 0x10, 4 * w[0x99]
    w[0x28], w[0x49], w[0x5B] = casa_()
    if r.random() < .5: grade_de(k, 0x74BE); w[0x4A] = w[0x5A] = 0
    else: grade_de(k, {1: 0x74E3, 2: 0x74F0}.get(n, 0x7505), True); w[0x4A], w[0x5A] = 0x10, 4 * w[0x99]
    if r.random() < .3: w[0x28], w[0x49], w[0x5B] = w[0x4B], w[0x4A], w[0x5A]
    w[0x5E] = r.randrange(8); w[0x90] = r.choice((0, 0x10)); w[0x8D] = 4 * w[0x99] if w[0x90] else 0; w[0x8E], w[0x8F] = r.randrange(4), r.randrange(2)
    w[0x79], w[0x7A], w[0x7B] = w[0x59], w[0x53], w[0x54]; w[0xE6] = r.randrange(1, 8)
    w[0x0B] = r.choice((0, 0, 1, 2, 4, 8))


def loja(k):
    """Loja $201 aberta: precos, quantos se tem, dinheiro e o dedo em um item a venda."""
    ficha(k); w, r = k.w, k.r; n = w[0x201] = r.randrange(86); t = k.rom[0x47AC0 + 9 * n:0x47AC9 + 9 * n]
    par(w, 0x67, 9 * n); w[0x202] = r.choice((0, 4, 6, 8, r.randrange(16))); par(w, 0x1EDC, r.randrange(65536)); w[0x9D89:0x9D91] = t[1:]
    venda = [i for i in range(8) if t[1 + i] != 255]; w[0x4B] = w[0x4E] = r.choice(venda); w[0x4D] = 0; w[0x59], w[0x53], w[0x54] = 0x80, 1, len(venda)
    for i in range(8): par(w, 0x9F09 + 2 * i, r.choice((1, 100, r.randrange(65536)))); w[0x9DC9 + i] = r.choice((0, 0, 1, 98, 99, r.randrange(100)))
    w[0x64], w[0x65] = w[0x9DC9 + w[0x4B]], r.choice((0, 0, 1, 2)); w[0x69] = w[0x64] + w[0x65]; w[0x6A] = (99 - w[0x69]) & 255
    w[0x28] = r.choice((1, 1, 2, 9, 10, 11, 12, max(1, w[0x64]), max(1, w[0x6A] & 0x7F), r.randrange(1, 100)))
    ouro = r.choice((0, 100, 65535, 9999999, r.randrange(10000000))); w[0x1860:0x1863] = ouro.to_bytes(3, "little")
    gente = r.sample(range(14), r.randrange(15)); w[0x9E09:0x9E19] = bytes(gente) + b"\xff" * (16 - len(gente))
    for i, q in enumerate(r.sample(range(14), 4)): w[0x9E01 + i] = r.choice((255, q))
    par(w, 0x9E89, 0x3849 + 2 * r.randrange(0x3000))
    for i in range(128): w[0xAA8D + i] = r.randrange(5)
    w[0x0B] = r.choice((0, 0, 1, 2, 4, 8)); w[0x49] = r.randrange(16)


def bolsa(k):
    """Loja vendendo: o dedo em uma linha do inventario."""
    loja(k); lista(k); w, r = k.w, k.r; w[0x5A], w[0x5B], w[0x5C] = 10, 1, 0xF5; w[0x59], w[0x53], w[0x54] = 1, 1, 10
    w[0x4A] = r.randrange(0xF5); w[0x4E] = r.randrange(10); w[0x4D] = 0; w[0x4B] = (w[0x4A] + w[0x4E]) & 255
    w[0x64] = w[0x1969 + w[0x4B]]; w[0x28] = r.choice((1, 1, 2, 9, 10, 11, w[0x64], r.randrange(1, w[0x64] + 1))); w[0x0A] = r.choice((0, 0, 0x10, 0x20)); w[0x0B] = r.choice((0, 0, 1, 2, 4, 8))


def registra_lojas(K, R, estado):
    A16 = K.A16
    # nomes
    R(0xC365E8, "letter_put", "wr", prep=com(nomeacao, a=0)); R(0xC36621, "letter_first", prep=nomeacao); R(0xC3683C, "naming_hdma", "wr")
    for i in (0, 1): R(0xC365E8, "letter_erase", "wk", k=i, prep=com(nomeacao, a=1 if i else 0xFF))
    for e, f in ((0x6705, "naming_draw"), (0x6771, "naming_portrait"), (0x678C, "naming_colors"), (0x66D8, "naming_portrait_add")): R(0xC30000 | e, f, "wr", prep=nomeacao)
    R(0xC365C2, "naming_finish", prep=nomeacao)
    # grupos
    for e, f in ((0x7296, "parties_finish"), (0x72F8, "cells_swap"), (0x73DB, "finger_to_parties"), (0x744C, "finger_to_free"), (0x7415, "parties_finger"), (0x7522, "parties_draw"), (0x7562, "parties_title"), (0x7572, "parties_windows"),
                 (0x75B8, "pointed_show"), (0x7613, "parties_refresh"), (0x762A, "parties_start"), (0x7677, "parties_show"), (0x7683, "free_walkers"), (0x76EA, "party_lists"), (0x7738, "party_cells"), (0x7853, "party_walkers"),
                 (0x790C, "party_locks"), (0x793F, "pointed_portrait_add"), (0x7953, "pointed_sheet"), (0x7C2F, "pointed_picture"), (0x7CAE, "pointed_colors")): R(0xC30000 | e, f, "wr", prep=grupos)
    for e, f in ((0x75C5, "parties_hdma"), (0x7802, "party_numbers"), (0x79AC, "pointed_clear")): R(0xC30000 | e, f, prep=grupos)
    R(0xC371B9, "parties_move", "wr", ret=K.U, saida=K.CY, prep=grupos); R(0xC375F7, "parties_count", "wro", prep=com(grupos, x=lambda k: 0x3849 + 2 * k.r.randrange(0x400)))
    # lojas
    for e, f in ((0xB8C4, "shop_draw"), (0xB95A, "shop_top"), (0xC2E1, "shop_labels"), (0xB986, "goods_draw"), (0xBC84, "good_owned_draw"), (0xBC87, "owned_draw"), (0xBCFD, "goods_compare"), (0xC09A, "shop_walkers_add"),
                 (0xC109, "shop_people"), (0xBBC0, "amount_draw"), (0xBBAE, "buy_amount"), (0xBAA5, "amount_screen"), (0xBABA, "buy_screen"), (0xB7E6, "buy_choose"), (0xB760, "shop_back"), (0xB5B7, "buy")): R(0xC30000 | e, f, "wr", prep=loja)
    for e, f in ((0xC018, "shop_hdma"), (0xB94E, "shop_clear"), (0xBC57, "goods_owned"), (0xBC92, "good_owned"), (0xC1CC, "shop_party"), (0xC23B, "shop_arrows_add"), (0xBB53, "buy_total"), (0xB86D, "amount_show"), (0xB82F, "buy_room")): R(0xC30000 | e, f, prep=loja)
    for e, f in ((0xBB65, "sell_total"), (0xBBB7, "sell_amount"), (0xBC9D, "bag_owned_draw"), (0xBBE0, "bag_open"), (0xB708, "sell")): R(0xC30000 | e, f, "wr", prep=bolsa)
    R(0xC3BFD3, "shop_title", "wr", prep=com(loja, a=0))
    R(0xC3BAD3, "sell_screen", "wr", prep=com(bolsa, w=lambda k: (par(k.w, 0x9E89, 0x7A0F), k.w)[1]))
    vendido = com(loja, a=0, v=lambda k: k.r.choice((255, k.r.randrange(256), k.w[0x9D89 + k.w[0x4B]])))
    for e, f in ((0xC068, "good_letters"), (0xBF69, "worn_draw"), (0xBAF8, "good_power")): R(0xC30000 | e, f, "wrv", prep=vendido)
    R(0xC3BA2C, "shop_price", "wra", ret=K.W, saida=A16, larg="00", prep=com(loja, w=lambda k: (par(k.w, 0x67, k.r.choice([rd(k.w, 0x67)] + [x for x in k.r.sample(range(0x8000), 4) if k.rom[0x47AC0 + x] & 0x38 != 0x38])), k.w)[1]), cobre={0xC3BA4F: [(0xC30000 | e, "00") for e in (0xBA4F, 0xBA55, 0xBA56, 0xBA58, 0xBA5A, 0xBA76, 0xBA92)]})
    R(0xC3BCAE, "shop_verdict", "wr", ret=K.B, saida=K.A8, prep=com(loja, w=lambda k: (k.w.__setitem__(0xE0, k.r.randrange(max(1, 14 - k.w[0x9E09:0x9E17].count(255)))), k.w)[1]))
    na = lambda prep, e: com(prep, w=lambda k: (grade_de(k, e), k.w)[1])
    estado(0x5D, nomeacao); estado(0x5F, na(nomeacao, 0x6647)); estado(0x25, na(loja, 0xB895))
    for n in (0x2C, 0x2D, 0x2E, 0x66, 0x67, 0x68, 0x69, 0x7D): estado(n, grupos)
    for n in (0x24, 0x26, 0x27, 0x28): estado(n, loja)
    for n in (0x29, 0x2A, 0x2B): estado(n, bolsa)
    def de_loja(k):
        g = k.x; v = k.v; loja(k); w, r = k.w, k.r; w[0x2D] = g; w[0x35C9 + g] = r.randrange(max(1, w[0x9E09:0x9E17].count(255) and 14 - w[0x9E09:0x9E17].count(255))); w[0x47] = r.choice((0, 1, 1, 9, r.randrange(256)))
        w[0x3649 + g] = v // 2; par(w, 0x34CA + g, 0xEBCD if k.t["end"] == 0xC3C253 else rd(k.rom, 0x18E917 + 2 * r.randrange(14))); w[0x35CA + g] = 0xD8
    def de_grupo(k):
        g = k.x; v = k.v; grupos(k); w, r = k.w, k.r; w[0x2D] = g; w[0x35C9 + g] = r.choice((255, r.randrange(14))); w[0x47] = r.choice((0, 1, 1, 7, r.randrange(256))); w[0x3649 + g] = v // 2; w[0x99] = r.choice((0, 1, 255)); w[0x28] = r.randrange(6)
    for e, passos, prep in ((0x68A3, 2, de_grupo), (0x7A19, 2, de_grupo), (0x7A5F, 2, de_grupo), (0x7B42, 6, de_grupo), (0xC141, 2, de_loja), (0xC253, 2, de_loja)):
        K.ROTINAS.append(dict(end=0xC30000 | e, func="task", args="wrKv", ret=K.U, saida=K.CY, larg="80", prep=com(tarefa(passos), a=lambda k: k.v, w=lambda k, p=prep: (p(k), k.w)[1]), k=e, bloco=None, cobre={}, db=0x7E, vezes=None, tela=True))

def principal(k):
    """Menu principal aberto, com o dedo em alguem que existe."""
    ficha(k); w, r = k.w, k.r
    if r.random() < .5: w[0x1188] = r.choice((0, 0x10, 0x20))
    w[0xB4] = r.choice((0, 0, w[0xB4])); grupo_dedo(k)
    for i in range(4):
        vazio = not rd(w, 0x85 + 2 * i); w[0x69 + i] = 255 if vazio else (rd(w, 0x6D + 2 * i) - FICHA) // TAM if rd(w, 0x6D + 2 * i) else r.randrange(16)
        par(w, 0x6D + 2 * i, 0 if vazio else FICHA + TAM * w[0x69 + i])
    gente = [i for i in range(4) if w[0x69 + i] != 255]; w[0x4B] = r.choice(gente); w[0x28] = r.choice(gente); w[0x5E] = r.choice(gente); w[0x5F] = r.choice(gente)
    w[0x4E] = w[0x4B]; w[0x22] = r.choice((0, 12, 24)); w[0x25] = r.randrange(6)


def comandos(k):
    """Alguem ($64) arrumando os quatro comandos."""
    principal(k); w, r = k.w, k.r; w[0x64] = w[0x28]; w[0x28] = r.randrange(4); par(w, 0x67, rd(w, 0x6D + 2 * w[0x64]))
    w[0x4B] = w[0x4E] = r.randrange(4); w[0x4D] = 0; w[0x59], w[0x53], w[0x54] = 0x80, 1, 4; w[0x51] = w[0x52] = 0


def na_lista(e, t, dados=None):
    """Lista $2A = t aberta, na grade do endereco `e`."""
    n, col, lin = LISTAS[t]
    def f(k):
        (dados or nomes(n))(k); w, r = k.w, k.r; grade_de(k, e); w[0x2A], w[0x5A], w[0x5B] = t, lin, col
        w[0x5C] = max(1, (n + col - 1) // col - lin); w[0x4A] = r.choice((0, w[0x5C], r.randrange(w[0x5C] + 1))); w[0x50] = (w[0x4E] + w[0x4A]) & 255
        w[0x4B] = (w[0x50] * col + w[0x4D]) & 255; w[0x5E] = r.randrange(7); w[0x5F] = r.randrange(16)
        for i in range(256): w[0x9E09 + i] = r.choice((0x20, 0x28)) if t == 1 else w[0x9E09 + i]
    return f


def arquivos(k):
    """Telas de save: arquivos que existem ou nao, e o cursor em um deles."""
    salvo(k); w, r = k.w, k.r
    w[0xAA71:0xAA7D] = bytes(r.choice((255, r.randrange(0x17))) for _ in range(12))
    for i in range(3):
        if r.random() < .4: par(w, 0x91 + 2 * i, 0)
    w[0x9E], w[0x9F] = r.choice((4, 0xFF)), r.choice((4, 0xFF)); w[0x66] = r.randrange(1, 4); w[0x224] = r.randrange(1, 4); k.sram[0x1FF0] = r.randrange(1, 4)


def alvo(k):
    """Item da casa $28 pronto para usar em $4B, com o menu do grupo aberto."""
    ficha(k); w, r = k.w, k.r; I = itens(k.rom); i = r.choice([j for j in range(4) if w[0x69 + j] != 255]); w[0x4B] = w[0x4E] = i; w[0x4D] = 0
    w[0x59], w[0x53], w[0x54] = 0x80, 1, 4; w[0x51] = w[0x52] = 0; w[0x80:0x8D] = k.rom[0x33042:0x3304F]
    for j in range(4):
        if w[0x69 + j] == 255: w[0x85 + 2 * j] = 0
    w[0x28] = r.randrange(256); w[0x1869 + w[0x28]] = r.choice((0xE7, r.choice(I[USO]))); par(w, 0x9E89, 0x790B); w[0x9E8E] = 0
    k.y = rd(w, 0x6D + 2 * i); w[k.y + 0x14] = r.choice((0, 0, 0x80, 0x40, 1, 4, 0x20))


def alvo_magia(k):
    """Magia escolhida em Skills e o dedo em alguem do grupo."""
    magia(k); w, r = k.w, k.r; w[0x59], w[0x53], w[0x54], w[0x4D] = 0x80, 1, 4, 0; w[0x51] = w[0x52] = 0; w[0x4E] = w[0x5F] = w[0x4B]
    w[0x80:0x8D] = k.rom[0x33042:0x3304F]
    for j in range(4):
        if w[0x69 + j] == 255: w[0x85 + 2 * j] = 0


def coliseu(k):
    """Coliseu: aposta que existe em $205, grupo com fichas e o dedo em uma casa."""
    ficha(k); w, r = k.w, k.r; w[0x205] = r.choice((0x29, r.randrange(255))); grade_de(k, 0xB332); w[0x201] = r.choice((0, 0, 1))
    if r.random() < .5: w[0x1EBD] |= 0x80
    w[FICHA + TAM * r.randrange(16)] = 3
    if r.random() < .3: w[rd(w, 0x6D + 2 * r.randrange(4)) + 0x14 or 0x1614] |= 0x20
    w[0x206], w[0x207], w[0x209] = r.randrange(256), r.randrange(255), r.choice((0, 1)); w[0xE1], w[0xE2] = r.randrange(256), r.randrange(256)
    w[0x99] = r.choice((8, 32)); par(w, 0x91, 0x3849 + 2 * r.randrange(0x200))
    n = r.randrange(33); w[0x9D89:0x9DA9] = bytes(r.choice((0, r.randrange(256))) if i >= n else 0 for i in range(32)); w[0xF8] = r.choice((0x7E, r.randrange(256)))


def ordem(k):
    """Ordem da batalha final em andamento: $4A ja escolhidos."""
    ficha(k); w, r = k.w, k.r; grade_de(k, 0xAC63)
    for i in range(16): w[0x1850 + i] = r.choice((0, 0x40, 0x41, 0x41, 0x43)); w[FICHA + TAM * i] = r.choice((i, r.randrange(20)))
    if sum(1 for i in range(16) if w[0x1850 + i] & 0x47 > 0x40) > 12: w[0x1850:0x1854] = bytes(4)
    n = r.choice((12, r.randrange(1, 13))); gente = r.sample(range(16), n); w[0x9D89:0x9D99] = b"\xff" + bytes(gente) + b"\xff" * (15 - n)
    q = w[0x4A] = r.choice((0, n, n - 1, r.randrange(n + 1))); pegos = r.sample(range(n), q)
    for i in range(12): w[0xAA8D + i] = 0x28 if i in pegos else 0x20; w[0x205 + i] = gente[pegos[i]] if i < q else 255


def comprimido(k):
    """Um dos tres pacotes do cenario do coliseu."""
    tela(k); e = k.r.choice((0x27168C, 0x271692, 0x27187A)); k.w[0xF3:0xF6] = k.rom[e:e + 2] + (b"\xe7" if e == 0x27187A else k.rom[e + 2:e + 3]); x = k.r.choice((0xB68D, 0x10000)); par(k.w, 0xF6, x); k.w[0xF8] = 0x7E + (x >> 16)


def visita(tipos, passeio):
    """O campo pede uma tela em $200, o jogador aperta `passeio` botoes ao acaso e depois insiste no que fecha a tela."""
    def f(k):
        coliseu(k); w, r = k.w, k.r; t = w[0x200] = r.choice(tipos); w[0x201] = r.choice((0, 1, 2)); w[0x202] = w[0x203] = 0; w[0x22B:0x236] = bytes(11)
        w[0x1D50:0x1D54] = b"\x12\x34\x56\x06"; w[0x1D4D] = r.randrange(6) | r.randrange(6) << 4; w[0x1D54] = r.randrange(6)   # botoes e Config como o jogo grava
        w[0x1850:0x1860] = bytes(16); w[0x1A6D] = 1
        for i, q in enumerate(r.sample(range(14), r.randrange(1, 5))): w[0x1850 + q] = 0x41 | i << 3 | r.choice((0, 0x20))
        if t == 4: w[0x201] = 1
        if t == 3: w[0x201] = r.randrange(86); w[0x202] = r.choice((0, 4, 6))
        if t == 1: par(w, 0x201, FICHA + TAM * r.randrange(14))
        for i in range(16): w[FICHA + TAM * i + 2:FICHA + TAM * i + 8] = bytes(r.randrange(0x80, 0xC0) for _ in range(6))
        if t == 7: w[0x1869:0x1969] = bytes(r.randrange(255) for _ in range(256))
        fim = {1: 0x1000, 2: 0x80, 4: 0x1000, 5: 0x1000, 6: 0x1000, 8: 0x1000}.get(t, 0x8000); l = []
        if r.random() < .5: k.sram = bytearray(0x2000)
        else: guarda = bytes(w); salvo(k); w[:] = guarda; k.sram[0x1FF0] = r.randrange(4); par(k.sram, 0x1FF8, 0xE41B); [par(k.sram, 0xA00 * i + 0x9FE, sum(k.sram[0xA00 * i:0xA00 * i + 0x9FE])) for i in range(3)]
        for i in r.sample(range(256), 40): w[0x1869 + i] = 0xE7
        for _ in range(passeio): l += [r.choice((0x40, 0x100, 0x200, 0x400, 0x800, 0x20) if t == 4 else (0x80, 0x80, 0x8000, 0x100, 0x200, 0x400, 0x400, 0x800, 0x40, 0x4000, 0x10, 0x20)), 0]
        k.roteiro = l + ([0x80, 0, 0x100, 0] if t == 7 else [0x80, 0, 0x1000, 0] if t == 1 else [0x8000, 0, 0x1000, 0] if not t else [fim, 0, 0, 0])
    return f


def registra_menu(K, R, estado):
    """Os estados do menu principal, a ordem dos comandos, os controles, o laco e a entrada."""
    na = lambda prep, e: com(prep, w=lambda k: (grade_de(k, e), k.w)[1])
    opcoes = lambda prep: com(prep, w=lambda k: (k.w.__setitem__(slice(0x232, 0x236), bytes((k.r.randrange(2), k.r.randrange(4), k.r.randrange(3), 0))), k.w)[1])
    for n in (0, 1, 2, 3, 7, 9, 0x0D, 0x12, 0x34, 0x47, 0x49, 0x4A, 0x4B, 0x50, 0x51, 0x5E, 0x64, 0x65, 0x6F, 0x77): estado(n, ficha)
    for n in (5, 6, 0x0F, 0x10, 0x11, 0x37): estado(n, principal)
    for n in (4, 0x3A, 0x3C): estado(n, com(magia, w=lambda k: (k.w.__setitem__(0x1D54, k.w[0x1D54] & 0xF8 | k.r.randrange(6)), k.w)[1]))
    for n in (0x3B, 0x3D): estado(n, alvo_magia)
    for n in (0x62, 0x63): estado(n, comandos)
    for n in (8, 0x19): estado(n, opcoes(na_lista(0x7D2B, 0)))
    for n, t, e in ((0x1A, 1, 0x4BA9), (0x1B, 2, 0x4C03), (0x1D, 3, 0x4C5B), (0x1E, 4, 0x4C27)): estado(n, na_lista(e, t))
    for n, q in ((0x1C, 8), (0x33, 8), (0x3E, 8)): estado(n, na(nomes(q), 0x4BDF))
    estado(0x0A, na(com(ficha, w=lambda k: ([k.w.__setitem__(0x79 + i, k.r.choice((0x20, 0x20, 0x24))) for i in range(7)], k.w)[1]), 0x4B6F))
    estado(0x0E, com(config, w=lambda k: (k.w.__setitem__(0x0B, k.r.choice((0, 0, 1, 2, 4, 8))), grade_de(k, 0x388D if k.w[0x4A] else 0x3867), k.w)[2]))
    for n in (0x13, 0x15, 0x20, 0x22, 0x52, 0x53, 0x54): estado(n, arquivos)
    estado(0x14, na(arquivos, 0x15B3)); estado(0x21, na(arquivos, 0x15C7))
    for n in (0x16, 0x1F, 0x23): estado(n, na(arquivos, 0x15E3))
    estado(0x17, na(opcoes(nomes(20)), 0x7D98)); estado(0x18, na(opcoes(nomes(20)), 0x7D53))
    estado(0x48, na(lambda k: (principal if k.r.random() < .7 else ficha)(k), 0x45C5)); estado(0x4C, na(lambda k: (principal if k.r.random() < .7 else ficha)(k), 0x48E6)); estado(0x70, alvo)
    estado(0x4D, na(com(nomes(27), w=lambda k: (k.w.__setitem__(0x99, k.r.randrange(27)), k.w.__setitem__(0xAB8D, k.r.randrange(27)), k.w.__setitem__(0xAB93, k.r.choice((255, k.r.randrange(17)))), k.w)[3]), 0x598C))
    # casas da tabela de estados que sobraram do original
    R(0xC37D1C, "cursor_grid", "wrK", k=0x7D2B, prep=grade, bloco=0xC319FB)
    R(0xC37AE5, "corner_portrait_add", "wr", prep=grupos, bloco=0xC319FB)
    R(0xC37B25, "places_put", prep=com(grupos, x=0, w=lambda k: (k.w.__setitem__(slice(0xE7, 0xEA), b"\x00\xa0\x7e"), k.w)[1]), bloco=0xC319FB)
    R(0xC3A1C3, "relic_worn_describe", "wr", cobre={0xC3A187: [(0xC3A1C3, "80")]})
    def letras(k):
        ficha(k); x, y = k.x, k.y = 0x3849 + 2 * k.r.randrange(0x2C00), k.r.randrange(0xE000); par(k.w, 0xE7, y); k.w[0xE9] = 0xD8; k.w[0xE5] = 7
    R(0xC367BF, "alphabet", "wrou", prep=letras)
    # ordem da batalha final e coliseu
    for e, f, args in ((0xAAFD, "order_clear", "w"), (0xAB4D, "order_people", "wr"), (0xAB89, "order_left", "wr"), (0xABB4, "order_right", "wr"), (0xAC19, "order_numbers", "wr"), (0xAB13, "order_draw", "wr"), (0xAAB2, "order_take", "w"), (0xAACA, "order_fill", "w")): R(0xC30000 | e, f, args, prep=com(ordem, w=lambda k: (k.w.__setitem__(0x4A, min(k.w[0x4A], 11)), k.w)[1]) if f == "order_take" else ordem)
    estado(0x73, ordem); estado(0x74, ordem)
    R(0xC3AD27, "bet_draw", "wr", prep=na_lista(0x7D2B, 0)); estado(0x71, opcoes(coliseu)); estado(0x72, na_lista(0x7D2B, 0))
    for e, f, args in ((0xB22C, "match_find", "wr"), (0xB033, "monster_place", "wr"), (0xB15A, "monster_palette", "wr"), (0xAF46, "monster_load", "wr"), (0xAF00, "monster_map", "w"), (0xAE93, "shadow_check", "w"), (0xAED9, "shadow_name", "wr"),
                       (0xAEA7, "shadow_draw", "wr"), (0xB24D, "bet_name", "wr"), (0xB255, "prize_name", "wr"), (0xB28D, "monster_name", "wr"), (0xAE34, "arena_draw", "wr"), (0xB34B, "arena_scene", "wr"), (0x6A66, "arena_load", "wr")): R(0xC30000 | e, f, args, prep=coliseu, vezes=200 if e in (0xB34B, 0x6A66) else None)
    for i, e in enumerate((0xB17D, 0xB197, 0xB1B1, 0xB1CB)): R(0xC30000 | e, "fighter_line", "wrk", k=i, prep=coliseu)
    estado(0x75, coliseu); estado(0x76, coliseu)
    K.rotina(0xC2FF6D, "unpack", "wr", larg="80", prep=comprimido, db=0, vezes=60)
    for e, passos in ((0xB2A5, 1), (0xB2F3, 2)):
        K.ROTINAS.append(dict(end=0xC30000 | e, func="task", args="wrKv", ret=K.U, saida=K.CY, larg="80", prep=com(tarefa(passos), a=lambda k: k.v, w=lambda k: ([f(k) for f in (lambda k: (setattr(k, "g", (k.x, k.v)), coliseu(k), setattr(k, "x", k.g[0]), setattr(k, "v", k.g[1]), k.w.__setitem__(0x2D, k.x), k.w.__setitem__(0x3649 + k.x, k.v // 2)),)], k.w)[1]), k=e, bloco=None, cobre={}, db=0x7E, vezes=None, tela=True))
    # laco e entrada
    def fechando(k):
        ficha(k); k.w[0x26], k.w[0x27] = k.r.choice(((2, 255), (2, 255), (255, 0), (0, 255))); par(k.w, 0x20, k.r.randrange(1, 5)); k.pad = [k.r.choice((0, 0x8000, 0x80)), 0]
    R(0xC301BA, "menu_run", "wr", prep=fechando, vezes=60)
    R(0xC300F8, "menu_setup", "wr", prep=visita((0, 1, 2, 3, 4, 5, 6, 7, 8), 0), vezes=60)
    R(0xC3001B, "menu", "wr", prep=visita((0, 0, 0, 1, 2, 3, 4, 7, 8), 100), vezes=400, passos=60000000,
      cobre={0xC300DD: [(0xC300DD, "80")], 0xC3011A: [(e, "80") for e in (0xC3011A, 0xC30121, 0xC3012B, 0xC30152, 0xC30166, 0xC3016F, 0xC301B3)], 0xC30138: [(0xC30138, "80")], 0xC3019F: [(0xC3019F, "80")]})


def registra(K):
    def R(end, func, args="w", ret=None, saida=None, prep=ficha, larg="80", **outros):
        K.rotina(end, func, args, ret, saida, larg=larg, prep=prep, db=0, **outros)
    X8, CY, A16, Y16 = K.X8, K.CY, K.A16, (lambda q: q.y)
    TIL = lambda k: 0x3849 + 2 * k.r.randrange(0x3000)
    # controle e quadro
    K.rotina(0xC0BB24, "timers", "w", larg="80", prep=relogios, db=0); K.rotina(0xC00015, "timers", "w", larg="80", prep=relogios, db=0)
    R(0xC3A424, "pad_reset", prep=pads); R(0xC3A5C4, "buttons_custom", prep=pads); R(0xC3A5D1, "buttons_default", prep=pads)
    R(0xC3A445, "pad_battle", "wr", prep=pads); R(0xC3A46E, "pad_menu", "wr", prep=pads); R(0xC3A47A, "pad_plain", "wr", prep=pads)
    R(0xC3A483, "pad_state", "wro", prep=com(pads, x=lambda k: k.pad[0])); R(0xC3A4BD, "pad_repeat", prep=pads); R(0xC3A4F6, "pad_repeat_confirm", prep=pads)
    R(0xC3A541, "pad_actions", "wr", larg="00", prep=pads); R(0xC3A581, "pad_action", "wry", larg="00", prep=com(pads, y=lambda k: k.r.randrange(4)))
    R(0xC31368, "frame_wait", prep=quadro); R(0xC3134D, "frame", "wr", prep=quadro); R(0xC33541, "screen_start", prep=quadro)
    # letras largas da descricao
    R(0xC3A5DE, "glyphs_clear", "wK", k=0x240); R(0xC3B437, "glyphs_clear", "wo", bloco=0xC319FB, prep=com(ficha, x=lambda k: 2 * k.r.randrange(1, 0x200), w=lambda k: (par(k.w, 0xF3, k.x), k.w)[1])); R(0xC3A600, "glyphs_queue", "wu"); R(0xC3A5F6, "glyphs_send", "wu"); R(0xC3A991, "description_queue")
    R(0xC3A8B1, "glyph", "wrv", prep=com(ficha, w=lambda k: (k.w.__setitem__(0x8E, 0), par(k.w, 0xED, 0), par(k.w, 0xEB, 0), k.w)[3]), cobre={0xC3A96F: [(0xC30000 | e, "00") for e in (0xA96F, 0xA973, 0xA977, 0xA97B, 0xA97F)]}); R(0xC3A63B, "glyph_word", "wr"); R(0xC3A9A9, "glyphs_rare", "wr")
    R(0xC3A783, "tiles_row", "wuKo", k=0x100, prep=com(ficha, y=lambda k: 0, w=lambda k: (k.w.__setitem__(slice(0xEB, 0xEE), b"\x49\x78\x7e"), par(k.w, 0xE7, 0x100), par(k.w, 0xE0, k.x), k.w)[3]))
    for e, m, a in ((0xA6AB, 0x7849, 0x184), (0xA662, 0x8049, 0x84), (0xA6F4, 0x7849, 0x484)): R(0xC30000 | e, "description_tiles", "woK", k=a, prep=com(ficha, x=m))
    R(0xC3A611, "word_tiles"); R(0xC31B99, "description_add")
    for e, f in ((0x8308, "item"), (0x5BE3, "magic"), (0x5BF6, "bonus"), (0x5C09, "esper")): R(0xC30000 | e, f"description_{f}_from")
    apontada = com(nomes(27), a=0, w=lambda k: (apontada_em(k), k.w)[1], v=lambda k: k.r.choice((255, k.r.randrange(27))))
    R(0xC35738, "description", "wrv", prep=apontada); R(0xC3572A, "description_chosen", "wr", prep=apontada)
    # listas que rolam
    def linha(k): ficha(k); k.v = 2 * k.r.randrange(16); k.x = k.r.randrange(32)
    R(0xC3809F, "list_place", "wvo", ret=K.W, saida=A16, prep=linha); R(0xC383F7, "list_top"); R(0xC38467, "list_name", "wrv", prep=com(ficha, w=lambda k: (par(k.w, 0xEB, 7), par(k.w, 0xEF, 0xF567), k.w.__setitem__(0xF1, 0xE6), k.w)[3], v=lambda k: k.r.randrange(54)))
    R(0xC38105, "list_slide", "wr"); R(0xC382DD, "list_row", "wr", prep=com(rola, w=lambda k: (k.w.__setitem__(0xE5, k.w[0x4A] * k.w[0x5B]), k.w)[1]))
    for e, f in ((0x8286, "back"), (0x829E, "ahead"), (0x81C7, "buttons")): R(0xC30000 | e, "list_" + f, "wr", prep=rola if e != 0x8286 else com(rola, w=lambda k: (k.w.__setitem__(0x4A, max(k.w[0x4A], 1)), k.w)[1]))
    for e, f in ((0x7E95, "item_slide_table"), (0x4E2D, "skill_slide_table"), (0x7E2B, "item_hdma"), (0x4DBC, "skill_hdma")): R(0xC30000 | e, f, "wr")
    # Item
    casa_item = com(ficha, v=lambda k: k.r.randrange(256), y=lambda k: k.v)
    for e, f, a in ((0x8045, "item_color", "wrv"), (0x80B9, "item_name", "wrv")): R(0xC30000 | e, f, a, prep=casa_item)
    R(0xC38C2B, "item_held", ret=K.B, saida=K.A8)
    for e, f in ((0x7FE6, "item_kind"), (0x7FA1, "item_row"), (0x7F88, "item_rows"), (0x7E0D, "items_draw"), (0x837A, "count_draw"), (0x8385, "count_clear"), (0x82F1, "item_describe"), (0x7D22, "item_move"), (0x7D8C, "item_options_move"),
                 (0x7DA3, "item_screen"), (0x838B, "rares_draw"), (0x85AD, "detail_title"), (0x85D5, "detail_people"), (0x8671, "detail_draw"), (0x8497, "item_choose"), 
                 (0x8A47, "item_target_text"), (0x8A0E, "item_target_draw"), (0x7E0D, "items_draw")): R(0xC30000 | e, f, "wr")
    for e, f in ((0x8356, "items_count"), (0x836B, "rares_count"), (0x8394, "rares_list"), (0x8436, "rare_names_from"), (0x8595, "detail_arrow_add"), (0x858C, "detail_start"), (0x8CD6, "item_share")): R(0xC30000 | e, f)
    R(0xC38445, "rare_name", "wro", prep=com(nomes(20), x=lambda k: k.r.randrange(32), w=lambda k: (par(k.w, 0xEB, 13), par(k.w, 0xEF, 0xFBA0), k.w.__setitem__(0xF1, 0xCE), k.w)[3])); R(0xC39D97, "item_spend", "wv", prep=com(ficha, v=lambda k: k.r.choice((255, k.w[0x1869 + k.r.randrange(256)])), w=lambda k: (k.r.random() < .2 and k.w.__setitem__(slice(0x1869, 0x1969), bytes(k.w[0x1869:0x1969]).replace(bytes([k.v]), bytes([k.v ^ 1]))), k.w)[1]))
    def de_uso(k):
        """Item da casa $28 escolhido para o membro $4B."""
        ficha(k); w, r = k.w, k.r; i = w[0x4B] = w[0x28]; k.y = rd(w, 0x6D + 2 * i)
        w[0x28] = r.randrange(256); w[0x1869 + w[0x28]] = r.choice(itens(k.rom)[USO]); par(w, 0x9E89, 0x790B); w[0x9E8E] = 0
        if r.random() < .6: w[k.y + 0x14] = r.choice((0, 0, 0x80, 0x40, 1, 4, 0x20))
    R(0xC38B3D, "item_helps", "wu", ret=K.U, saida=CY, prep=de_uso); R(0xC38C33, "item_heal", "wru", prep=de_uso); R(0xC38A6D, "item_target_count", "wr", prep=de_uso); R(0xC38AE7, "item_use", "wr", prep=de_uso); R(0xC38B1A, "item_apply", "wru", prep=de_uso)
    R(0xC388AE, "elements", "wv"); R(0xC38937, "element_icon", larg="00", prep=com(ficha, w=lambda k: (par(k.w, 0xEB, 0x7849), k.w.__setitem__(0xED, 0x7E), k.w)[2]))
    R(0xC35AED, "teach_text", "wr", prep=com(ficha, w=lambda k: (k.w.__setitem__(0xE1, k.r.choice((255, k.r.randrange(54)))), par(k.w, 0x9E89, 0x8431), k.w)[2]))
    # Skills
    for e, f in ((0x4EE5, "skill_member"), (0x4D27, "skill_labels"), (0x4C80, "skill_screen"), (0x4B59, "skill_cursor_place"), (0x4B56, "skill_cursor_move"), (0x4B8B, "magic_cursor_place"), (0x4B88, "magic_cursor_move"), (0x4F1C, "magic_list"),
                 (0x5774, "dance_draw"), (0x55D4, "blitz_draw"), (0x52D7, "bushido_draw"), (0x5486, "esper_list")): R(0xC30000 | e, f, "wr")
    for e, f in ((0x51B9, "spell_dim"), (0x520F, "lore_list"), (0x5266, "lore_names_from"), (0x536E, "bushido_list"), (0x5328, "bushido_names_from"), (0x53C1, "rage_list"), (0x5409, "rage_names_from"), (0x54FA, "esper_names_from"), (0x561B, "blitz_list"), (0x5620, "dance_list"),
                 (0x57C1, "dance_names_from"), (0x5BDB, "lesson_from")): R(0xC30000 | e, f)
    for n, fs in ((54, ((0x4F9E, "magic_row"), (0x4F87, "magic_rows"), (0x4D7F, "magic_draw"), (0x51C6, "magic_cost_draw"), (0x584B, "spell_target_text"), (0x5812, "spell_target_draw"), (0x56E5, "description_magic"))),
                  (24, ((0x5256, "lore_row"), (0x523C, "lore_rows"), (0x51F9, "lore_draw"), (0x56EB, "description_lore"))), (8, ((0x5311, "bushido_row"), (0x52F4, "bushido_rows"), (0x560A, "blitz_row"), (0x55EA, "blitz_rows"), (0x57AA, "dance_row"), (0x578A, "dance_rows"), (0x5700, "description_blitz"), (0x5715, "description_bushido"))),
                  (255, ((0x53EE, "rage_row"), (0x53A7, "rage_rows"), (0x5391, "rage_draw"))), (27, ((0x54E3, "esper_row"), (0x546C, "esper_rows"), (0x5452, "esper_draw"), (0x5B54, "esper_lessons"), (0x599F, "esper_detail_draw"), (0x56DF, "description_esper"))), (20, ((0x841B, "rare_row"), (0x83DE, "rare_rows"), (0x8339, "rare_describe")))):
        for e, f in fs: R(0xC30000 | e, f, "wr", prep=nomes(n))
    def licao(k): nomes(27)(k); k.w[0x4B] = k.r.randrange(7); k.w[0xAB8D + k.w[0x4B]] = k.r.choice((255, k.r.randrange(17 if k.w[0x4B] == 6 else 27)))
    R(0xC35B93, "lesson_describe", "wr", prep=licao)
    R(0xC350A2, "spell_known", "wv", ret=K.B, saida=K.A8, prep=com(ficha, v=lambda k: k.r.randrange(54)))
    R(0xC3514D, "spell_color", "wrv", prep=com(ficha, v=lambda k: k.r.randrange(54)))
    # Equip e Relic
    for a, b, m, g in ((0x8E97, 0x8EA0, 0x8E9D, 0x8EA6), (0x8EBD, 0x8EC6, 0x8EC3, 0x8ECC), (0x8ED5, 0x8EDE, 0x8EDB, 0x8EE4), (0x6403, 0x640C, 0x6409, 0x6412)):
        R(0xC30000 | a, "cursor_grid", "wrK", k=g, prep=grade); R(0xC30000 | b, "cursor_place", "wrK", k=g + 5, prep=grade); R(0xC30000 | m, "cursor_move", "wrK", k=g + 5, prep=grade)
    R(0xC38E88, "cursor_grid", "wrK", k=0x8EA6, prep=grade); R(0xC38E91, "cursor_place_scroll", "wrK", k=0x8EAB, prep=grade); R(0xC38E8E, "list_move", "wrK", k=0x8EAB, prep=rola)
    R(0xC39664, "equip_option", "wr", prep=com(ficha, w=lambda k: (k.w.__setitem__(0x4B, k.r.randrange(4)), k.w)[1])); R(0xC38EED, "party_gear_draw", "wr")
    for i, e in enumerate((0x8F1C, 0x8F36, 0x8F52, 0x8F6E)): R(0xC30000 | e, "party_gear_line", "wrk", k=i)
    um = com(ficha, v=lambda k: k.r.choice((255, k.r.randrange(256))), y=lambda k: rd(k.w, 0x6D + 2 * k.w[0x28]))
    R(0xC38F8A, "party_gear_member", "wrv", prep=com(ficha, v=lambda k: 4 + 8 * k.r.randrange(4))); R(0xC38FE1, "gear_name", "wrv", prep=um)
    for e, f in ((0x904E, "equip_option_names"), (0x905C, "relic_option_names"), (0x906A, "relic_draw"), (0x9093, "gear_base"), (0x9110, "caster_equip"), (0x911B, "equip_worn"), (0x9131, "relics_worn"), (0x913E, "gear_stats"),
                 (0x9233, "gear_preview"), (0x9320, "gear_compare"), (0x93E5, "member_name"), (0x93FC, "gear_hands"), (0x9497, "party_gear_hdma"), (0x94B6, "equip_hdma"), (0x9520, "equip_slide_table"), (0x960C, "gear_options"),
                 (0x9614, "gear_action"), (0x965D, "gear_title"), (0x96F0, "gear_optimum"), (0x9795, "fit_weapons"), (0x97D7, "fit_shields"), (0x9975, "hand_labels"), (0x9AD3, "equip_list_move"),
                 (0x9AEB, "equip_list_open"), (0x9B0D, "equip_long_list"), (0x9B59, "fit_gear"), (0x9C41, "fit_mask"), (0x9CAC, "equip_rows"), (0x9CE2, "equip_row"), (0x9E50, "relic_open"), (0x9EEB, "relic_leave"), (0x9F1C, "relic_warning"),
                 (0xA051, "fit_relics"), (0xA150, "fit_sort"), (0xA1D8, "relic_describe"), (0x1F64, "list_page")): K.rotina(0xC30000 | e, f, "w" if f == "party_gear_hdma" else "wr", K.U if f == "list_page" else None, CY if f == "list_page" else None, larg="80", prep=rola if e == 0x1F64 else casas if e != 0x9B0D else cheias, db=0)
    for e, f in ((0x9207, "gear_keep"), (0x9371, "attack_new"), (0x93AB, "attack_old"), (0x941D, "bare_hands"), (0x96A8, "gear_remove"), (0x9C2A, "fit_list_clear"), (0x9C87, "gear_preview_clear"), (0x9DC4, "slot_finger_add"),
                 (0x9E0F, "gear_queue_both"), (0x9E14, "gear_queue_turns"), (0x9E23, "gear_queue_right"), (0x9E37, "gear_queue_left"), (0x9F5C, "relic_changed")): R(0xC30000 | e, f, prep=casas)
    for i, e in ((2, 0x9435), (3, 0x9443), (4, 0x9451), (5, 0x945F)): R(0xC30000 | e, "gear_slot", "wrk", k=i)
    K.rotina(0xC391C4, "gear_status", "w", larg="80", prep=ficha); R(0xC393F2, "member_sheet", ret=K.W, saida=Y16); R(0xC396D2, "gear_event", "wr", prep=historia); R(0xC39819, "fit_best", "wr", ret=K.B, saida=K.A8, prep=cheias); R(0xC3983F, "fit_best_grip", "wr", ret=K.B, saida=K.A8, prep=casas)
    R(0xC399E8, "grip", "wru", prep=um); R(0xC39A42, "gear_fits", "wr", ret=K.U, saida=CY, prep=cheias); R(0xC39A4A, "gear_place", ret=K.W, saida=Y16)
    R(0xC39A56, "gear_fits_row", "wrvu", ret=K.U, saida=CY, prep=com(cheias, a=0, v=lambda k: k.r.randrange(k.w[0x9D89]), y=lambda k: rd(k.w, 0x6D + 2 * k.w[0x28]) + k.w[0x5F])); R(0xC39D11, "equip_item_name", "wrv", prep=com(cheias, v=lambda k: k.r.randrange(k.w[0x9D89]), y=lambda k: k.v))
    R(0xC39D5E, "item_return", "wv", prep=com(ficha, v=lambda k: k.r.choice((255, k.w[0x1869 + k.r.randrange(256)], k.r.randrange(256)))))
    # Status
    for e, f in ((0x5D05, "status_draw"), (0x5D17, "status_base"), (0x5D3C, "status_all_words"), (0x5D41, "status_words"), (0x5D5C, "status_labels"), (0x5D83, "status_next"), (0x5DC1, "mimic_commands"), (0x5F8D, "status_member"), (0x60A0, "exp_left"), (0x6102, "status_commands"),
                 (0x61AC, "member_portrait_add"), (0x61B2, "gear_portrait_add"), (0x625B, "status_marks"), (0x6354, "status_guest")): R(0xC30000 | e, f, "wr", prep=com(ficha, w=lambda k: (k.w.__setitem__(0xC9, k.r.randrange(16)), k.w)[1]))
    R(0xC35D77, "status_send", "", vezes=20); R(0xC3620B, "status_hdma"); R(0xC36306, "word_clear"); R(0xC35F50, "mimic_shade"); R(0xC35FC2, "status_sheet", "wrv", prep=com(ficha, v=lambda k: k.w[0x69 + k.w[0x28]]))
    R(0xC35EE6, "command_name", "wrv", prep=com(ficha, a=0, wm=0x9E8B, v=lambda k: k.r.randrange(0x20))); R(0xC35F25, "command_color", "wv", prep=com(ficha, v=lambda k: k.r.randrange(16)))
    R(0xC35ED7, "command_line", "wrvu", prep=com(ficha, v=lambda k: k.r.randrange(0x20), y=TIL)); R(0xC3612C, "command_now", "wru", ret=K.B, saida=K.A8, prep=com(ficha, y=lambda k: rd(k.w, 0x67) + k.r.randrange(4)))
    R(0xC360CA, "exp_total", "wrv", prep=com(ficha, v=lambda k: k.r.randrange(1, 100)))
    # tarefas destas telas
    for e, passos in ((0x8183, 2), (0x9DDD, 2), (0xA80E, 2)):
        K.ROTINAS.append(dict(end=0xC30000 | e, func="task", args="wrKv", ret=K.U, saida=CY, larg="80", prep=com(tarefa(passos), a=lambda k: k.v, w=lambda k: (lista(k), apontada_em(k), k.w)[2]), k=e, bloco=None, cobre={}, db=0x7E, vezes=None, tela=True))
    # estados: um quadro de cada
    # estados que saltam por tabelas proprias
    SALTOS = {0x0A: {0xC320B3: [(0xC30000 | e, "80") for e in (0x20B3, 0x211C, 0x20EE, 0x2105, 0x216E, 0x21A6, 0x21DE)]}, 0x25: {0xC3B7A0: [(0xC30000 | e, "80") for e in (0xB7A3, 0xB7C7, 0xB7A0)]}}
    def estado(n, prep):
        e = 0xC30000 | TABELA[n]
        R(e, "state", "wrk", k=n, prep=com(prep, a=2 * n, w=lambda k: (botoes(k, n), k.w)[1]), bloco=0xC319FB if n != 0x53 else None, vezes=1500, cobre=SALTOS.get(n, {}))
    for n in (0x0B, 0x0C, 0x35, 0x36, 0x38, 0x39, 0x42, 0x43, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x79, 0x7A, 0x7E, 0x7F): estado(n, cheias)
    registra_lojas(K, R, estado)
    registra_menu(K, R, estado)


def apontada_em(k): k.w[0xE7:0xEE] = b"\x40\xfe\xcf\x00\x40\x39\xcf"


def historia(k):
    """O campo pede para refazer o equipamento de alguem do grupo."""
    ficha(k); w, r = k.w, k.r; ids = r.sample(range(16), 4)
    w[0x1850:0x1860] = bytes(16); w[0x201] = r.choice(ids)
    for i in range(4): w[0x1850 + ids[i]] = 0x40 | i << 3 | w[0x1A6D]


GRADE = {0x36: (4, 1), 0x59: (2, 1), 0x55: (1, 4), 0x56: (1, 4), 0x5A: (1, 2), 0x5C: (1, 2), 0x0C: (1, 4)}


def botoes(k, n):
    """Estado $26 = n e um botao de cada vez, como o menu ve."""
    w, r = k.w, k.r
    w[0x26] = n
    w[0x08], w[0x09] = r.choice(((0, 0), (0x80, 0), (0, 0x80), (0x10, 0), (0x20, 0), (r.randrange(256), r.randrange(256))))
    if r.random() < .6: w[0xB5] = 0
    s = rd(w, 0x6D + 2 * (w[0x28] & 3)) or FICHA; w[s] = w[s] if n == 0x75 else r.choice((12, r.randrange(13))); w[s + 0x14] &= 0x3D   # quem abriu a tela podia abrir
    if n in GRADE: w[0x53], w[0x54] = GRADE[n]; w[0x4D], w[0x4E] = r.randrange(w[0x53]), r.randrange(w[0x54]); w[0x4B] = w[0x4E] * w[0x53] + w[0x4D]
    if n not in (5, 6): w[0x25] = 2 if n in (0x35, 0x36, 0x55, 0x56, 0x57, 0x7E, 0x7F) else 3
    if n == 0x1A and r.random() < .3:                  # Warp e Exit
        i = w[0x4B]; w[0x9D89 + i] = r.choice((0x12, 0x2A)); w[0x9E09 + i] = 0x20; w[0x201] = r.randrange(4); w[0x08], w[0x09], w[0x0A], w[0x0B] = 0x80, 0, 0, 0
    if n == 0x74 and r.random() < .3:                  # falta um para completar a ordem
        w[0x9D8A:0x9D96] = bytes(r.sample(range(16), 12)); w[0x4A] = 11; i = r.randrange(12); w[0x08], w[0x09], w[0x0B] = 0x80, 0, 0
        w[0xAA8D:0xAA99] = b"\x28" * 12; w[0xAA8D + i] = 0x20; w[0x4B] = w[0x4E] = i + 1
    if n == 0x54 and r.random() < .5: par(w, 0x20, 0)
    if n == 0x70 and r.random() < .2: w[0x1869 + w[0x28]] = 0xE7; w[rd(w, 0x6D + 2 * w[0x4B])] = 14
    if n != 0x11: w[0x22] = r.choice((0, 1, w[0x22]))

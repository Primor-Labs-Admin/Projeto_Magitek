"""Rotinas dos menus (bancos C3 e D4) que o conferidor compara com a ROM.

registra(K) recebe o modulo conferidor e acrescenta as rotinas a lista dele. Os
sorteios montam um menu possivel: pagina zero em ordem, fichas em $1600, grupo,
tarefas com animacoes de verdade. Aqui so ha enderecos."""
FICHA, TAM = 0x1600, 0x25
TEXTOS = (0x1A24, 0x1A3C, 0x1A51, 0x1A5D, 0x1A6C, 0x1A78, 0x37FD, 0x380B, 0x3817, 0x4918, 0x496E, 0x49A1, 0x49F1, 0x4AB3, 0x4AC9, 0x419D)
LISTAS = ((0x3723, 6), (0x3729, 8), (0x3741, 6), (0x3759, 4), (0x375D, 8), (0x3765, 10), (0x4993, 14), (0x4A28, 12))
JANELAS = (0x189C, 0x18A0, 0x18A4, 0x18A8, 0x31BB, 0x31BF, 0x31C3, 0x31C7, 0x31CB, 0x31CF, 0x31D3, 0x39E2, 0x39E6)
GRADES = (0x2F85, 0x3867, 0x388D)
ANIMACOES = (0x088D, 0x0896, 0x0B8C, 0x0BC4, 0x0BFC, 0x0C34, 0x39CB)
TAREFAS = {0x07B8: 2, 0x07FF: 4, 0x08D1: 2, 0x0947: 2, 0x0B12: 5, 0x0FDD: 2, 0x2F42: 2, 0x2FC0: 2, 0x3064: 2, 0x309F: 2, 0x30CA: 2, 0x35D4: 3, 0x361F: 3, 0x3980: 2}


def par(w, e, v): w[e], w[e + 1] = v & 255, v >> 8 & 255
def rd(d, e): return d[e] | d[e + 1] << 8


def tela(k):
    """Pagina zero de um menu aberto: $00 vale zero, grupo com fichas, cursores dentro da lista."""
    w, r = k.w, k.r
    w[0] = w[1] = 0
    ids = r.sample(range(14), 4)
    for i in range(16): w[FICHA + TAM * i + 1] = r.randrange(0x17)
    for i in range(4):
        vazio = r.random() < .25
        w[0x69 + i] = 0xFF if vazio else ids[i]
        par(w, 0x6D + 2 * i, FICHA + TAM * ids[i])
        w[0x60 + i] = r.randrange(24, 64) * 2
        s = FICHA + TAM * ids[i]
        if r.random() < .7: w[s] = r.choice((1, 12, 13, 14, r.randrange(16)))
        if r.random() < .5: w[s + 0x14] = r.choice((0, 0x80, 0x20, 1 << r.randrange(8)))
        if r.random() < .3: w[s + 0x15] = 0
        if r.random() < .5: par(w, s + 0x0B, r.randrange(1, 9999) | r.randrange(4) << 14); par(w, s + 9, r.randrange(9999))
        if r.random() < .5: par(w, s + 0x0F, r.randrange(1, 999) | r.randrange(4) << 14); par(w, s + 13, r.randrange(999))
    par(w, 0x67, FICHA + TAM * ids[0])
    w[0x28], w[0x4B], w[0x25] = r.randrange(4), r.randrange(4), r.randrange(6)
    w[0x1A6D] = r.randrange(1, 4)
    w[0x200], w[0x9C] = r.randrange(10), r.randrange(4)
    w[0x2E] = w[0x32] = w[0x98] = 0
    if r.random() < .5: w[0x1A69:0x1A6D] = bytes(4)
    for a, b in ((0x53, 0x4D), (0x54, 0x4E)): w[a] = r.randrange(1, 12); w[b] = r.choice((0, w[a] - 1, r.randrange(w[a])))
    w[0x3249:0x32C9] = bytes(0x80)                     # nenhuma tarefa; casa livre fica zerada
    for e in (0x3649, 0x35C9, 0x3749): w[e:e + 0x80:2] = bytes(0x40)
    par(w, 0x0E, 0x300); par(w, 0x10, 0x500)
    w[0x31], w[0x33] = 0x80, 3
    if r.random() < .5: w[0x85 + 2 * r.randrange(4)] = 0


def anima(k, x):
    """Uma animacao do jogo na casa x, em um quadro que existe."""
    w, r = k.w, k.r
    lista = r.choice(ANIMACOES); par(w, 0x32C9 + x, lista); w[0x35CA + x] = 0xC3
    w[0x36C9 + x] = q = 0 if k.rom[0x30000 + lista + 2] >= 0xFE else 3 * r.randrange(2)
    w[0x36CA + x] = r.choice((0, 1, 0xFF, 0xFE, k.rom[0x30000 + lista + q + 2]))
    w[0x374A + x] = 0
    w[0x3749 + x] = r.choice((0, 0, 2 * r.randrange(8)))


def casa(k):
    """Tarefa em andamento na casa $2D, com espaco na lista de sprites."""
    tela(k); w, r = k.w, k.r
    x = w[0x2D] = r.randrange(64) * 2; w[0x2E] = 0; k.x = x; anima(k, x)
    w[0x31] = r.choice((0, 1, 2, r.randrange(1, 129))); w[0x33] = r.randrange(4); w[0x34] = r.randrange(256)
    par(w, 0x0E, 0x300 + 4 * r.randrange(64)); par(w, 0x10, 0x500 + r.randrange(16))


def tarefa(passos, prep=None):
    def f(k):
        casa(k); w, r = k.w, k.r
        k.v = 2 * r.randrange(passos); w[0x3649 + k.x] = k.v // 2
        if r.random() < .7: w[0x33CB + k.x] = w[0x344B + k.x] = 0
        if r.random() < .3: w[0x3349 + k.x] = w[0x334A + k.x] = 0
        if r.random() < .3: w[0x35C9 + k.x] = 0
        if r.random() < .3: par(w, 0x20, 0)
        if r.random() < .3: par(w, 0x4A, 0)
        if prep: prep(k)
    return f


def paleta(k):
    """Origem e destino dentro das copias de paleta em 7E:3049."""
    w, r = k.w, k.r
    par(w, 0x33C9 + k.x, 0x3049 + 32 * r.randrange(16)); w[0x36C9 + k.x] = 0x7E
    b = r.choice((0x7E, 0xD8, 0xED)); w[0x36CA + k.x] = b
    par(w, 0x3449 + k.x, 0x3049 + 32 * r.randrange(16) if b == 0x7E else 0x5860)
    w[0x3349 + k.x], w[0x334A + k.x] = r.randrange(32), 0


def grupo_dedo(k):
    """Pelo menos uma casa do grupo ocupada e o cursor sobre ela, como o jogo garante."""
    w, r = k.w, k.r
    for i in range(4): w[0x69 + i] = i
    w[0x80:0x8D] = k.rom[0x33042:0x3304F]
    vazia = r.randrange(5)
    if vazia < 4: w[0x69 + vazia] = 255; w[0x85 + 2 * vazia] = 0
    w[0x0B] = r.choice((1, 2, 4, 8, 0)) if vazia == 4 else r.choice((4, 8))
    w[0x59], w[0x53], w[0x54], w[0x4D], w[0x4E] = 0x80, 1, 4, 0, r.randrange(4)
    par(w, 0x51, 0)
    if vazia == w[0x4E] and w[0x0B] == 0: w[0x0B] = 4
    par(w, 0x22B, r.randrange(7) << 8); par(w, 0x22D, r.randrange(4) << 8)
    if r.random() < .3: w[0x46] = r.choice((0, 4, 0x14, 0x10))


def faixa(k): k.w[0x22] = k.r.choice((0, 12, k.r.randrange(13))); k.w[0x45] = k.r.choice((8, 0)); k.w[0x33CA + k.x] = k.r.randrange(8, 0xD0)


def seta(k):
    if not k.v: k.w[0x4A] = 0                          # Config sempre abre na primeira pagina


def tarefas(k, fim=0x80):
    """Varias tarefas de verdade ao mesmo tempo, nas casas antes de `fim`."""
    tela(k); w, r = k.w, k.r
    for x in r.sample(range(0, fim, 4), r.randrange(7)):   # casas vizinhas dividem um byte ($33C9/$33CB): o jogo nao junta paleta e objeto
        t = r.choice([t for t in TAREFAS if t not in (0x2F42, 0x2FC0)]); guarda = k.x
        par(w, 0x3249 + x, t); w[0x3649 + x] = r.randrange(TAREFAS[t]); anima(k, x)
        k.x = x
        if t == 0x0FDD: paleta(k)
        if t == 0x3980: w[0x3649 + x] = 1
        k.x = guarda
    w[0x22] = r.choice((0, 12, r.randrange(13)))
    if r.random() < .5: w[0x45] = w[0x46] = 0


def numero(k):
    tela(k); w, r = k.w, k.r
    if r.random() < .5: par(w, 0xF3, r.randrange(10 ** r.randrange(1, 5)))
    if r.random() < .5: w[0xF3] = r.randrange(0x98); w[0x1862] = r.randrange(0x9A); w[0x1868] = r.randrange(0x9A)
    k.a = r.choice((k.a, r.randrange(256), r.randrange(100)))


def janela(k):
    """Descricao de uma janela ja aberta em $EB-$F2."""
    tela(k); w, r = k.w, k.r
    par(w, 0xEB, 0x3849 + 2 * r.randrange(0x3000)); w[0xED] = 0x7E; w[0xE9] = 0xC3
    par(w, 0xEF, r.randrange(1, 32)); par(w, 0xF1, r.randrange(1, 28))


def texto(k):
    tela(k); w, r = k.w, k.r
    if r.random() < .5: w[0xE9] = 0xC3; par(w, 0xE7, r.choice(TEXTOS))
    else:
        n = r.randrange(30); w[0xE9] = 0x7E; par(w, 0xE7, 0x9E89); par(w, 0x9E89, 0x3849 + 2 * r.randrange(0x3000)); w[0x9E8B + n] = 0


def grade(k):
    tela(k); w, r = k.w, k.r
    if r.random() < .5: par(w, 0x51, 0)
    if r.random() < .2: i = r.randrange(2); w[0x4D + i] = w[0x53 + i] + r.randrange(3); w[0x51 + i] = r.randrange(3)
    par(w, 0xE7, r.choice(GRADES) + 5); w[0xE9] = 0xC3
    w[0x0B] = r.choice((0, 1, 2, 4, 8, r.randrange(256)))
    if r.random() < .5: w[0xAE] = 0x21
    if r.random() < .4: w[0x4F], w[0x50] = r.randrange(4), r.randrange(60)


def salvo(k):
    """Saves: vazios, estragados ou com a soma certa."""
    tela(k); w, r, s = k.w, k.r, k.sram
    for i in range(3):
        o = 0xA00 * i; f = r.random()
        for e in range(16): s[o + 0x250 + e] = r.choice((0, 0x40 | r.randrange(4) << 3 | 1))
        s[o + 0x46D] = 1; s[o + 0x250 + r.randrange(14)] = 0x41
        for j in range(16):
            s[o + 37 * j + 1] = r.randrange(0x17)
        soma = sum(s[o:o + 0x9FE]) & 0xFFFF
        if f < .7: par(s, o + 0x9FE, soma)
    w[0x21F] = r.randrange(4); w[0x66] = r.randrange(4); k.v = r.randrange(4)


def atual(k):
    """Arquivo em $1600 com a soma em $E7, certa ou nao."""
    tela(k)
    if k.r.random() < .5: k.w[0xE7:0xE9] = k.w[0x1FFE:0x2000]


def marca(k):
    tela(k)
    if k.r.random() < .7: par(k.sram, 0x1FF8 + 2 * k.r.randrange(4), 0xE41B)


def previa(k, n):
    """Como a lista de saves chama: arquivo n em $66, soma dele em $91, $93 ou $95."""
    tela(k); w, r = k.w, k.r
    w[0x66] = n
    if r.random() < .3: par(w, 0x8F + 2 * n, 0)
    i = r.randrange(4); w[0x69 + i] = i
    if r.random() < .5: w[FICHA + TAM * i + 1] = 14


def rostos(k):
    tela(k); w, r = k.w, k.r; w[0x66] = r.randrange(4)
    for i in range(12): w[0xAA71 + i] = r.choice((255, r.randrange(0x17)))


def relogio(k):
    w, r = k.w, k.r; tela(k)
    for e, m in ((0x21B, 99), (0x21C, 59), (0x21D, 59), (0x21E, 60)): w[e] = r.choice((m, m, r.randrange(m)))


def tempo(k):
    tela(k)
    if k.r.random() < .5: k.w[0x1188] = k.r.choice((0, 0x10, 0x20))
    if k.r.random() < .5: k.w[0x1189] = k.w[0x118A] = 0
    if k.r.random() < .7: k.w[0xB4] = 0


def config(k):
    """Pagina e linha de Config com o direcional apertado."""
    tela(k); w, r = k.w, k.r
    w[0x4A] = r.randrange(2); w[0x4B] = r.randrange(6 if w[0x4A] else 9); w[0x4E] = w[0x4B]; w[0x0B] = r.randrange(1, 3)
    w[0x1D4D] = r.randrange(6) | r.randrange(6) << 4 | r.randrange(2) << 3 | r.randrange(2) << 7
    w[0x1D4E] = r.randrange(8) | r.randrange(16) << 4; w[0x1D54] = r.randrange(6) | r.randrange(8) << 3 | r.randrange(2) << 7
    w[0x08] = r.choice((0, 0x10, 0x20, r.randrange(256)))
    w[0xAE] = r.choice((0, 0x21))
    for e in range(0x1D56, 0x1DC7, 2): w[e] &= 0x7F
    par(w, 0x9A, r.choice((0, 0x7FFF, r.randrange(0x8000))))


def magia(k):
    """Magia de Skills: conjurador $28, magia em $9D89 + $99, alvo $4B."""
    tarefas(k, 0x30); w, r = k.w, k.r                  # as casas dos retratos e icones livres, senao o original para de vez
    w[0x99] = r.randrange(54); m = r.choice((0x2D, 0x2E, 0x2F, 0x32, 0x33, 0x22, 0x23, 0x2C, 0x30, 0x31, r.randrange(54), 0x99))
    w[0x9D89 + w[0x99]] = m; k.v = m
    w[0x9C] = r.randrange(2); w[0x21B] = r.randrange(100); w[0x21C] = r.randrange(60)
    for i in (w[0x28], w[0x4B]):
        if w[0x69 + i] & 0x80: w[0x69 + i] = (rd(w, 0x6D + 2 * i) - FICHA) // TAM
    for i in range(4):
        if r.random() < .15 and i not in (w[0x28], w[0x4B]): par(w, 0x6D + 2 * i, 0); w[0x69 + i] = 255
    s = rd(w, 0x6D + 2 * w[0x28]); w[s + 14] &= 3
    k.y = FICHA + TAM * r.randrange(14)
    if r.random() < .5: w[k.y + 0x14] = r.choice((0, 0x04, 0x80, 0x02, 0x40, 0x01)); w[k.y + 0x15] &= 0x7F
    if r.random() < .3: w[0x11D7] = r.choice((0, 0x20, 0x40, 0x60))
    k.x = k.y


def itens(k):
    tela(k); w, r = k.w, k.r
    for i in range(256):
        if r.random() < .3: w[0x1869 + i] = w[0xAA8D + i] = 255
    w[0xE0] = k.rom[0x326F5 + r.randrange(17)]; k.y = 0


def recusa(k):
    """Entrada de uma tela por personagem: comandos que existem e estados variados."""
    tela(k); w, r = k.w, k.r; s = rd(w, 0x6D + 2 * w[0x28])
    for i in range(4): w[s + 0x16 + i] = r.choice((255, 0, r.randrange(0x20)))
    if r.random() < .3: w[s + 0x16:s + 0x1A] = b"\xff" * 4


def registra(K):
    def R(end, func, args="w", ret=None, saida=None, prep=tela, larg="80", **outros):
        K.rotina(end, func, args, ret, saida, larg=larg, prep=prep, db=0, **outros)
    X8, CY, A16, Y16 = K.X8, K.CY, K.A16, (lambda q: q.y)
    def com(prep, **v):
        def f(k):
            prep(k)
            for l, x in v.items(): setattr(k, l, x(k) if callable(x) else x)
        return f

    R(0xC302DB, "timer_exit", prep=tempo)
    for e in TEXTOS: R(0xC302F9, "text", "wru", prep=com(tela, y=e))
    R(0xC302FF, "text_pointed", "wr", prep=texto)
    R(0xC30326, "window_tiles", "wru")
    R(0xC30341, "window", "wru", prep=com(tela, y=lambda k: k.r.choice(JANELAS)))
    R(0xC30375, "window_rows", larg="00", prep=janela)
    for e, a, b in ((0x490, 1, 5), (0x4A3, 0, 8), (0x4AC, 1, 8), (0x4B6, 1, 3)):
        R(0xC30000 | e, "put_digits", "wovh", prep=com(tela, x=lambda k: 0x3849 + 2 * k.r.randrange(0x3000), v=a, a=b << 8 | a))
    for e, a, b in ((0x486, 2, 5), (0x49A, 0, 5), (0x4C0, 0, 3)):
        R(0xC30000 | e, "put_digits", "wovh", prep=com(tela, x=lambda k: 0x3849 + 2 * k.r.randrange(0x3000), v=a, a=b << 8 | a))
    R(0xC304E0, "number3", "wrv", prep=numero)
    R(0xC304F9, "digits3", "wrv", prep=numero)
    R(0xC3052E, "number5", "wr", prep=numero)
    R(0xC30582, "number8", "wr", prep=numero)
    R(0xC305FE, "cursor_grid", "wru", prep=com(tela, y=lambda k: k.r.choice(GRADES)))
    R(0xC3061E, "cursor_skip_empty")
    R(0xC30630, "cursor_source", "wu")
    R(0xC30637, "cursor_place_down", "wru", prep=com(grade, y=lambda k: k.r.choice(GRADES) + 5))
    R(0xC30640, "cursor_place", "wru", prep=com(grade, y=lambda k: k.r.choice(GRADES) + 5))
    R(0xC30648, "cursor_place_scroll", "wru", prep=com(grade, y=lambda k: k.r.choice(GRADES) + 5))
    R(0xC30643, "cursor_place_pointed", "wr", prep=grade)
    R(0xC30650, "cursor_index_down", prep=grade)
    R(0xC30677, "cursor_index_across", prep=grade)
    R(0xC3069E, "cursor_index_scroll", prep=grade)
    R(0xC306C5, "cursor_point", "wr", prep=grade)
    R(0xC3072D, "cursor_buttons", prep=grade)
    R(0xC307B0, "finger_add", ret=K.B, saida=X8)
    for e, passos, extra in ((0x7B8, 2, None), (0x7FF, 4, None), (0x8D1, 2, None), (0x947, 2, None), (0xB12, 5, None), (0xFDD, 2, paleta), (0x2F42, 2, grupo_dedo),
                             (0x2FC0, 2, grupo_dedo), (0x3064, 2, None), (0x309F, 2, None), (0x30CA, 2, None), (0x35D4, 3, faixa), (0x361F, 3, faixa), (0x19C7, 1, None), (0x3980, 2, seta)):
        p = tarefa(passos, extra)
        K.ROTINAS.append(dict(end=0xC30000 | e, func="task", args="wrKv", ret=K.U, saida=CY, larg="80", prep=com(p, a=lambda k: k.v), k=e, bloco=None, cobre={0xC32FC8: [(0xC32FC8, "80"), (0xC33014, "80")]} if e == 0x2FC0 else {}, db=0x7E, vezes=None, tela=True))
    R(0xC3089F, "fingers_party")
    R(0xC30908, "scroll_arrows", prep=com(tela, w=lambda k: (k.w.__setitem__(0x4A, k.r.choice((0, k.w[0x5C], 5))), k.w)[1]))
    R(0xC3091F, "scroll_add", ret=K.B, saida=X8)
    R(0xC30933, "scroll_add_left", ret=K.B, saida=X8)
    for i, e in enumerate((0xA22, 0xA4B, 0xA76, 0xAA1)): R(0xC30000 | e, "portrait_add", "wrk", k=i)
    R(0xC30C6C, "member_numbers", "wro", prep=com(tela, x=lambda k: 0x332D + 0x4C * k.r.randrange(4)))
    R(0xC30D2B, "shows_mp", ret=K.U, saida=CY)
    R(0xC30D65, "points_bonus"); R(0xC30D92, "cap_hp", prep=numero); R(0xC30D9F, "cap_mp", prep=numero)
    R(0xC30DAC, "item_cursor_recall"); R(0xC30DBA, "cursor_memory_swap"); R(0xC30DFF, "skill_cursor_first"); R(0xC30E0A, "skill_cursor_recall")
    for e, v, o in ((0xE28, 0, 0x3849), (0xE36, 0x400, 0x4049), (0xE44, 0x800, 0x4849), (0xE52, 0x1000, 0x5849), (0xE60, 0x1800, 0x6849), (0xE6E, 0x4000, 0x7849), (0xE7C, 0x4800, 0x8849)):
        R(0xC30000 | e, "screen_send", "ou", prep=com(tela, x=v, y=o), vezes=20)
    R(0xC30EA3, "sound_cursor", prep=grade); R(0xC30EA9, "sound_select"); R(0xC30EB2, "sound_confirm", "", vezes=20)
    for e, v in ((0xEC0, 0x22), (0xEB9, 0x23), (0xEC7, 0x24)): R(0xC30000 | e, "sound_menu", "k", k=v, vezes=20)
    for e, v in ((0xECE, 0xBF), (0xEE5, 0xC5)): R(0xC30000 | e, "sound_play", "wk", k=v)
    for e, v, o, n in ((0xEE9, 0, 0x3849, 0x1000), (0xEFD, 0, 0x3849, 0x800), (0xF11, 0x400, 0x4049, 0x800), (0xF25, 0x4000, 0x7849, 0x1000), (0xF39, 0x4000, 0x7849, 0x800), (0xF4D, 0x4400, 0x8049, 0x800)):
        R(0xC30000 | e, "queue_main", "woua", prep=com(tela, x=v, y=o, a=n))
    for e, v, o, n in ((0xF61, 0x4000, 0x7849, 0x800), (0xF75, 0x4400, 0x8049, 0x800)): R(0xC30000 | e, "queue_second", "woua", prep=com(tela, x=v, y=o, a=n))
    R(0xC30F89, "queue_second_none")
    R(0xC30F8E, "palette_copy", "wrvou", prep=com(tela, v=lambda k: k.r.choice((0xD8, 0xED, 0x7E)), x=lambda k: 0x3049 + k.r.randrange(0x100), y=lambda k: 0x3049 + 32 * k.r.randrange(16)))
    R(0xC30FAA, "palette_fade_add", "wvou", ret=K.B, saida=X8)
    R(0xC31037, "palette_step", "wr", larg="00", prep=lambda k: (casa(k), paleta(k), k.w.__setitem__(slice(0xE0, 0xE6), bytes((k.w[0x33C9 + k.x], k.w[0x33CA + k.x], 0x7E, k.w[0x3449 + k.x], k.w[0x344A + k.x], k.w[0x36CA + k.x]))), par(k.w, 0xF1, k.r.randrange(32))))
    R(0xC31051, "color_step", larg="00", prep=lambda k: (tela(k), par(k.w, 0xF1, k.r.randrange(32))))
    R(0xC31114, "tasks_reset"); R(0xC3114E, "sprites_clear", larg="00")
    R(0xC31173, "task_add", "wvu", ret=K.B, saida=X8, prep=com(tarefas, v=lambda k: k.r.randrange(4), y=lambda k: k.r.choice(tuple(TAREFAS))))
    R(0xC311B0, "tasks_run", "wr", prep=tarefas)
    K.rotina(0xC31206, "anim_start", "wrx", larg="80", prep=casa); K.rotina(0xC31221, "anim", "wr", larg="80", prep=casa)
    K.rotina(0xC31227, "anim_step", "wr", larg="80", prep=casa)
    K.rotina(0xC31338, "sprites_hide_rest", "w", larg="00", prep=com(tela, w=lambda k: (k.w.__setitem__(0x31, k.r.randrange(0x81)), k.w)[1]))
    R(0xC313C8, "clock_tick", prep=relogio); R(0xC32A21, "clock_reset")
    R(0xC31412, "send_frame"); R(0xC31463, "send_sprites", ""); R(0xC31488, "send_main"); R(0xC314AC, "send_second", prep=com(tela, w=lambda k: (par(k.w, 0x1B, k.r.choice((0, 0x4000, 0x20))), k.w)[1]))
    R(0xC314D2, "send_palettes"); R(0xC3D263, "send_mode7")
    R(0xC314FE, "file_load", "wr", prep=salvo); R(0xC3151D, "file_save", "wrv", prep=salvo); R(0xC31566, "file_read", "wrv", prep=salvo)
    R(0xC31586, "timers_save"); R(0xC31595, "timers_load")
    for a, b, g in ((0x36FF, 0x3708, 0x370E), (0x15A4, 0x15AD, 0x15B3), (0x3858, 0x3861, 0x3867), (0x387E, 0x3887, 0x388D), (0x4B50, None, 0x4B6F), (0x4B82, None, 0x4BA9), (0x4C18, None, 0x4C27),
                    (0x7D44, 0x7D4D, 0x7D53), (0x7D80, 0x7D86, 0x7D98), (0x8E50, 0x8E59, 0x8E5F), (0x8E6C, 0x8E75, 0x8E7B)):
        R(0xC30000 | a, "cursor_grid", "wrK", k=g, prep=grade)
        if b and g != 0x15B3: R(0xC30000 | b, "cursor_place", "wrK", k=g + 5, prep=grade)
    for e, g in ((0x3705, 0x3713), (0x385E, 0x386C), (0x3884, 0x3892), (0x7D4A, 0x7D58), (0x8E56, 0x8E64), (0x8E72, 0x8E80), (0x15AA, 0x15CE), (0x15BE, 0x15CC), (0x15DA, 0x15E8)):
        R(0xC30000 | e, "cursor_move", "wrK", k=g, prep=grade)
    for e, g in ((0x15AD, 0x15CE), (0x15C1, 0x15CC), (0x15DD, 0x15E8)): R(0xC30000 | e, "cursor_place", "wrK", k=g, prep=grade)
    for e, g in ((0x15B8, 0x15C7), (0x15D4, 0x15E3), (0x7D1C, 0x7D2B)): R(0xC30000 | e, "cursor_grid", "wrK", k=g, prep=grade)
    R(0xC37D25, "cursor_place_scroll", "wrK", k=0x7D30, prep=grade)
    # telas de save
    R(0xC315EC, "files_save_screen", "wr", prep=salvo, vezes=600); R(0xC31608, "files_load_screen", "wr", prep=salvo, vezes=600); R(0xC31632, "files_draw", "wr", prep=salvo, vezes=600)
    for n, e in enumerate((0x171D, 0x17CA, 0x182D), 1): R(0xC30000 | e, "file_summary", "wrk", k=n, prep=lambda k, n=n: previa(k, n))
    for n, e in enumerate((0x6F61, 0x6FB8, 0x6FDC), 1): R(0xC30000 | e, "file_faces", "wk", k=n, prep=lambda k, n=n: previa(k, n))
    for n, e in enumerate((0x3AA1, 0x3ABD, 0x3AD9), 1): R(0xC30000 | e, "file_background", "wrk", k=n, prep=lambda k, n=n: previa(k, n))
    for n, e in enumerate((0x3AF5, 0x3B09, 0x3B1D), 1): R(0xC30000 | e, "file_palette", "wk", k=n, prep=lambda k, n=n: previa(k, n))
    R(0xC331A8, "file_background", "wrk", k=1, prep=lambda k: previa(k, 1)); R(0xC331A8, "file_background", "wrk", k=2, prep=lambda k: previa(k, 2)); R(0xC331A8, "file_background", "wrk", k=3, prep=lambda k: previa(k, 3))
    R(0xC31890, "files_send", "", vezes=20); R(0xC318AC, "game_keep"); R(0xC318C1, "game_restore"); R(0xC318D1, "strips", "wK", k=0x18F0); R(0xC336A3, "strips", "wK", k=0x36C2)
    R(0xC31903, "file_faces_add", "wr", prep=rostos); R(0xC319D1, "file_sum"); R(0xC319EB, "file_valid", ret=K.W, saida=Y16, prep=atual)
    R(0xC325DF, "file_commit", "wr", prep=salvo); R(0xC37083, "file_mark", ""); R(0xC37023, "sram_check", "", ret=K.U, saida=CY, prep=marca); R(0xC3704B, "sram_clear", "")
    R(0xC3709B, "new_game", "wr"); R(0xC37068, "cursor_memory_reset"); R(0xC348F7, "cursor_memory_clear")
    # grupo e menu principal
    R(0xC31DD2, "party_equip", "wr"); R(0xC31E2D, "member_confirm", "wr", prep=recusa); R(0xC31E4E, "member_refused", "wr", ret=K.U, saida=CY, prep=recusa); R(0xC34D3D, "skills_known", "wr", prep=recusa)
    R(0xC32130, "scroll_add_skills"); R(0xC324EE, "portraits_restart", "wr", prep=tarefas); R(0xC324F8, "pads_swap")
    R(0xC326B8, "items_keep"); R(0xC326E0, "items_arrange", "wr", prep=itens, vezes=300); R(0xC32706, "items_of_type", "wru", ret=K.W, saida=Y16, prep=itens)
    R(0xC32929, "esper_set", "wr"); R(0xC34F08, "esper_name_lit", "wr"); R(0xC334E6, "esper_name", "wru", prep=com(tela, y=0x421D, w=lambda k: (k.r.random() < .3 and k.w.__setitem__(rd(k.w, 0x67) + 0x1E, 255), k.w)[1]))
    R(0xC32A76, "main_open", "wr"); R(0xC31BA8, "party_load", "wr")
    R(0xC32B39, "spell_apply", "wru", prep=magia); R(0xC32B9A, "clamp_hp", "wu", ret=K.U, saida=CY, prep=magia); R(0xC32BBC, "clamp_mp", "wu", ret=K.U, saida=CY, prep=magia)
    R(0xC32BDE, "spell_after", "wr", prep=magia); R(0xC32C01, "party_refresh", "wr", prep=magia); R(0xC32C14, "spell_helps", "wu", ret=K.U, saida=CY, prep=magia)
    R(0xC32C86, "spell_all", "wr", prep=magia); R(0xC32CCC, "caster_power", "wr", prep=magia); R(0xC32CDF, "caster_equip", "wr", prep=magia); R(0xC32CEA, "spell_pay", "wr", prep=magia)
    R(0xC32D03, "caster_sheet", ret=K.W, saida=Y16); R(0xC32D0B, "target_sheet", ret=K.W, saida=Y16); R(0xC32D13, "spell_chosen", ret=K.B, saida=K.A8); R(0xC3510D, "spell_cost", "wrv", ret=K.B, saida=X8, prep=magia)
    R(0xC32DB7, "target_one", "wr", prep=lambda k: (tela(k), grupo_dedo(k))); R(0xC32DD1, "party_swap"); R(0xC32E10, "row_change"); R(0xC32E3C, "portraits_remove"); R(0xC35807, "portrait_remove_first")
    R(0xC32E62, "main_choose", "wr", prep=com(tela, w=lambda k: (k.w.__setitem__(0x4B, k.r.randrange(7)), k.w)[1])); R(0xC32E7A, "open_config"); R(0xC32E86, "open_items"); R(0xC32E90, "open_member", "wr"); R(0xC32EAA, "open_save")
    R(0xC32EC6, "order_start", "wr"); R(0xC32EEB, "finger_all_add"); R(0xC32F06, "finger_member_hold"); R(0xC32F21, "finger_item_hold")
    R(0xC32F98, "party_cursor", "wr"); R(0xC32FB1, "party_grid", "wr"); R(0xC32FF5, "party_cursor_first", "wr"); R(0xC33008, "party_cursor_place", "wr", prep=lambda k: (tela(k), grupo_dedo(k)))
    R(0xC3304F, "fade_out_add"); R(0xC33056, "fade_in_add"); R(0xC3305D, "mosaic_add")
    R(0xC330F5, "main_draw", "wr", prep=numero, vezes=600); R(0xC33128, "file_draw", "wrk", k=0, prep=com(salvo, w=lambda k: (k.w.__setitem__(0x66, k.r.randrange(1, 4)), k.w)[1]), vezes=600)
    R(0xC3314C, "file_draw", "wrk", k=1, prep=com(salvo, w=lambda k: (k.w.__setitem__(0x66, k.r.randrange(1, 4)), k.w)[1]), vezes=600)
    R(0xC33170, "main_body", "wr", prep=numero, vezes=600); R(0xC3318A, "member_boxes_clean", "wr", vezes=1000); R(0xC33193, "member_boxes", "wr"); R(0xC3319F, "main_send", "", vezes=20)
    R(0xC331D7, "load_question", "wr"); R(0xC331E5, "save_question", "wr"); R(0xC331F3, "main_commands", "wr"); R(0xC33221, "main_totals", "wr", prep=numero)
    R(0xC3326C, "time_update", "wr", prep=tempo); R(0xC33295, "time_text", "wr"); R(0xC332CE, "gold_cap", prep=numero); R(0xC33548, "main_frame", "wr", prep=tempo)
    for i, e in enumerate((0x32F1, 0x333D, 0x3389, 0x33D5)): R(0xC30000 | e, "member_box", "wrk", k=i)
    R(0xC33427, "status_icons", "wruo", prep=com(tela, y=lambda k: 0x3927 + 0x180 * k.r.randrange(4), x=0x1578))
    R(0xC334CF, "name", "wru", prep=com(tela, y=0x3919)); R(0xC3352F, "screen_off"); R(0xC3354E, "wipe_ready"); R(0xC33582, "wipe_add", "wr")
    R(0xC33677, "wipe_down", "wxv", ret=K.B, saida=K.A8, prep=com(tela, x=lambda k: k.r.randrange(256))); R(0xC3368D, "wipe_up", "wxv", ret=K.B, saida=K.A8, prep=com(tela, x=lambda k: k.r.randrange(256)))
    R(0xC37FD9, "text_ready", "wr", prep=com(texto, w=lambda k: (par(k.w, 0x9E89, 0x4000), k.w.__setitem__(0x9EA0, 0), k.w)[2]))
    R(0xC391EC, "status_immune", "wvu", prep=magia); R(0xC391FB, "status_float", "wvu", prep=magia)
    # Config
    R(0xC323A7, "window_color_reset", "wr", prep=config); R(0xC323EC, "config_page_turn", "wr", prep=config); R(0xC32331, "config_confirm", "wr", prep=config)
    R(0xC32368, "config_open_commands", prep=config); R(0xC32379, "config_open_controller", prep=config); R(0xC32388, "config_colors_reset", "wr", prep=config)
    R(0xC3389E, "config_draw", "wr", prep=config, vezes=600); R(0xC33950, "config_rgb", "wr"); R(0xC3395E, "config_palette", "wr"); R(0xC339EA, "config_page2", "wr", prep=grade); R(0xC339F5, "config_page1", "wr", prep=grade)
    R(0xC33A4C, "window_split"); R(0xC33A6B, "window_split_off"); R(0xC33A87, "wallpaper", "wr"); R(0xC33B30, "wallpaper_queue", "wv"); R(0xC33B5B, "wallpaper_palette", "wvx", prep=com(tela, x=lambda k: 32 * k.r.randrange(4)))
    for e, f in ((0x3B8C, "battle"), (0x3BB7, "battle_speed"), (0x3BF2, "message_speed"), (0x3C33, "commands"), (0x3C5C, "gauge"), (0x3C85, "sound"), (0x3CB0, "cursor"), (0x3CDB, "reequip"), (0x3D06, "controller"),
                 (0x3FFD, "magic_order"), (0x403B, "magic_names"), (0x40EA, "window"), (0x4133, "color")): R(0xC30000 | e, "config_" + f, "wr", prep=config)
    R(0xC33D2F, "config_input", "wr", prep=config)
    for i, e in enumerate((0x3D61, 0x3D7A, 0x3DAB, 0x3DE8, 0x3E01, 0x3E1A, 0x3E4E, 0x3E6D, 0x3E86, 0x3E9F, 0x3ECD, 0x3F01, 0x3F3C, 0x3F5B, 0x3F7A)): R(0xC30000 | e, "config_change", "wrk", k=i, prep=config)
    R(0xC33E3F, "sound_mono", "wv"); R(0xC33F99, "font_color"); R(0xC33FAD, "window_color_show", "wu", prep=com(tela, y=lambda k: 14 * k.r.randrange(8))); R(0xC33FC4, "color_store", "wr", prep=config)
    R(0xC34058, "config_magic_name", "wrxy", prep=com(tela, x=lambda k: k.r.randrange(24), y=lambda k: k.r.randrange(1, 4))); R(0xC34116, "scale_digit", "wr", prep=com(tela, w=lambda k: (par(k.w, 0xF7, 0x4000), k.w.__setitem__(0xFA, 0), k.w)[2]))
    R(0xC341C3, "color_bars", "wr", prep=config); R(0xC341FE, "color_split", prep=config); R(0xC34221, "color_join", prep=com(config, w=lambda k: (k.w.__setitem__(slice(0xE0, 0xE3), bytes(k.r.randrange(32) for _ in range(3))), k.w)[1]))
    for i, e in enumerate((0x4263, 0x4250, 0x423D)): R(0xC30000 | e, "color_part", "wrk", k=i, prep=com(config, w=lambda k: (k.w.__setitem__(slice(0xE0, 0xE3), bytes(k.r.randrange(32) for _ in range(3))), k.w)[1]))
    # variaveis, desenhos e cores
    R(0xC300C0, "vectors"); R(0xC368FA, "variables"); R(0xC36904, "scroll_clear"); R(0xC36915, "party_find", "wr", prep=com(tela, w=lambda k: (k.w.__setitem__(slice(0x1850, 0x1860), bytes(k.r.choice((0, k.r.randrange(256))) for _ in range(16))), k.w)[1]))
    R(0xC36989, "party_store"); R(0xC369A9, "party_keep"); R(0xC369BA, "text_list", "wrou", prep=lambda k: (tela(k), [setattr(k, *p) for p in zip("xy", k.r.choice(LISTAS))])); R(0xC369DC, "window_strips"); R(0xC36A08, "window_strips_off")
    for e, m in zip((0x6A15, 0x6A19, 0x6A1E, 0x6A23, 0x6A28, 0x6A2D, 0x6A32, 0x6A37, 0x6A3C, 0x6A41, 0x6A46, 0x6A4B), range(0, 0x6000, 0x800)): R(0xC30000 | e, "map_clear", "wK", k=m, vezes=200)
    R(0xC36A87, "load_all", "wr", vezes=100); R(0xC36B13, "load_font", "r", vezes=10); R(0xC36B37, "load_window_font", "r", vezes=10); R(0xC36BBC, "window_colors_reset", "wr"); R(0xC36BE8, "palette_base_load", "wr")
    R(0xC36C09, "portrait_palettes", "wr"); R(0xC36C60, "palette_window_load", "wr"); R(0xC36C84, "palette_cursor_load", "wr"); R(0xC36CC7, "palette_map_load", "wr"); R(0xC36CE9, "load_party_sprites", "wr", vezes=100)
    R(0xC36D67, "sprite_row_clear", larg="00"); R(0xC36D79, "load_walkers", "wr", vezes=100); R(0xC36E67, "load_cursor", "r", vezes=10); R(0xC36E82, "portraits_load", "wr", vezes=1000); R(0xC36EBF, "portrait_queue", "wr")
    R(0xC36FA6, "face_id", "wv", ret=K.B, saida=K.A8, prep=com(tela, v=lambda k: k.r.choice((14, k.r.randrange(256))))); R(0xC37000, "load_portrait", "ro", larg="00", prep=com(tela, x=lambda k: 0x320 * k.r.randrange(16)), vezes=200); R(0xC37010, "unused_clear"); R(0xC3A796, "popup_clear")
    # banco D4
    R(0xD4CA00, "party_clear"); R(0xD4CA1D, "gradient", "wrv", prep=com(tela, v=lambda k: k.r.randrange(2))); R(0xD4CB8F, "floor"); R(0xD4CBFC, "ending_floor"); R(0xD4CD48, "video_menu", "", vezes=20); R(0xD4CDF3, "variables")
    R(0xD4CE55, "name_brightness"); R(0xD4CE8C, "video_title", "", vezes=20); R(0xD4CED7, "video_mode7", "", vezes=20); R(0xD4CF22, "windows", "", vezes=20); R(0xD4CF3B, "buffer_keep"); R(0xD4CF4B, "buffer_restore")

"""Janelas do campo (banco C0) para o conferidor: texto das conversas, molduras, cores e fundos animados."""
from rotinas_campo import campo, le, par
from rotinas_telas import com

TEXTO = 0x14000                                      # texto inventado, na WRAM (7F:4000)


def janela(k):
    """Uma conversa no meio: da ROM ou inventada, com ou sem palavra em espera."""
    campo(k); r, w = k.r, k.w
    if r.random() < .5: a = 0xCD0000 + r.randrange(0x1F000)
    else:
        a = 0x7E0000 + TEXTO; w[TEXTO:TEXTO + 64] = bytes(r.choice((r.randrange(0x20, 0x7F), r.randrange(0x80, 256), 0x7F, 0, r.randrange(1, 0x20))) for _ in range(64))
        w[TEXTO] = r.choice((w[TEXTO], r.randrange(0x20)))
    if r.random() < .1: a = r.choice((0xCDFFFD, 0xCE00FE, 0xCD10FF))
    w[0xC9], w[0xCA], w[0xCB] = a & 255, a >> 8 & 255, a >> 16
    ler = lambda e: w[e - 0x7E0000] if e < 0x800000 else k.rom[e - 0xC00000]
    if ler(a) == 0x14 and not ler(a + 1): return janela(k)                     # zero espacos daria a volta na memoria
    for i in range(16):
        n = r.randrange(1, 7); w[0x1602 + 37 * i:0x1608 + 37 * i] = bytes(r.randrange(0x80, 0xC0) for _ in range(n)) + b"\xff" * (6 - n)
    if le(w, 0xC9) and a >= 0xCD0000 and r.random() < .3: w[0xCF] = 0x80
    w[0x755:0x75C] = bytes(r.choice((0, r.randrange(10))) for _ in range(7)); w[0x583] = r.choice((r.randrange(256), 0xCF)); w[0x584] = r.randrange(54)
    if r.random() < .1: w[0x755:0x75B] = bytes(6)
    par(w, 0xC1, r.randrange(4) << 9 | r.randrange(14) << 5); par(w, 0xC3, r.randrange(4) << 9 | r.randrange(14) << 5)
    w[0xBF] = r.choice((4, r.randrange(4, 0xE0), r.randrange(4, 0x80))); w[0xC8] = r.choice((0xE0, 0xE0, 0xF8)); w[0xC5] = r.choice((0, 1)); w[0x568] = 1
    n = r.randrange(1, 7); w[0x9183:0x9183 + n + 1] = bytes(r.randrange(0x20, 0x7F) for _ in range(n)) + b"\0"
    w[0xCF] = 0x80 if r.random() < .8 else r.randrange(n); w[0x56F] = r.randrange(5); par(w, 0xCD, r.randrange(0x20, 0x480))


def comando_texto(k):                                # comandos e o primeiro byte de cada um
    janela(k); r, w = k.r, k.w; w[0xCF] = 0x80; w[0xC9:0xCC] = bytes((0, 0x40, 0x7F)); c = w[TEXTO] = r.choice(tuple(range(0x17)) + tuple(range(0x19, 0x20)))
    w[TEXTO + 1] = r.randrange(1, 8) if c == 0x14 else r.randrange(256)


def conversa(k):
    comando_texto(k) if k.r.random() < .2 else janela(k); r, w = k.r, k.w
    w[0x567] = r.choice((0, 1, r.randrange(100))); w[0x568] = r.choice((0, 1, 1, 1, 0x80)); w[0x745] = r.choice((0, 8))
    par(w, 0x569, r.choice((0, 0, 0, 0, r.randrange(1, 900)))); par(w, 0x56B, r.choice((0, 0, 0x8001, 0x8000, 0x8000 | r.randrange(900), 1, 0x100)))
    w[0xD3] = r.choice((0, 1, 1, 2, 2)); w[0xCC] = r.choice((0, 0, 9, r.randrange(10))); w[0x56F] = r.randrange(5); w[0x56E] = r.randrange(max(1, w[0x56F])); w[0x56D] = r.choice((0, 1))
    w[7] = r.choice((0, 1 << r.randrange(4), r.randrange(256))); w[6] = r.choice((0, 0x80, r.randrange(256)))


def titulo(k):
    janela(k); r, w = k.r, k.w; w[0x520] = r.randrange(73); w[0x1EB9] &= 0xBF if r.random() < .9 else 0xFF; w[0x745] = r.choice((8, 8, 8, 0)); w[0x568] = 0; w[0xCF] = 0x80; w[0xC8] = 0xE0


def quadro(k):
    campo(k); r, w = k.r, k.w; w[0xBA] = r.choice((0, 1, 1, 0x80, 0x81)); w[0xBB] = r.randrange(6); w[0xBC] = r.randrange(16); w[0x564] = r.choice((0, 0, 1, 2))


def fundo(k): campo(k); k.w[0x53B] = k.r.randrange(21) | k.r.randrange(7) << 5


def fundo_andando(k):
    fundo(k); r, w = k.r, k.w
    if r.random() < .2: w[0x53B] = 0
    if r.random() < .2: w[0x53B] &= 0x1F


def anima(k):
    campo(k); r, w = k.r, k.w; w[0x53A] = n = r.randrange(11)
    for i in range(2):
        a = 0x9825 + 12 * max(0, n - 1) + 6 * i; b = 0x10E7 + 8 * i; t = k.rom[a:a + 6]
        w[b + 3], w[b + 1] = t[0], t[1]; w[b + 4:b + 8] = t[2:6]
        w[b] = r.choice((t[1] - 1 & 255, r.randrange(max(1, t[1])))); w[b + 2] = max(0, (t[0] & 15) - r.choice((1, r.randrange(1, 16))))
        if r.random() < .2: w[b + 3] &= 0x8F


def pacote(k):
    """Dados comprimidos de verdade: os planos animados e os textos do jogo usam o mesmo formato."""
    campo(k); r, w = k.r, k.w; i = r.randrange(6); a = le(k.rom, 0x26CDA0 + 3 * i) + 0xCDC0; par(w, 0xF3, a); w[0xF5] = 0xE6; par(w, 0xF6, r.randrange(0x2000, 0xA000)); w[0xF8] = r.choice((0x7E, 0x7F))


def registra(K):
    def R(e, f, args="w", prep=campo, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=com(prep, a=0), db=0, **o)
    for e, f, args, prep in ((0x7F64, "dialog_reset", "w", campo), (0x88A9, "text_clear", "w", campo), (0x857E, "text_vram_clear", "", campo), (0x8603, "text_send", "w", janela), (0x8642, "text_pack", "w", janela),
                             (0x88D3, "glyph_merge", "w", janela), (0x8967, "text_shift", "w", janela), (0x898A, "glyph", "wr", janela), (0x848A, "text_widths", "wr", campo), (0x84D0, "text_char", "wr", janela),
                             (0x851A, "text_line", "wr", janela), (0x8554, "text_page", "wr", janela), (0x8067, "text_word", "wr", janela), (0x824D, "text_step", "wr", comando_texto), (0x824D, "text_step", "wr", janela),
                             (0x814C, "dialog_frame", "wr", conversa), (0x879A, "cursor_draw", "wr", campo), (0x7FE5, "title", "wr", titulo), (0x2EA8, "title_open", "w", campo), (0x2FED, "title_close", "w", titulo),
                             (0x3040, "window_keep", "w", quadro), (0x3081, "window_step", "wr", quadro), (0x8D17, "palette_anim_load", "wr", anima), (0x8D74, "palette_anim", "wr", anima),
                             (0x8ED5, "tile_anim_start", "wr", fundo), (0x8EDC, "tile_anim_load", "wr", fundo), (0x8FB1, "tile_anim_load_top", "wr", fundo), (0x903F, "tile_anim_send", "w", fundo_andando), (0x9178, "tile_anim_send_top", "w", fundo_andando)):
        R(e, f, args, prep, vezes={"tile_anim_start": 200, "tile_anim_load": 200, "tile_anim_load_top": 200, "title": 300}.get(f), passos=20000000)
    R(0x85B0, "text_vram_wipe", "wr", com(campo, w=lambda k: (k.w.__setitem__(0xCC, k.r.randrange(10)), k.w)[1]))
    R(0x883E, "cursor_send", "w", com(janela, w=lambda k: (k.w.__setitem__(0x582, k.r.randrange(3)), k.w)[1]))
    R(0x046C, "unpack", "wr", pacote, vezes=200, passos=20000000)

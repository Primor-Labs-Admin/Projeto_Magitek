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
    w[0x62CA] = r.randrange(4)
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

"""Efeitos de tela do campo (banco C0) para o conferidor: luzes, tremor, escurecer, cores e envio dos sprites."""
from rotinas_campo import OBJ, campo, le, par
from rotinas_telas import com


def luz(k):
    campo(k); r, w = k.r, k.w; w[0x77B] = r.choice((0x80, 0x80, 0x80, 0)) | r.randrange(32); w[0x77C] = 2 * r.choice((0, 1, 2, r.randrange(64), r.randrange(32))); w[0x781] = r.choice((1, 1, 1, 0)); par(w, 0x77F, OBJ * r.randrange(48)); w[0x521] = r.randrange(256) | r.choice((0, 0x20))
    for o in (le(w, 0x803), le(w, 0x77F)):
        for e, c in ((0x86A, 0x5C), (0x86D, 0x60)): par(w, o + e, le(w, c) + r.randrange(0x100))


def tremor(k):
    campo(k); r, w = k.r, k.w; w[0x74A] = r.randrange(256)


def escuro(k):
    campo(k); r, w = k.r, k.w; w[0x4A] = r.choice((0x10, 0x90, 0x81, r.randrange(256))); w[0x4C] = r.choice((0, 0xF0, 0xFF, r.randrange(256)))


def veneno(k):
    campo(k); r, w = k.r, k.w; w[0x11F0] = r.choice((0, 15, r.randrange(256))); par(w, 0x796, r.choice((0, r.randrange(0x1000), r.randrange(0x100))))


def passo(k):
    """O grupo parado no meio de uma casa, sem cena: o momento em que encontros, relogios, entradas e o menu podem agir."""
    campo(k); r, w = k.r, k.w; o = le(w, 0x803); raro = lambda *v: r.choice(v) if r.random() < .06 else 0
    for e in (0x84, 0x59, 0x78E, 0x56, 0x4A, 0x55E, 0x87E + o, 0x869 + o, 0x86C + o): w[e] = raro(1, 2)
    w[0x86A + o] &= 0xF0; w[0x86D + o] &= 0xF0
    if r.random() < .06: w[r.choice((0x86A, 0x86D)) + o] |= 1
    w[0x87C + o] = 2 | r.randrange(16) << 4 if r.random() < .95 else r.randrange(256); w[0xE5:0xE8] = b"\0\0\xca" if r.random() < .95 else r.choice((b"\1\0\xca", b"\0\0\xcb"))
    w[0x57] = r.choice((1, 1, 1, 0)); w[0x525] = 0x80 if r.random() < .95 else 0; w[0x1EB9] &= 0xDF if r.random() < .95 else 255; w[0x1EB8] &= 0xFB if r.random() < .9 else 255; w[6] = r.choice((0x40, 0x40, 0xFF, 0)); w[0x1F6F] = r.choice((0, 0xFF, r.randrange(256)))
    par(w, 0xDA, OBJ * r.randrange(48)); w[0x1F64] = r.randrange(2); w[0x11F9] = r.randrange(256); w[0x1DDD:0x1E1D] = bytes(r.choice((0, 0, 0, r.randrange(1, 256))) for _ in range(63)) + b"\1"
    for i in range(4): t = 0x1189 + 6 * i; par(w, t, r.choice((0, 1, r.randrange(65536)))); w[t + 2:t + 5] = r.choice((b"\0\0\0", b"\0\0\1", r.randbytes(3)))
    m = 0x40000 + 2 * le(w, 0x82); a, b = le(k.rom, m), le(k.rom, m + 2)
    if a < b and r.random() < .7: e = 0x40000 + a + 5 * r.randrange((b - a) // 5); w[0xAF:0xB1] = k.rom[e:e + 2]


def registra(K):
    def R(e, f, args="w", prep=campo, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=com(prep, a=0), db=0, **o)
    for e, f, args in ((0x0592, "screen_setup", ""), (0x0FE9, "sprites_hide", "w"), (0x0FBF, "sprite_list_send", ""), (0x1001, "colors_send", ""), (0x0F4D, "fade_in", "w"), (0x04F8, "page_clear", "w")): R(e, f, args, vezes=50)
    R(0x0F95, "vram_send"); R(0x063C, "window_masks", "wr", com(campo, w=lambda k: ([k.w.__setitem__(e, 0) for e in (0x77B, 0x781) if k.r.random() < .7], k.w)[1])); R(0x034E, "map_music", prep=com(campo, w=lambda k: (k.w.__setitem__(0x53C, k.r.choice((0, k.r.randrange(256)))), k.w)[1]))
    R(0x0F5F, "fade_step", prep=escuro); R(0x0E37, "poison_flash", "wr", veneno); R(0x0EA0, "shake_step", "wr", tremor); R(0x06AF, "spotlight", prep=luz); R(0x0823, "pyramid", "wr", luz); R(0x0BBD, "searchlight", "wr", luz); R(0x0D95, "color_waves", "wr")
    for e, f in ((0x07E2, "sine"), (0x0801, "cosine")): R(e, f, "wr", ret=K.B, saida=lambda q: q.a & 255)
    R(0xBBCC, "timers_step", prep=passo); R(0xBBF1, "timer_scene", prep=passo); R(0xBC6F, "step_scene", "wr", passo); R(0xBD8D, "new_game", "wr", vezes=30); R(0x989D, "scene_none")
    R(0xC32D, "encounter", "wr", passo); R(0xC176, "world_encounter", "wr", com(passo, w=lambda k: (k.w.__setitem__(slice(0x1200, 0x1300), k.r.randbytes(256)), k.w)[1]), ret=K.B, saida=lambda q: q.a & 255); R(0xC5D4, "menu_button", prep=passo)
    letras = com(campo, w=lambda k: (k.w.__setitem__(0x531, k.rom[0x2D8F11 + 33 * k.r.randrange(415)]), k.w)[1])
    R(0xC880, "map_letters_load", "wr", letras, vezes=100); R(0xC72A, "map_letters_send", "wr", com(campo, w=lambda k: (k.w.__setitem__(slice(0x633, 0x643), k.r.randbytes(16)), k.w)[1]), vezes=50); R(0xC723, "map_letters", "wr", letras, vezes=50)

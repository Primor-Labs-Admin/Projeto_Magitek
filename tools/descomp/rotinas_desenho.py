"""Desenho dos personagens do campo (banco C0) para o conferidor: lista de sprites e envio das poses ao video."""
from rotinas_campo import CAMERA, OBJ, campo, le, par
from rotinas_telas import com


def tabelas(k):
    """As tabelas que o jogo monta ao carregar o mapa: a vaga de cada sprite nos bits extras."""
    campo(k); r, w = k.r, k.w
    for i in range(256): w[0x7800 + i], w[0x7900 + i], w[0x7A00 + i] = i >> 4, k.rom[0x571C + (i & 15)], k.rom[0x572C + (i & 15)]
    w[0x47] = r.randrange(256)


def povo(k):
    """Objetos de todo tipo, a maioria dentro da tela ou na beira dela."""
    tabelas(k); r, w = k.r, k.w; w[0xDD] = r.choice((48, 48, 2 * r.randrange(1, 25)))
    for e in (0x5C, 0x60, 0x64, 0x68): par(w, e, r.choice((0, r.randrange(0x400))))
    par(w, 0x7F, r.choice((0, 0, r.randrange(8), 0xFFFE))); w[0x45] = r.randrange(256); par(w, 0xB4, r.choice((0xF8, 0x1B8)))
    for i in range(50):
        o = OBJ * i; preso = 8 * r.randrange(2)
        for e, c in ((0x86A, 0x5C), (0x86D, 0x60)): par(w, o + e, le(w, c + preso) + r.choice((r.randrange(0x110), r.randrange(0x110), r.randrange(-0x30, 0x30), r.randrange(65536))))
        par(w, 0x86F + o, r.choice((0, 0, r.randrange(0x30)))); par(w, 0x871 + o, r.choice((0, 0x40))); par(w, 0x799 + 2 * i, o) if i < 49 else None
        w[0x868 + o] = r.choice((0, 0, 0, 0x20, 0x40, 0x60, 0x80, 0x80, 0xA0, 0xC0, 0xE0)) | r.randrange(2)
        w[0x876 + o], w[0x877 + o] = r.randrange(128), r.randrange(128); w[0x879 + o] = r.randrange(0xA5); w[0x87C + o] = r.randrange(16) | 0x80 * (preso > 0) | r.choice((0, 0x20))
        w[0x88C + o] = r.choice((0, 0, 0, 0x40, 0x80, r.randrange(256))); w[0x880 + o] = r.choice((0, 0x10, 0x20, 0x30)) | 2 * r.randrange(8); w[0x881 + o] = r.choice((0, 0x10, 0x20, 0x30)) | 2 * r.randrange(8)
    for i in range(24): par(w, 0x803 + 2 * i, OBJ * r.randrange(49))
    for i in range(24): par(w, 0x10F7 + 2 * i, r.choice((CAMERA, OBJ * r.randrange(48))))


def coisa(k): povo(k); k.y = OBJ * k.r.randrange(16, 48); k.w[0x78F] = k.r.randrange(33)


def cobertura(k):
    campo(k); r, w = k.r, k.w; w[0x74], w[0x76] = r.choice((0, 1, 255)), r.choice((0, 1, 255))
    for i in range(4): w[0x765 + 4 * i] = r.choice((0, r.randrange(256)))


def registra(K):
    def R(e, f, args="w", prep=campo, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=com(prep, a=0), db=0, **{"vezes": None, **o})
    for e, f, args, n in ((0x55EF, "sprites_none", "w", 50), (0x566A, "who_clear", "w", 10), (0x56B1, "sprite_vram_clear", "w", 10), (0x567F, "sprite_vram_common", "", 10), (0x560A, "sprites_start", "w", 10),
                          (0x56E3, "sprite_bits", "wr", 10), (0x50EB, "sprite_palettes", "wr", 10), (0x6974, "sprite_outline", "wr", 10), (0x6ADB, "timer_font", "wr", 10)): R(e, f, args, vezes=n)
    R(0x5104, "portrait", "wr", com(campo, w=lambda k: (k.w.__setitem__(0x795, k.r.randrange(17)), k.w.__setitem__(0x1EB8, k.r.randrange(256)), k.w)[2]), vezes=200)
    R(0x547E, "sprite_upload", "wru", coisa); R(0x5454, "sprites_upload", "wr", coisa, vezes=300)
    R(0x677B, "sprites_send", "wr", povo); K.rotina(0xC06879, "sprite_send_one", "wrvo", larg="80", db=0, prep=com(povo, v=lambda k: k.r.randrange(256), a=0, x=lambda k: k.r.randrange(0x8000)), vezes=400)
    R(0x5938, "sprites_lead", "w", povo); R(0x5A2D, "sprites_draw", "wr", povo)
    R(0xCC95, "overlay_draw", "w", cobertura); R(0x6A04, "timer_draw", "wr", com(campo, w=lambda k: (k.w.__setitem__(0x1188, k.r.randrange(256)), par(k.w, 0x1189, k.r.randrange(65536)), k.w)[2]))

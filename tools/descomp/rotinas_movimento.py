"""Movimento no campo (banco C0) para o conferidor: passos, roteiros dos objetos, conversa, bau e porta."""
from rotinas_campo import CAMERA, NINGUEM, OBJ, campo, inicios, le, par
from rotinas_telas import com

ROTEIRO = 0x14000                                    # roteiro inventado, na WRAM (7F:4000)
TIPOS = (0xF7, 0, 1, 2, 3, 4, 7, 9, 0x0A, 0x1B, 0x21, 0x22, 0x27, 0x41, 0x42, 0x81, 0x82, 0xC1, 0x43, 0x83, 0x0B, 0x13)


def chao(k):
    """Um mapa com todo tipo de piso e gente espalhada por ele."""
    campo(k); r, w = k.r, k.w
    w[0x86], w[0x87] = r.choice((15, 31, 63, 127)), r.choice((15, 31, 63))              # a tabela de quem esta em cada casa so tem 64 linhas
    for i in range(256): w[0x7600 + i] = r.choice(TIPOS) if r.random() < .8 else r.randrange(256); w[0x7700 + i] = r.choice((0x8F, 0x8F, 0x0F, 0x4F, 0xCF, 0xFF, r.randrange(256)))
    for t in (0x15, 0x17, 0x1C): w[0x7600 + t] = r.choice((0x22, 0x27, 0xF7, 0x01))
    livre = r.random(); w[0x2000:0x6000] = bytes(0xFF if r.random() < livre else 2 * r.randrange(48) for _ in range(0x4000))
    w[0x59] = w[0x84] = w[0xBA] = w[0x55E] = 0; w[0x47] = r.randrange(256); w[0xDD] = r.choice((48, 48, 2 * r.randrange(1, 25))); w[0xB2] = r.choice((1, 1, 2, 3)); w[0x4C] = 0xF0; w[0x1EB9] &= 0x7F
    par(w, 0xB4, r.choice((0xF8, 0x1B8)))
    for e in (0x55A, 0x55B, 0x55C): w[e] = r.choice((0, 0, 0, 5, 5, 5, 4))
    if r.random() < .8: w[0xE5:0xE8] = b"\0\0\xca"
    for i in range(50):
        o = OBJ * i; w[0x875 + o] = r.randrange(6); w[0x87E + o] = r.randrange(9); w[0x882 + o] = r.choice((0, 0, 0, r.randrange(256))); w[0x886 + o] = r.choice((0, 0, r.randrange(9)))
        w[0x888 + o] = r.choice((1, 2, 3, 4, r.randrange(8))); w[0x868 + o] = r.choice((0, 1)) | r.choice((0, 0, 0, 2, 4, 6)) | r.randrange(4) << 3 | r.choice((0, 0, 0x20, 0x40, 0x60, 0x80)); w[0x88C + o] = r.choice((0, 0, 0, r.randrange(256)))
        w[0x887 + o] = r.choice((0, 0, r.randrange(256))); par(w, 0x871 + o, r.choice((0, 0x40, 0xFFC0, 0x20, r.randrange(65536)))); par(w, 0x873 + o, r.choice((0, 0x40, 0xFFC0, 0x20, r.randrange(65536))))
        if r.random() < .5: w[0x869 + o] = w[0x86C + o] = 0; w[0x86A + o] &= 0xF0; w[0x86D + o] &= 0xF0
        w[0x87A + o] = w[0x86A + o] >> 4 | (w[0x86B + o] << 4) & 0xF0; w[0x87B + o] = w[0x86D + o] >> 4 | (w[0x86E + o] << 4) & 0xF0; w[0x87A + o] &= w[0x86]; w[0x87B + o] &= w[0x87]
        if r.random() < .4: w[0x2000 + le(w, 0x87A + o)] = 2 * min(i, 47)
        w[0x87D + o] = r.choice((0, 1, 2, 3, r.randrange(256))); w[0x878 + o] = w[0x879 + o] = r.randrange(0xA5)
        roteiro(k, o)
    for e in (0x62C, 0x62D, 0x62E, 0x62F): w[e] = r.choice((255, r.randrange(128)))
    w[0x559] = r.choice((0, 0, 1)); w[6] = r.choice((0x80, 0x80, r.randrange(256))); w[7] = r.choice((1, 2, 4, 8, 1, 2, 4, 8, 0, r.randrange(16)))
    w[0x743] = r.choice((0, 1, 2, 3, 0x80)); w[0x744] = r.choice((1, 2))
    if r.random() < .5: w[0x1FC0] &= 0x7F
    w[0xB3] = r.randrange(1, 9)


COMANDOS = (0xC6, 0xC7, 0xC8, 0xC9, 0xCC, 0xCD, 0xCE, 0xCF, 0xD1, 0xD5, 0xD7, 0xDC, 0xDD, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFF)


def roteiro(k, o, comeco=None):
    """Um roteiro que sempre chega a uma espera: cada comando e seguido de pausas."""
    r, w = k.r, k.w; e = ROTEIRO + 128 * (o // OBJ); d = bytearray([0xE0, 0, 0xE0, 0] * 32); n = 40
    for _ in range(r.randrange(1, 5)):
        c = comeco or r.choice((r.choice(COMANDOS), r.randrange(0x80, 0xB0), r.randrange(0x80), 0xC0 | r.randrange(6), r.choice(COMANDOS))); comeco = None; d[n] = c
        d[n + 1:n + 4] = bytes((r.randrange(16), r.randrange(16), r.randrange(4)))
        if c in (0xFA, 0xFB, 0xFC, 0xFD): d[n + 1] = r.choice((4, 8, 12))
        if 0xE1 <= c <= 0xE6 or c == 0xC9: d[n + 1] = r.randrange(256)
        if c == 0xC8: d[n + 1] = r.randrange(4)
        n += 1 + (c in (0xC8, 0xC9, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xFA, 0xFB, 0xFC, 0xFD)) + (c == 0xE0) + 3 * (c == 0xF9) + 2 * (c == 0xD5)
        if c in (0xFC, 0xFD, 0xFB, 0xFA): break
    d[n:] = (b"\xe0\x00" * 64)[:128 - n]
    if c in (0xFC, 0xFA): v = d[n - 1]; d[n - 2 - v:n - 2] = (b"\xe0\x00" * 8)[:v]                 # o desvio para tras cai em uma pausa
    w[e:e + 128] = d; par(w, 0x883 + o, (e + 40) & 0xFFFF); w[0x885 + o] = 0x7F


def objeto(k):
    chao(k); k.x = k.y = OBJ * k.r.randrange(48); k.a = 0


def perto(k):                                        # o grupo, com o objeto da vez no lugar de quem anda
    chao(k); r, w = k.r, k.w; k.y = le(w, 0x803); par(w, 0xDA, k.y); arredores(k)


def arredores(k):
    """Pisos coerentes em volta do grupo: os casos raros aparecem."""
    r, w = k.r, k.w; o = le(w, 0x803); x, y = le(w, 0x86A + o) >> 4 & 255, le(w, 0x86D + o) >> 4 & 255
    for dy in range(-2, 2):
        for dx in range(-1, 2):
            yy = y + dy & w[0x87] if dy else y; e = (yy & 63) << 8 | (x + dx & w[0x86]); w[0x10000 + e] = r.choice((w[0x10000 + e], r.choice((0x15, 0x17, 0x1C)), r.randrange(256)))
    w[0x643:0x743] = bytes(255 if r.random() < .5 else r.randrange(256) for _ in range(256))
    around = [w[0x10000 + ((y - 2 + i & w[0x87] if i != 2 else y) << 8 | (x - 1 + j & w[0x86]))] for i in range(4) for j in range(3)]
    w[0xA3:0xAF] = bytes(around); w[0xB6], w[0xB7], w[0xB8], w[0xB9] = w[0x7600 + w[0xA7]], w[0x7700 + w[0xA7]], w[0x7600 + w[0xAA]], w[0x7700 + w[0xAA]]
    w[0xAF], w[0xB0] = x, y; w[0x1129:0x1159] = bytes(48); par(w, 0x1127, 2 * r.choice((0, 23, r.randrange(24))))
    if r.random() < .6: w[0x867 + o], w[0x87C + o] = 0xC0 | w[0x1A6D], 2


def porta(k):
    perto(k); r, w = k.r, k.w; o = k.y; w[0x87F + o] = r.choice((0, 0, 2, 2, 1)); t = r.choice((0x15, 0x17, 0x1C)); w[0xAD if w[0x87F + o] else 0xA7] = t; w[0x7600 + t] = r.choice((0x22, 0x27, 0x27, 0xF7, 1))
    y = w[0xB0] - (0 if w[0x87F + o] else 2) + 1 & 255; w[0x2000 + (y << 8 | w[0xAF])] = r.choice((255, 255, 4))


def portas_abertas(k):
    chao(k); r, w = k.r, k.w; n = r.randrange(24); par(w, 0x1127, 2 * n)
    for i in range(n): par(w, 0x1129 + 2 * i, e := r.randrange(0x4000)); w[0x10000 + e] = r.choice((5, 7, 0x0C, r.randrange(256)))


def conversar(k):
    perto(k); r, w = k.r, k.w; o = k.y; w[0x87C + o] = 2; w[0x87F + o] = r.randrange(4); d = ((0, -1), (1, 0), (0, 1), (-1, 0))[w[0x87F + o]]; n = r.randrange(16, 48); w[0xE5:0xE8] = b"\0\0\xca"
    x, y = w[0xAF] + d[0], w[0xB0] + d[1]
    if r.random() < .3: w[0x2000 + ((y & w[0x87]) << 8 | x & w[0x86])] = 255; w[0x7600 + w[0x10000 + ((y & w[0x87]) << 8 | x & w[0x86])]] = 7; x += d[0]; y += d[1]
    w[0x2000 + ((y & w[0x87]) << 8 | x & w[0x86])] = 2 * n; w[0x87C + OBJ * n] = r.choice((1, 3, 0x21, 0, 4, 0x41)); w[0x888 + OBJ * n] = r.randrange(8); w[0xB8] = r.choice((1, 2, 3, 4, r.randrange(256))); w[0x889 + OBJ * n:0x88C + OBJ * n] = bytes((r.randrange(256), r.randrange(256), r.randrange(4)))


def bau(k):
    from rotinas_campo import baus
    perto(k); r, w = k.r, k.w
    while le(k.rom, 0x2D82F4 + 2 * (m := r.randrange(3, 0x19F))) == le(k.rom, 0x2D82F6 + 2 * m): pass
    par(w, 0x82, m); a, b = le(k.rom, 0x2D82F4 + 2 * m), le(k.rom, 0x2D82F6 + 2 * m); e = 0x2D8634 + r.randrange(a, b, 5); f = w[0x87F + k.y] = r.randrange(4); w[0x86] = w[0x87] = 127
    x, y = k.rom[e], k.rom[e + 1]; w[0x87A + k.y] = x - (0, 1, 0, -1)[f] & 127; w[0x87B + k.y] = y - (-1, 0, 1, 0)[f] & 127
    w[0x2000 + (y << 8 | x)] = 255; w[0x10000 + (y << 8 | x)] = r.choice((0x13, 0x13, 0x55)); w[6] |= 0x80; w[0x1E40:0x1E70] = bytes(r.randrange(256) & r.randrange(256) for _ in range(48)); w[0xE5:0xE8] = b"\0\0\xca"
    w[0x1862] = r.choice((0, 0x98, 0x97)); w[0x1861] = r.choice((w[0x1861], 0x96, 0x95)); w[0x1869 + r.randrange(256)] = 255
    if r.random() < .1: w[0x87A + k.y] ^= 1


def encosta(k):
    chao(k); r, w = k.r, k.w; k.y = OBJ * r.choice((r.randrange(16, 48), r.randrange(16, 48), r.randrange(16))); w[0x87C + k.y] |= 0x40; w[0xE5:0xE8] = b"\0\0\xca"
    for e in (0x59, 0x84, 0x55E): w[e] = r.random() < .03


def encontro(k):
    chao(k); r, w = k.r, k.w; w[0x55E] = r.choice((1, 1, 1, 0, 2)); w[0x55F] = r.randrange(4); par(w, 0x560, OBJ * r.randrange(16)); par(w, 0x562, OBJ * r.randrange(16, 48)); o = le(w, 0x803)
    if r.random() < .9: w[0x869 + o] = w[0x86C + o] = 0; w[0x86A + o] &= 0xF0; w[0x86D + o] &= 0xF0
    a = le(w, 0x560); w[0x541] = (le(w, 0x86A + a) >> 4) + r.choice((0, 1, -1, r.randrange(-60, 60))) & 255; w[0x542] = (le(w, 0x86D + a) >> 4) + r.choice((0, 1, -1, r.randrange(-60, 60))) & 255


def quadro(k):
    """A vez de seis objetos: o primeiro e o grupo quando $47 e multiplo de 4."""
    chao(k); arredores(k); r, w = k.r, k.w; par(w, 0x803, OBJ * r.randrange(16)); o = le(w, 0x803); arredores(k); w[0x867 + o], w[0x87C + o] = 0xC0 | w[0x1A6D], r.choice((2, 2, 2, 4))
    for i in range(1, 24): par(w, 0x803 + 2 * i, OBJ * r.randrange(16, 48))
    if r.random() < .2: par(w, 0x803 + 2 * r.randrange(24), CAMERA)
    for i in range(16, 49): w[0x87C + OBJ * i] = r.choice((0, 1, 1, 1, 2 if r.random() < .02 else 3, 3, 4)) | r.choice((0, 0, 0x20, 0x40, 0x10, 0x80))


def jogador(k):
    quadro(k); r, w = k.r, k.w; par(w, 0xDA, le(w, 0x803)); w[0xE5:0xE8] = b"\0\0\xca"; w[0x868 + le(w, 0x803)] &= r.choice((0xF9, 0xFF)); w[0x55A:0x55D] = bytes(r.choice((0, 0, 0, 5, 4)) if r.random() < .3 else 0 for _ in range(3))
    o = le(w, 0x803)
    if r.random() < .4:                              # escadaria
        t = w[0x10000 + (w[0xB0] << 8 | w[0xAF])]; w[0x7600 + t] = r.choice((0x41, 0x81, 0x42, 0x82, 0x43, 0x83, 0x45, 0x85)); w[7] = r.choice((1, 2))
        for a in w[0xA3:0xAF]:
            if r.random() < .5 and a != t: w[0x7600 + a] = r.choice((0x41, 0x81, 0xC1, 0xC2, 0xF7))
    if r.random() < .3: conversa_perto(k)


def conversa_perto(k):
    r, w = k.r, k.w; f = w[0x87F + le(w, 0x803)] & 3; d = ((0, -1), (1, 0), (0, 1), (-1, 0))[f]; w[0x2000 + ((w[0xB0] + d[1] & w[0x87]) << 8 | w[0xAF] + d[0] & w[0x86])] = 2 * r.randrange(16, 48); w[7] = 0


def coberta(k):
    perto(k); r, w = k.r, k.w; w[0x87C + k.y] = r.choice((2, 2, 2, 2, 0x12, 3)); w[0x87E + k.y] = r.randrange(9); w[0xB2] = r.choice((1, 1, 2, 3)); w[0x74], w[0x76] = r.choice((0, 255)), r.choice((0, 255))
    par(w, 0x5C, le(w, 0x86A + k.y) - r.randrange(200)); par(w, 0x60, le(w, 0x86D + k.y) - r.randrange(200)); w[0xB8] = r.choice((w[0xB8], r.choice((0x41, 0x82, 0xC1, 0x45))))


def comando(c):
    def f(k):
        chao(k); r, w = k.r, k.w; k.y = OBJ * r.choice((r.randrange(16), r.randrange(48), le(w, 0x803) // OBJ, 48)); par(w, 0xDA, k.y); w[0xDE] = 1; w[0x882 + k.y] = w[0x886 + k.y] = 0; roteiro(k, k.y, c)
        if c == 0xD0: w[0x867 + k.y] &= 0x7F
        if c == 0xF9: w[0xE5:0xE8] = r.choice((b"\0\0\xca", b"\0\0\xca", b"\1\0\xca", b"\0\0\xcb")); w[0x55E] = r.choice((0, 0, 1))
    return f


def andando(k):
    comando(0x81)(k); r, w = k.r, k.w; w[0x886 + k.y] = r.randrange(1, 9); w[0x87E + k.y] = r.randrange(1, 9); w[0x882 + k.y] = r.choice((0, 0, 0, 3)); w[0x87C + k.y] = r.choice((1, 1, 0x11, 0x81)); w[0x88C + k.y] = r.choice((0, 0, 0x40))
    w[0x868 + k.y] &= r.choice((0x7F, 0xFF))


def multidao(k):
    chao(k); r, w = k.r, k.w; m = r.randrange(3, 0x19F); par(w, 0x82, m); w[0x86], w[0x87] = r.choice((31, 63, 127)), r.choice((31, 63))


def registra(K):
    def R(e, f, args="w", prep=chao, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=com(prep, a=0), db=0, **o)
    AC = lambda q: q.a & 255
    R(0x7CE1, "object_place", "wu", objeto); R(0x7C2D, "object_front", "wu", objeto); R(0x5617, "object_level", "wu", objeto); R(0x5044, "around", prep=perto); R(0x5238, "object_map")
    for d in range(9): K.rotina(0xC07D03, "object_next", "wruk", larg="80", db=0, k=d, prep=com(objeto, a=d), vezes=200)
    K.rotina(0xC07CA9, "object_back", "wux", larg="80", db=0, prep=com(objeto, x=lambda k: k.r.randrange(256), a=0))
    R(0x7E77, "object_velocity", "wru", com(objeto, w=lambda k: (k.w.__setitem__(0x87E + k.y, k.r.randrange(1, 13)), k.w)[1])); R(0x7D2A, "camera_speed", prep=com(chao, w=lambda k: (par(k.w, 0x73, k.r.choice((0, 0x40, 0xFFC0, k.r.randrange(65536)))), k.w)[1]))
    R(0x7E08, "camera_follow", "wu", com(perto, y=lambda k: k.r.choice((k.y, CAMERA)))); R(0x573C, "objects_move", "wr", quadro); R(0x5839, "object_pose", "wru", com(objeto, y=lambda k: k.r.choice((k.y, le(k.w, 0x803)))))
    R(0x730E, "object_touch", "wu", encosta); R(0x73AC, "object_meet", "wr", encontro); R(0x7BB1, "object_wander", "wru", com(objeto, y=lambda k: k.y))
    for c in COMANDOS + (0xD0, 0x81, 0x9D, 0xA5, 0x33, 0xC2): R(0x76E9, "object_script", "wru", comando(c), vezes=400)
    R(0x76E9, "object_script", "wru", andando); R(0x7578, "objects_step", "wr", quadro, vezes=3000)
    R(0x4B60, "steps_add", prep=com(chao, w=lambda k: (k.r.random() < .3 and k.w.__setitem__(slice(0x1866, 0x1869), k.r.choice((b"\x7f\x96\x98", b"\xff\xff\x01", b"\xff\x02\x03"))), k.w)[1]))
    K.rotina(0xC04A3F, "step_health", "w", larg="80", db=0, prep=com(veneno, a=0)); R(0x4AEC, "step_flags", prep=com(chao, w=lambda k: (k.w.__setitem__(0x1A6D, k.r.randrange(5)), k.w)[1]))
    R(0x4F2D, "bridge_enter", "wr", perto); R(0x4F9F, "lead_front", "w", perto); R(0x4FE6, "lead_back", "wr", perto)
    for d in range(1, 5): K.rotina(0xC04E16, "step_try", "wrk", ret=K.B, saida=AC, larg="80", db=0, k=d, prep=com(perto, a=d))
    R(0x4D51, "door_open", "wru", porta, ret=K.B, saida=AC); R(0x4D17, "doors_redraw", "wr", portas_abertas); R(0x02E5, "digits", "wr", com(chao, w=lambda k: (k.w.__setitem__(slice(0x22, 0x25), k.r.randrange(10000000).to_bytes(3, "little")), k.w)[1]))
    R(0x4B83, "chest_open", "wr", bau); R(0x46F4, "talk", "wr", conversar); R(0x485F, "player", "wr", jogador, vezes=3000); R(0xC8A5, "overlay", "wr", coberta)
    R(0x52A8, "map_objects", "wr", multidao, vezes=600); R(0x55C1, "sprites_take"); R(0x4627, "lead_place"); R(0x4651, "lead_face", "wr"); R(0x467E, "lead_level", prep=perto)


def veneno(k):
    chao(k); r, w = k.r, k.w
    for i in range(16): s = 0x1600 + 37 * i; w[s + 0x14] = r.choice((0, 4, 4, 0x80, r.randrange(256))); w[s + 0x23] = r.choice((0xE5, 0xFF)); w[s + 0x24] = r.choice((0xE5, 0xFF)); par(w, s + 9, r.choice((1, r.randrange(10), r.randrange(10000)))); w[0x1850 + i] = 0x40 | w[0x1A6D] if r.random() < .6 else w[0x1850 + i]

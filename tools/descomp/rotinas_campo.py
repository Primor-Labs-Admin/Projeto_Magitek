"""Rotinas do campo (banco C0) para o conferidor: mapas, grupo e o motor das cenas."""
import ctypes as C

from rotinas_telas import com, historia, visita

OBJ, NINGUEM, CAMERA = 41, 0x7D9, 0x7B0
CENA = 0x14000                                       # roteiro inventado, na WRAM (7F:4000)


def par(w, e, v): w[e], w[e + 1] = v & 255, v >> 8 & 255
def le(w, e): return w[e] | w[e + 1] << 8


def cena_em(k, dados, em=CENA):
    """Escreve um roteiro na WRAM e aponta $E5 para ele, com os seis bytes ja lidos."""
    w = k.w; w[em:em + len(dados)] = bytes(dados); par(w, 0xE5, em & 0xFFFF); w[0xE7] = 0x7E + (em >> 16)
    w[0xEA:0xF0] = w[em:em + 6]


def campo(k):
    """Estado do campo com objetos, grupo e filas possiveis."""
    r, w = k.r, k.w
    w[0:4] = b"\x00\x00\xff\xff"; k.a = 0
    grupo = w[0x1A6D] = r.randrange(1, 4) if r.random() < .5 else 1
    par(w, 0x82, r.randrange(3, 0x19F))
    for i in range(50):
        o = OBJ * i
        w[0x867 + o] = r.choice((0xC0, 0xC0, 0x40, 0x80, 0)) | r.randrange(4) << 3 | r.choice((grupo, 0, r.randrange(8))) | r.choice((0, 0, 0x20))
        for e in (0x869, 0x86C): w[e + o] = r.choice((0, r.randrange(256)))
        for e in (0x86A, 0x86D): par(w, e + o, r.randrange(128) << 4 | r.choice((0, 0, 0, r.randrange(16))))
        par(w, 0x87A + o, r.randrange(0x4000)); w[0x87C + o] = r.randrange(256) & r.choice((0xF0, 0xFF)); w[0x87E + o], w[0x87F + o] = r.randrange(4), r.randrange(4)
        par(w, 0x88D + o, le(w, 0x82) if r.random() < .5 else r.randrange(0x19F)); w[0x88F + o] = r.randrange(23) * 2
    w[0x867 + NINGUEM] = w[0x867 + CAMERA] = 0
    for i in range(49): par(w, 0x799 + 2 * i, OBJ * i)
    for i in range(16): w[0x1850 + i] = r.choice((grupo, r.randrange(8))) | r.randrange(32) << 3
    for i in range(48): par(w, 0x803 + 2 * i, OBJ * r.choice((r.randrange(16), r.randrange(49), 49)))
    par(w, 0x803, OBJ * r.randrange(16))
    par(w, 0x1FA6, OBJ * r.randrange(16))
    if r.random() < .6: w[0x867 + le(w, 0x803)] = 0xC0 | grupo
    for i in range(4): par(w, 0x7FB + 2 * i, OBJ * r.choice((r.randrange(16), 49)))
    for i in range(23): par(w, 0x10F7 + 2 * i, r.choice((CAMERA, OBJ * r.randrange(48))))
    for i in range(16):
        s = 0x1600 + 37 * i; w[s] = r.choice((i, 0, 2, 5, 6)) if i < 14 else i; w[s + 8] = r.choice((r.randrange(1, 100), r.randrange(1, 100), 99, 1))
        for j in range(7): w[s + 0x1E + j] = r.choice((255, r.randrange(256)))
        par(w, s + 0x0B, r.randrange(10000) | r.randrange(4) << 14); par(w, s + 0x0F, r.randrange(1000) | r.randrange(4) << 14)
        par(w, s + 9, r.choice((0, r.randrange(10000)))); par(w, s + 13, r.randrange(1000))
    for i in range(256): w[0x1869 + i], w[0x1969 + i] = r.choice((255, r.randrange(256))), r.choice((1, 99, r.randrange(1, 100)))
    par(w, 0xE8, 3 * r.randrange(1, 12)); par(w, 0xE3, r.choice((1, r.randrange(1, 300)))); w[0x798] = 0
    for e in (0x55A, 0x55B, 0x55C): w[e] = r.choice((0, 5, r.randrange(1, 7)))
    w[0xE1] = 0; w[0x55D] = r.randrange(1, 4); w[0x4A] = r.choice((0, r.randrange(256))); w[0x4D] = r.choice((0, r.randrange(256)))
    if r.random() < .3: w[0x867 + OBJ * r.randrange(16)] = 0xC0 | grupo
    cena_em(k, r.randbytes(64))


def quem(r): return r.choice((r.randrange(16), r.randrange(49), r.randrange(0x31, 0x35)))


def comando(op):
    def f(k):
        campo(k); r, w = k.r, k.w; d = bytearray([op]) + r.randbytes(90)
        k.a = op; k.x = 0 if op < 0x35 else 2 * (op - 0x35); k.y = 0
        if 0x35 <= op <= 0x44 or op in (0x77, 0x78, 0x7A, 0x7C, 0x7D, 0x7F, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x98): d[1] = quem(r)
        if op == 0x3C: d[2:5] = bytes(r.choice((255, quem(r))) for _ in range(3))
        if op == 0x3F: d[1], d[2] = r.randrange(16), r.randrange(8)
        if op == 0x40: d[1], d[2] = r.randrange(16), r.randrange(0x40)
        if op == 0x46: d[1] = r.randrange(8)
        if op == 0x7B: w[0x867 + OBJ * r.randrange(16)] = 0xC0 | r.randrange(1, 4)                                      # sempre ha um grupo com gente
        if op == 0x79: d[1] = r.randrange(8)
        if op == 0x8D: d[1] = r.randrange(16)
        if op == 0x61: d[2] = r.randrange(0x80); d[3] = d[2] + r.randrange(0x40); d[1] = r.randrange(8)
        if op == 0x49: w[0xBA] = r.randrange(2)
        if op == 0x4A: w[0xD3] = r.randrange(4)
        if op in (0x48, 0x4B): par(d, 1, r.randrange(0xC00) | r.randrange(8) << 13)
        if op in (0x4C, 0x4D, 0x8E): d[2] |= 0x3F * (r.random() < .5)
        if op in (0x64, 0x65): d[1] = r.randrange(8)
        if op in (0x6A, 0x6B): par(d, 1, r.choice((0x1FF, 0x1FE, 0, 1, 2, r.randrange(3, 0x19F))) | r.randrange(128) << 9); par(w, 0x1F69, r.choice((0, 1, 2, r.randrange(3, 0x19F))))
        if op in (0x73, 0x74): d[3], d[4] = r.randrange(1, 9), r.randrange(1, 9); d[5], d[2] = d[3], r.randrange(256); d[3:5] = d[3], d[4]
        if op == 0xAF: w[0x201] = r.choice((0, w[0x201]))
        if op in (0x80, 0x81) and r.random() < .5: d[1] = w[0x1869 + r.randrange(256)]
        if op in (0x80, 0x81): w[0x1869 + r.randrange(256)] = 255
        if op in (0x84, 0x85): w[0x1862] = r.choice((0, 0x98, 0x97, r.randrange(0x99))); w[0x1861] = r.choice((w[0x1861], 0, 0x96, 0x97))
        if op == 0x87 and r.random() < .5: d[1] = w[0x161E + 37 * r.randrange(16)] + 0x36 & 255
        if op in (0x8B, 0x8C): d[2] = r.choice((0x7F, 0xFF, r.randrange(8), r.randrange(8) | 0x80))
        if op == 0x8B and r.random() < .1: d[2] = 0x80 | (n := r.randrange(8)); v = le(k.rom, 0xAED8 + 2 * n); [par(w, 0x1609 + 37 * i, v) for i in range(16)]
        if op == 0x8D and r.random() < .2: w[0x1869:0x1969] = bytes([r.randrange(255)]) * 256                      # inventario sem vaga
        if op == 0xA1: d[1] = r.randrange(4)
        if op in (0xB1, 0xFE): w[0x5C4 + le(w, 0xE8)] = r.choice((1, 1, r.randrange(256)))
        if op == 0xFE and r.random() < .5: par(w, 0xE8, 3)
        if op == 0xB6: w[0x56E] = r.randrange(4)
        if op == 0xBC: d[2] = r.randrange(7)
        if op == 0xBE:
            d[1] = r.randrange(1, 16); w[0x1EB4], w[0x1EB5] = r.choice((0, 1 << r.randrange(8), w[0x1EB4])), r.choice((0, 1 << r.randrange(8)))
        if 0xC0 <= op < 0xD0:
            for i in range(8):
                v = r.randrange(0x700); b = 1 << (v & 7); quero = r.random() < (.2 if op < 0xC8 else .85)       # o desvio passa por varias marcas
                aceso = bool(w[0x1E80 + (v >> 3)] & b); par(d, 1 + 2 * i, v | (0x8000 if aceso == quero else 0))
        if op == 0xE2: par(w, 0x1E, r.randrange(16))
        if 0xE8 <= op < 0xEC:
            d[1] = r.randrange(8)
            if r.random() < .3: d[2:4] = w[0x1FC2 + 2 * d[1]:0x1FC4 + 2 * d[1]]
        if op in (0xB4, 0xB5): d[1] = r.randrange(1, 256)
        if op == 0xF9: d[1] = r.choice((d[1], k.porta[1]))
        cena_em(k, d)
    return f


def tela_do_campo(op, tipo, passeio):
    """A cena abre uma tela de menu e o jogador mexe nela ate fechar."""
    entra = visita((tipo,), passeio) if tipo is not None else historia
    def f(k):
        campo(k); r, w = k.r, k.w; antes = bytes(w[:0x1200]); entra(k); d = bytearray([op, r.randrange(256), 0, 0, 0, 0] + [0xFD] * 20)
        w[:0x100], w[0x740:0x1200] = antes[:0x100], antes[0x740:0x1200]; grupo = w[0x1A6D]
        for i in range(16): w[0x867 + OBJ * i] = w[0x1850 + i]
        quem = [i for i in range(16) if w[0x1850 + i] & 0x47 == 0x40 | grupo]
        par(w, 0x803, OBJ * r.choice(quem)); par(w, 0x7FB, le(w, 0x803))
        if op in (0x98, 0x9C): d[1] = r.choice(quem) if op == 0x9C else r.randrange(14)
        if op == 0x99: d[1] = 1
        if op == 0x9B: d[1] = r.randrange(86); w[0x879 + le(w, 0x803)] = r.choice((0, 4, 6))
        k.a, k.x, k.y = op, 2 * (op - 0x35), 0; par(w, 0x1F64, r.randrange(3, 0x19F)); cena_em(k, d, 0xFE00)
    return f


TELAS = (0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0xAB, 0xBB)
CENAS = []


def inicios(rom):
    """Onde comecam as cenas do jogo: pisos que disparam cena, pessoas com quem se fala e entrada de cada mapa."""
    if not CENAS:
        l = {}
        for m in range(0x19F):
            for tab, tam, desl in ((0x40000, 5, 2), (0x41A10, 9, 0)):
                for x in range(le(rom, tab + 2 * m), le(rom, tab + 2 * m + 2), tam):
                    e = tab + x + desl; l[(rom[e] | rom[e + 1] << 8 | rom[e + 2] << 16) & 0x3FFFF] = 1
            e = 0x11FA00 + 3 * m; l[rom[e] | rom[e + 1] << 8 | rom[e + 2] << 16] = 1
        CENAS.extend(sorted(a for a in l if a < 0x2E600))
    return CENAS


def livre(w):
    """Tudo o que a cena esperava ja aconteceu."""
    par(w, 0xE3, 0); w[0x798] = w[0xE1] = w[0xBA] = w[0x84] = w[0x4A] = w[0x4D] = 0; w[0xD3] = 1; w[0x55A:0x55D] = bytes(3)


def cena(k):
    """Uma cena de verdade, da ROM: anda alguns comandos em C e compara dali ate a proxima espera."""
    while True:
        campo(k); r, w, rom = k.r, k.w, k.rom; par(w, 0xE8, 3); w[0x5C7] = 1; w[0x594:0x597] = b"\0\0\xca"
        a = 0xCA0000 + r.choice(inicios(rom)); w[0xE5:0xE8] = bytes((a & 255, a >> 8 & 255, a >> 16)); b = (C.c_uint8 * len(w)).from_buffer(w); f = k.lib.mg_c0_event_test; f.argtypes = [C.c_void_p, C.c_char_p, C.c_uint8]; f.restype = None
        def passo(buf):
            e = (buf[0xE5] | buf[0xE6] << 8 | buf[0xE7] << 16) - 0xC00000
            if not 0xA0000 <= e < 0xCE600 or rom[e] in TELAS: return False
            if rom[e] & 0xF0 == 0xC0 and any(le(rom, e + 1 + 2 * i) & 0x7FFF >= 0x700 for i in range((rom[e] & 7) + 1)): return False     # marca que nao existe: nao e cena
            buf[0xE3] = 1; buf[0xEA:0xF0] = list(rom[e:e + 6]); f(buf, rom, rom[e]); return True
        ok = True
        for _ in range(r.choice((0, 0, 3, 10, 30, 60))):
            livre(b)
            if not le(b, 0xE8) or not passo(b): break
        livre(b); w = k.w = bytearray(b); w[0x5C4 + le(w, 0xE8)] = min(3, max(1, w[0x5C4 + le(w, 0xE8)])); t = (C.c_uint8 * len(w)).from_buffer(bytearray(w))
        for _ in range(3000):                        # ate a primeira espera, sem tela de menu no caminho
            par(t, 0xE3, 0); antes = bytes(t[0xE5:0xE8]); ok = passo(t)
            if not ok or t[0x798] or t[0xE1] or any(t[e] not in (0, 5) for e in (0x55A, 0x55B, 0x55C)) or le(t, 0xE3) or antes == bytes(t[0xE5:0xE8]): break
        else: ok = False
        if ok and le(w, 0xE8): return


def fila(k):
    campo(k); k.x = k.y = OBJ * k.r.randrange(17); i = k.r.randrange(5)
    if i < 4: par(k.w, 0x7FB + 2 * i, k.y)


def espera(k):
    campo(k); r, w = k.r, k.w
    par(w, 0xE3, r.choice((0, 0, 0, 0, 0, 5))); w[0x798] = r.random() < .1
    for e in (0x55A, 0x55B, 0x55C): w[e] = r.choice((0, 5, 0, 5, 0, 5, 0, 1))
    w[0xE1] = r.choice((0, 0x80, 0x40, 0x20)) | r.randrange(32); w[0xE2] = r.randrange(49)
    for a, b in ((0x541, 0x557), (0x542, 0x558)): w[b] = w[a] + r.choice((0, 0, 1, -1, 2, 7)) & 255
    cena_em(k, [r.choice((0xB4, 0xFD, 0x5B, 0x54, 0x58, 0x32, 0x07)), 3, 0xFD, 0xFD, 0xFD, 0xFD])      # um ou dois comandos simples
    for e in (0x84, 0x58): w[e] = r.choice((0, 1))
    if r.random() < .5: w[0x47] = w[0x47] | 3


def cores(k):
    campo(k); r, w = k.r, k.w
    w[0xDF] = r.randrange(128) * 2; w[0xE0] = r.randrange(128) * 2
    w[0x1A], w[0x1B] = r.randrange(32), r.randrange(32) * 4; par(w, 0x20, r.randrange(32) << 5)
    for i in range(256):
        if r.random() < .3: w[0x7400 + 2 * i:0x7402 + 2 * i] = w[0x7200 + 2 * i:0x7202 + 2 * i]


def clarao(k):
    campo(k); w, r = k.w, k.r
    w[0x4D] = r.choice((0, w[0x4D])); w[0x54] = w[0x54] & r.choice((0x1F, 0xFF)); w[0x4B] = r.choice((8, 0x88, 1, 0x82, w[0x4B]))


def mapa(k):
    campo(k); r, w = k.r, k.w; w[0x536] = r.randrange(32); w[0x540] = r.randrange(64)
    w[0x4B] = r.choice((0, 1)); par(w, 0x53E, r.choice((0, le(w, 0x53E))))
    for i in range(4): w[0x1F66 + i] = w[0x1FC0 + i] = r.randrange(128)
    for e in range(0x86, 0x8C): w[e] = r.choice((15, 31, 63, 127))
    for i in range(0, 0x140): w[0x1E40 + i] = r.randrange(256)


def baus(k):
    mapa(k); a = 0x2D82F4 + 2 * le(k.w, 0x82)
    while k.rom[a:a + 2] == k.rom[a + 2:a + 4]: par(k.w, 0x82, k.r.randrange(3, 0x19F)); a = 0x2D82F4 + 2 * le(k.w, 0x82)
    for x in range(le(k.rom, a), le(k.rom, a + 2), 5):
        if k.r.random() < .6: k.w[0x10000 + le(k.rom, 0x2D8634 + x)] = 0x13


def portas(base, tam):
    lista, raras = [], []                            # raras: as que guardam a volta ou voltam ao lugar guardado
    def f(k):
        campo(k); r, w, rom = k.r, k.w, k.rom
        if not lista:
            for m in range(3, 0x19F):
                for x in range(le(rom, base + 2 * m), le(rom, base + 2 * m + 2), tam): lista.append((m, x))
            raras.extend((m, x) for m, x in lista if le(rom, base + x + tam - 4) & 0x200 or le(rom, base + x + tam - 4) & 0x1FF == 0x1FF)
        m, x = r.choice(raras if r.random() < .3 else lista); par(w, 0x82, m); d = rom[base + x:base + x + tam]; w[0xAF], w[0xB0] = d[0], d[1]
        if tam == 7: e = 0xB0 if d[2] & 0x80 else 0xAF; w[e] = w[e] + r.randrange(-1, (d[2] & 0x7F) + 2) & 255
        if r.random() < .1: w[0xAF] = r.randrange(128)
        if r.random() < .03: par(w, 0x82, r.randrange(3, 0x19F))
        par(w, 0x1F69, r.choice((0, 1, 2, r.randrange(3, 0x19F))))
        for e in (0x84, 0x59, 0x85, 0x56): w[e] = r.random() < .03
        o = le(w, 0x803)
        if r.random() < .9: w[0x86A + o] &= 0xF0; w[0x86D + o] &= 0xF0; w[0xE5:0xE8] = b"\0\0\xca"
        w[0xB2] = r.choice((1, 1, 2)); w[0xB8] = r.choice((0, 4))
    return f


def proximo(k):
    campo(k); r, w = k.r, k.w; w[0x1A6D] = r.randrange(4); i = r.randrange(16); w[0x867 + OBJ * i] = 0xC0 | r.randrange(1, 4)
    if r.random() < .8:
        w[0x1EB9] |= 0x40; w[0x84] = w[0x55E] = 0; w[0xE5:0xE8] = b"\0\0\xca"; o = le(w, 0x803); w[0x869 + o] = w[0x86C + o] = 0; w[0x86A + o] &= 0xF0; w[0x86D + o] &= 0xF0
    w[0x762] = r.randrange(2)


def ficha(k): campo(k); k.y = 37 * k.r.randrange(16)
def cresce(k): ficha(k); a = k.r.randrange(98); par(k.w, 0x20, a); par(k.w, 0x22, k.r.randrange(a, 99))
def marca(k): campo(k); k.a = k.r.randrange(256)
def item(k): campo(k); k.w[0x1A] = k.r.choice((k.w[0x1869 + k.r.randrange(256)], k.r.randrange(255))); k.w[0x1869 + k.r.randrange(256)] = 255


def registra(K):
    def R(e, f, args="w", prep=campo, larg="80", **o): K.rotina(0xC00000 | e, f, args, larg=larg, prep=prep, db=0, **o)
    AC = lambda q: q.a & 255
    for e, f, args in ((0x0505, "page_keep", "w"), (0x0515, "page_restore", "w"), (0x0374, "screen_off", ""), (0x0386, "screen_on", ""), (0x0573, "vectors", "w"), (0x7091, "party_order_keep", "w"), (0x7077, "party_order_restore", "w"),
                       (0x6E88, "party_places_keep", "w"), (0x6EBF, "party_maps_restore", "w"), (0x6EDA, "party_places_restore", "w"), (0x6F21, "party_palettes_keep", "w"), (0x6F3D, "party_palettes_restore", "w"), (0x520C, "party_layer_reset", "w"),
                       (0x70B6, "object_table", "w"), (0x711D, "party_map_set", "w"), (0x6CF3, "party_equip", "wr"), (0x714A, "object_order", "w"), (0x6F67, "party_leader", "w"), (0xBB0C, "flags_clear", "w"), (0xBB18, "chests_clear", "wr"),
                       (0x5228, "flags_initial", "wr"), (0xBA81, "facing_flags", "wr"), (0xBD20, "party_load", "w"), (0x068D, "lines_reset", "w"), (0x0F56, "fade_out", "w"), (0xCD2C, "timers_clear", "w"), (0x1A46, "return_step", "wr"), (0x1A2A, "return_keep", "w")): R(e, f, args)
    R(0x6D77, "party_next", prep=proximo); R(0x6D26, "party_next_button", prep=proximo)
    R(0x70D8, "party_line_cut", "wu", prep=fila); R(0x5592, "sprite_take", "wu", prep=fila); R(0x55B1, "sprite_free", "wu", prep=fila)
    R(0x9EA2, "party_slot", "wv", ret=K.B, saida=AC, prep=com(campo, v=lambda k: k.r.randrange(8), a=lambda k: k.v, w=lambda k: (k.r.random() < .5 and [k.w.__setitem__(0x867 + OBJ * i, 0xC0 | i % 4 << 3 | k.v) for i in range(k.r.randrange(5))], k.w)[1]))
    for e, f in ((0x062E, "rand"), (0xC479, "rand_battle"), (0xC496, "rand_formation")): R(e, f, "wr", ret=K.B, saida=AC)
    for e, f in ((0xBAB6, "flag_1ea0"), (0xBAC1, "flag_1ee0"), (0xBACC, "flag_1f00"), (0xBAD7, "flag_1f20"), (0xBAE2, "flag_1f40")): R(e, f, "wv", ret=K.B, saida=AC, prep=com(campo, a=0))
    R(0xBAAB, "flag", "wa", ret=K.B, saida=AC, prep=com(campo, a=lambda k: k.r.randrange(0x700)), larg="80")
    R(0x02D3, "sound_effect", "wv", prep=com(campo, a=0))
    R(0x9F78, "level_mean", "w", ret=K.B, saida=AC, prep=com(campo, w=lambda k: (par(k.w, 0x1EDE, k.r.choice((0, k.r.randrange(65536), 1 << k.r.randrange(14)))), k.w)[1]))
    for e, f in ((0xA17F, "skills_natural"), (0xA235, "exp_from_level"), (0xA27E, "hp_from_level"), (0xA2BC, "mp_from_level")): R(e, f, "wru", prep=ficha)
    R(0xC562, "hp_grow", "wru", prep=cresce); R(0xC59B, "mp_grow", "wru", prep=cresce)
    R(0xAEE8, "hp_max", "wu", prep=ficha); R(0xAFA3, "mp_max", "wu", prep=ficha); R(0xACFC, "item_add", prep=item)
    R(0xA70B, "tint_color", "wrv", ret=K.B, saida=AC, prep=lambda k: (campo(k), k.w.__setitem__(0xEB, k.v))[0], cobre={})
    for i, (a, b) in enumerate(((0x1147, 0x138F), (0x1289, 0x14D1), (0x118B, 0x13D3), (0x11E5, 0x142D), (0x12E5, 0x152D), (0x122F, 0x1477), (0x1344, 0x158C))):
        for objetos, e in enumerate((a, b)): K.ROTINAS.append(dict(end=0xC00000 | e, func="tint", args="wkn", ret=None, saida=None, larg="80", prep=com(cores, v=objetos), k=i + 1, bloco=None, cobre={}, db=0, vezes=1000, passos=2000000))
    R(0x1123, "flash_set", "wrv", prep=com(campo, a=0)); R(0x102B, "flash_add", "wrv", prep=com(campo, a=0)); R(0x103D, "flash_sub", "wrv", prep=com(campo, a=0)); R(0x1053, "flash_step", prep=clarao)
    for e, f, args in ((0x1638, "map_blend", "wr"), (0x166D, "map_scroll", "wr"), (0x17E7, "map_sizes", "wr"), (0x177F, "map_camera", "w"), (0x1729, "map_scroll_reset", "wr"), (0x1B7B, "map_place", "w")): R(e, f, args, prep=mapa)
    R(0x15D7, "chests_draw", "wr", prep=baus)
    R(0x18E4, "doors_long", "wr", prep=portas(0x2DF480, 7)); R(0x1A77, "doors_short", "wr", prep=portas(0x1FBB00, 6)); R(0x18A3, "doors_check", "wr", prep=portas(0x1FBB00, 6))
    R(0x9DF0, "event_object", "w", ret=K.W, saida=lambda q: q.y, prep=com(campo, w=lambda k: (k.w.__setitem__(0xEB, quem(k.r)), k.w)[1]))
    R(0x9DAD, "event_sheet", "w", ret=K.W, saida=lambda q: q.y, prep=com(campo, w=lambda k: (k.w.__setitem__(0xEB, quem(k.r)), k.w)[1]))
    R(0xA5A7, "event_battle", "wr"); R(0x7FBF, "dialog_find", "wr", prep=com(campo, w=lambda k: (par(k.w, 0xD0, k.r.randrange(0xC00)), k.w)[1]))
    K.rotina(0xC09A6D, "event_run", "wr", larg="80", prep=cena, db=0, vezes=1500)
    R(0x9A6D, "event_run", "wr", prep=espera); R(0x9A5A, "event_frame", "wr", prep=espera)
    # um teste por comando de cena
    for op in range(0x100):
        if op in (0xEE, 0xAB, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D): continue                 # telas de menu: abaixo
        if op < 0x31 and op not in (0, 5, 0x30): continue
        e = 0x9BA5 if op < 0x31 else 0x9C0B if op < 0x35 else None
        K.rotina(0xC00000 | (e or le(K.le_rom_uma(), 0x98C4 + 2 * (op - 0x35))), "event_test", "wrk", larg="80", k=op, prep=comando(op), db=0, vezes=1000)
    R(0xAE0D, "event_test", "wrk", k=0xEE, prep=com(comando(0xEE), w=lambda k: (k.w.__setitem__(0xEB, k.r.randrange(12)), k.w)[1]))
    for op, tipo in ((0x98, 1), (0x99, 4), (0x9A, 7), (0x9B, 3), (0x9C, None), (0x9D, 8), (0xAB, 2)):
        K.rotina(0xC00000 | le(K.le_rom_uma(), 0x98C4 + 2 * (op - 0x35)), "event_test", "wrk", larg="80", k=op, prep=tela_do_campo(op, tipo, 40), db=0, vezes=60, passos=60000000)

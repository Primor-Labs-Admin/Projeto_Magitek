#!/usr/bin/env python3
"""Compara cada rotina em C com a rotina original da ROM, lado a lado.

Para cada rotina: sorteia uma WRAM, roda a original (65816, rotina_oraculo.c) e a
versao em C sobre copias iguais e compara a WRAM inteira (menos a pilha,
$0100-$01FF) e os valores devolvidos. Mede tambem quantas instrucoes da rotina
original o sorteio exercitou.

  MAGITEK_TEST_ROM=rom.sfc python tools/descomp/conferidor.py [--n 3000] [--grava]

--grava escreve docs/descompilacao/conferidas.tsv (so enderecos, nomes e contagens).
"""
import argparse, csv, ctypes as C, os, random, subprocess, sys, tempfile, zipfile
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
WRAM = 0x20000
P, B, W, U = C.c_char_p, C.c_uint8, C.c_uint16, C.c_uint
BORDA = bytes([0, 1, 2, 4, 0x10, 0x20, 0x7F, 0x80, 0xFE, 0xFF])


class Regs(C.Structure):
    _fields_ = [("a", W), ("x", W), ("y", W), ("c", B), ("m8", B), ("x8", B), ("db", B),
                ("steps", C.c_uint32), ("bad", C.c_uint32), ("ngfx", B), ("gfx", B * 31)]


def le_rom():
    p = Path(os.environ["MAGITEK_TEST_ROM"])
    if p.suffix == ".zip":
        with zipfile.ZipFile(p) as z:
            d = z.read(next(n for n in z.namelist() if n.lower().endswith((".sfc", ".smc"))))
    else:
        d = p.read_bytes()
    return d[512:] if len(d) % 1024 == 512 else d


def compila_oraculo():
    d = Path(tempfile.mkdtemp(prefix="descomp_"))
    so, ls = d / "oraculo.so", RAIZ / "oracle/lakesnes"
    subprocess.run([os.environ.get("CC", "cc"), "-O2", "-shared", "-fPIC", f"-I{ls}",
                    str(RAIZ / "tools/descomp/rotina_oraculo.c"), str(ls / "cpu.c"),
                    str(ls / "statehandler.c"), "-o", str(so)], check=True)
    lib = C.CDLL(str(so))
    lib.rotina_run.argtypes = [P, C.c_void_p, C.c_uint32, C.POINTER(Regs), C.c_void_p, C.c_uint32]
    return lib


class Caso:
    """i: registradores de entrada; w: WRAM editavel antes das duas execucoes."""
    def __init__(self, r, w, rom):
        self.r, self.w, self.rom = r, w, rom
        self.x, self.y = r.randrange(10) * 2, r.randrange(10) * 2
        self.a, self.c = r.randrange(65536), r.randrange(2)
        self.v = r.choice(BORDA) if r.random() < .3 else r.randrange(256)   # argumento de 8 bits


ROTINAS = []


def rotina(end, func, args="", ret=None, saida=None, larg="88", prep=None, k=None, bloco=None):
    """args: letras w r x y v(8 bits em A) h(parte alta de A) a(16 bits em A) o(X de 16 bits) c(carry) k(constante); ret: tipo de retorno em C;
    saida: (registradores) -> valor equivalente ao retorno; k: constante passada ao C;
    bloco: trecho da lista original que reune varias entradas de tabela (somadas em blocos())."""
    ROTINAS.append(dict(end=end, func=func, args=args, ret=ret, saida=saida, larg=larg, prep=prep, k=k, bloco=bloco))


A8, A16 = (lambda q: q.a & 255), (lambda q: q.a)
X8, Y8, CY = (lambda q: q.x & 255), (lambda q: q.y & 255), (lambda q: q.c)


def lista_valida(k):
    """Listas de acoes sem ciclos: nos livres, finais ou ligados a um no de numero maior."""
    w, r = k.w, k.r
    vagos = r.choice((0, .02, .5, .95))
    for n in range(128):
        w[0x3184 + n] = 0xFF if r.random() < vagos else (n if n == 127 or r.random() < .4 else r.randrange(n, 128))
    for p in [0x340A] + [0x32CC + i for i in range(20)]:
        w[p] = 0xFF if r.random() < .5 else r.randrange(128)
    w[0x3A7A] = r.choice((0x02, 0x0C, 0x17, 0x19, 0x26, r.randrange(256)))
    w[0x3A7B] = r.randrange(256)
    if r.random() < .5: w[0xB1] &= 0xBF
    for i in range(0, 8, 2): w[0x302C + i], w[0x302D + i] = r.randrange(256), r.randrange(0x20, 0x31)
    w[0x3A64], w[0x3A65] = r.randrange(256), r.randrange(256)


def fatal(k):
    lista_valida(k); k.w[0x3AA0 + k.x] &= 0xEF; k.w[0x3EE5 + k.x] |= 2; k.w[0x3205 + k.x] |= 2
    if k.r.random() < .15: k.w[k.r.choice((0x3EE5, 0x3205)) + k.x] &= 0xFD
    if k.r.random() < .1: k.w[0x3AA0 + k.x] |= 0x10


def lista_contador(k):
    lista_valida(k)
    if k.r.random() < .5: k.w[0x3219 + k.x] = 0


def modo_estado(k):
    k.w[0x11A4] = k.w[0x11A4] & 0xF3 | k.r.randrange(3) << 2


def acumulados(k):
    r, w = k.r, k.w
    for b in (0x33D0, 0x33E4):
        for off in (0, 0x14):
            e = b + k.y + off
            if e >= 0x3400: continue
            v = r.choice((0xFFFF, 0, r.randrange(10000), r.randrange(65536)))
            w[e], w[e + 1] = v & 255, v >> 8
    if r.random() < .5: w[0x3A3C] = w[0x3A3D] = 0
    if r.random() < .7: w[0x3A82] |= 0x80; w[0x3A83] |= 0x80


def dano(k):
    acumulados(k)
    r, w = k.r, k.w
    if r.random() < .4: w[0xF0], w[0xF1] = r.randrange(256), r.randrange(0x28)
    if r.random() < .15: w[0x11A9] = 4
    if r.random() < .5: w[0x11A4] &= 0x7F
    if r.random() < .5: w[0x3EE4 + k.y] &= 0xBF
    if r.random() < .5: w[0x11A1] = r.choice((0, 1, 2, 4, 8, 16, 32, 64, 128))
    if r.random() < .5: w[0x3EC8] = 0
    if r.random() < .5: w[0x3BCC + k.y] = 0
    if r.random() < .5: w[0x3BCD + k.y] = 0
    if r.random() < .5: w[0x3BE1 + k.y] = 0
    w[0xBC] = r.choice((0, 0, 1, 2, 3, 255))


def dano_y(k):
    if k.r.random() < .4: k.y = k.x
    dano(k)


def multiplicador(k):
    k.w[0xBC] = k.r.choice((0, 1, 2, 3, 255))
    if k.r.random() < .4: k.a &= 0x1FFF


def raro(end, idx=None):
    def f(k):
        if k.r.random() < .3: k.w[end + (getattr(k, idx) if idx else 0)] = 0
    return f


def sorteia_mascara(k):
    k.a = k.r.choice((0, k.a, k.a & k.r.randrange(65536), 1 << k.r.randrange(16)))


def alvos(k):
    for i in range(10):
        m = 1 << (i if i < 4 else i + 4); k.w[0x3018 + 2 * i], k.w[0x3019 + 2 * i] = m & 255, m >> 8


def mascara_atores(k):
    alvos(k); k.a = k.r.choice((0, k.a, 1 << k.r.randrange(16)))


def quatro(k):
    while True:                                      # soma 0 nao tem resultado definido no original
        k.v, k.x = k.r.randrange(256), k.r.randrange(5) * 4
        if sum(k.rom[0x25269 + k.x + i] + 1 for i in range(4) if k.v & 0x80 >> i) & 255: return


def controle(k):
    for b in (0x32B8, 0x32B9):
        k.w[b + k.x] = k.r.choice((0xFF, 0x80 | k.r.randrange(10) * 2, k.r.randrange(128)))


def pessoa(k): k.y = k.r.randrange(16)
def script(k): k.x = k.r.randrange(0x3950 - 4); k.w[0xF0], k.w[0xF1] = k.x & 255, k.x >> 8
def var(k): k.x = k.r.randrange(256)


def gil(k):
    if k.r.random() < .5: k.w[0x1862] = 0
    if k.r.random() < .3: k.w[0x1861] = 0


rotina(0xC24781, "mul8", "a", W, A16)
rotina(0xC24792, "div", "axR", W, lambda q: (q.a, q.x & 255), prep=lambda k: setattr(k, "x", k.v))
rotina(0xC247B7, "mul24", "wa", W, A16)
rotina(0xC247D6, "add_half", "v", B, A8)
rotina(0xC20DD1, "shift_product", "wn", W, A16, "08", prep=lambda k: (setattr(k, "v", k.r.randrange(16)), setattr(k, "a", k.v)))
rotina(0xC20DCB, "ratio16", "wa", W, A16, "08")
rotina(0xC251F0, "bit_index", "v", B, X8)
rotina(0xC251F9, "mask_to_actor", "wa", B, Y8, prep=mascara_atores)
rotina(0xC2520E, "count_bits", "a", B, X8, "08", prep=sorteia_mascara)
rotina(0xC25217, "bit_position", "vcI", B, lambda q: (q.a & 255, q.x & 255))
rotina(0xC21D2D, "bit_from_index", "x", B, A8, prep=lambda k: setattr(k, "x", k.r.randrange(10)))
rotina(0xC21E57, "bit_from_index", "x", B, A8, prep=lambda k: setattr(k, "x", k.r.randrange(10)))
rotina(0xC24B5A, "rand", "wr", B, A8)
rotina(0xC24B65, "rand_below", "wrv", B, A8)
rotina(0xC24B53, "rand_bit0", "wr", U, CY)
rotina(0xC2522A, "rand_target", "wra", W, A16, "08", prep=sorteia_mascara)
rotina(0xC25247, "rand_weighted", "wrvx", B, X8, prep=quatro)
rotina(0xC237DC, "rand_esper", "wr", B, A8)
rotina(0xC20792, "flag0_clear", "wxv")
rotina(0xC211B4, "flag0_set", "wxv")
rotina(0xC24656, "flag0_set", "wyv")
rotina(0xC20A43, "flag1_clear", "wxv")
rotina(0xC25BAB, "flag1_set", "wxv")
rotina(0xC20A41, "defend_clear", "wx")
rotina(0xC2464C, "char_flag_set", "wyv")
rotina(0xC20E32, "status1_set", "wyv")
rotina(0xC2469C, "mark_monster_gone", "wy")
rotina(0xC246A9, "mark_dead", "wy")
rotina(0xC247E3, "clear_party_slot", "wx")
rotina(0xC209B4, "condemn_start", "wrx")
rotina(0xC209CE, "condemn_stop", "wx")
rotina(0xC209D2, "speed_rates", "wx")
rotina(0xC20B36, "morph_save", "w")
rotina(0xC20728, "revive_status", "wx")
rotina(0xC20783, "seize_update", "wx")
rotina(0xC2075B, "control_release", "wxy")
rotina(0xC20739, "control_release_all", "wx", prep=controle)
rotina(0xC2082D, "love_release", "wxy")
rotina(0xC20836, "charm_release", "wxy")
rotina(0xC2362F, "last_attacker_set", "wxyc")
rotina(0xC2361B, "last_attacker_pick", "wrxy")
rotina(0xC235E3, "record_attack", "wrxy")
rotina(0xC23838, "air_anchor", "wx")
rotina(0xC23852, "kill_actor", "wxyc")
rotina(0xC2384A, "kill_and_hide", "wxyc")
rotina(0xC2385E, "no_damage", "w")
rotina(0xC23865, "sync_targets", "w")
rotina(0xC2447F, "status_merge", "w", larg="08")
rotina(0xC24490, "status_plan", "w", prep=modo_estado)
rotina(0xC244FF, "status_reset", "wy", larg="08")
rotina(0xC24E54, "node_alloc", "w", B, A8, prep=lista_valida)
rotina(0xC24E66, "queue_prepare", "wx")
rotina(0xC24E77, "queue_execute", "wx")
rotina(0xC24E84, "queue_retaliate", "wx")
rotina(0xC24E91, "action_immediate", "wrvx", prep=lista_valida)
rotina(0xC24EAD, "action_default", "wrx", prep=lista_valida)
rotina(0xC24EB2, "action_retaliate", "wrx", prep=lista_valida)
rotina(0xC24ECB, "action_normal", "wrx", prep=lista_valida)
rotina(0xC24F08, "action_mp_cost", "wrx", B, A8, prep=lista_valida)
rotina(0xC20301, "action_remove", "wx", prep=lista_valida)
rotina(0xC20A0F, "action_remove_all", "wrx", prep=lista_contador)
rotina(0xC20A4A, "near_fatal", "wrx", prep=fatal)
rotina(0xC20A91, "veldt_reset", "wr", prep=lista_valida)
rotina(0xC235D4, "gfx_params", "w")
rotina(0xC2629E, "gfx_push", "w")
rotina(0xC235AD, "gfx_append", "w")
rotina(0xC235BE, "gfx_replace", "w")
rotina(0xC235BB, "gfx_replace_params", "w")
rotina(0xC22B63, "item_offset", "v", W, A16)
rotina(0xC230DC, "character_id", "wy", B, A8, "80", prep=pessoa)
rotina(0xC2283C, "max_points", "wa", W, A16, "08")
rotina(0xC22861, "evade_convert", "v", B, A8)
rotina(0xC22966, "attack_load", "wrv")
rotina(0xC22C21, "attacker_level", "wx")
rotina(0xC22951, "attacker_init", "wx")
rotina(0xC25723, "magic_target_cost", "rv", W, A16, "80")
rotina(0xC25736, "mp_cost_relics", "wv", B, A8)
rotina(0xC237B6, "take_gil", "wa", W, A16, "08", prep=gil)
rotina(0xC21A5F, "ai_fetch", "wr", larg="80", prep=script)
rotina(0xC21DEE, "ai_default_target", "wy", prep=raro(0x3A2E))
rotina(0xC21E38, "ai_var_set", "wxyv", prep=var)
rotina(0xC21E45, "ai_var_get", "wxy", prep=var)
rotina(0xC2202D, "targets_remove_self", "wy")
rotina(0xC22037, "targets_dead", "w")
rotina(0xC2204E, "targets_reflect", "w")
rotina(0xC25A4D, "targets_present", "w")
rotina(0xC22B69, "damage_magic", "w", prep=raro(0x11AF))
rotina(0xC22B9D, "damage_base", "wx")
rotina(0xC20D4A, "damage_relics", "wx")
rotina(0xC20D3D, "damage_scale", "w")
rotina(0xC2370B, "damage_multiplier", "wa", W, A16, "08", prep=multiplicador)
rotina(0xC20C9E, "damage_modify", "wrxy", prep=dano)
rotina(0xC20D87, "damage_fraction", "wxy", prep=dano)
rotina(0xC20DDD, "damage_mp_actors", "wXY", None, lambda q: (q.x & 255, q.y & 255))
rotina(0xC20DED, "damage_drain_cap", "wxy", prep=dano)
rotina(0xC20E21, "zombie_touch", "wry", U, CY)
rotina(0xC20E39, "damage_ultima", "wx", prep=dano)
rotina(0xC20C2D, "damage_accumulate", "wrxy", prep=dano)
rotina(0xC20B83, "damage_target", "wrxy", prep=dano)
rotina(0xC213A7, "damage_net", "wyH", W, lambda q: (q.a, q.c), "08", prep=acumulados)
rotina(0xC21390, "hp_empty", "wy", larg="08")
rotina(0xC21323, "damage_apply_hp", "wy", U, CY, "08", prep=acumulados)
rotina(0xC21350, "damage_apply_mp", "wy", U, CY, "08", prep=acumulados)
rotina(0xC212F5, "damage_apply", "wxy", larg="08", prep=dano_y)

# ---- segundo grupo (magitek_c2b.c) ----
def par(w, e, v): w[e], w[e + 1] = v & 255, v >> 8 & 255


def numeros(k):
    for e in range(0x33D0, 0x33E4, 2):
        if k.r.random() < .5: par(k.w, e, 0xFFFF)


def lote_dano(k):
    alvos(k); par(k.w, 0xF0, 0)
    vazio = k.r.choice((.3, .8))
    for e in range(0x33D0, 0x33F8, 2): par(k.w, e, 0xFFFF if k.r.random() < vazio else k.r.choice((0, k.r.randrange(10000))))
    if k.r.random() < .7: k.w[0x3A82] = k.r.randrange(10) * 2
    if k.r.random() < .5: k.w[0x3A3C] = k.w[0x3A3D] = 0


def acerto(k):
    r, w = k.r, k.w
    alvos(k)
    k.y = r.randrange(10) * 2
    if r.random() < .7: w[0xB3] &= 0x7F
    if r.random() < .8: w[0x3EF8 + k.y] &= 0x7F
    if r.random() < .7: w[0x11A2] &= 0xF9
    w[0xB5] = r.choice((0, 6, r.randrange(256)))
    if r.random() < .5: w[0x11A9] = 0
    if r.random() < .5: w[0x3EC9] = 1
    if r.random() < .5: w[0x3A36] = w[0x3A37] = 0
    w[0x11A4] = w[0x11A4] & 0x8F | r.choice((0, 0, 0, 0x10, 0x20, 0x40))
    if r.random() < .3: w[0x11A8] = r.choice((0, 5, 255))
    if r.random() < .6: par(w, 0x3EE4 + k.y, r.randrange(65536) & 0x7FBF & ~0x1A); par(w, 0x3EF8 + k.y, 0)
    if r.random() < .6: par(w, 0x3A54, 0)
    if r.random() < .5: w[0x3E4C + k.y] &= 0xFE
    if r.random() < .3: w[0x3CE4 + k.y] = w[0x3CE5 + k.y] = 0
    if r.random() < .3: w[0x341C] = 0


def cobertura(k):
    r, w = k.r, k.w
    alvos(k); w[0xF4] = r.choice((0xFF, r.randrange(10) * 2)); w[0xF8] = k.y if r.random() < .6 else r.randrange(20)
    if r.random() < .8: w[0xB2] &= 0xFD
    par(w, 0xB8, r.choice((0, *([1 << r.choice((0, 1, 2, 3, 8, 9, 10, 11, 12, 13))] * 9))))
    for i in range(0, 20, 2):
        if r.random() < .8:
            w[0x3AA0 + i] |= 1; w[0x32B9 + i] |= 0x80; w[0x3359 + i] |= 0x80; w[0x3C58 + i] |= 0x40
            par(w, 0x3EE4 + i, r.choice((0, 0x200, 0x210))); par(w, 0x3EF8 + i, r.choice((0, 0, 0x10)))
        w[0x336C + i] = r.choice((0xFF, r.randrange(10) * 2))


def presentes(k):
    alvos(k)
    for i in range(0, 20, 2):
        if k.r.random() < .5: k.w[0x3AA0 + i] |= 1
        if k.r.random() < .5: k.w[0x3C1D + i] &= 7


def estados(k):
    presentes(k); r, w = k.r, k.w
    for b in (0x3DD4, 0x3DE8, 0x3DFC, 0x3E10):
        for i in range(0, 20, 2):
            v = r.choice((0, 0, 1 << r.randrange(16), r.randrange(65536))); par(w, b + i, v)


def ataque_estado(k):
    alvos(k); modo_estado(k); r, w = k.r, k.w
    if r.random() < .5: w[0x3C95 + k.y] |= 0x80; w[0x11A2] |= 8; w[0x11A4] = w[0x11A4] & 0xF3 | 4
    if r.random() < .6: w[0x11A7] |= 1
    if r.random() < .4: w[0x11AA:0x11AE] = bytes(4)


def ordem(k):
    presentes(k); r, w = k.r, k.w
    w[0x201F] = r.randrange(4); w[0xB0] = r.choice((0, 0x40, 0x80, r.randrange(256)))
    w[0x3EE1] = r.choice((255, 255, 255, 1)); w[0x3A40] = r.choice((0, r.randrange(16)))
    for i in range(0, 20, 2):
        if r.random() < .8: w[0x3219 + i] = 255
        if r.random() < .6: w[0x3B19 + i] = r.randrange(20, 70)


def registro(k): k.x = 32 * k.r.randrange(384)
def furia(k): k.w[0x33A8 + k.y] = k.r.choice((255, k.r.randrange(256)))


def furia_lista(k):
    furia(k); n = k.r.randrange(1, 40); k.w[0x3A9A] = k.r.choice((n, 255))
    for i in range(256): k.w[0x257E + i] = k.r.randrange(255) if i < n or n == 39 else 255


def personagem(k):
    k.x = k.r.randrange(4) * 2; alvos(k)
    par(k.w, 0x3010 + k.x, 37 * k.r.randrange(16))
    if k.r.random() < .5: k.w[0x3C1D + k.x] = 0


def equipamento(k):
    if k.r.random() < .2: k.w[0x11C9] = 0x9F
    k.x = k.r.randrange(4) * 2


def item(k):
    r, w = k.r, k.w
    k.y = r.randrange(6); k.v = r.randrange(256); w[0x11C6] = r.choice((255, 1)); w[0x11C7] = r.choice((255, 1))


def ficha(k):
    r, w = k.r, k.w
    k.v = r.randrange(16); b = 0x1600 + 37 * k.v; w[b] = r.randrange(0x42)
    limite = r.choice((70, 70, 256))
    for i in range(4): w[b + 0x1A + i] = r.choice((0, 255)) if limite == 256 else r.randrange(20, 70)
    for i in range(6): w[b + 0x1F + i] = r.choice((255, r.randrange(256), r.randrange(90)))


def arma(k):
    if k.r.random() < .4: k.w[0xB6] = 0xEF
    if k.r.random() < .5: k.w[0x3EE4 + k.x] = k.w[0x3EE4 + k.x] & 0xDF | k.r.choice((0, 0x20))


def ferramenta(k): k.v = k.r.choice((k.r.randrange(0xA3, 0xB0), k.r.randrange(256)))


def comando(k):
    r, w = k.r, k.w
    k.v = r.choice((r.randrange(0x1E), r.randrange(256))); k.a = k.a & 255 | r.choice((r.randrange(256), r.randrange(0xA3, 0xAB), r.randrange(0xE4, 0xFF))) << 8


def mira(k):
    presentes(k); r, w = k.r, k.w
    w[0xBB] = r.choice((2, 0x40, 0x41, 0x43, 0x04, 0x61, 0x6A, 0x01, r.randrange(256))); w[0x201F] = r.randrange(4)
    if r.random() < .5: w[0xBA] &= 0xBB
    if r.random() < .5: w[0x3A46] &= 0xFD
    if r.random() < .4: par(w, 0xB8, 0)
    if r.random() < .5: w[0xBA] &= 0xEF
    if r.random() < .5: w[0x3EE5 + k.x] &= 0xDF
    if r.random() < .7: w[0x3403] = w[0x2F46] = w[0x3408] = w[0x3409] = w[0x3A78] = w[0x3A79] = 255
    w[0x2EAC] = r.choice((0x15, r.randrange(64))); w[0x2EAD] = 63 ^ w[0x2EAC]
    w[0x3A32] = r.randrange(16) * 16
    for i in range(0x2C5F, 0x2D5F): w[i] = w[i] % 10
    if r.random() < .5: w[0x3A40] = 0


def comando_mira(k): mira(k); comando(k)


def roleta(k):
    if k.r.random() < .5: k.a = 0x8C0C


def lista_magias(k):
    r, w = k.r, k.w; e = r.randrange(0x2000, 0x3000); par(w, 0xEE, e)
    k.v = r.randrange(1, 64) * 4; k.a = r.randrange(65536)
    vago = r.choice((.1, .8))
    for i in range(0, 256, 4):
        if r.random() < vago: w[e + i] = 255


def danca(k):
    if k.r.random() < .5: k.w[0x32E1 + k.y] = 255


def imitar(k): k.w[0x3A7C] = k.r.choice((0x17, k.r.randrange(0x1E), k.r.randrange(256)))


def lacos(k):
    lista_valida(k); alvos(k); r, w = k.r, k.w
    w[0x33F8], w[0x33F9] = r.randrange(10) * 2, r.choice((k.x, 255)); w[0x3404] = r.choice((k.x, 255))
    for b in range(0x336C, 0x3380): w[b] = r.choice((255, r.randrange(10) * 2))
    for b in range(0x3394, 0x33A8): w[b] = r.choice((255, r.randrange(10) * 2))


def turno(k):
    lista_valida(k); alvos(k); r, w, x = k.r, k.w, k.x
    if r.random() < .5: k.x = x = r.randrange(4) * 2
    if r.random() < .6:
        par(w, 0x3EE4 + x, r.choice((0, 8))); par(w, 0x3EF8 + x, 0)
        for b in (0x3205, 0x3255, 0x32B9, 0x3359, 0x3395): w[b + x] |= 0x80
        w[0x3A97] = w[0x2F4C] = 0; w[0xB1] &= 0x7F
        w[0x3AA0 + x] = r.randrange(256); w[0x3AA1 + x] = r.randrange(256)
    w[0x3404] = r.choice((255, 255, x, 2)); w[0x32CC + x] = r.choice((255, 3))
    if r.random() < .2: w[0x3A97] = 1
    if r.random() < .1: w[0x3ED8 + x] = 0x0D
    if r.random() < .5: w[0xB0] &= 0xFB
    if r.random() < .2: w[0x2F45] = 0
    if r.random() < .2: w[0x3A38] = 0


def fila(k):
    k.w[0x3A66] = k.r.randrange(256); k.w[0x3A67] = k.r.randrange(256)
    for i in range(0x3820, 0x3920): k.w[i] = k.r.choice((k.x, 255, k.w[i]))


def formacao(k):
    while True:
        r, w = k.r, k.w
        w[0x2F48], w[0x3A6D], w[0x3A76] = r.randrange(1, 16) << 4 | r.randrange(16), r.randrange(256), r.randrange(1, 5)
        m = w[0x2F48]
        if w[0x3A6D] & 2:
            if m & 0xB0: m &= 0xB0
            if m & 0xD0: m &= 0xD0
        if w[0x3A76] < 3 and m & 0x70: m &= 0x70
        if sum(k.rom[0x25279 + i] + 1 for i in range(4) if m & 0x80 >> i) & 255: return


def tipo_batalha(k):
    k.w[0x201F] = k.r.randrange(4); k.x = k.r.randrange(4) * 2
    if k.r.random() < .7: k.w[0xB1] &= 0x7F; k.w[0x2F4B] &= 0xFB


def grimorio(k):
    r, w = k.r, k.w; e = r.randrange(0x2000, 0x2A00)
    if r.random() < .7: k.x = r.randrange(4) * 2
    if len_o(k): k.x = e
    else: par(w, 0x302C + k.x, e)
    for i in range(0, 316, 4): w[e + i] = r.choice((255, 0x23, r.randrange(54)))
    w[0x3C09 + (k.x if k.x < 20 else 0)] = r.choice((0, 1)); w[0x3A4C] = r.randrange(100)


def len_o(k): return getattr(k, "t", {}).get("func") == "magic_blocked"


rotina(0xC2629B, "gfx_command", "wv")
rotina(0xC262BF, "gfx_command16", "wa", larg="08")
rotina(0xC26400, "gfx_clear", "w")
rotina(0xC263DB, "gfx_store_targets", "w")
rotina(0xC26398, "show_numbers_single", "wc", larg="08", prep=numeros)
rotina(0xC263B4, "show_numbers_block", "wc", larg="08")
rotina(0xC262EF, "damage_apply_all", "wx", larg="08", prep=lote_dano)
rotina(0xC223BF, "dodge_pick", "wry", B, A8)
rotina(0xC2239C, "stamina_check", "wry", U, CY)
rotina(0xC2220D, "hit_check", "wry", U, CY, prep=acerto)
rotina(0xC212C0, "cover_candidate", "wx", larg="08", prep=cobertura)
rotina(0xC212A8, "cover_assign", "wy", larg="08", prep=cobertura)
rotina(0xC2123B, "cover_check", "wx", larg="08", prep=cobertura)
rotina(0xC24598, "status_also_remove", "wa", larg="08")
rotina(0xC245C1, "status_mark_changed", "wy")
rotina(0xC2450D, "status_load", "wy", larg="08", prep=presentes)
rotina(0xC24585, "status_store", "wy", larg="08")
rotina(0xC24391, "status_update_all", "w", prep=estados)
rotina(0xC24406, "status_attack", "wy", prep=ataque_estado)
rotina(0xC2474F, "menu_magic", "wrv")
rotina(0xC2261E, "actors_clear", "w")
rotina(0xC22639, "gfx_queue_clear", "w")
rotina(0xC22575, "gauges_init", "wr", prep=ordem)
rotina(0xC22650, "immunity_fix", "wx")
rotina(0xC22675, "immunity_update", "wx")
rotina(0xC226C9, "immunity_update_all", "w")
rotina(0xC22DA0, "first_strike", "wx", U, CY)
rotina(0xC22DC1, "monster_traits", "wroy", larg="80", prep=registro)
rotina(0xC20610, "rage_set", "wry")
rotina(0xC227A8, "character_load", "wx", prep=personagem)
rotina(0xC2286D, "equip_to_battle", "wx", prep=equipamento)
rotina(0xC20F7D, "hp_boost_bits", "wv", B, A8, prep=lambda k: setattr(k, "v", k.r.choice((8, 0x40))))
rotina(0xC20F9A, "equip_item", "wrvy", larg="80", prep=item)
rotina(0xC20E77, "equip_update", "wrv", prep=ficha)
rotina(0xC2299F, "attacker_weapon", "wxc", prep=arma)
rotina(0xC22A37, "item_effect", "wrvxc", prep=ferramenta)
rotina(0xC226D3, "target_rules", "wrvh", prep=comando)
rotina(0xC25917, "targets_allowed", "w")
rotina(0xC258FA, "targets_filter", "wx", prep=mira)
rotina(0xC25937, "targets_default", "wx", prep=mira)
rotina(0xC259AC, "targets_split", "wrx", prep=mira)
rotina(0xC2587E, "targets_choose", "wrx", prep=mira)
rotina(0xC203E4, "command_delay", "wrxvh", prep=comando_mira)
rotina(0xC21DBF, "attack_command", "rv", W, A16)
rotina(0xC203B9, "roulette_fix", "a", W, A16, prep=roleta)
rotina(0xC20534, "rand_known", "wrvh", B, A8, prep=lista_magias)
rotina(0xC20575, "rand_blitz", "wr", B, A8)
rotina(0xC2058D, "rand_tool", "wr", B, A8)
rotina(0xC20584, "rand_magitek", "wr", B, A8)
rotina(0xC2059C, "rand_dance", "wry", B, A8, prep=danca)
rotina(0xC205D1, "rand_rage", "wry", B, A8, prep=furia_lista)
rotina(0xC2021E, "mimic_save", "wrx", prep=imitar)
rotina(0xC207AD, "control_check", "wx", prep=turno)
rotina(0xC20710, "jump_landed", "wx", prep=presentes)
rotina(0xC20799, "reraise", "wrxv", prep=lacos)
rotina(0xC207C8, "links_release", "wrx", prep=lacos)
rotina(0xC20986, "turn_cancel", "wx", prep=turno)
rotina(0xC20977, "turn_reset", "wx", prep=turno)
rotina(0xC211EF, "turn_menu", "wx", prep=turno)
rotina(0xC208C6, "turn_release", "wx", prep=turno)
rotina(0xC2091F, "turn_check", "wx", prep=turno)
rotina(0xC25BE2, "escape_queue", "wrx", prep=turno)
rotina(0xC211BB, "gauge_tick", "wrx", prep=turno)
rotina(0xC21211, "morph_tick", "wrx", prep=lista_valida)
rotina(0xC20B4A, "extra_turn", "wx", prep=fila)
rotina(0xC24AB9, "living_update", "w", prep=presentes)
rotina(0xC22E3A, "formation_pick", "wr", prep=formacao)
rotina(0xC22EDC, "no_escape_menu", "w")
rotina(0xC22E9B, "preemptive_roll", "wrx", prep=tipo_batalha)
rotina(0xC22E68, "formation_apply", "wr", prep=tipo_batalha)
rotina(0xC257AA, "magic_blocked", "wo", U, CY, "80", prep=grimorio)
rotina(0xC25763, "magic_enable", "wx", prep=grimorio)

# ---- terceiro grupo (magitek_c2c.c): execucao do ataque ----
def efeito(k):
    """Efeito em um alvo: x = atacante, que o original le da pilha (05,s)."""
    lista_valida(k); alvos(k); r, w, x, y = k.r, k.w, k.x, k.y
    if r.random() < .3: k.x = x = r.randrange(4) * 2
    if r.random() < .3: k.y = y = r.randrange(4, 10) * 2
    if r.random() < .05: k.y = y = x
    w[0x1F4] = x
    if r.random() < .5: par(w, 0x3EE4 + y, 0); par(w, 0x3EF8 + y, 0x8000 * r.randrange(2))
    for b in (0x3358, 0x3394, 0x32B9):
        w[b + x] = r.choice((255, w[b + x])); w[b + y] = r.choice((255, w[b + y]))
    if r.random() < .5: w[0xB5] = r.choice((0, 0x16))
    if r.random() < .3: w[0x3A70] = 0
    if r.random() < .5: w[0x3AA1 + y] &= 0xFB
    if r.random() < .3: w[0x3C80 + y] = 0
    if r.random() < .2: par(w, 0x3308 + y, 0xFFFF)
    if r.random() < .3: w[0x3308 + y + r.randrange(2)] = 255
    if r.random() < .6: w[0x3B18 + x], w[0x3B18 + y] = r.randrange(1, 100), r.randrange(1, 100)
    if r.random() < .2: w[0x3B18 + y] = w[0x3B18 + x]
    if r.random() < .1: w[0x3BE0 + y] = 255
    if r.random() < .3: w[0x3A76] = r.randrange(5)
    if r.random() < .5: par(w, 0x3D98 + x, r.choice((0, r.randrange(30))))
    if r.random() < .2: w[0x1861] = w[0x1862] = 0; w[0x1860] = r.choice((0, r.randrange(256)))
    par(w, 0x1FF9 + y, r.randrange(384))
    for i in range(0, 20, 2): par(w, 0x1FF9 + i, r.randrange(384))
    if r.random() < .2: w[0x3BCC + r.randrange(20)] = 0
    for i in range(0x11AA, 0x11AE): w[i] = r.choice((0, 1 << r.randrange(8), w[i]))
    if r.random() < .5: w[0xEF] = 0


def antes(k):
    """Efeito antes do golpe: em C2:42E1 o atacante chega em Y."""
    efeito(k); r, w = k.r, k.w; y = k.y
    k.c = r.randrange(2)
    if r.random() < .5: w[0xB2] &= 0xFD
    w[0x3EC9] = r.choice((0, 1, 2, 5, 10))
    if r.random() < .5: par(w, 0x3C08 + y, r.randrange(40))
    if r.random() < .5: par(w, 0x3BF4 + y, r.choice((r.randrange(100), 1000 * r.randrange(10))))
    if r.random() < .6: w[0xB1] &= 0xFE; w[0x3AA0 + y] &= 0xFB
    if r.random() < .5:
        for i in range(0x2B86, 0x2BAE, 5): w[i] = 0x17
    if r.random() < .5: w[0x1868] = 0; w[0x1867] = r.randrange(256)
    if r.random() < .2: w[0x3EC8] = 255
    if r.random() < .3: w[0x3A76] = r.randrange(3)
    w[0x11A8] = r.choice((2, 3))
    if r.random() < .5: w[0x021E] = r.randrange(60)
    if r.random() < .3: par(w, 0xA2, 1 << r.randrange(14))
    if r.random() < .4: w[0x3402] = 255
    for i in range(0, 20, 2):
        if r.random() < .5: par(w, 0x3EE4 + i, 0); par(w, 0x3EF8 + i, 0)
    if r.random() < .2:
        for i in range(0, 8, 2): w[0x3AA0 + i] &= 0xFE
    if r.random() < .5: par(w, 0x3D98 + y, r.choice((0, r.randrange(300))))


def animacao(k):
    if k.r.random() < .3: k.w[0x3A70] = 0
    if k.r.random() < .3: k.w[0xB8] = 0


def morte(k):
    efeito(k); k.v = k.r.choice((0xEE, 0x7E))
    if k.r.random() < .5: k.y |= 8


def dados_do_golpe(k):
    r, w = k.r, k.w
    w[0x11A9] = r.randrange(88) * 2


def efeito_qualquer(k): efeito(k); dados_do_golpe(k)
def antes_qualquer(k): antes(k); dados_do_golpe(k); k.x = k.y


def pinca(k):
    alvos(k); k.w[0x201F] = k.r.randrange(4); k.w[0x11A2] |= k.r.random() < .9
    for e in (0x2F50, 0x2F51): k.w[e] = k.r.choice((0, 255, k.w[e]))


def nome_golpe(k):
    k.w[0x3412] = k.r.choice((*range(9), 255)); k.w[0xB2] |= k.r.random() < .9


def lore(k):
    r, w = k.r, k.w; w[0x3007] = r.choice((255, *[r.randrange(4) * 2] * 9)); w[0x11A3] |= 4 * (r.random() < .9)
    for i in range(0, 8, 2): par(w, 0x3EE4 + i, r.choice((0, 0, 1 << r.randrange(16)))); par(w, 0x3EF8 + i, r.choice((0, 0, 1 << r.randrange(16))))
    if r.random() < .8: w[0xB6] = r.randrange(0x8B, 0xA3)


def marcados(k):
    efeito(k); w = k.w; w[0x11A3] |= 8 * (k.r.random() < .9)
    if k.r.random() < .2:
        for i in range(0, 20, 2): w[0x3E4C + i] &= 0xF9


def golpe(k):
    """Batalha plausivel para a execucao inteira do ataque."""
    antes(k); mira(k); r, w, x = k.r, k.w, k.x
    dados_do_golpe(k)
    if r.random() < .5: w[0x11A9] = 0
    for i in range(0, 20, 2):
        w[0x3AA0 + i] |= r.random() < .9
        if r.random() < .8: par(w, 0x3EE4 + i, r.choice((0, 0, 0, 1 << r.randrange(16)))); par(w, 0x3EF8 + i, r.choice((0, 0, 0, 1 << r.randrange(16))))
        for b in (0x32B8, 0x32B9, 0x3358, 0x3359, 0x3394, 0x3395): w[b + i] = r.choice((255, 255, 255, r.randrange(10) * 2))
        for b in (0x336C, 0x336D): w[b + i] = r.choice((255, r.randrange(10) * 2))
        for b in (0x3DD4, 0x3DE8, 0x3DFC, 0x3E10): par(w, b + i, r.choice((0, 0, 1 << r.randrange(16))))
        par(w, 0x33D0 + i, 0xFFFF); par(w, 0x33E4 + i, 0xFFFF)
        par(w, 0x1FF9 + i, r.randrange(384))
        w[0x3C1D + i] &= 0x27
    w[0x3A82], w[0x3A83] = 255, 255
    w[0x33F8], w[0x33F9] = r.choice((255, r.randrange(10) * 2)), r.choice((255, r.randrange(10) * 2))
    par(w, 0x3A4C, r.choice((0, 0, r.randrange(60)))); par(w, 0x3C08 + x, r.randrange(1000))
    w[0x3405] = r.choice((255, 255, 255, 255, r.randrange(8))); w[0x3412] = r.choice((255, 6, r.randrange(9)))
    if r.random() < .7: w[0x322D + x] = r.randrange(256)
    w[0x3414] = r.choice((255, 0)); w[0x341C] = r.choice((255, 0)); w[0x341D] = r.choice((255, 0)); w[0x3415] = r.choice((255, 0))
    w[0xBC] = r.choice((0, 0, 1, 3)); w[0xBD] = r.choice((0, 0, 2)); w[0x201F] = r.randrange(4)
    w[0xBB] = r.choice((2, 0x40, 0x41, 0x43, 0x04, 0x61, 0x6A, 0x01))
    w[0x3007] = r.choice((255, r.randrange(4) * 2)); w[0x3A3C] = w[0x3A3D] = 0
    w[0x3AA1 + x] = r.randrange(256); w[0x3A70] = r.choice((0, 0, 1, 2, 3))
    modo_estado(k)
    for e in (0xB8, 0x3A4E, 0x3A30, 0xA6, 0x3A78, 0x3408): w[e] &= 0x0F; w[e + 1] &= 0x3F      # so existem 4 + 6 atores
    if r.random() < .4: par(w, 0xA6, 0)
    if w[0x3412] == 6: w[0x11A4] &= 0xF3
    k.a = r.choice((0x3F0F, 1 << r.choice((0, 1, 2, 3, 8, 9, 10, 11, 12, 13)), r.randrange(65536) & 0x3F0F))


def devolve(k): golpe(k); k.w[0x3405] = k.r.choice((255, 255, k.r.randrange(8)))


def ataque(k):
    golpe(k); r, w, x = k.r, k.w, k.x
    w[0x3400] = r.choice((255, 255, r.randrange(255))); w[0x3413] = r.choice((255, 0, 0, 6)); w[0x3405] = 255; w[0x3417] = 255
    if r.random() < .1: w[0x3417] = r.randrange(10) * 2
    w[0x3410] = r.choice((255, 0x23, r.randrange(256))); w[0x3401] = r.choice((255, 255, 3)); w[0x3A7C] = r.choice((0, 0x1E, r.randrange(30)))
    if r.random() < .5: w[0x3B68 + x] = w[0x3B69 + x] = r.randrange(256)
    if r.random() < .3: w[0x3B68 + x + r.randrange(2)] = 0
    w[0x3A89] = r.choice((0, 0x40 | r.randrange(256)))
    if w[0x3412] == 6: w[0x3400] = 255; w[0x322D + x] &= 0xCF   # golpe especial: so estados comuns


rotina(0xC23B1B, "effect_miss", "wy", prep=alvos)
rotina(0xC2396C, "mark_hidden", "wy")
rotina(0xC23CAF, "mp_restore_max", "wy")
rotina(0xC2409C, "no_targets", "w")
rotina(0xC240D6, "message", "wv")
rotina(0xC23FB0, "follow_attack", "wv")
rotina(0xC24039, "bounce_hits", "wyv")
rotina(0xC23F24, "mp_critical", "wryv", prep=antes)
rotina(0xC257C2, "gfx_actors", "wx", prep=animacao)
rotina(0xC23890, "instant_death", "wryvc", prep=morte)
rotina(0xC23792, "level_check", "wrxyc", U, CY, prep=efeito)
rotina(0xC2372F, "control_menu", "wrxy", prep=efeito)
rotina(0xC23BD0, "random_status", "wry", larg="08", prep=efeito)
EFEITOS = {end: i * 2 for i, end in reversed(list(enumerate((
    0x388C, 0x388C, 0x388C, 0x3D43, 0x38F2, 0x388C, 0x388C, 0x388C, 0x38FE, 0x388C, 0x388C,
    0x388C, 0x388C, 0x388D, 0x388C, 0x388C, 0x3C5B, 0x388C, 0x3A3C, 0x3934, 0x388C, 0x388C,
    0x388C, 0x3CA2, 0x388C, 0x3C4C, 0x388C, 0x388C, 0x3C90, 0x388C, 0x388C, 0x3978, 0x3CB8,
    0x3C04, 0x3922, 0x3C8C, 0x388C, 0x3B6B, 0x3989, 0x396C, 0x3BB0, 0x388C, 0x388C, 0x3980,
    0x388C, 0x3D37, 0x3CCE, 0x3DA8, 0x3C6E, 0x388C, 0x388C, 0x3966, 0x3C91, 0x3D49, 0x388C,
    0x3D1E, 0x396C, 0x395E, 0x3D27, 0x3BCB, 0x388C, 0x388C, 0x3D7C, 0x3D85, 0x3DB0, 0x388C,
    0x388C, 0x388C, 0x3CFD, 0x388C, 0x388C, 0x388C, 0x388C, 0x388C, 0x3DB8, 0x396C, 0x3D17,
    0x388C, 0x388C, 0x388C, 0x3B98, 0x388C, 0x399E, 0x3AC5, 0x3B71, 0x3B29, 0x3A8D, 0x3C78))))}
ANTES = {end: i * 2 for i, end in reversed(list(enumerate((
    0x3E8A, 0x3E8B, 0x4044, 0x3E8A, 0x3E8A, 0x3F73, 0x3F6E, 0x3F22, 0x3E8A, 0x4158, 0x3F89,
    0x3F9F, 0x3F7E, 0x3E8A, 0x3ECA, 0x3F50, 0x3E8A, 0x3F65, 0x3E8A, 0x41F6, 0x3E8A, 0x4263,
    0x4234, 0x3E8A, 0x404E, 0x3FFC, 0x40FE, 0x3F54, 0x42B7, 0x40A1, 0x3EA0, 0x3E8A, 0x3E8A,
    0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x40BB, 0x413C, 0x414D, 0x410F, 0x3E8A,
    0x4037, 0x3E8A, 0x3E8A, 0x3E8A, 0x428B, 0x40DA, 0x40F1, 0x4061, 0x3E8A, 0x3E8A, 0x421B,
    0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x41E6, 0x3E8A, 0x3E8A, 0x3E8A, 0x4285,
    0x4280, 0x42CA, 0x424B, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3FAD, 0x402C, 0x40C8, 0x4136,
    0x404E, 0x3E8A, 0x3E8A, 0x4095, 0x3FB7, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A, 0x3E8A))))}
NADA = (0x388C, 0x3C90, 0x3E8A)
for end, i in EFEITOS.items():
    if end not in NADA: rotina(0xC20000 | end, "hit_effect", "wrkxyc", k=i, prep=efeito, bloco=0xC2388D)
for end, i in ANTES.items():
    if end not in NADA: rotina(0xC20000 | end, "pre_effect", "wrkyc", k=i, prep=antes, bloco=0xC23E8B)
rotina(0xC2387E, "hit_effect_run", "wrxyc", prep=efeito_qualquer)
rotina(0xC23E7D, "pre_effect_run", "wrxc", prep=antes_qualquer)
rotina(0xC214AD, "side_attack", "wx", U, CY, prep=pinca)
rotina(0xC237EB, "follow_load", "wrx", prep=raro(0x3400))
rotina(0xC2363E, "weapon_spell", "wr", prep=efeito)
rotina(0xC23666, "show_attack_name", "wx", prep=nome_golpe)
rotina(0xC236D6, "learn_lore", "w", prep=lore)
rotina(0xC2352B, "dispel_marked", "w", prep=marcados)
rotina(0xC23292, "attack_once", "wrx", larg="08", prep=golpe)
rotina(0xC23483, "attack_bounce", "wrxa", larg="08", prep=devolve)
rotina(0xC2317B, "attack_run", "wrx", prep=ataque)
rotina(0xC23167, "attack_self", "wrx", prep=ataque)


TIPO = dict(w=C.c_void_p, r=P, x=B, y=B, v=B, n=B, h=B, a=W, o=W, c=U, k=B)
GFX = C.CFUNCTYPE(None, C.c_void_p, C.c_void_p, B)


class Conferidor:
    def __init__(self, rom, semente=20261224):
        self.rom, self.orac = rom, compila_oraculo()
        self.c = C.CDLL(str(RAIZ / "native/build/libmagitek.so"))
        self.gfx = []                                # pedidos ao modulo grafico na versao em C
        self.gancho = GFX(lambda _u, _w, comando: self.gfx.append(comando))
        self.c.mg_c2_gfx_set_hook(self.gancho, None)
        self.r = random.Random(semente)
        self.uso = {int(l["endereco"], 16): int(l["tamanho_bytes"]) for l in
                    csv.DictReader(open(RAIZ / "docs/descompilacao/rotinas.tsv"), delimiter="\t")}
        self.blocos = {}
        self.fundo = self.r.randbytes(WRAM * 4)
        self.borda = bytes(self.r.choice(BORDA) for _ in range(0x10000))

    def wram(self):
        r, o = self.r, self.r.randrange(WRAM * 3)
        w = bytearray(self.fundo[o:o + WRAM])
        if r.random() < .4:                          # bytes de borda nas areas de batalha
            for ini, fim in ((0xE0, 0x100), (0x11A0, 0x11C0), (0x3A00, 0x3F30)):
                p = r.randrange(0x8000); w[ini:fim] = self.borda[p:p + fim - ini]
        return w

    def confere(self, t, n):
        """Devolve dict com casos iguais e a primeira diferenca, se houver."""
        f = getattr(self.c, "mg_c2_" + t["func"]); f.restype = t["ret"]
        cover = (C.c_uint8 * len(self.rom))()
        nome = "mg_c2_" + t["func"] + ("" if t["k"] is None else f"[{t['k']:02X}]")
        res = dict(end=t["end"], func=nome, casos=0, iguais=0, erro=None)
        for i in range(n):
            k = Caso(self.r, self.wram(), self.rom)
            k.t = t
            if t["prep"]: t["prep"](k)
            a = k.v | (k.a & 0xFF00) if "v" in t["args"] else k.a
            q = Regs(a, k.x, k.y, k.c, int(t["larg"][0] == "8"), int(t["larg"][1] == "8"), 0x7E)
            wo = (C.c_uint8 * WRAM).from_buffer(bytearray(k.w)); wc = (C.c_uint8 * WRAM).from_buffer(bytearray(k.w))
            st = self.orac.rotina_run(self.rom, wo, t["end"], C.byref(q), cover, 2000000)
            if st:
                res["erro"] = f"original nao terminou (caso {i}, codigo {st}, acesso {q.bad:x})"; break
            args, tipos, extra = [], [], []
            for l in t["args"]:
                if l in "RIHXY":
                    e = {"R": B, "I": B, "H": U, "X": B, "Y": B}[l](k.x if l == "X" else k.y if l == "Y" else 0)
                    extra.append(e); args.append(C.byref(e)); tipos.append(C.c_void_p)
                else:
                    args.append({"w": wc, "r": self.rom, "x": k.x, "y": k.y, "v": k.v, "n": k.v, "h": k.a >> 8, "a": k.a, "o": k.x, "c": k.c, "k": t["k"]}[l])
                    tipos.append(TIPO[l])
            f.argtypes = tipos
            self.gfx.clear()
            v = f(*args)
            res["casos"] += 1
            obt = tuple(([v] if t["ret"] else []) + [e.value for e in extra])
            esp = t["saida"](q) if t["saida"] else ()
            esp = esp if isinstance(esp, tuple) else (esp,)
            mo, mc = bytes(wo), bytes(wc)
            pedidos = list(q.gfx[:q.ngfx])
            if pedidos != self.gfx or obt != esp or mo[:0x100] != mc[:0x100] or mo[0x200:] != mc[0x200:]:
                dif = [f"{e:04X}:{mo[e]:02X}/{mc[e]:02X}" for e in range(WRAM) if mo[e] != mc[e] and not 0x100 <= e < 0x200][:8]
                res["erro"] = f"caso {i} x={k.x} y={k.y} a={a:04X}: retorno original {esp} C {obt}; graficos {pedidos}/{self.gfx}; WRAM original/C {dif}"; break
            res["iguais"] += 1
        ini = t["end"] - 0xC00000
        if t["bloco"]:                               # entrada de tabela: vai ate a proxima rotina da lista
            fim, paradas = 0x26800, {e - 0xC00000 for e in self.uso if e != t["bloco"]}
        else:
            fim, paradas = min((e for e in self.uso if e > t["end"]), default=t["end"] + 1) - 0xC00000, ()
        mapa = instrucoes(self.rom, ini, fim, t["larg"], cover, paradas)
        res["instr"], res["vistas"] = len(mapa), sum(v for _n, v in mapa.values())
        if t["bloco"]:
            soma = self.blocos.setdefault(t["bloco"], {})
            for o, (tam, viu) in mapa.items(): soma[o] = (tam, viu or soma.get(o, (0, False))[1])
        return res


def instrucoes(rom, ini, fim, larg, cover, paradas=()):
    """Segue os desvios da rotina (sem sair dela) e devolve {endereco: (bytes, exercitada)}."""
    fila, visto = [(ini, larg[0] == "8", larg[1] == "8", ())], {}
    while fila:
        o, m, x, pilha = fila.pop()
        while ini <= o < fim and o not in visto and (o == ini or o not in paradas):
            op = rom[o]; lo = op & 15; viu = bool(cover[o])
            if lo == 9 and not op & 0x10: n = 2 if m else 3
            elif op in (0xA0, 0xA2, 0xC0, 0xE0): n = 2 if x else 3
            elif op in (0x22, 0x5C) or lo == 15: n = 4
            elif op in (0x20, 0x44, 0x54, 0x62, 0x82, 0xF4) or lo in (12, 13, 14) or lo == 9: n = 3
            elif op in (0x40, 0x60) or lo in (8, 10, 11): n = 1
            else: n = 2
            visto[o] = (n, viu)
            if op == 0x08: pilha += ((m, x),)
            if op == 0x28 and pilha: (m, x), pilha = pilha[-1], pilha[:-1]
            if op == 0xC2: m, x = m and not rom[o + 1] & 0x20, x and not rom[o + 1] & 0x10
            if op == 0xE2: m, x = m or bool(rom[o + 1] & 0x20), x or bool(rom[o + 1] & 0x10)
            if op & 0x1F == 0x10 or op == 0x80:
                alvo = o + 2 + (rom[o + 1] ^ 0x80) - 0x80
                fila.append((alvo, m, x, pilha))
            if op == 0x4C: fila.append((ini & 0xFF0000 | rom[o + 1] | rom[o + 2] << 8, m, x, pilha))
            if op in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x6C, 0x7C, 0xDC, 0x80, 0x82): break
            o += n
    return visto


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--n", type=int, default=3000)
    ap.add_argument("--grava", action="store_true"); ap.add_argument("--so")
    o = ap.parse_args(); c = Conferidor(le_rom()); falhas = 0; linhas = []
    for t in ROTINAS:
        if o.so and o.so not in t["func"]: continue
        s = c.confere(t, o.n); falhas += bool(s["erro"])
        linhas.append(s)
        print(f"{'FALHA' if s['erro'] else 'ok   '} {s['end']:06X} {s['func'][6:]:24} {s['iguais']}/{o.n} instrucoes {s['vistas']}/{s['instr']} {s['erro'] or ''}")
    print(f"{len(linhas)} rotinas, {falhas} com diferenca")
    for ini, mapa in c.blocos.items():               # trechos feitos de varias entradas de tabela
        tam, viu = sum(n for n, _v in mapa.values()), sum(v for _n, v in mapa.values())
        print(f"bloco {ini:06X}: {tam} de {c.uso[ini]} bytes, instrucoes {viu}/{len(mapa)}")
        if tam >= c.uso[ini]:
            t = next(t for t in ROTINAS if t["bloco"] == ini)
            linhas = [s for s in linhas if s["end"] != ini]
            linhas.append(dict(end=ini, func="mg_c2_" + t["func"], iguais=o.n, instr=len(mapa), vistas=viu))
    if o.grava and not falhas and not o.so:
        with open(RAIZ / "docs/descompilacao/conferidas.tsv", "w") as f:
            f.write("endereco\tfuncao_c\tcasos_iguais\tinstrucoes\tinstrucoes_exercitadas\n")
            for s in linhas: f.write(f"{s['end']:06X}\t{s['func']}\t{s['iguais']}\t{s['instr']}\t{s['vistas']}\n")
    return bool(falhas)


if __name__ == "__main__": sys.exit(main())

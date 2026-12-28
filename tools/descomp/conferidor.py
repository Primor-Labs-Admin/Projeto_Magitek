#!/usr/bin/env python3
"""Compara cada rotina em C com a rotina original da ROM, lado a lado.

Para cada rotina: sorteia uma WRAM, roda a original (65816, rotina_oraculo.c) e a
versao em C sobre copias iguais e compara a WRAM inteira (menos a pilha,
$0100-$01FF) e os valores devolvidos. Mede tambem quantas instrucoes da rotina
original o sorteio exercitou.

  MAGITEK_TEST_ROM=rom.sfc python tools/descomp/conferidor.py [--n 3000] [--grava]

--grava escreve docs/descompilacao/conferidas.tsv (so enderecos, nomes e contagens).
"""
import argparse, csv, ctypes as C, multiprocessing, os, random, re, subprocess, sys, tempfile, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rotinas_campo
import rotinas_desenho
import rotinas_efeitos
import rotinas_final
import rotinas_janelas
import rotinas_mapa
import rotinas_luta
import rotinas_menu
import rotinas_mundo
import rotinas_movimento
import rotinas_som
import rotinas_telas

RAIZ = Path(__file__).resolve().parents[2]
WRAM = 0x20000
P, B, W, U = C.c_char_p, C.c_uint8, C.c_uint16, C.c_uint
FAIXAS = ((0xC00000, 0xC0D800), (0xC10000, 0xC20000), (0xC20000, 0xC2686C), (0xC2A88F, 0xC2DE00), (0xC2E63D, 0xC2FAAF), (0xC2FF6D, 0xC30000), (0xC30000, 0xC3F200), (0xC50000, 0xC506B9), (0xD4CA00, 0xD4CF5B), (0xE5F400, 0xE5FE16), (0xEE0000, 0xEEB200), (0xF05000, 0xF07C63))  # codigo que ja tem versao em C, em parte
PREFIXO = {0xC0: "mg_c0_", 0xC1: "mg_c1_", 0xC2: "mg_c2_", 0xC3: "mg_c3_", 0xC5: "mg_c5_", 0xD4: "mg_d4_", 0xE5: "mg_e5_", 0xEE: "mg_ee_", 0xF0: "mg_7e_"}
def desenho_c2(end): return 0xC2A88F <= end < 0xC2DE00 or 0xC2E63D <= end < 0xC2FAAF or end in (0xC26411, 0xC26828)                    # desenho da batalha guardado no banco C2


BORDA = bytes([0, 1, 2, 4, 0x10, 0x20, 0x7F, 0x80, 0xFE, 0xFF])


class Registro(C.Structure):
    """Escritas nos registradores do console, na ordem: registrador << 8 | valor. `n` e `h` valem para todas; `v` guarda as primeiras 4 milhoes."""
    _fields_ = [("n", C.c_uint32), ("h", C.c_uint32), ("v", C.c_uint32 * 0x400000), ("eco", C.c_uint8 * 4), ("mudo", C.c_uint8)]

    def lista(self): return self.v[:min(self.n, 0x400000)]


class Regs(C.Structure):
    _fields_ = [("a", W), ("x", W), ("y", W), ("c", B), ("m8", B), ("x8", B), ("db", B),
                ("steps", C.c_uint32), ("bad", C.c_uint32), ("ngfx", B), ("gfx", B * 127), ("pc", W), ("clock", B), ("tela", B),
                ("wm", C.c_uint32), ("sram", C.c_void_p), ("reg", C.c_void_p), ("pad", W * 2),
                ("roteiro", C.c_void_p), ("nrot", C.c_uint32), ("porta", B * 4)]


def le_rom():
    p = Path(os.environ["MAGITEK_TEST_ROM"])
    if p.suffix == ".zip":
        with zipfile.ZipFile(p) as z:
            d = z.read(next(n for n in z.namelist() if n.lower().endswith((".sfc", ".smc"))))
    else:
        d = p.read_bytes()
    return d[512:] if len(d) % 1024 == 512 else d


ROM_LIDA = []
def le_rom_uma():
    """A mesma ROM, lida uma vez so; vazia se nao houver."""
    if not ROM_LIDA: ROM_LIDA.append(le_rom() if "MAGITEK_TEST_ROM" in os.environ else bytes(0x300000))
    return ROM_LIDA[0]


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
        self.r, self.w, self.rom, self.roteiro, self.porta = r, w, rom, (), [r.choice((0, r.randrange(256))) for _ in range(4)]
        self.x, self.y = r.randrange(10) * 2, r.randrange(10) * 2
        self.a, self.c = r.randrange(65536), r.randrange(2)
        self.v = r.choice(BORDA) if r.random() < .3 else r.randrange(256)   # argumento de 8 bits


ROTINAS = []


def rotina(end, func, args="", ret=None, saida=None, larg="88", prep=None, k=None, bloco=None, cobre=(), db=0x7E, vezes=None, passos=2000000):
    """args: letras w r x y v(8 bits em A) h(parte alta de A) a(16 bits em A) o(X de 16 bits) u(Y de 16 bits) c(carry) k K(constante de 8 ou 16 bits); ret: tipo de retorno em C;
    saida: (registradores) -> valor equivalente ao retorno; k: constante passada ao C;
    db: banco de dados; 0 = rotina de menu, com video, som e save (Regs.tela, que o banco C1 tambem usa); vezes: limite de casos das que nao dependem do sorteio;
    bloco: trecho da lista original que reune varias entradas de tabela (somadas em blocos());
    cobre: outros enderecos de entrada que este mesmo teste percorre, como {rotina da lista: entradas}."""
    ROTINAS.append(dict(end=end, func=func, args=args, ret=ret, saida=saida, larg=larg, prep=prep, k=k, bloco=bloco, cobre=dict(cobre), db=db, vezes=vezes, passos=passos))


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
rotina(0xC2220D, "hit_check", "wrxy", U, CY, prep=acerto)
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


# ---- grupos 4 a 6 (magitek_c2d/e/f.c): roteiros dos inimigos, comandos e a acao inteira ----
ROTEIRO, FORMACAO = 0xF8700, 0xF5900


def comandos_do_roteiro(rom):
    """Enderecos onde comeca cada comando dos roteiros, e os que seguem FE (inicio de bloco)."""
    todos, blocos = [], []
    for m in range(384):
        p, fins, novo = rom[0xF8400 + 2 * m] | rom[0xF8401 + 2 * m] << 8, 0, True
        while fins < 2:
            op = rom[ROTEIRO + p]; todos.append(p)
            if novo: blocos.append(p)
            novo = op >= 0xFE; fins += op == 0xFF
            p += rom[0x21DAF + op - 0xF0] if op >= 0xF0 else 1
    return todos, blocos


def elenco(k):
    """Batalha plausivel com nomes, formacao e filas validas; x = quem age."""
    ataque(k); lista_valida(k); r, w = k.r, k.w
    for i in range(0, 8, 2):
        w[0x3ED8 + i] = r.choice((255, r.randrange(16))); w[0x3ED9 + i] = r.randrange(16); par(w, 0x302C + i, 0x208E + 0x9E * i)
    for i in range(0, 12, 2):
        w[0x2001 + i], w[0x2002 + i] = r.randrange(256), r.choice((0, 0, 1, 255))
        w[0x3F01 + i] = r.choice((0, w[0x3F01 + i])); w[0x3E54 + i] &= 0x7F | r.randrange(256); w[0x32D5 + i] = r.choice((255, 3))
    for i in range(0, 20, 2):
        w[0x32E0 + i] = r.choice((255, r.randrange(128), 0x80 | r.randrange(10), r.randrange(10)))
        w[0x32F4 + i], w[0x32F5 + i] = r.choice((255, r.randrange(256))), r.choice((255, r.randrange(10) * 2))
        w[0x327C + i] = r.choice((255, r.randrange(10) * 2))
        for b in range(0x3290, 0x32B8, 0x14): w[b + i], w[b + 1 + i] = r.choice((255, r.randrange(10) * 2)), r.choice((255, r.randrange(10) * 2))
        w[0x3D48 + i] = r.randrange(8); w[0x3AA1 + i] = r.choice((w[0x3AA1 + i], w[0x3AA1 + i] & 0xBF))
        w[0x3204 + i] = r.choice((0, 0, 1 << r.randrange(8), r.randrange(256))); w[0x3219 + i] = r.choice((0, 255, r.randrange(256)))
        w[0x3269 + i] = r.choice((255, 0)); w[0x3C58 + i] = r.randrange(256)
    par(w, 0x3010, 0); par(w, 0x3012, 37); par(w, 0x3014, 74); par(w, 0x3016, 111)
    for e in (0x2F4C, 0x2F4E, 0x2F50, 0x3A56, 0x33FE, 0x3A3C, 0x3A42):
        par(w, e, r.choice((0, 0, r.randrange(65536) & 0x3F0F)))
    par(w, 0x3A74, r.randrange(65536) & 0x3F0F); w[0x3A73] &= 0x3F; w[0x3A76], w[0x3A77] = r.randrange(5), r.randrange(7)
    par(w, 0x11E0, r.choice((0x1CF, r.randrange(576)))); w[0x3EE2] = r.choice((255, r.randrange(4) * 2))
    w[0x340A] = r.choice((255, r.randrange(128))); w[0x3417] = 255; w[0x3416] = r.choice((255, k.x)); w[0x3419] = r.choice((0, 255, 1))
    w[0x3A46] &= 0x7F; w[0x3A47] = r.randrange(256); w[0x3A97] = r.choice((0, 0, 255)); w[0x3A3F] = r.randrange(8)
    for i in range(16): w[0x3F44 + i] = k.rom[0xF6200 + 15 * r.randrange(576) + i]
    if r.random() < .4: w[0xB1] &= 0xFE
    if r.random() < .5: w[0xB1] &= 0xBF
    w[0x201F] = r.randrange(4); w[0x2F48] = r.choice((0xF0, 0x80, 0x90, 0xF1))
    k.y = k.x


def acao(k, c=None):
    """$B5/$B6 e a copia em $3A7C, como a fila de acoes deixa."""
    elenco(k); r, w, x = k.r, k.w, k.x
    if c is None: c = k.t["k"]
    if c is None: c = r.choice([n for n in range(0x31) if n != 0x20])
    b = r.randrange(256)
    if c == 7: b = r.randrange(0x55, 0x5D)
    if c == 9: b = r.randrange(0xA3, 0xAB)
    if c == 0x0A: b = r.choice((255, r.randrange(0x5D, 0x65)))
    if c == 0x0F: b = r.choice((0x94, 0xFE, r.randrange(0x51), r.randrange(0x51, 256)))
    if c in (0x26, 0x27): b = r.randrange(10) * 2
    if c == 0x30: b = r.choice((*range(10), 11, 12, 13))
    if c in (0x2E, 0x2F): b = r.choice((0, 1, 2, r.randrange(0x40)))
    if c == 0x2E: w[0xB8] = r.randrange(256)
    w[0xB5], w[0xB6] = c, b; w[0x3A7C], w[0x3A7D] = c, b; k.a = r.randrange(256) << 8 | c * 2; k.c = 0
    w[0xB2] = w[0xB3] = 255; w[0xBD] = 0; w[0x3400] = w[0x3401] = w[0x3412] = w[0x3413] = w[0x3414] = w[0x3415] = 255
    w[0x341A] = w[0x341B] = w[0x341C] = w[0x341D] = 255; w[0x3410] = w[0x3411] = 255
    w[0x3A70] = 0; w[0x3A8E] = 0; w[0x3A89] = 0; w[0x3A93] = r.choice((0, 2, 0x20, 0xFF))
    if r.random() < .5: w[0x33A8 + x] = 255
    for i in range(0, 20, 2):
        if w[0x33A9 + i] > 1: w[0x33A9 + i] = r.randrange(2)
    if c == 0:
        w[0x3EE5 + x] = w[0x3EE5 + x] & 0xDB | 2; w[0x3EE4 + x] &= 0xED
        w[0x3A3F] = r.choice((2, 3, 9)); w[0x3F2F] = r.choice((0, 0, 0, 255)); w[0xBE] = r.choice((w[0xBE], *(i - 1 & 255 for i in range(256) if not k.rom[0xFD00 + i] & 15)))
        if r.random() < .7: w[0x3ED8 + x] = r.choice((0x0A, 0x0B, 0x0C, r.randrange(16)))
        if r.random() < .8: k.x = k.y = x & 6; w[0x3EE5 + k.y] = w[0x3EE5 + k.y] & 0xDB | 2; w[0x3EE4 + k.y] &= 0xED; w[0x3ED8 + k.y] = r.choice((0x0B, 0x0C, r.randrange(16)))
    if c == 6 and r.random() < .5: k.x = k.y = x = r.randrange(4) * 2; w[0x3ED8 + x] = 0x0D
    if c in (2, 0x17, 0x0F, 0x13) and r.random() < .5: k.x = k.y = x = r.randrange(4) * 2; w[0x3ED8 + x] = 0
    if c == 3 or c == 4: w[0x3EF9 + x] ^= 8 * r.randrange(2)
    if c == 0x0E: w[0x3EF9 + x] = w[0x3EF9 + x] & 0xEF | 0x10 * r.randrange(2); w[0x32B8 + x] = r.randrange(4, 10) * 2
    if c == 0x13: w[0x32E1 + x] = r.choice((255, r.randrange(8))); w[0x3A6F] = r.randrange(8); w[0x11E2] = r.randrange(0x38)
    if c == 0x16: w[0x3CA8 + x], w[0x3CA9 + x] = r.choice((0x1C, 0x1D, 0x24, 0x25)), r.choice((0x1D, 0))
    if c == 0x24: w[0xB8], w[0xB9] = r.randrange(6), r.randrange(64); w[0x3A73] = r.randrange(64)
    if c == 0x26: w[0xB8] = r.choice((0x0D, r.randrange(256))); w[0x3A77] = r.randrange(2)
    if c == 0x29: w[0x3A7D] = r.randrange(10) * 2
    if c == 0x2A:
        w[0x2F45] = r.random() < .9; w[0xB1] &= 0xFD if r.random() < .8 else 255; w[0x3A38] = r.choice((0, 15, r.randrange(16)))
        for i in range(0, 8, 2):
            if r.random() < .6: w[0x3219 + i] = 0; w[0x3AA0 + i] = 1; w[0x3EE4 + i] &= 0xFD; w[0x3EF9 + i] &= 0xDF
    if c == 0x2F: w[0xB8], w[0xB9] = r.randrange(0x40), r.randrange(8)
    if c == 0x30: w[0xB8] = r.choice((0x36, r.randrange(0x4E))) if b not in (11, 12) else r.randrange(32)
    if c == 0x22 and r.random() < .5: w[0x3E24 + x] = r.choice((0, 0x0C, 0x0D, 0x0E, 255))
    if c == 0x27 and r.random() < .3: par(w, 0x3C30 + b, 0)


def umaro(k):
    elenco(k); r, w = k.r, k.w; k.x = k.y = y = r.randrange(4) * 2
    w[0x3CD0 + y], w[0x3CD1 + y] = r.choice((0xC5, 0xC6, 255)), r.choice((0xC5, 0xC6, 255)); w[0x3A74] = r.choice((15, w[0x3018 + y], 0, 9))
    w[0xB5] = 0; w[0x3A7C] = 0; w[0x3412] = w[0x3413] = w[0x3400] = 255; w[0x3414] = 255
    for i in range(0, 8, 2): w[0x3EF9 + i] &= 0xDF if r.random() < .7 else 255; w[0x3EE5 + i] = r.choice((0, 0x80, 0x20, w[0x3EE5 + i]))


def alvo_roteiro(k):
    elenco(k); k.v = k.r.randrange(0x4E)
    if k.r.random() < .3: k.v = k.r.choice((0x4C, 0x4D, 0x45, 0x48))


def condicao(k):
    elenco(k); r, w, n = k.r, k.w, k.t["k"]; k.c = 0
    a, b = r.randrange(0x4E), r.randrange(256)
    if n in (1, 2, 3): a, b = r.randrange(8), r.randrange(8)
    if n == 4: a = 1 << r.randrange(8)
    if n in (8, 9): b = r.randrange(32); a = r.choice((0x43, 0x38, 0x46, a))
    if n in (0x0B, 0x16): b = r.choice((0, 1, b))
    if n in (0x0C, 0x0D, 0x14, 0x15): a = r.randrange(0x30); b = b if n < 0x14 else r.randrange(8)
    if n in (0x11, 0x12, 0x19): a = r.choice((0, 1, 2, 3))
    if n == 0x13: a, b = r.randrange(2), r.randrange(7)
    if n == 0x1B: a, b = (w[0x11E0], w[0x11E1]) if r.random() < .5 else (r.randrange(256), 0)
    if n == 0x10: w[0x3ECA] = r.randrange(4)
    if n in (6, 7): par(w, 0x3BF4 + k.y, r.randrange(3000)); a = r.choice((0x36, a))
    w[0x3A2D], w[0x3A2E], w[0x3A2F] = n, a, b


def leitura(k):
    if not hasattr(Caso, "pontos"): Caso.pontos = comandos_do_roteiro(k.rom)
    k.x = k.r.choice(Caso.pontos[0])


def roteiro(k):
    if not hasattr(Caso, "pontos"): Caso.pontos = comandos_do_roteiro(k.rom)
    elenco(k); r, w = k.r, k.w
    todos, blocos = Caso.pontos
    par(w, 0xF0, r.choice(blocos)); par(w, 0xF2, r.choice(blocos if r.random() < .7 else todos)); w[0xF4], w[0xF5] = r.choice((255, 0, 1, 2)), 0
    w[0x3A98] = r.choice((0, 0, 1))
    if r.random() < .5: w[0x3EE5 + k.x] &= 0xDF
    par(w, 0x3254 + k.x, r.choice(blocos)); par(w, 0x3D0C + k.x, r.choice(blocos)); w[0x3240 + k.x], w[0x3241 + k.x] = r.choice((255, 0, 1)), 0


def controlado(k):
    elenco(k); par(k.w, 0x1FF9 + k.x, k.r.randrange(384)); k.x |= 8 if k.r.random() < .5 else 0


def menu(k):
    elenco(k); r, w = k.r, k.w; k.x = k.y = x = r.randrange(4) * 2
    e = k.rom[0x2544A + x] | k.rom[0x2544B + x] << 8
    for i in range(4): w[e + 3 * i] = r.choice((3, 0x0B, 7, 0x0C, 0x17, 2, 6, 0, 0x1D, r.randrange(0x1E), 255))
    w[0x1CF6] = r.choice((1, 2, 0x0F, 0x10, r.randrange(256))); w[0x3BA4 + x], w[0x3BA5 + x] = r.randrange(256), r.choice((0, r.randrange(256)))
    w[0x3EE4 + x] = w[0x3EE4 + x] & 0xDF | r.choice((0, 0, 0, 0x20))


def forma(k):
    menu(k); r, w = k.r, k.w
    if r.random() < .3: k.x = k.y = r.randrange(10) * 2
    w[0x3EF9 + k.x] ^= 8 * r.randrange(2); w[0x3EBB] = r.randrange(16)
    for i in range(0, 48, 3): w[0x202E + i] = r.choice((3, 4, 0, 255))


def pendentes(k):
    turno(k); r, w = k.r, k.w
    for i in range(0, 20, 2):
        w[0x3AA0 + i] |= r.random() < .8; w[0x3204 + i] = r.choice((0, 1 << r.randrange(8), r.randrange(256))); w[0x32E0 + i] = r.randrange(256)
        w[0x3AA1 + i] = r.randrange(256); par(w, 0x3EE4 + i, r.choice((0, 0x80, 0x200, r.randrange(65536)))); w[0x3C1D + i] &= 7
        w[0x32CC + i] = r.choice((255, 255, r.randrange(128)))
        e = r.randrange(0x2000, 0x2A00); par(w, 0x302C + i, e)
    w[0x3EE2] = r.choice((255, 0, 2)); par(w, 0x3010, 0); par(w, 0x3012, 37); par(w, 0x3014, 74); par(w, 0x3016, 111)


def pos_acao(k):
    lacos(k); r, w = k.r, k.w
    for i in range(0, 20, 2):
        w[0x3AA0 + i] |= r.random() < .8; w[0x3EE4 + i] = r.choice((0, 0x80, 0x82, 2, 0x40, r.randrange(256))); w[0x3EF9 + i] = r.randrange(256)
        for b in (0x32B8, 0x32B9, 0x3358, 0x3359, 0x3394, 0x3395): w[b + i] = r.choice((255, 255, r.randrange(10) * 2))
        w[0x3C1D + i] &= 7
    for i in range(0, 8, 2): w[0x3ED8 + i] = r.choice((0x0E, r.randrange(16)))
    par(w, 0x2F4E, r.choice((0, r.randrange(65536) & 0x3F0F)))


def ficha_item(k): k.v = k.r.choice((255, *range(256)))


def devolucao(k):
    alvos(k); k.w[0x3A8C] = k.r.randrange(256)
    for i in range(0, 8, 2): k.w[0x32F4 + i] = k.r.choice((255, k.r.randrange(256)))


def ordens(k, nos):
    """Ordens possiveis no jogo nos nos dados da fila; os demais ficam como estao."""
    r, w = k.r, k.w
    for v in nos:
        n = v * 2; c = r.choice([i for i in range(0x31) if i not in (0x1F, 0x20)]); par(w, 0x3520 + n, r.randrange(65536) & 0x3F0F)
        b = r.randrange(256)
        if c in (0x26, 0x27, 0x29): b = r.randrange(10) * 2
        if c == 0x30: b = r.choice((*range(10), 11, 12, 13))
        if c in (0x2E, 0x2F): b = r.randrange(0x40)
        if c == 0x24: w[0x3520 + n] = r.randrange(6)
        if c == 7: b = r.randrange(0x55, 0x5D)
        if c == 0x0A: b = r.randrange(0x5D, 0x65)
        w[0x3420 + n], w[0x3421 + n] = c, b; w[0x3620 + n] = r.choice((0, 5)); w[0x3621 + n] = 0
    w[0x3A6F] = r.randrange(8); w[0x11E2] = r.randrange(0x38); w[0x3A93] = 0; w[0x3A4A] = r.choice((0, 0, 15))
    for i in range(0, 20, 2):
        if w[0x33A9 + i] > 1: w[0x33A9 + i] = r.randrange(2)
        w[0x32E1 + i] = r.choice((255, r.randrange(8)))
        w[0x3EE4 + i] = w[0x3EE4 + i] & 0xDF | r.choice((0, 0, 0x20)); w[0x32B8 + i] = r.choice((255, r.randrange(4, 10) * 2))


def no_da_fila(k):
    elenco(k); r, w = k.r, k.w; k.v = r.randrange(128); k.y = k.v * 2; k.a = k.a & 0xFF00 | k.v; ordens(k, (k.v,))
    w[0x340A] = r.choice((k.v, 255, w[0x3184 + k.v])); k.c = r.randrange(2)


def filas(k):
    """As quatro filas, os menus e os roteiros prontos para uma volta do laco."""
    if not hasattr(Caso, "pontos"): Caso.pontos = comandos_do_roteiro(k.rom)
    elenco(k); r, w = k.r, k.w; ordens(k, range(128)); blocos = Caso.pontos[1]
    for n in range(128): w[0x3184 + n] = 255 if n >= 64 else n if n % 32 == 31 or r.random() < .5 else r.randrange(n + 1, n // 32 * 32 + 32)
    for n in range(128):
        q = r.random()
        if q < .15: w[0x3420 + 2 * n] = 0x12
        elif q < .25: w[0x3420 + 2 * n] = 0x16
        elif q < .35 and n > 31: w[0x3420 + 2 * n] = 0x1F    # roteiro: so nas listas dos inimigos
    for i in range(0, 20, 2):
        for b in (0x3254, 0x3268, 0x3D0C, 0x3D20): par(w, b + i, r.choice(blocos) | 0x8000 * (b == 0x3254 and i < 8 and r.random() < .6))
        for b in (0x3240, 0x3241): w[b + i] = r.choice((255, 0, 1))
        for b in (0x32CC, 0x32CD): n = 32 * (i > 7); w[b + i] = r.choice((255, n + r.randrange(32), n + r.randrange(32)))
        par(w, 0x1FF9 + i, r.randrange(384)); w[0x3205 + i] = r.randrange(256); w[0x322C + i] = r.choice((255, 0, r.randrange(256)))
        w[0x3395 + i] = r.choice((255, 255, 0)); w[0x3AA0 + i] = w[0x3AA0 + i] & 0xAF | r.choice((0, 0, 0, 0x10, 0x40))
        if r.random() < .6: par(w, 0x3E60 + i, 0); par(w, 0x3E74 + i, 0)
        if r.random() < .6: w[0x3EE5 + i] &= 0xCF
        w[0x3219 + i] = r.choice((254, 255, r.randrange(256)))
    for i in range(0, 8, 2):
        if r.random() < .5: w[0x3EF9 + i] &= 0xFE; w[0x3EE4 + i] &= 0xF7
        w[0x3CF8 + i] = r.choice((0, 1, 5, 54)); w[0x33A8 + i] = r.choice((255, r.randrange(255)))
        for j in range(4): w[0x202E + 6 * i + 3 * j] = r.choice((0, 1, 2, 3, 5, 6, 7, 9, 0x0A, 0x0B, 0x0C, 0x10, 0x13, 0x17, 0x1D, 255))
        for j in range(0, 0x13C, 4): w[0x208E + 0x9E * i + j] = r.choice((255, r.randrange(0x36)))
    w[0x3A9A] = r.choice((3, 40, 255)); w[0x2020] = r.randrange(8); w[0x1CF6] = r.choice((0x0F, 0x10, r.randrange(256))); w[0x3A87] = r.choice((0, 1, 5, 24))
    w[0x1D28] |= 1; w[0x1D4C] |= 2; w[0x3A9B] = r.randrange(1, 256)
    for i in range(256): w[0x257E + i] = r.randrange(255) if i < 40 else 255
    par(w, 0x33FC, r.choice((0xFFFF, r.randrange(65536)))); par(w, 0x33FE, r.randrange(65536)); par(w, 0x3F2C, r.choice((0, 0xFFFF, r.randrange(65536))))
    w[0x3404], w[0x3402] = r.choice((255, k.x)), r.choice((1, 0, r.randrange(256)))
    w[0x3406], w[0x3407], w[0x340A] = (r.choice((255, r.randrange(10) * 2)) for _ in range(3))   # atores nas duas primeiras, no na ultima
    w[0x3F28] = r.choice((0x12, 0x16)); w[0x3F24] = r.choice((0x12, 0)); w[0x3F25] = r.randrange(256)
    w[0x3F20], w[0x3F21] = r.choice((0, 2, 5, 0x0B, 0x15)), r.randrange(0x36); par(w, 0x3F22, r.randrange(65536) & 0x3F0F); par(w, 0x3F26, r.randrange(65536) & 0x3F0F)
    par(w, 0x3F2A, r.randrange(65536) & 0x3F0F)
    for b in (0x3720, 0x3820, 0x3920):
        for i in range(256): w[b + i] = r.choice((255, r.randrange(10) * 2))
    for p in (0x3A64, 0x3A66, 0x3A68): w[p] = r.randrange(256); w[p + 1] = w[p] + r.choice((0, 0, 1, 5)) & 255
    v = 80; w[0x340A] = r.choice((255, v)); w[0x3420 + 2 * v] = r.choice((0x22, 0x23, 0x29, 0x2C)); w[0x3421 + 2 * v] = r.randrange(10) * 2; w[0x3184 + v] = r.choice((v, 81))
    w[0x3A46] = r.choice((0, 0, 0x10, 4, 0x14)); w[0x3A58] = r.choice((0, r.randrange(16)))
    if r.random() < .5: w[0x3A39] = 0; w[0x3A40] = 0
    w[0x201F] = r.randrange(4)


def confuso(k): filas(k); k.x = k.r.randrange(4) * 2


def menu_dado(k):
    """Ordens esperando nos quatro lugares do menu ($2BAE)."""
    filas(k); r, w = k.r, k.w; w[0x3A6A] = 8 * r.randrange(4); k.x = k.y = r.randrange(4) * 2
    for i in range(4):
        e = 0x2BAE + 8 * i; w[e] = r.choice((255, r.randrange(4))); w[e + 1] = r.choice((0x17, 0x0F, 0x13, 0x10, 0x0A, 0x19, 1, 8, r.randrange(0x1E)))
        w[e + 2] = r.randrange(8); w[e + 5] = r.randrange(0x36); par(w, e + 3, r.randrange(65536) & 0x3F0F); par(w, e + 6, r.randrange(65536) & 0x3F0F)
        if w[e + 1] in (0x19, 0x0A, 1) or r.random() < .1 and w[e + 1] not in (0x0F, 0x10, 0x13): w[e + 2] = r.choice((255, w[e + 2], r.randrange(256)))
    if r.random() < .3: w[0x2BAE + w[0x3A6A]] = 255
    k.a = w[0x2BB0 + w[0x3A6A]] << 8 | w[0x2BAF + w[0x3A6A]]


def relogio(k):
    menu_dado(k); r, w = k.r, k.w
    if r.random() < .6: w[0x2BAE + w[0x3A6A]] = 255
    if r.random() < .8: w[0x2F41] = 0
    w[0x3A6C] = w[0x0E] - r.choice((0, 1, 2, 2, 2, 3)) & 255; w[0x3A3E] = r.choice((255, 7)); w[0x2F45] = r.choice((0, 1))
    w[0x33F8] = r.choice((255, 255, r.randrange(10) * 2)); par(w, 0x2F42, r.choice((0xFFFF, 1 << r.randrange(4))))
    for i in range(0, 20, 2):
        w[0x3AA0 + i] = r.choice((1, 1, 9, 9, 0x8B, r.randrange(256))); w[0x3ADD + i] |= 0x80 * (r.random() < .7)
        w[0x3AF1 + i] = r.choice((0, 0, 0, 1, 9)); w[0x3B05 + i] = r.choice((0, 1, 2, 9))
        for b in (0x3F0C, 0x3F0D, 0x3CF9): w[b + i] = r.choice((0, 1, 9))
        w[0x3E4C + i] = r.choice((0, 8, 0x10)); w[0x3358 + i] = r.choice((255, r.randrange(10) * 2)); w[0x3EE5 + i] = r.choice((0, 0x40)); w[0x3E4D + i] = r.choice((0, 0, 0x40))
    if r.random() < .5: w[0x3A3B] = 0
    if r.random() < .5: w[0xB0] &= 0xFB
    if r.random() < .5: w[0xB1] &= 0xFD
    if r.random() < .5: w[0x3A91] = r.choice((0x0F, 0x8F, 0x0A, 0x0B))


def volta(k):
    filas(k); r, w = k.r, k.w
    for i in range(4):
        w[0x2F30 + i] = r.random() < .3; w[0x3ED9 + 2 * i] = r.randrange(16)
        for e in (0x2B86, 0x2B9A): w[e + 5 * i] = r.choice((255, r.randrange(256)))
    if r.random() < .3: w[0x3A3A] = 0
    if r.random() < .6: w[0x340A] = 255; w[0x3407] = 255
    for i in range(0, 12, 2): par(w, 0x3388 + i, r.choice((1, 2, 3, 0xFFFF, r.randrange(384))))


def acao_inteira(k):
    acao(k); pende = k.w[0x3EE2]; k.x = k.y; k.w[0x3EE2] = pende


def monta(k):
    elenco(k); r, w = k.r, k.w; par(w, 0x11E0, r.choice((r.randrange(576), 0x8000 | r.randrange(560))))
    par(w, 0x3ED4, r.choice((0xFFFF, 0x1CF, r.randrange(576)))); par(w, 0x3EB9, r.randrange(65536)); par(w, 0x3EBE, r.choice((0, 500)))
    w[0x3A47] = r.randrange(256); w[0x3A97] = r.choice((0, 0, 255)); w[0x0206] = r.randrange(256)
    if r.random() < .5: i = r.randrange(8); par(w, 0x11E0, k.rom[0xF3780 + 4 * i] | k.rom[0xF3781 + 4 * i] << 8)
    k.a = r.randrange(384); k.y = r.randrange(4, 10) * 2
    if r.random() < .3: k.a = r.choice([m for m in range(384) if k.rom[0xF0010 + 32 * m] > 60])
    for i in range(0, 20, 2): par(w, 0x1FF9 + i, r.choice((0xFFFF, k.a, r.randrange(384))))


def troca(k):
    # sem nenhum tipo de formacao permitido, C2:5247 sortearia pela pilha
    monta(k); w = k.w; w[0xB5] = 0x20; k.x = k.y
    par(w, 0xB8, k.r.choice([f for f in range(576) if k.rom[FORMACAO + 4 * f] & 0xF0 != 0xF0]) | 0x8000 * k.r.randrange(2))


rotina(0xC21F25, "ai_targets", "wrvyc", U, CY, prep=alvo_roteiro, cobre={
    **{0xC20000 | e: [e | 0xC20000] for e in (0x1F88, 0x1F8A, 0x1F93, 0x1F9F, 0x1FA1, 0x1FA5, 0x1FA8, 0x1FAC, 0x1FAF, 0x1FB3, 0x1FB8, 0x1FBD, 0x1FC2,
                                             0x1FC7, 0x1FCA, 0x1FCC, 0x1FD1, 0x1FD6, 0x1FDB, 0x1FE5, 0x1FFB, 0x2011, 0x2023)}})
CONDICOES = (
    0x1D2C, 0x1C40, 0x1C3F, 0x1C3B, 0x1C5E, 0x1C70, 0x1BB7, 0x1BC8, 0x1BD7, 0x1C26, 0x1D2C,
    0x1C86, 0x1C9C, 0x1C90, 0x1CC6, 0x1CBA, 0x1CCC, 0x1CDC, 0x1CE4, 0x1CFA, 0x1CA2, 0x1CB4,
    0x1C7F, 0x1D34, 0x1D0D, 0x1CD2, 0x1C2C, 0x1D16, 0x1D22)
for i, end in enumerate(CONDICOES):
    if CONDICOES.index(end) == i: rotina(0xC20000 | end, "ai_condition", "wrky", U, CY, prep=condicao, k=i, bloco=0xC21BB7,
                                         cobre={e: [e] for e in (0xC21C55, 0xC21C8B, 0xC21CEF, 0xC21D26) if i in (1, 0x0B, 0x11, 9)})
rotina(0xC21A43, "ai_skip", "roH", B, lambda q: (q.a & 255, q.x), "80", prep=leitura, cobre={0xC21A42: [(0xC21A42, "80")]})
rotina(0xC21A2F, "ai_run", "wrx", larg="08", prep=roteiro, cobre={
    0xC21A74: [0xC20000 | e for e in (
    0x1B22, 0x1B47, 0x1B6E, 0x1B66, 0x1B1C, 0x1B57, 0x1B05, 0x1B8E, 0x1B72, 0x1B76, 0x1BA0,
    0x1B6A, 0x1A91, 0x1A74, 0x1A7B, 0x1A7B)],
    **{e: [e] for e in (0xC21A80, 0xC21AAF, 0xC21B25, 0xC21B28, 0xC21B78, 0xC21A9B)}, 0xC21AB4: [0xC21AB4]})
rotina(0xC202DC, "ai_turn", "wrx", prep=roteiro)
rotina(0xC20634, "control_attack", "wrx", prep=controlado)
rotina(0xC2298D, "plain_command", "wrv", prep=lambda k: setattr(k, "v", k.r.choice((0, 3, 5, 0x0B, 0x15, 0x20, 0x29))), cobre={})
rotina(0xC217C7, "both_weapons", "wrx", prep=lambda k: k.w.__setitem__(0x3A7C, 0), cobre={0xC2298A: [0xC2298A]})
rotina(0xC21512, "jump_weapon", "wv", prep=lambda k: setattr(k, "v", k.r.choice((0x1C, 0x1D, 0x24, 0x25, k.v))), cobre={0xC2151E: [0xC2151E]})
rotina(0xC2161B, "fight", "wrx", prep=lambda k: acao(k, k.r.choice((0, 6))))
rotina(0xC2163B, "umaro_fight", "wry", prep=umaro, cobre={0xC2167E: [0xC21692, 0xC2170D, 0xC2167E], 0xC21714: [0xC21714], 0xC2175F: [0xC2175F]})
COMANDOS = (
    0x15C8, 0x1897, 0x1741, 0x1936, 0x1927, 0x1591, 0x1610, 0x1847, 0x188D, 0x1885, 0x159D,
    0x195B, 0x175F, 0x151F, 0x1976, 0x1726, 0x1560, 0x199D, 0x151E, 0x177D, 0x194C, 0x196A,
    0x17F6, 0x1741, 0x1907, 0x1763, 0x171E, 0x171A, 0x17E5, 0x175F, 0x19B2, 0x151E, 0x5072,
    0x50D1, 0x500B, 0x4F57, 0x4F97, 0x50CD, 0x4F5F, 0x50DD, 0x151E, 0x5161, 0x20DE, 0x642D,
    0x51A8, 0x51B2, 0x1DFA, 0x1E1A, 0x1E5E)
for i, end in enumerate(COMANDOS):
    if COMANDOS.index(end) == i and end not in (0x151E, 0x5072):
        rotina(0xC20000 | end, "command", "wrky", prep=acao, k=i, bloco=0xC2151F, cobre={
            **({0xC24FC2: [0xC20000 | e for e in (0x4FE0, 0x4FCB, 0x4FEC, 0x4FCE, 0x4FC2, 0x4FFF)]} if i == 0x24 else {}),
            **{e: [e] for e in {0: (0xC21610,), 0x0F: (0xC21765,), 0x1A: (0xC21720,), 3: (0xC21937,), 4: (0xC2192E,), 1: (0xC2189E,), 0x24: (), 0x21: (0xC250D3,),
                             0x13: (0xC21554,), 0x10: (0xC21554,), 0x0A: (0xC219C1,)}.get(i, ())}})
rotina(0xC25D26, "panel_copy", "w")
rotina(0xC2069B, "after_action", "wr", prep=pos_acao)
rotina(0xC2527D, "menu_commands", "wrx", prep=menu, cobre={0xC25301: [0xC20000 | e for e in (0x5326, 0x5322, 0x531D, 0x5314, 0x5301)]})
rotina(0xC20AA8, "morph_change", "wrx", prep=forma)
rotina(0xC2083F, "pending_updates", "wr", prep=pendentes, cobre={0xC208C5: [0xC208C5]})
rotina(0xC2147A, "actors_enter", "w", prep=elenco)
rotina(0xC2144F, "actors_leave", "wr", prep=elenco)
rotina(0xC21429, "keep_dead", "w", prep=elenco)
rotina(0xC254DC, "item_entry", "wrv", prep=ficha_item)
rotina(0xC262C7, "items_return", "wr", prep=devolucao)
rotina(0xC24CC3, "party_counter", "wrx", prep=elenco, bloco=0xC24C5B)
rotina(0xC24C5B, "counters", "wr", prep=elenco, bloco=0xC24C5B)
rotina(0xC20276, "action_load", "wrxnc", B, A8, prep=no_da_fila)
rotina(0xC213D3, "action_run", "wrx", prep=acao_inteira)
rotina(0xC22166, "immediate_run", "wrxv", prep=no_da_fila, bloco=0xC22163)
rotina(0xC230E8, "formation_load", "wr", prep=monta)
rotina(0xC22D71, "monster_script", "wray", larg="00", prep=monta)
rotina(0xC22C30, "monster_load", "wray", larg="80", prep=monta)
rotina(0xC22EE1, "monsters_load", "wr", prep=monta)
rotina(0xC25072, "formation_change", "wrx", prep=troca, bloco=0xC2151F)


rotina(0xC20420, "confused_choice", "wrx", W, A16, prep=confuso, cobre={
    0xC204F6: [0xC204F6], 0xC2051A: [0xC2051A], 0xC2054F: [0xC2054F], 0xC20557: [0xC20557], 0xC20560: [0xC20560]})
rotina(0xC2031C, "action_choose", "wrx", prep=filas, cobre={e: [e] for e in (0xC203C6, 0xC203CE, 0xC203D7, 0xC203DE)})
rotina(0xC22188, "turn_prepare", "wrx", prep=filas)
rotina(0xC200F9, "turn_run", "wrx", prep=filas, cobre={e: [e] for e in (0xC200E4, 0xC201D9, 0xC201D8, 0xC20267)})
rotina(0xC24B7B, "counter_run", "wrx", prep=filas, cobre={e: [e] for e in (0xC24BF4, 0xC24C54)})
rotina(0xC22095, "equip_changed", "wr", prep=volta)
rotina(0xC25C73, "enemy_list", "w", prep=volta)
rotina(0xC20019, "loop_before_end", "wr", U, lambda q: int(q.pc == 0x19), prep=volta, bloco=0xC20019, cobre={0xC200CC: [0xC200CC], 0xC22163: [0xC22163]})
rotina(0xC20084, "loop_after_end", "wr", prep=volta, bloco=0xC20019)

rotina(0xC24D89, "command_fix", "wrxlh", W, A16, prep=menu_dado)
rotina(0xC24D1F, "menu_orders", "wr", prep=menu_dado, cobre={e: [e] for e in (0xC24D6D, 0xC24D77)})
rotina(0xC21193, "wait_tick", "wx", cobre={0xC211BA: [0xC211BA]})
rotina(0xC25A83, "counters_tick", "wr", prep=relogio, cobre={e: [e] for e in (
    0xC25AE8, 0xC25AE9, 0xC25B06, 0xC25B3B, 0xC25B45, 0xC25B4E, 0xC25B4F, 0xC25BB2, 0xC25BC7, 0xC25BD0, 0xC25BF1, 0xC25BFC, 0xC25C1A, 0xC25C1B)})
rotina(0xC25C54, "gauges_copy", "w")
rotina(0xC2111B, "clock", "wr", prep=relogio)


# ---- comeco e fim da batalha (magitek_c2h.c) ----
def fichas(k):
    """Dezesseis fichas plausiveis em $1600 e um grupo com personagens diferentes."""
    elenco(k); r, w = k.r, k.w; ids = list(range(14)) + [0x10, 0x11]; r.shuffle(ids)
    for i, c in enumerate(ids):
        b = 0x1600 + 37 * i; w[b] = c; w[b + 8] = r.choice((1, 5, 98, 99, r.randrange(1, 100)))
        for d, teto in ((9, 9999), (11, 9999), (13, 999), (15, 999)): par(w, b + d, min(r.choice((teto, r.randrange(teto + 1))), 0x3FFF) | r.randrange(4) << 14 * (d in (11, 15)))
        w[b + 0x11], w[b + 0x12], w[b + 0x13] = r.randrange(256), r.randrange(256), r.choice((0, 0, 1, r.randrange(0xE4)))
        for d in range(4): w[b + 0x16 + d] = r.choice((0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13, 0x17, 0x0C, 255, r.randrange(0x1E)))
        for d in range(4): w[b + 0x1A + d] = r.choice((0x7F, 0x80, r.randrange(1, 0x81)))
        w[b + 0x1E] = r.choice((255, r.randrange(27)))
        for d in range(6): w[b + 0x1F + d] = r.choice((255, 0x66, 0x67, 0x9C, r.randrange(255)))
    lugares = r.sample(range(16), 4)
    for i, l in enumerate(lugares):
        x = 2 * i; w[0x3ED8 + x] = w[0x1600 + 37 * l] if r.random() < .9 else 255; w[0x3ED9 + x] = l; par(w, 0x3010 + x, 37 * l); par(w, 0x302C + x, 0x208E + 0x13C * i)
    for e in range(0x1A6E, 0x1A6E + 54 * 12): w[e] = r.choice((0, 255, 255, 0x80, 99, r.randrange(100)))
    for i in range(256): w[0x1869 + i] = r.choice((255, 0xA3 + r.randrange(8), r.randrange(256))); w[0x1969 + i] = r.randrange(100)
    w[0x3EC0] = r.choice((255, r.randrange(256))); par(w, 0xF4, 0x1A6E + 54 * r.randrange(12)); w[0x1D54] = r.randrange(256)
    w[0xFB], w[0xF1] = r.choice((0, 1, 10, r.randrange(256))), r.choice((0, 8)); w[0x3EE2] = r.choice((255, 0, 2, 4, 6))
    k.a = k.o = 37 * r.choice(lugares); k.x = k.a


def grupo(k):
    fichas(k); r, w = k.r, k.w; k.x = r.randrange(4) * 2; w[0x3EBB] = r.randrange(256); w[0x3EBC] = r.randrange(256); w[0x11E4] = r.randrange(256)
    if r.random() < .3: w[0x1D4C] = 0
    if r.random() < .5: w[0x3ED8 + k.x] = 0x0C if r.random() < .5 else r.randrange(12)
    b = 0x1600 + w[0x3010 + k.x] + 256 * w[0x3011 + k.x]
    if r.random() < .4: w[0x3ED8 + k.x] = 0x0B; w[b + 0x16 + r.randrange(4)] = 0x10
    if r.random() < .3: w[0xF6] = 0; w[0xF7] = 255
    for i in range(0, 0x13C, 4): w[0x208E + 0x9E * k.x + i] = r.choice((255, r.randrange(0x36) if i < 0xDC else r.randrange(24)))


def comeco(k):
    """Memoria do campo na hora em que a batalha comeca: grupo, formacao, inventario."""
    fichas(k); r, w = k.r, k.w; par(w, 0x11E0, r.choice((r.randrange(512), r.randrange(512), 0x1D7, 0x200, 0x201, 0x202, 0x23E))); par(w, 0x3ED4, w[0x11E0] | w[0x11E1] << 8)
    w[0x1A6D] = r.randrange(1, 4); w[0x3EE0] = r.choice((0, 255, 255, 255)); w[0x3EE1] = r.choice((255, r.randrange(256))); w[0x3F4B] = r.choice((255, 0))
    lugares = r.sample(range(4), 4)
    for i in range(16): w[0x1850 + i] = r.randrange(256) & 0xF8 | (0 if w[0x1A6D] and r.random() < .8 or not lugares else 0)
    for l in r.sample(range(16), r.randrange(1, 5)): w[0x1850 + l] = r.randrange(256) & 0xE0 | lugares.pop() << 3 | w[0x1A6D]
    for i in range(12): w[0x0205 + i] = r.choice((255, r.randrange(16)))
    for i in range(0, 8, 2): w[0x3ED8 + i] = 255 if r.random() < .8 else r.randrange(14); w[0x3ED9 + i] = r.choice((255, r.randrange(16)))
    w[0x1EDF] = r.choice((0, 8, r.randrange(256))); w[0x2F49] = r.choice((0, 0x80, r.randrange(256))); w[0x2F4A] = r.randrange(24)
    for i in range(4): par(w, 0x3018 + 2 * i, 1 << i)
    if r.random() < .3: w[0x3A97] = 0
    par(w, 0x3EB9, r.randrange(65536)); par(w, 0x3EBE, 500)


def comeco_todo(k):
    comeco(k); r, w = k.r, k.w; w[0x3EE2] = 255
    convidados = sorted({k.rom[0x10FD04 + 5 * i + 24 * j] & 0x3F for i in range(4) for j in range(24)} - {*range(14), 0x3F})
    for i in range(16):                               # convidados que a formacao pode trazer
        if w[0x1600 + 37 * i] > 13: w[0x1600 + 37 * i] = r.choice(convidados)
    w[0x3EE2] = r.choice((255, 255, 0, 2, 4, 6))
    if w[0x11E0] == 0x3E and w[0x11E1] == 2: w[0x3EE0] = 255; w[0x0208] = w[0x1600 + 37 * r.randrange(16)]    # coliseu: aqui e o personagem, nao o lugar
    for i in range(0, 8, 2): w[0x3ED8 + i] = w[0x3ED9 + i] = 255


VOLTA_DO_FIM = b"\xfe\xff\xc2"                      # em $01F3: para onde volta o RTL que encerra a batalha


def acaba(k):
    """Fim de luta: vencida, perdida, fugida ou encerrada por roteiro."""
    fichas(k); r, w = k.r, k.w; w[0x1F3:0x1F6] = VOLTA_DO_FIM
    for i in range(4): w[0x2F30 + i] = r.random() < .3
    for i in range(0, 12, 2): par(w, 0x3EEC + i, r.choice((0, 0x80, 2, 0x40, r.randrange(65536)))); par(w, 0x2001 + i, r.randrange(384)); par(w, 0x3D8C + i, r.randrange(65536)); par(w, 0x3DA0 + i, r.randrange(65536))
    for i in range(6): w[0x2002 + 2 * i] = r.choice((0, 0, 1, 255))
    if r.random() < .3: [par(w, b + i, 0) for b in (0x3D8C, 0x3DA0) for i in range(0, 12, 2)]
    par(w, 0x3ED4, r.choice((r.randrange(512), r.randrange(576)))); par(w, 0x11E0, r.choice((0x1D7, 0x200, 0x201, r.randrange(512)))); w[0x11E4] = r.randrange(256)
    w[0x3EE0] = r.choice((0, 255)); w[0x3A6E] = r.choice((0, 0, 2, 4, 6, 8, 10, 12)); w[0x1DD1] = r.choice((0, 0, 0, 0x20, r.randrange(256))); w[0x3A95] = r.choice((0, 0, 0, 1))
    w[0x3A74] = r.choice((0, 15, r.randrange(16))); w[0x3A77] = r.choice((0, 0, 0, 1)); w[0x3A76] = bin(w[0x3A74]).count("1"); w[0x3A97] = r.choice((0, 0, 0, 255, r.randrange(256)))
    w[0x3A8A], w[0x3A8D] = r.choice((0, 15, 1)), r.choice((15, 1)); w[0x3A39] = r.choice((0, 0, 1)); w[0x3A88] = r.choice((0, r.randrange(16)))
    for i in range(4): par(w, 0x3018 + 2 * i, 1 << i); w[0x3C59 + 2 * i] = r.randrange(256); par(w, 0x3C30 + 2 * i, r.choice((0, r.randrange(1000)))); w[0x3ED9 + 2 * i] &= 15
    w[0x3003], w[0x300A], w[0x300B] = (r.choice((255, r.randrange(4) * 2)) for _ in range(3)); w[0x201F] = r.choice((0, 0, r.randrange(4))); w[0x3EBD] = r.randrange(256) & r.choice((255, 0xF7)); w[0x1EDE] = r.randrange(256)
    w[0x33FA] = r.choice((255, r.randrange(4, 10) * 2)); w[0x2F4B] = r.randrange(256); w[0x11E2] = r.randrange(0x38); w[0x0205] = r.choice((255, w[0x1869], w[0x2686], r.randrange(256))); w[0x0207] = r.randrange(256)
    for b in range(0x3A84, 0x3A87): w[b] = r.randrange(256) & r.randrange(256) & r.randrange(256)
    w[0x1D4C] = r.choice((0, 255, r.randrange(256))); w[0x1CF7], w[0x1D28] = r.randrange(256), r.randrange(256); w[0x1862] = r.choice((0, 0, 0x98)); w[0x3EBC] = r.randrange(256)
    if r.random() < .04: w[0x1860:0x1863] = b"\x7f\x96\x98"; w[0x2F3E:0x2F41] = b"\x01\0\0"
    for i in range(256): w[0x2686 + 5 * i] = r.choice((255, w[0x0205], r.randrange(256))); w[0x2689 + 5 * i] = r.choice((1, 2, r.randrange(100)))
    if r.random() < .1:                               # Shadow vai embora: 1/16 das vitorias com ele de pe
        x = w[0x3003] = r.randrange(4) * 2; w[0x3A6E] = w[0x1DD1] = w[0x3A95] = w[0x3A77] = w[0x201F] = 0; w[0x300B] = w[0x3EE0] = 255
        w[0x3A74], w[0x3A76], w[0x3EE4 + x], w[0x3EBD] = 15, 4, 0, 0; w[0x1EDE] |= 8
        w[0xBE] = r.choice([i for i in range(255) if k.rom[0xFD01 + i] < 16])
    w[0x3A8C] = r.randrange(256); w[0x340A] = 255; w[0x33FC:0x3404] = b"\xff" * 8


def nivel(k):
    fichas(k); r, w = k.r, k.w; b = 0x1600 + k.a; w[0xF2] = r.choice((0, 0x2E)); par(w, 0x2F35, r.randrange(65536)); w[0x2F37] = r.choice((0, 0xE4, r.randrange(256)))
    w[b + 8] = r.choice((98, 99, r.randrange(1, 99))); n = w[b + 8]
    if r.random() < .6 and n < 99:                    # experiencia em volta do que o proximo nivel pede
        e = 8 * sum(k.rom[0x2D821E + 2 * i] | k.rom[0x2D821F + 2 * i] << 8 for i in range(1, n + 1)) + r.choice((-1, 0, 1, r.randrange(2000)))
        w[b + 0x11:b + 0x14] = max(e, 0).to_bytes(3, "little")
    if r.random() < .1: w[b + 0x11:b + 0x14] = b"\xc0\xe1\xe4"; w[0x2F35:0x2F38] = b"\0\0\0"
    if r.random() < .3: w[0x1CF7] = w[0x1D28] = 0
    if r.random() < .5: w[0xF0] = 0


def natural(k):
    nivel(k); r = k.r; k.v = r.choice((0, 6, 2, 5, r.randrange(16))); n = r.choice((*(k.rom[0x26F490 + i] for i in range(16)), *(k.rom[0x2CE3C1 + 2 * i] for i in range(32)), r.randrange(100)))
    k.a = n << 8 | k.v


def ensina(k):
    nivel(k); r = k.r; k.v = r.choice((0, 1, 20, r.randrange(256))); k.y = r.randrange(54); k.c = 0


def esper(k): fichas(k); k.v = k.r.randrange(27); k.a = k.v


def mochila(k): fichas(k)


rotina(0xC24730, "menu_effect", "wrxv", prep=lambda k: setattr(k, "x", k.r.choice((0, 2))), cobre={0xC24778: [(0xC24778, "88")]})
rotina(0xC20009, "menu_effect", "wrxv", prep=lambda k: setattr(k, "x", k.r.choice((0, 2))))
rotina(0xC25551, "magic_lists", "wr", prep=fichas)
rotina(0xC2568D, "magic_own", "wrx", prep=grupo, cobre={e: [(e, "80")] for e in (0xC256E9, 0xC256F6, 0xC25704)})
rotina(0xC2532C, "menu_build", "wrx", prep=grupo, cobre={
    0xC2540B: [0xC2540B, 0xC25429, 0xC25439, 0xC2543E, 0xC25445], 0xC25432: [0xC25432], 0xC25434: [0xC25434], 0xC25438: [0xC25438]})
rotina(0xC2546E, "inventory_load", "wr", prep=mochila, cobre={0xC254CD: [(0xC254CD, "00")]})
rotina(0xC2580C, "skills_load", "w", prep=mochila)
rotina(0xC22544, "party_load", "wr", prep=grupo)
rotina(0xC22F2F, "party_setup", "wr", prep=comeco)
rotina(0xC223ED, "battle_setup", "wr", prep=comeco_todo)
rotina(0xC20000, "battle_start", "wr", prep=comeco_todo)
rotina(0xC2000C, "battle_start", "wr", prep=comeco_todo, cobre={0xC20016: [0xC20016]})
rotina(0xC20003, "clock", "wr", prep=relogio)
rotina(0xC20006, "equip_update", "wrv", prep=lambda k: (fichas(k), setattr(k, "v", k.r.randrange(16))))
rotina(0xC25FD4, "dialog", "wv")
rotina(0xC24903, "battle_close", "wr", prep=acaba)
rotina(0xC25FCA, "battle_lost", "wrv", prep=acaba)
rotina(0xC24936, "results_save", "w", prep=acaba)
rotina(0xC24A07, "rages_learn", "w", prep=acaba)
rotina(0xC24A22, "next_stage", "wr", prep=acaba, cobre={0xC24A9E: [0xC24A9E]})
rotina(0xC25FEF, "equip_teach", "wro", larg="80", prep=fichas)
rotina(0xC2602A, "esper_teach", "wrv", larg="80", prep=esper, cobre={0xC26293: [(0xC26293, "80")], 0xC2604B: [(0xC2604B, "80")], 0xC2606C: [(0xC2606C, "80")]})
rotina(0xC26235, "exp_add", "wro", larg="80", prep=nivel)
rotina(0xC261B6, "natural_learn", "wrvh", larg="80", prep=natural, cobre={0xC26222: [(0xC26222, "80")]})
rotina(0xC260C2, "level_raise", "wro", larg="80", prep=nivel, cobre={
0xC2617A: [(0xC2617A, "80")], 0xC2618E: [(0xC2618E, "80")],
    0xC26170: [(e, "80") for e in (0xC26170, 0xC26174, 0xC26178, 0xC26197, 0xC26198, 0xC26199, 0xC2619A, 0xC2619B)]})
rotina(0xC261B0, "esper_bonus", "wka", larg="80", prep=lambda k: (fichas(k), setattr(k, "x", 12), setattr(k, "y", k.a)), k=6, bloco=0xC26170)
rotina(0xC2606D, "levels_check", "wro", larg="80", prep=nivel)
rotina(0xC26133, "magic_learned", "w", larg="80", prep=fichas)
rotina(0xC25D57, "rewards", "wr", prep=acaba, cobre={0xC26279: [0xC26279], 0xC26283: [(0xC26283, "80")]})
rotina(0xC20081, "battle_end", "wr", U, lambda q: {0x16: 3}.get(q.pc, 0), prep=lambda k: (acaba(k), k.w.__setitem__(0x3EE0, 255), k.w.__setitem__(0x3A6E, 12)), bloco=0xC20019)
rotina(0xC247ED, "battle_end", "wr", U, lambda q: {0x19: 1, 0xCA: 2, 0x16: 3}.get(q.pc, 0), prep=acaba, cobre={
    e: [e] for e in (0xC200C5, 0xC247EC, 0xC2488F, 0xC24897, 0xC248A1, 0xC248A6, 0xC248C4, 0xC248CE, 0xC248E0, 0xC248EB, 0xC248F0, 0xC24A76)})

rotinas_menu.registra(sys.modules[__name__])
rotinas_telas.registra(sys.modules[__name__])
rotinas_final.registra(sys.modules[__name__])
rotinas_campo.registra(sys.modules[__name__])
rotinas_janelas.registra(sys.modules[__name__])
rotinas_movimento.registra(sys.modules[__name__])
rotinas_desenho.registra(sys.modules[__name__])
rotinas_efeitos.registra(sys.modules[__name__])
rotinas_mapa.registra(sys.modules[__name__])
rotinas_luta.registra(sys.modules[__name__])
rotinas_mundo.registra(sys.modules[__name__])
rotinas_som.registra(sys.modules[__name__])

TIPO = dict(w=C.c_void_p, r=P, x=B, y=B, v=B, n=B, h=B, l=B, a=W, o=W, u=W, c=U, k=B, K=W)
GFX = C.CFUNCTYPE(None, C.c_void_p, C.c_void_p, B)


class Conferidor:
    def __init__(self, rom, semente=20261224):
        self.rom, self.orac = rom, compila_oraculo()
        self.c = C.CDLL(str(RAIZ / "native/build/libmagitek.so"))
        self.rom_c = None                            # outra ROM so para a versao em C
        self.fora = []                               # pedacos da WRAM que nao contam (rascunho de um mod)
        self.gfx = []                                # pedidos ao modulo grafico na versao em C
        self.gancho = GFX(lambda _u, _w, comando: self.gfx.append(comando))
        self.c.mg_c2_gfx_set_hook(self.gancho, None)
        self.hw_o, self.hw_c = Registro(), Registro()
        self.c.mg_hw_set_hook(C.cast(self.orac.hw_anota, C.c_void_p), C.byref(self.hw_c))
        self.c.mg_hw_wram_tell.restype = C.c_uint32
        self.r = random.Random(semente)
        self.uso = {int(l["endereco"], 16): int(l["tamanho_bytes"]) for l in
                    [*csv.DictReader(open(RAIZ / "docs/descompilacao/rotinas.tsv"), delimiter="\t"), *csv.DictReader(open(RAIZ / "docs/descompilacao/modulo.tsv"), delimiter="\t")]}
        w = (B * WRAM)(); self.c.mg_c1_extra_load(w, rom)            # o programa compactado, como um banco F0 depois da ROM
        self.codigo = rom + bytes(0x5000) + bytes(w[0x5000:0x7C63]) + bytes(0x10000 - 0x7C63)
        self.blocos, self.donos = {}, {}
        self.fundo = self.r.randbytes(WRAM * 4)
        self.borda = bytes(self.r.choice(BORDA) for _ in range(0x10000))

    def wram(self):
        r, o = self.r, self.r.randrange(WRAM * 3)
        w = bytearray(self.fundo[o:o + WRAM])
        if r.random() < .4:                          # bytes de borda nas areas de batalha
            for ini, fim in ((0xE0, 0x100), (0x11A0, 0x11C0), (0x3A00, 0x3F30)):
                p = r.randrange(0x8000); w[ini:fim] = self.borda[p:p + fim - ini]
        return w

    @staticmethod
    def nome(t): return PREFIXO[0xC1 if desenho_c2(t["end"]) else t["end"] >> 16] + t["func"]

    def segue(self, roteiro, q, portas=None):
        """Controle quadro a quadro, igual para os dois lados; os quatro ultimos quadros se repetem ate a tela fechar."""
        self.roteiro, self.quadro, n = (W * max(1, len(roteiro)))(*roteiro), 0, len(roteiro)
        q.roteiro, q.nrot = C.addressof(self.roteiro), n
        def passa(_user):
            f, self.quadro = self.quadro, self.quadro + 1
            v = self.roteiro[f if f < n else n - 4 + f % 4]; self.c.mg_hw_set_pads(v, 0)
            if portas: self.c.mg_hw_set_sound_ports(bytes((portas[0], v & 255, portas[2], v >> 8)))
        self.espera = C.CFUNCTYPE(None, C.c_void_p)(passa) if n else C.CFUNCTYPE(None, C.c_void_p)(0)
        self.c.mg_hw_set_wait(self.espera, None)

    def confere(self, t, n):
        """Devolve dict com casos iguais e a primeira diferenca, se houver."""
        f = getattr(self.c, self.nome(t)); f.restype = t["ret"]
        cover = (C.c_uint8 * len(self.codigo))()
        n = min(n, t["vezes"] or n); tela = not t["db"] or "tela" in t or t["end"] >> 16 == 0xC1 or desenho_c2(t["end"])
        nome = self.nome(t) + ("" if t["k"] is None else f"[{t['k']:02X}]")
        res = dict(end=t["end"], func=nome, casos=0, iguais=0, erro=None)
        for i in range(n):
            k = Caso(self.r, self.wram(), self.rom)
            k.t, k.lib, k.gancho = t, self.c, (C.cast(self.orac.hw_anota, C.c_void_p), C.byref(self.hw_c))
            k.sram, k.wm = bytearray(self.wram()[:0x2000]) if tela else b"", 0x9000 + self.r.randrange(0x2000)
            k.pad = [self.r.choice((0, 0x80, 0x8000, 1 << self.r.randrange(4, 16), self.r.randrange(65536))) for _ in range(2)]
            if t["prep"]: t["prep"](k)
            self.ruim = k                             # o caso em curso, para quem quiser guardar o que falhou
            a = k.v | (k.a & 0xFF00) if "v" in t["args"] else k.a
            q = Regs(a, k.x, k.y, k.c, int(t["larg"][0] == "8"), int(t["larg"][1] == "8"), t["db"])
            wo = (C.c_uint8 * WRAM).from_buffer(bytearray(k.w)); wc = (C.c_uint8 * WRAM).from_buffer(bytearray(k.w))
            if tela:
                so = (C.c_uint8 * 0x2000).from_buffer(bytearray(k.sram)); sc = (C.c_uint8 * 0x2000).from_buffer(bytearray(k.sram))
                q.tela, q.wm, q.sram, q.reg = 1, k.wm, C.addressof(so), C.addressof(self.hw_o)
                q.pad[:] = k.pad; q.porta[:] = k.porta; self.c.mg_hw_set_sound_ports(bytes(k.porta)); self.c.mg_hw_set_pads(*k.pad); self.c.mg_hw_set_sram(sc); self.c.mg_hw_wram_seek(k.wm); self.c.mg_hw_out(0x4200, 0); self.hw_c.n = self.hw_c.h = 0
                self.segue(k.roteiro, q, k.porta if t["end"] >> 16 == 0xE5 else None)
                self.c.mg_hw_set_sound_reader(*((C.cast(self.orac.hw_eco, C.c_void_p), C.byref(self.hw_c)) if t["end"] >> 16 == 0xC5 else (None, None)))
                self.hw_o.mudo = self.hw_c.mudo = k.porta[0] & 1
            st = self.orac.rotina_run(self.rom, wo, t["end"], C.byref(q), cover, t.get("passos", 2000000))
            if st:
                res["erro"] = f"original nao terminou (caso {i}, codigo {st}, acesso {q.bad:x}, em {q.pc:04X})"; break
            args, tipos, extra = [], [], []
            for l in t["args"]:
                if l in "RIHXY":
                    e = {"R": B, "I": B, "H": U, "X": B, "Y": B}[l](k.x if l == "X" else k.y if l == "Y" else 0)
                    extra.append(e); args.append(C.byref(e)); tipos.append(C.c_void_p)
                else:
                    args.append({"w": wc, "r": self.rom_c or self.rom, "x": k.x, "y": k.y, "v": k.v, "n": k.v, "h": k.a >> 8, "l": k.a & 255, "a": k.a, "o": k.x, "u": k.y, "K": t["k"], "c": k.c, "k": t["k"]}[l])
                    tipos.append(TIPO[l])
            f.argtypes = tipos
            self.gfx.clear()
            v = f(*args)
            res["casos"] += 1
            obt = tuple(([v] if t["ret"] else []) + [e.value for e in extra])
            esp = t["saida"](q) if t["saida"] else ()
            esp = esp if isinstance(esp, tuple) else (esp,)
            mo, mc = bytes(wo), bytes(wc)
            for ini, fim in self.fora: mo, mc = (m[:ini] + bytes(fim - ini) + m[fim:] for m in (mo, mc))
            pedidos = list(q.gfx[:q.ngfx])
            pilha = 0x1500 if t["end"] >> 16 == 0xC1 or t["end"] in (0xC00019, 0xC0FF00) or desenho_c2(t["end"]) else 0x100
            if pedidos != self.gfx or obt != esp or mo[:pilha] != mc[:pilha] or mo[pilha + 0x100:] != mc[pilha + 0x100:]:
                dif = [f"{e:04X}:{mo[e]:02X}/{mc[e]:02X}" for e in range(WRAM) if mo[e] != mc[e] and not pilha <= e < pilha + 0x100][:8]
                res["erro"] = f"caso {i} x={k.x} y={k.y} a={a:04X}: retorno original {esp} C {obt}; graficos {pedidos}/{self.gfx}; WRAM original/C {dif}"; break
            if tela and ((self.hw_o.n, self.hw_o.h) != (self.hw_c.n, self.hw_c.h) or C.string_at(self.hw_o.v, min(self.hw_o.n, 0x400000) * 4) != C.string_at(self.hw_c.v, min(self.hw_o.n, 0x400000) * 4)):
                a, b = self.hw_o.lista(), self.hw_c.lista(); p = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                res["erro"] = f"caso {i}: escritas no console {len(a)}/{len(b)}, primeira diferenca na {p}: original {[f'{v:06X}' for v in a[p:p + 4]]} C {[f'{v:06X}' for v in b[p:p + 4]]}"; break
            if tela and (bytes(so) != bytes(sc) or q.wm != self.c.mg_hw_wram_tell()):
                res["erro"] = f"caso {i}: save igual {bytes(so) == bytes(sc)}; porta da WRAM original {q.wm:05X} C {self.c.mg_hw_wram_tell():05X}"; break
            res["iguais"] += 1
        res["cover"] = {ini: bytes(cover[ini - 0xC00000:fim - 0xC00000]) for ini, fim in FAIXAS}
        ini = t["end"] - 0xC00000
        prox = min((e for e in self.uso if e > t["end"]), default=t["end"] + 1) - 0xC00000
        mapa = self.trecho(ini, t["bloco"], t["larg"], cover) if t["bloco"] else instrucoes(self.codigo, ini, prox, t["larg"], cover)
        res["instr"], res["vistas"] = len(mapa), sum(v for _n, v in mapa.values()); res["faltam"] = [o for o, (_n, v) in sorted(mapa.items()) if not v]
        for bloco, entradas in t["cobre"].items():
            for e in entradas: self.trecho((e if isinstance(e, int) else e[0]) & 0x3FFFFF, bloco, "88" if isinstance(e, int) else e[1], cover, t["func"])
        return res


    def trecho(self, ini, bloco, larg, cover, func=None):
        """Entrada de um bloco: segue ate a proxima rotina da lista e soma as instrucoes ao bloco."""
        mapa = instrucoes(self.codigo, ini, fim_da_faixa(ini), larg, cover, {e - 0xC00000 for e in self.uso if e != bloco})
        soma = self.blocos.setdefault(bloco, {})
        if func: self.donos[bloco] = func
        for o, (tam, viu) in mapa.items(): soma[o] = (tam, viu or soma.get(o, (0, False))[1])
        return mapa


with open(RAIZ / "docs/descompilacao/inalcancaveis.tsv") as _f:
    MORTOS = {o for l in csv.DictReader(_f, delimiter="\t") for o in range(int(l["inicio"], 16) - 0xC00000, int(l["fim"], 16) - 0xC00000)}


def fim_da_faixa(o):
    return next(fim for ini, fim in FAIXAS if ini <= o + 0xC00000 < fim) - 0xC00000


def tamanho(op, m, x):
    """Bytes da instrucao, dada a largura (True = 8 bits) de A e de X."""
    lo = op & 15
    if lo == 9 and not op & 0x10: return 2 if m else 3
    if op in (0xA0, 0xA2, 0xC0, 0xE0): return 2 if x else 3
    if op in (0x22, 0x5C) or lo == 15: return 4
    if op in (0x20, 0x44, 0x54, 0x62, 0x82, 0xF4) or lo in (9, 12, 13, 14): return 3
    return 1 if op in (0x40, 0x60) or lo in (8, 10, 11) else 2


def instrucoes(rom, ini, fim, larg, cover, paradas=()):
    """Segue os desvios da rotina (sem sair dela) e devolve {endereco: (bytes, exercitada)}."""
    fila, visto = [(ini, larg[0] == "8", larg[1] == "8", ())], {}
    while fila:
        o, m, x, pilha = fila.pop()
        while ini <= o < fim and o not in visto and (o == ini or o not in paradas):
            viu = bool(cover[o])
            if viu and o >= 0x300000: m, x = bool(cover[o] & 2), bool(cover[o] & 4)
            op = rom[o]; n = tamanho(op, m, x)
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
    return {o: v for o, v in visto.items() if o not in MORTOS}


def confere_parte(parte, partes, n, so):
    """Uma fatia das rotinas, em processo proprio, com sorteio proprio."""
    c = Conferidor(le_rom(), 20261224 + parte); linhas = []; pedacos = {}
    for i, t in enumerate(ROTINAS):
        if i % partes != parte or so and not re.search(so, c.nome(t)): continue
        s = c.confere(t, n); linhas.append((i, s)); cover = s.pop("cover")
        if not s["erro"]:                            # trechos dentro de outras rotinas, por onde este teste tambem passou
            total = sum(len(c1) - c1.count(0) for c1 in cover.values()); nome = c.nome(t)
            for (ini, fim), c1 in zip(FAIXAS, cover.values()):
                if not any(c1): continue
                inicios = sorted(e for e in c.uso if ini <= e < fim)
                for e, prox in zip(inicios, inicios[1:] + [fim]):
                    larg = {o: c1[o] for o in range(e - ini, prox - ini) if c1[o]}
                    if larg:
                        p = pedacos.setdefault(e - 0xC00000, [(0, 0, ""), {}]); p[0] = max(p[0], (len(larg), -total, nome))
                        for o, m in larg.items(): p[1][o + ini - 0xC00000] = (tamanho(c.codigo[o + ini - 0xC00000], m & 2, m & 4), m)
        print(f"{'FALHA' if s['erro'] else 'ok   '} {s['end']:06X} {s['func'][6:]:24} {s['iguais']}/{s['casos']} instrucoes {s['vistas']}/{s['instr']} {s['erro'] or ' '.join(f'{e & 0xFFFF:04X}' for e in s['faltam'][:12])}", flush=True)
    return linhas, c.blocos, c.donos, pedacos


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--n", type=int, default=3000)
    ap.add_argument("--grava", action="store_true"); ap.add_argument("--so", help="so as funcoes cujo nome casa com esta expressao; com --grava, atualiza as linhas delas e mantem as outras"); ap.add_argument("--processos", type=int, default=os.cpu_count())
    o = ap.parse_args(); c = Conferidor(le_rom()); linhas, pedacos = [], {}
    sem = [c.nome(t) for t in ROTINAS if re.search(o.so or "", c.nome(t)) and not hasattr(c.c, c.nome(t))]
    if sem: sys.exit("sem versao em C: " + " ".join(sem))
    with multiprocessing.Pool(o.processos) as pool:
        for ls, blocos, donos, ps in pool.starmap(confere_parte, [(i, o.processos, o.n, o.so) for i in range(o.processos)]):
            linhas += ls; c.donos.update(donos)
            for e, (dono, vistas) in ps.items():
                p = pedacos.setdefault(e, [(0, 0, ""), {}]); p[0] = max(p[0], dono); p[1].update(vistas)
            for ini, mapa in blocos.items():
                soma = c.blocos.setdefault(ini, {})
                for e, (tam, viu) in mapa.items(): soma[e] = (tam, viu or soma.get(e, (0, False))[1])
    linhas = [s for _i, s in sorted(linhas, key=lambda p: p[0])]; larguras = bytearray(len(c.codigo)); falhas = sum(bool(s["erro"]) for s in linhas)
    print(f"{len(linhas)} rotinas, {falhas} com diferenca")
    for ini, mapa in c.blocos.items():               # trechos feitos de varias entradas de tabela
        tam, viu = sum(n for n, _v in mapa.values()), sum(v for _n, v in mapa.values())
        print(f"bloco {ini:06X}: {tam} de {c.uso[ini]} bytes, instrucoes {viu}/{len(mapa)}")
        if tam >= c.uso[ini]:
            func = c.donos.get(ini) or next(t["func"] for t in ROTINAS if t["bloco"] == ini)
            linhas = [s for s in linhas if s["end"] != ini]
            linhas.append(dict(end=ini, func=c.nome(dict(end=ini, func=func)), iguais=o.n, instr=len(mapa), vistas=viu))
    feitas = {s["end"] for s in linhas if s["vistas"] == s["instr"]}
    for _dono, vistas in pedacos.values():
        for e, (_tam, marca) in vistas.items(): larguras[e] = marca
    for e, (dono, vistas) in sorted(pedacos.items()):
        end = e + 0xC00000
        if end in feitas or not larguras[e]: continue
        if sum(tam for tam, _m in vistas.values()) < c.uso[end]:        # a rotina atravessa outras entradas da lista
            mapa = instrucoes(c.codigo, e, fim_da_faixa(e), "".join("8" if larguras[e] & b else "0" for b in (2, 4)), larguras)
            # o que falta do tamanho tem de estar em outras entradas: daqui ate a proxima, tudo visto ou inalcancavel
            prox = min((i for i in c.uso if i > end), default=0xF07C63) - 0xC00000
            trecho = sum(tam for tam, _m in vistas.values()) + sum(o in MORTOS for o in range(e, prox))
            if not all(v for _t, v in mapa.values()) or max(trecho, sum(tam for tam, _v in mapa.values())) < min(c.uso[end], prox - e): continue
            vistas = mapa
        linhas = [s for s in linhas if s["end"] != end]
        linhas.append(dict(end=end, func=dono[2], iguais=o.n, instr=len(vistas), vistas=len(vistas)))
    linhas.sort(key=lambda s: s["vistas"] / max(1, s["instr"]))                  # com mais de um teste para a mesma rotina, vale o mais completo
    linhas = list({s["end"]: s for s in linhas if s["end"] in c.uso or s["vistas"] == s["instr"]}.values())
    if o.grava and not falhas:
        novas = {f"{s['end']:06X}": f"{s['end']:06X}\t{s['func']}\t{s['iguais']}\t{s['instr']}\t{s['vistas']}\n" for s in linhas}
        if o.so:                                     # o que ja estava conferido por outro teste continua como estava
            velhas = {l.split("\t")[0]: l for l in open(RAIZ / "docs/descompilacao/conferidas.tsv").readlines()[1:]}
            minhas = {f"{e:06X}" for t in ROTINAS if re.search(o.so, c.nome(t)) for e in (t["end"], *t["cobre"])}
            def completa(l): return l.split("\t")[3].strip() == l.split("\t")[4].strip()
            # uma rodada curta, sem diferencas, nao desfaz a prova de uma longa que exercitou tudo
            novas = velhas | {e: l for e, l in novas.items() if e not in velhas or (e in minhas and (completa(l) or not completa(velhas[e])))}
        with open(RAIZ / "docs/descompilacao/conferidas.tsv", "w") as f:
            f.write("endereco\tfuncao_c\tcasos_iguais\tinstrucoes\tinstrucoes_exercitadas\n")
            f.writelines(novas[e] for e in novas)
    return bool(falhas)


if __name__ == "__main__": sys.exit(main())

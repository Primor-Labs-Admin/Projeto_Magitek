#include <string.h>
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define ATTACKS 0x046AC0u   /* C4:6AC0, registros de 14 bytes */

/* ---- aritmetica ---- */
uint16_t mg_c2_mul8(uint16_t ab){ return (uint16_t)((ab & 255u) * (ab >> 8)); }

/* Dividir por zero devolve $FFFF e o proprio dividendo, como o divisor do SNES. */
uint16_t mg_c2_div(uint16_t n, uint8_t d, uint8_t *remainder){
    if(remainder) *remainder = (uint8_t)(d ? n % d : n);
    return (uint16_t)(d ? n / d : 0xffffu);
}

/* $E8 (8 bits) x a (16 bits) = $E8-$EA. Devolve o produto >> 8. */
uint16_t mg_c2_mul24(uint8_t *w, uint16_t a){
    unsigned m = w[0xe8], p = m * a;
    wr16(w + 0xec, m * (a >> 8));
    wr16(w + 0xe8, p);
    w[0xea] = (uint8_t)(p >> 16);
    return (uint16_t)(p >> 8);
}

uint8_t mg_c2_add_half(uint8_t a){
    unsigned v = a + (a >> 1);
    return (uint8_t)(v > 255 ? 255 : v);
}

/* Desloca $E8-$EB n+1 bits a direita; so $EA-$EB e gravado de volta. */
uint16_t mg_c2_shift_product(uint8_t *w, uint8_t n){
    unsigned lo = rd16(w + 0xe8), hi = rd16(w + 0xea);
    int k = n;
    do {
        lo = (lo >> 1) | ((hi & 1u) << 15);
        hi >>= 1;
        k = (k - 1) & 255;
    } while(!(k & 0x80));
    wr16(w + 0xea, hi);
    return (uint16_t)lo;
}

uint16_t mg_c2_ratio16(uint8_t *w, uint16_t a){
    mg_c2_mul24(w, a);
    return mg_c2_shift_product(w, 3);
}

uint8_t mg_c2_bit_index(uint8_t a){
    uint8_t n = 0;
    while(a >>= 1) n++;
    return n;
}

/* Sem nenhum ator na mascara o indice passa de zero e volta $FE. */
uint8_t mg_c2_mask_to_actor(const uint8_t *w, uint16_t mask){
    int x = 0x12;
    while(x >= 0 && !(rd16(w + 0x3018 + x) & mask)) x -= 2;
    return (uint8_t)x;
}

uint8_t mg_c2_count_bits(uint16_t a){
    uint8_t n = 0;
    for(; a; a >>= 1) n = (uint8_t)(n + (a & 1));
    return n;
}

/* `high` e o nono bit do indice, que o original recebe no carry. */
uint8_t mg_c2_bit_position(uint8_t n, unsigned high, uint8_t *byte_index){
    *byte_index = (uint8_t)((n >> 3) | (high ? 0x20u : 0u));
    return (uint8_t)(1u << (n & 7));
}

/* O original gira 9 bits (A e carry): 8 da zero e 9 volta ao bit 0. */
uint8_t mg_c2_bit_from_index(uint8_t x){ return (uint8_t)(1u << (x % 9u)); }

/* ---- sorteio ---- */
uint8_t mg_c2_rand(uint8_t *w, const uint8_t *rom){ return rom[0xfd00u + ++w[0xbe]]; }

uint8_t mg_c2_rand_below(uint8_t *w, const uint8_t *rom, uint8_t n){
    return (uint8_t)((mg_c2_rand(w, rom) * (unsigned)n) >> 8);
}

unsigned mg_c2_rand_bit0(uint8_t *w, const uint8_t *rom){ return mg_c2_rand(w, rom) & 1u; }

uint16_t mg_c2_rand_target(uint8_t *w, const uint8_t *rom, uint16_t mask){
    unsigned bit = 1, skip;
    wr16(w + 0xee, mask);
    if(!mask) return 0;
    skip = mg_c2_rand_below(w, rom, mg_c2_count_bits(mask));
    for(;; bit <<= 1) if((mask & bit) && !skip--) return (uint16_t)bit;
}

/* Quatro opcoes (bits 7..4 de mask) com os pesos da linha em C2:5269. Se os
 * pesos somam 0 modulo 256, o original le a pilha; aqui o resultado e 0. */
uint8_t mg_c2_rand_weighted(uint8_t *w, const uint8_t *rom, uint8_t mask, uint8_t row){
    unsigned total = 0, r;
    int i;
    for(i = 3; i >= 0; i--, row++, mask = (uint8_t)(mask << 1)){
        if(mask & 0x80) total = (total + rom[0x25269u + row] + 1u) & 255u;
        w[0xfc + i] = (uint8_t)total;
    }
    r = mg_c2_rand_below(w, rom, (uint8_t)total);
    for(i = 3; i > 0 && r >= w[0xfc + i]; i--) {}
    return (uint8_t)i;
}

uint8_t mg_c2_rand_esper(uint8_t *w, const uint8_t *rom){
    unsigned r = mg_c2_rand_below(w, rom, 0x19);
    return (uint8_t)(r + (r >= 0x0b ? 2u : 0u) + 0x36u);
}

/* ---- marcas e contadores ---- */
void mg_c2_flag0_clear(uint8_t *w, uint8_t x, uint8_t keep){ w[0x3aa0 + x] &= keep; }
void mg_c2_flag0_set(uint8_t *w, uint8_t x, uint8_t bits){ w[0x3aa0 + x] |= bits; }
void mg_c2_flag1_clear(uint8_t *w, uint8_t x, uint8_t keep){ w[0x3aa1 + x] &= keep; }
void mg_c2_flag1_set(uint8_t *w, uint8_t x, uint8_t bits){ w[0x3aa1 + x] |= bits; }
void mg_c2_defend_clear(uint8_t *w, uint8_t x){ mg_c2_flag1_clear(w, x, 0xfd); }
void mg_c2_char_flag_set(uint8_t *w, uint8_t y, uint8_t bits){ w[0x3204 + y] |= bits; }
void mg_c2_status1_set(uint8_t *w, uint8_t y, uint8_t bits){ w[0x3dd4 + y] |= bits; }

void mg_c2_mark_monster_gone(uint8_t *w, uint8_t y){
    uint8_t m = w[0x3019 + y];
    w[0x2f2f] |= m;
    w[0x3a3a] = (uint8_t)(w[0x3a3a] & ~m);
}
void mg_c2_mark_dead(uint8_t *w, uint8_t y){ w[0x3a56] |= w[0x3018 + y]; }
void mg_c2_clear_party_slot(uint8_t *w, uint8_t x){ w[0x1850 + w[0x3ed9 + x]] = 0; }

void mg_c2_condemn_start(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t level = w[0x11af], e = (uint8_t)(mg_c2_rand_below(w, rom, level) + level);
    w[0xee] = e;
    w[0x3b05 + x] = (uint8_t)(e <= 0x3c ? 0x3cu - e + 0x15u : 0x14u);
}
void mg_c2_condemn_stop(uint8_t *w, uint8_t x){ w[0x3b05 + x] = 0; }

/* Slow $20, normal $40, haste $54; inimigos tambem usam o fator $3A90. */
void mg_c2_speed_rates(uint8_t *w, uint8_t x){
    uint8_t st = w[0x3ef8 + x];
    unsigned rate = st & 4 ? 0x20u : st & 8 ? 0x54u : 0x40u;
    unsigned speed = (w[0x3b19 + x] + 0x14u) & 255u;
    w[0x3add + x] = (uint8_t)rate;
    if(x >= 8) speed = (speed * w[0x3a90]) >> 8;
    wr16(w + 0x3ac8 + x, (speed * (rate + rate / 2)) >> 4);
}

void mg_c2_morph_save(uint8_t *w){
    if(!(w[0x3ee2] & 0x80)) w[0x1cf6] = (uint8_t)((w[0x1cf6] * (unsigned)w[0x3f31]) >> 8);
}

void mg_c2_revive_status(uint8_t *w, uint8_t x){ w[0x3ee4 + x] &= 0x7f; w[0x3204 + x] &= 0xbf; }

void mg_c2_seize_update(uint8_t *w, uint8_t x){
    mg_c2_flag1_set(w, x, 0x40);
    w[0x3204 + x] |= 0x40;
    mg_c2_flag0_clear(w, x, 0x7f);
}

/* x = quem controla, y = quem e controlado. */
void mg_c2_control_release(uint8_t *w, uint8_t x, uint8_t y){
    w[0x3e4d + y] &= 0xfe;
    w[0x3ef9 + y] &= 0xef;
    w[0x32b9 + x] = 0xff;
    w[0x32b8 + y] = 0xff;
    w[0x2f54] = (uint8_t)(w[0x2f54] & ~w[0x3019 + x]);
    mg_c2_seize_update(w, x);
    mg_c2_seize_update(w, y);
}

/* Bit 7 marca par valido e $FF, nenhum; o teste original tambem aceita $7F. */
static unsigned paired(uint8_t v){ return v >= 0x7f && v != 0xff; }
void mg_c2_control_release_all(uint8_t *w, uint8_t x){
    uint8_t v = w[0x32b9 + x];
    if(paired(v)) mg_c2_control_release(w, x, v & 0x7f);
    v = w[0x32b8 + x];
    if(paired(v)) mg_c2_control_release(w, v & 0x7f, x);
}

void mg_c2_love_release(uint8_t *w, uint8_t x, uint8_t y){ w[0x336c + x] = 0xff; w[0x336d + y] = 0xff; }
void mg_c2_charm_release(uint8_t *w, uint8_t x, uint8_t y){ w[0x3394 + x] = 0xff; w[0x3395 + y] = 0xff; }

/* $32E0: metade do indice do ultimo atacante; bit 7 = ja definido. */
void mg_c2_last_attacker_set(uint8_t *w, uint8_t x, uint8_t y, unsigned carry){
    if(!(w[0x32e0 + y] & 0x80)) w[0x32e0 + y] = (uint8_t)((x >> 1) | (carry ? 0x80 : 0));
}
void mg_c2_last_attacker_pick(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    if((w[0x32e0 + y] & 0x80) && !mg_c2_rand_bit0(w, rom)) return;
    w[0x32e0 + y] = (uint8_t)((x >> 1) | 0x80);
}

void mg_c2_record_attack(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    mg_c2_last_attacker_pick(w, rom, x, y);
    w[0x3290 + y] = x;
    w[0x3d48 + y] = w[0x3a7c];
    if(w[0x3410] != 0xff){ w[0x3d49 + y] = w[0x3410]; w[0x3291 + y] = x; }
    if(w[0x3411] != 0xff){ w[0x3d5c + y] = w[0x3411]; w[0x32a4 + y] = x; }
    w[0x3d5d + y] = w[0x11a1];
    w[0x32a5 + y] = x;
}

void mg_c2_air_anchor(uint8_t *w, uint8_t x){
    if(w[0x3205 + x] & 4) return;
    w[0x3205 + x] |= 4;
    w[0x11a3] |= 0x40;
}
void mg_c2_kill_actor(uint8_t *w, uint8_t x, uint8_t y, unsigned carry){
    mg_c2_last_attacker_set(w, x, y, carry);
    w[0x3dd4 + x] |= 0x80;
}
void mg_c2_kill_and_hide(uint8_t *w, uint8_t x, uint8_t y, unsigned carry){
    w[0x3de9 + x] |= 0x20;
    mg_c2_kill_actor(w, x, y, carry);
}
void mg_c2_no_damage(uint8_t *w){ w[0x11af] = 0; w[0x11ae] = 0; }

void mg_c2_sync_targets(uint8_t *w){
    if(rd16(w + 0x3414) & 0x8000u){
        unsigned t = rd16(w + 0xb8);
        wr16(w + 0x3a30, t);
        wr16(w + 0x3a4e, rd16(w + 0x3a4e) | t);
    } else wr16(w + 0xb8, rd16(w + 0x3a30));
}

/* ---- estados ---- */
/* $F8/$FA atuais, $F4/$F6 a retirar, $FC/$FE a colocar. */
void mg_c2_status_merge(uint8_t *w){
    wr16(w + 0xfc, (rd16(w + 0xfc) | rd16(w + 0xf8)) & ~rd16(w + 0xf4));
    wr16(w + 0xfe, (rd16(w + 0xfe) | rd16(w + 0xfa)) & ~rd16(w + 0xf6));
}

/* $11A4 bits 2-3: 0 coloca, 1 retira, 2 alterna (3 nao existe nos dados). */
void mg_c2_status_plan(uint8_t *w){
    unsigned mode = (w[0x11a4] >> 2) & 3u;
    unsigned a = rd16(w + 0x11aa), b = rd16(w + 0x11ac), cur = rd16(w + 0xf8), cur2 = rd16(w + 0xfa);
    unsigned rem = 0, rem2 = 0, add = 0, add2 = 0;
    if(mode != 1){ add = a & ~cur; add2 = b & ~cur2; }
    if(mode != 0){ rem = a & cur; rem2 = b & cur2; }
    /* Golpe fisico retira $10 do primeiro grupo; fogo retira $0200 do segundo. */
    if(!(w[0x11a2] & 1) && (cur & 0x10) && !(a & 0x10)) rem |= 0x10;
    if((w[0x11a1] & 1) && (cur2 & 0x200) && !(b & 0x200)) rem2 |= 0x200;
    wr16(w + 0xfc, add); wr16(w + 0xfe, add2);
    wr16(w + 0xf4, rem); wr16(w + 0xf6, rem2);
}

void mg_c2_status_reset(uint8_t *w, uint8_t y){
    wr16(w + 0x3dd4 + y, 0); wr16(w + 0x3de8 + y, 0);
    wr16(w + 0x3dfc + y, 0); wr16(w + 0x3e10 + y, 0);
}

/* ---- filas de acoes ---- */
/* $3184: lista encadeada de 128 nos. No livre tem bit 7; no final aponta para si. */
uint8_t mg_c2_node_alloc(uint8_t *w){
    int n = 0x7f;
    while(n >= 0 && !(w[0x3184 + n] & 0x80)) n--;
    if(n < 0) n = 0;
    return w[0x3184 + n] = (uint8_t)n;
}

void mg_c2_queue_prepare(uint8_t *w, uint8_t x){
    w[0x3720 + w[0x3a65]] = x;
    w[0x3a65]++;
    mg_c2_flag1_clear(w, x, 0xfe);
}
void mg_c2_queue_execute(uint8_t *w, uint8_t x){ w[0x3820 + w[0x3a67]] = x; w[0x3a67]++; }
void mg_c2_queue_retaliate(uint8_t *w, uint8_t x){ w[0x3920 + w[0x3a69]] = x; w[0x3a69]++; }

uint8_t mg_c2_action_mp_cost(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t command = w[0x3a7a], attack = w[0x3a7b], slot;
    if(w[0xb1] & 0x40){ w[0xb1] &= 0xbf; return 0; }
    if(command != 0x19 && command != 0x0c && command != 0x02 && command != 0x17) return 0;
    if(x >= 8) return rom[ATTACKS + 5u + 14u * attack];
    slot = w[0x3084 + attack];
    if(slot == 0xff) return 0;
    return w[((rd16(w + 0x302c + x) + 4u * slot) & 0xffffu) + 3u];
}

static void action_store(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t head, uint8_t node){
    unsigned y = head;
    while(w[0x3184 + y] != y && !(w[0x3184 + y] & 0x80)) y = w[0x3184 + y];
    w[0x3184 + y] = node;
    y = (node * 2u) & 255u;
    w[0x3620 + y] = mg_c2_action_mp_cost(w, rom, x);
    wr16(w + 0x3420 + y, rd16(w + 0x3a7a));
    wr16(w + 0x3520 + y, rd16(w + 0xb8));
}

void mg_c2_action_immediate(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t x){
    uint8_t node;
    w[0x3a7a] = command;
    w[0x3a7b] = x;
    node = mg_c2_node_alloc(w);
    if(w[0x340a] == 0xff) w[0x340a] = node;
    action_store(w, rom, x, w[0x340a], node);
}
void mg_c2_action_retaliate(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t node = mg_c2_node_alloc(w);
    if(w[0x32cd + x] == 0xff){
        mg_c2_queue_retaliate(w, x);
        w[0x32cd + x] = node;
    }
    action_store(w, rom, x, w[0x32cd + x], node);
}
void mg_c2_action_normal(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t node = mg_c2_node_alloc(w);
    if(w[0x32cc + x] == 0xff) w[0x32cc + x] = node;
    action_store(w, rom, x, w[0x32cc + x], node);
}
void mg_c2_action_default(uint8_t *w, const uint8_t *rom, uint8_t x){
    if(w[0xb1] & 1) mg_c2_action_retaliate(w, rom, x);
    else mg_c2_action_normal(w, rom, x);
}

void mg_c2_action_remove(uint8_t *w, uint8_t x){
    uint8_t node = w[0x32cc + x], next;
    if(node & 0x80) return;
    next = w[0x3184 + node];
    w[0x32cc + x] = next == node ? 0xff : next;
    w[0x3184 + node] = 0xff;
}

void mg_c2_action_remove_all(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t y = w[0x3a64];
    do mg_c2_action_remove(w, x); while(!(w[0x32cc + x] & 0x80));
    do {
        if(w[0x3720 + y] == x) w[0x3720 + y] = 0xff;
        y++;
    } while(y < w[0x3a65]);
    if(!w[0x3219 + x]){
        w[0x3219 + x]--;
        mg_c2_flag0_clear(w, x, 0xd3);
    }
    if(x < 8) mg_c2_action_immediate(w, rom, 0x2c, x);
}

/* Reliquias que conjuram Safe, Shell e Reflect quando a vida esta baixa. */
void mg_c2_near_fatal(uint8_t *w, const uint8_t *rom, uint8_t x){
    static const uint8_t spell[3] = {0x25, 0x1c, 0x24};
    unsigned i, relics;
    if((w[0x3aa0 + x] & 0x10) || !(w[0x3ee5 + x] & 2) || !(w[0x3205 + x] & 2)) return;
    w[0x3205 + x] ^= 2;
    relics = w[0x3c59 + x];
    for(i = 0; i < 3; i++) if(relics >> i & 1u){
        w[0xb8] = spell[i];
        mg_c2_action_immediate(w, rom, 0x26, x);
    }
}

void mg_c2_veldt_reset(uint8_t *w, const uint8_t *rom){
    int x;
    for(x = 6; x >= 0; x -= 2){
        uint8_t m = w[0x3018 + x];
        if((m & w[0x3a74]) && !(m & w[0x3f2c])) mg_c2_action_remove_all(w, rom, (uint8_t)x);
    }
}

/* ---- comandos graficos ---- */
void mg_c2_gfx_params(uint8_t *w){
    wr16(w + 0x3a28, rd16(w + 0xb4));
    wr16(w + 0x3a2a, rd16(w + 0xb6));
}
void mg_c2_gfx_push(uint8_t *w){
    unsigned x = w[0x3a72];
    wr16(w + 0x2d6e + x, rd16(w + 0x3a28));
    wr16(w + 0x2d70 + x, rd16(w + 0x3a2a));
    w[0x3a72] = (uint8_t)(x + 4);
}
void mg_c2_gfx_append(uint8_t *w){
    w[0x3a71] = w[0x3a72];
    mg_c2_gfx_params(w);
    mg_c2_gfx_push(w);
}
void mg_c2_gfx_replace(uint8_t *w){
    uint8_t end = w[0x3a72];
    w[0x3a72] = w[0x3a71];
    mg_c2_gfx_push(w);
    w[0x3a72] = end;
}
void mg_c2_gfx_replace_params(uint8_t *w){ mg_c2_gfx_params(w); mg_c2_gfx_replace(w); }

/* ---- propriedades ---- */
uint16_t mg_c2_item_offset(uint8_t item){ return (uint16_t)(item * 30u); }
uint8_t mg_c2_character_id(const uint8_t *w, uint8_t slot){ return w[0x1600 + slot * 37u]; }

/* Bits 15-14: bonus de 0, 1/4, 1/2 ou 1/8; bits 13-0: valor. */
uint16_t mg_c2_max_points(uint8_t *w, uint16_t packed){
    static const uint8_t shift[4] = {16, 2, 1, 3};
    unsigned v = packed & 0x3fffu;
    wr16(w + 0xee, v);
    return (uint16_t)(v + (v >> shift[packed >> 14]));
}

uint8_t mg_c2_evade_convert(uint8_t a){
    unsigned v = a >= 128 ? 1u : 256u - 2u * a;
    return (uint8_t)(v > 255 ? 255 : v);
}

void mg_c2_attack_load(uint8_t *w, const uint8_t *rom, uint8_t attack){
    memcpy(w + 0x11a0, rom + ATTACKS + 14u * attack, 14);
    w[0x11a9] = (uint8_t)(w[0x11a9] & 0x80 ? 0 : w[0x11a9] << 1);
}

void mg_c2_attacker_level(uint8_t *w, uint8_t x){
    uint8_t other = w[0x3417];
    w[0x11af] = w[0x3b18 + (other & 0x80 ? x : other)];
}
void mg_c2_attacker_init(uint8_t *w, uint8_t x){
    w[0x11ae] = w[(w[0x11a2] & 1 ? 0x3b2c : 0x3b41) + x];
    w[0x3a89] = 0;
    mg_c2_attacker_level(w, x);
}

/* Byte baixo: alvos; byte alto: MP. */
uint16_t mg_c2_magic_target_cost(const uint8_t *rom, uint8_t spell){
    const uint8_t *p = rom + ATTACKS + 14u * spell;
    return (uint16_t)(p[0] | p[5] << 8);
}
uint8_t mg_c2_mp_cost_relics(const uint8_t *w, uint8_t cost){
    if(w[0xf8] & 0x40) return 1;
    return (uint8_t)(w[0xf8] & 0x20 ? ((cost + 1u) & 255u) >> 1 : cost);
}

/* Devolve o que foi realmente tirado. */
uint16_t mg_c2_take_gil(uint8_t *w, uint16_t amount){
    unsigned lo = rd16(w + 0x1860), gil = lo | (unsigned)w[0x1862] << 16;
    wr16(w + 0xee, lo);
    if(gil < amount){
        w[0x1860] = w[0x1861] = w[0x1862] = 0;
        return (uint16_t)lo;
    }
    gil -= amount;
    wr16(w + 0x1860, gil);
    w[0x1862] = (uint8_t)(gil >> 16);
    return amount;
}

/* ---- IA e alvos ---- */
void mg_c2_ai_fetch(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x3a2c, rom + 0x0f8700u + rd16(w + 0xf0), 4); }
void mg_c2_ai_default_target(uint8_t *w, uint8_t y){ if(!w[0x3a2e]) w[0x3a2e] = w[0x3019 + y]; }

/* Variaveis 0-$23 sao da batalha; dai em diante, do proprio inimigo. */
static unsigned ai_var(uint8_t var, uint8_t y){ return var < 0x24 ? 0x3eb0u + var : 0x3dacu + y; }
void mg_c2_ai_var_set(uint8_t *w, uint8_t var, uint8_t y, uint8_t v){ w[ai_var(var, y)] = v; }
void mg_c2_ai_var_get(uint8_t *w, uint8_t var, uint8_t y){ w[0xee] = w[ai_var(var, y)]; }

void mg_c2_targets_remove_self(uint8_t *w, uint8_t y){
    wr16(w + 0xb8, rd16(w + 0xb8) & ~rd16(w + 0x3018 + y));
}
static void targets_by_flag(uint8_t *w, unsigned base){
    unsigned x, t = 0;
    for(x = 0; x < 20; x += 2) if(w[base + x] & 0x80) t |= rd16(w + 0x3018 + x);
    wr16(w + 0xb8, t);
}
void mg_c2_targets_dead(uint8_t *w){ targets_by_flag(w, 0x3ee4); }
void mg_c2_targets_reflect(uint8_t *w){ targets_by_flag(w, 0x3ef8); }

/* Tira de $B8 quem nao esta presente, morto ou escondido. */
void mg_c2_targets_present(uint8_t *w){
    int x;
    for(x = 0x12; x >= 0; x -= 2){
        unsigned m = rd16(w + 0x3018 + x);
        if((m & rd16(w + 0xb8)) &&
           (!(w[0x3aa0 + x] & 1) || (w[0x3ee4 + x] & (x < 8 ? 0x80 : 0xc2)) || (w[0x3ef9 + x] & 0x20)))
            wr16(w + 0xb8, rd16(w + 0xb8) & ~m);
    }
}

/* ---- dano ---- */
void mg_c2_damage_magic(uint8_t *w){
    unsigned power = w[0x11a6], d;
    w[0xe8] = w[0x11af];
    d = w[0x11af] ? power * 4u : power;
    mg_c2_mul24(w, (uint16_t)(power * w[0x11ae]));
    wr16(w + 0x11b0, d + mg_c2_shift_product(w, 4));
}

void mg_c2_damage_base(uint8_t *w, uint8_t x){
    unsigned power, level = w[0x11af], d, relics;
    if(!(w[0x11a2] & 1)){ mg_c2_damage_magic(w); return; }
    power = w[0x11a6];
    if(x >= 8) power *= 4u;
    if(!(w[0xb3] & 0x40)) power += (power + (power >> 1)) >> 1;
    w[0xe8] = (uint8_t)level;
    mg_c2_mul24(w, (uint16_t)(power + w[0x11ae]));
    d = rd16(w + 0xe8);
    w[0xea] = w[0xe8];
    w[0xe8] = (uint8_t)level;
    d = mg_c2_mul24(w, (uint16_t)d);
    if(x < 8){
        d = (d + (((w[0x11a6] * 2u + d) & 0xffffu) >> 1)) & 0xffffu;
        relics = w[0x3c58 + x];
        if(relics & 1) d >>= 1;
        if(relics & 0x10) d -= d >> 2;
    }
    wr16(w + 0x11b0, d);
}

/* Reliquias que somam 1/4 ou 1/2 ao dano do atacante. */
void mg_c2_damage_relics(uint8_t *w, uint8_t x){
    unsigned d = rd16(w + 0x11b0), bonus = d, lo = w[0x3c44 + x], hi = w[0x3c45 + x];
    if(w[0x11a4] & 1) return;
    if(!(w[0x11a3] & 0x80) && (w[0x11a2] & 1)){
        wr16(w + 0xee, bonus);
        if(!(lo & 1)) return;
        bonus >>= 1;
    } else {
        wr16(w + 0xee, bonus);
        if(!(lo & 2)){
            if(!(hi & 2)) return;
            bonus >>= 1;
        }
    }
    wr16(w + 0xee, bonus);
    d += bonus >> 1;
    wr16(w + 0x11b0, d > 0xffff ? 0xffff : d);
}

/* $F0 = $F0 x $E8 / 256 + 1 */
void mg_c2_damage_scale(uint8_t *w){ wr16(w + 0xf0, mg_c2_mul24(w, (uint16_t)rd16(w + 0xf0)) + 1u); }

uint16_t mg_c2_damage_multiplier(uint8_t *w, uint16_t d){
    unsigned n = w[0xbc], half = d >> 1, v = d;
    if(!n || ((w[0xb3] & 0x10) && (w[0x11a2] & 0x20))) return d;
    wr16(w + 0xee, half);
    while(n--) if((v += half) > 0xffff) v = 0xffff;
    w[0xbc] = 0;
    return (uint16_t)v;
}

void mg_c2_damage_modify(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    unsigned physical, def, d;
    wr16(w + 0xf0, rd16(w + 0x11b0));
    if(!w[0x3414]) return;
    w[0xe8] = mg_c2_rand(w, rom) | 0xe0;
    mg_c2_damage_scale(w);
    physical = !(w[0x11a3] & 0x80) && (w[0x11a2] & 1);
    if(!(w[0x11a2] & 0x20)){                              /* respeita defesa */
        def = w[(physical ? 0x3bb8 : 0x3bb9) + y];
        if(def != 255 && !(w[0x3a82] & w[0x3a83] & 0x80)) def = 0xc0;
        w[0xe8] = (uint8_t)(def == 255 ? 0 : 255 - def);
        mg_c2_damage_scale(w);
        if(w[0x3ef8 + y] & (physical ? 0x40 : 0x20)){     /* Safe / Shell */
            w[0xe8] = 0xaa;
            mg_c2_damage_scale(w);
        }
        d = rd16(w + 0xf0);
        if(physical){
            if(w[0x3aa1 + y] & 2) d >>= 1;                /* defendendo */
            if(w[0x3aa1 + y] & 0x20) d >>= 1;             /* fila de tras */
        } else if(w[0x3ef9 + y] & 8) d >>= 1;
        wr16(w + 0xf0, d);
    }
    if(!(w[0x11a4] & 1) && x < 8 && y < 8) wr16(w + 0xf0, rd16(w + 0xf0) >> 1);
    wr16(w + 0xf0, mg_c2_damage_multiplier(w, (uint16_t)rd16(w + 0xf0)));
}

/* Ataques em MP usam os vetores de MP, $14 bytes depois dos de HP. */
void mg_c2_damage_mp_actors(const uint8_t *w, uint8_t *x, uint8_t *y){
    if(w[0x11a3] & 0x80){ *x = (uint8_t)(*x + 0x14); *y = (uint8_t)(*y + 0x14); }
}

/* Dano por fracao (n/16) da vida atual ou maxima. */
void mg_c2_damage_fraction(uint8_t *w, uint8_t x, uint8_t y){
    unsigned pending = rd16(w + 0x33d0 + y), v;
    if(pending == 0xffff) pending = 0;
    wr16(w + 0xee, pending);
    mg_c2_damage_mp_actors(w, &x, &y);
    w[0xe8] = w[0x11a6];
    if(w[0xb5] == 1 || (w[0x11a2] & 4)) v = rd16(w + 0x3c1c + y);
    else {
        v = rd16(w + 0x3bf4 + y);
        v = v > pending ? v - pending : 0;
    }
    v = mg_c2_ratio16(w, (uint16_t)v);
    wr16(w + 0xf0, v ? v : 1);
}

/* Dreno nao passa do que a vitima tem nem do que falta a quem recebe. */
void mg_c2_damage_drain_cap(uint8_t *w, uint8_t x, uint8_t y){
    unsigned v;
    mg_c2_damage_mp_actors(w, &x, &y);
    if(!(w[0x3414] & 0x80)) return;
    if(w[0xf2] & 1){ uint8_t t = x; x = y; y = t; }
    v = rd16(w + 0x3bf4 + y);
    if(v < rd16(w + 0xf0)) wr16(w + 0xf0, v);
    if(w[0xb2] & 0x80){
        v = (rd16(w + 0x3c1c + x) - rd16(w + 0x3bf4 + x)) & 0xffffu;
        if(v < rd16(w + 0xf0)) wr16(w + 0xf0, v);
    }
}

/* 1/16 envenena, 1/16 cega. Devolve o carry, que segue para $32E0. */
unsigned mg_c2_zombie_touch(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t r = mg_c2_rand(w, rom);
    if(r < 0x10) mg_c2_status1_set(w, y, 4);
    else if(r < 0x20) mg_c2_status1_set(w, y, 1);
    return r >= 0x20;
}

/* Ultima Weapon: dano pela vida e pelo nivel; troca a animacao pela forca. */
void mg_c2_damage_ultima(uint8_t *w, uint8_t x){
    unsigned d = mg_c2_mul8((uint16_t)(w[0x3b18 + x] | ((w[0x3bf5 + x] + 1u) & 255u) << 8));
    w[0xe8] = (uint8_t)mg_c2_div((uint16_t)d, (uint8_t)(w[0x3c1d + x] + 1u), 0);
    mg_c2_mul24(w, (uint16_t)rd16(w + 0xf0));
    d = mg_c2_shift_product(w, 5) + 1u;
    wr16(w + 0xf0, d);
    if((d & 0xffffu) >= 0x1f5){
        w[0xb7] = (uint8_t)((d & 0xffffu) >= 0x3e9 ? 0x5c : 0x5b);
        mg_c2_gfx_replace_params(w);
    }
}

static void accumulate(uint8_t *w, unsigned heals, uint8_t y){
    unsigned v;
    if((heals ^ w[0xf2]) & 1u) y = (uint8_t)(y + 0x14);
    v = rd16(w + 0x33d0 + y);
    if(v == 0xffff) v = 0;
    v += rd16(w + 0xf0);
    wr16(w + 0x33d0 + y, v >= 10000 ? 9999 : v);
}

void mg_c2_damage_accumulate(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    unsigned carry = w[0x11a2] & 1u;
    if(carry && (w[0x3a82] & w[0x3a83] & 0x80)){
        if(w[0x3ee4 + x] & 2) carry = mg_c2_zombie_touch(w, rom, y);
        w[0x3dfd + y] |= (w[0x11ab] ^ 0xa0) & 0xa0 & w[0x3ee5 + y];
        w[0x32b9 + y] |= 0x80;
    }
    if(w[0x11a4] & 2){
        mg_c2_damage_drain_cap(w, x, y);
        mg_c2_last_attacker_set(w, y, x, carry);
        accumulate(w, 1, x);
    }
    accumulate(w, 0, y);
}

void mg_c2_damage_target(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    uint8_t element, st;
    if(!w[0x11a6]) return;
    if(w[0x11a4] & 0x80) mg_c2_damage_fraction(w, x, y);
    else mg_c2_damage_modify(w, rom, x, y);
    w[0xf2] = 0;
    st = w[0x3ee4 + y];
    element = w[0x11a1];
    if(st & 0x40){ wr16(w + 0xf0, 0); goto finish; }
    w[0xf2] = w[0x11a4];
    if(w[0x11a2] & 8){                                    /* inverte em mortos-vivos */
        unsigned undead = w[0x3c95 + y] & 0x80;
        if(undead){
            if(w[0x11aa] & 0x82) return;
            w[0xf2] = 0;
        }
        if((undead || (st & 2)) && (w[0x11a4] & 2)) w[0xf2] ^= 1;
    }
    if(element){
        if(!(element & ~w[0x3ec8]) || (!(w[0x3bcc + y] & element) && (w[0x3bcd + y] & element)))
            wr16(w + 0xf0, 0);                            /* anulado / imune */
        else if(w[0x3bcc + y] & element) w[0xf2] ^= 1;    /* absorve */
        else if(w[0x3be1 + y] & element) wr16(w + 0xf0, rd16(w + 0xf0) >> 1);
        else if((w[0x3be0 + y] & element) && !(w[0xf1] & 0x80)) wr16(w + 0xf0, rd16(w + 0xf0) << 1);
    }
finish:
    if(w[0x11a9] == 4) mg_c2_damage_ultima(w, x);
    mg_c2_damage_accumulate(w, rom, x, y);
}

/* Cura acumulada menos dano acumulado. *heals = resultado nao negativo. */
uint16_t mg_c2_damage_net(uint8_t *w, uint8_t y, unsigned *heals){
    unsigned dmg, heal;
    if(rd16(w + 0x33d0 + y) != 0xffff && (rd16(w + 0x3018 + y) & rd16(w + 0x3a3c))) wr16(w + 0x33d0 + y, 0);
    dmg = rd16(w + 0x33d0 + y);
    if(dmg == 0xffff || !(w[0x3a82] & w[0x3a83] & 0x80)) dmg = 0;
    wr16(w + 0xee, dmg);
    heal = rd16(w + 0x33e4 + y);
    if(heal == 0xffff) heal = 0;
    *heals = heal >= dmg;
    return (uint16_t)(heal - dmg);
}

void mg_c2_hp_empty(uint8_t *w, uint8_t y){
    w[0x3a89] = 0;
    wr16(w + 0x3bf4 + y, 0);
    if(!(w[0x3ee4 + y] & 2)) mg_c2_status1_set(w, y, 0x80);
}

/* Devolvem 1 quando houve perda, 0 quando houve cura ou nada. */
unsigned mg_c2_damage_apply_hp(uint8_t *w, uint8_t y){
    unsigned heals, net = mg_c2_damage_net(w, y, &heals), cur = rd16(w + 0x3bf4 + y);
    if(!net) return 0;
    if(heals){
        unsigned max = rd16(w + 0x3c1c + y);
        cur += net;
        wr16(w + 0x3bf4 + y, cur > max ? max : cur);
        return 0;
    }
    net = 0x10000u - net;
    wr16(w + 0xee, net - 1u);
    if(cur > net) wr16(w + 0x3bf4 + y, cur - net);
    else mg_c2_hp_empty(w, y);
    return 1;
}

unsigned mg_c2_damage_apply_mp(uint8_t *w, uint8_t y){
    unsigned heals, net = mg_c2_damage_net(w, y, &heals), cur = rd16(w + 0x3c08 + y);
    if(!net) return 0;
    if(heals){
        unsigned max = rd16(w + 0x3c30 + y);
        cur += net;
        wr16(w + 0x3c08 + y, cur > max ? max : cur);
    } else {
        net = 0x10000u - net;
        wr16(w + 0xee, net - 1u);
        wr16(w + 0x3c08 + y, cur > net ? cur - net : 0);
        if(cur <= net && (w[0x3c95 + y] & 1)) mg_c2_hp_empty(w, y);   /* morre sem MP */
    }
    mg_c2_char_flag_set(w, y, 0x80);
    return !heals;
}

void mg_c2_damage_apply(uint8_t *w, uint8_t x, uint8_t y){
    unsigned hurt = w[0x11a3] & 0x80 ? mg_c2_damage_apply_mp(w, y) : mg_c2_damage_apply_hp(w, y);
    if(!hurt) return;
    w[0xee] = x;
    mg_c2_last_attacker_set(w, x, y, 1);
    if(x == y) return;
    w[0x327c + y] = x;
    w[0x3419] = (uint8_t)(w[0x3419] & ~w[0x3018 + y]);
}

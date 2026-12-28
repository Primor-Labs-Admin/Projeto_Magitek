/* Segundo grupo de rotinas do banco C2: preparo da batalha, equipamento,
 * acerto, estados, alvos, turnos e aplicacao do dano. Ver magitek_c2.h. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void or16(uint8_t *p, unsigned v){ wr16(p, rd16(p) | v); }
static void and16(uint8_t *p, unsigned v){ wr16(p, rd16(p) & v); }
static uint8_t sat8(unsigned v){ return (uint8_t)(v > 255 ? 255 : v); }
static unsigned mask_of(const uint8_t *w, uint8_t x){ return rd16(w + 0x3018 + x); }
static unsigned has_status(const uint8_t *w, uint8_t x, unsigned first, unsigned second){  /* C2:5864 */
    return (rd16(w + 0x3ee4 + x) & first) || (rd16(w + 0x3ef8 + x) & second);
}
static unsigned bit_index16(unsigned v){ unsigned n = 0; while(v >>= 1) n++; return n; }

#define MONSTERS 0x0f0000u
#define ITEMS    0x185000u

/* ---- chamadas ao modulo grafico (C2:6411 -> banco C1) ---- */
static MgC2Gfx gfx_hook;
static void *gfx_user;
void mg_c2_gfx_set_hook(MgC2Gfx hook, void *user){ gfx_hook = hook; gfx_user = user; }
void mg_c2_gfx_call(uint8_t *w, uint8_t command){ if(gfx_hook) gfx_hook(gfx_user, w, command); }
#define gfx_exec mg_c2_gfx_call

void mg_c2_gfx_command(uint8_t *w, uint8_t c){ w[0x3a28] = c; mg_c2_gfx_push(w); }
void mg_c2_gfx_command16(uint8_t *w, uint16_t c){ wr16(w + 0x3a28, c); mg_c2_gfx_push(w); }
void mg_c2_gfx_clear(uint8_t *w){ memset(w + 0xa0, 0, 16); }
void mg_c2_gfx_store_targets(uint8_t *w){
    memmove(w + 0x2c6e + w[0x3a32], w + 0xa0, 16);
    w[0x3a32] = (uint8_t)(w[0x3a32] + 0x10);
}
/* Ate quatro numeros vao um a um; com cinco ou mais, em bloco. */
void mg_c2_show_numbers_single(uint8_t *w, unsigned many){
    int x;
    if(many) return;
    for(x = 0x12; x >= 0; x -= 2){
        unsigned v = rd16(w + 0x33d0 + x);
        if(v == 0xffff) continue;
        wr16(w + 0x3a2a, v);
        mg_c2_gfx_command16(w, (uint16_t)((x >> 1) << 8 | 0x0b));
    }
}
void mg_c2_show_numbers_block(uint8_t *w, unsigned many){
    unsigned i, to;
    if(!many) return;
    mg_c2_gfx_command(w, 3);
    to = 0x2bceu + 20u * w[0x3a34]++;
    for(i = 0; i < 20; i++) w[to + i] = w[0x33d0 + i];            /* byte a byte, como o MVN */
}

/* ---- aplicacao do dano em todos os alvos ---- */
void mg_c2_damage_apply_all(uint8_t *w, uint8_t x){
    int y;
    unsigned v, n = 0;
    wr16(w + 0xf0, 0); wr16(w + 0xf2, 0);
    for(y = 0x12; y >= 0; y -= 2){
        uint8_t *dmg = w + 0x33d0 + y, *heal = w + 0x33e4 + y;
        unsigned m = mask_of(w, (uint8_t)y);
        if(rd16(dmg) != 0xffff || rd16(heal) != 0xffff){
            and16(w + 0x3a5a, ~m);
            mg_c2_damage_apply(w, x, (uint8_t)y);
            if(y == w[0x3a82] && (v = rd16(dmg)) != 0xffff){      /* golem / interceptor */
                unsigned hp = rd16(w + 0x3a36);
                wr16(w + 0x3a36, hp >= v ? hp - v : 0);
            }
            if((v = rd16(heal)) != 0xffff){
                wr16(heal, v | 0x8000);
                if(rd16(dmg) != 0xffff) wr16(w + 0xf2, rd16(w + 0xf2) + 1);
                else { wr16(dmg, v | 0x8000); wr16(heal, 0xffff); }
            }
        }
        if(m & rd16(w + 0x3a5a)) wr16(dmg, 0x4000);               /* "errou" */
        if(rd16(dmg) != 0xffff) wr16(w + 0xf0, rd16(w + 0xf0) + 1);
    }
    v = w[0xf0] >= 5;
    mg_c2_show_numbers_single(w, v);
    mg_c2_show_numbers_block(w, v);
    if(rd16(w + 0xf2)){
        for(y = 0x12; y >= 0; y -= 2){
            wr16(w + 0x33d0 + y, rd16(w + 0x33e4 + y));
            n += rd16(w + 0x33d0 + y) != 0xffff;
        }
        mg_c2_show_numbers_single(w, n >= 5);
        mg_c2_show_numbers_block(w, n >= 5);
    }
    memset(w + 0x33d0, 0xff, 40);
}

/* ---- acerto ---- */
/* Escolhe a animacao de esquiva; devolve 0 (nenhuma) ou o tipo + 1. */
uint8_t mg_c2_dodge_pick(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t e = (uint8_t)(y + !(w[0x11a2] & 1)), kinds = w[0x3ce4 + e] | w[0xfe], k;
    if(!kinds) return 0;
    k = (uint8_t)mg_c2_rand_target(w, rom, kinds);
    if(k & 0x40) w[0x3a83] = e;
    if(k & 0x20) w[0x3a82] = e;
    return w[0xaa + (e >> 1)] = (uint8_t)(mg_c2_bit_index(k) + 1u);
}

/* Resistencia do alvo por vigor. Devolve 1 = errou. */
unsigned mg_c2_stamina_check(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t rate = (uint8_t)((w[0x11a8] * (unsigned)w[0x3b55 + y]) >> 8);
    w[0xee] = rate;
    if(mg_c2_rand_below(w, rom, 100) >= rate) return 1;
    w[0xee] = mg_c2_rand(w, rom) & 0x7f;
    return w[0x3b40 + y] >= w[0xee];
}

static unsigned missed(uint8_t *w, const uint8_t *rom, uint8_t y, int animate){
    if(animate && !(w[0x3ee4 + y] & 0x1a) && y < 8 && mg_c2_dodge_pick(w, rom, y) >= 6){
        memset(w + 0x11aa, 0, 4);                         /* protegido: acerta sem estados */
        return 0;
    }
    w[0xb2] |= 2;
    w[0x3a89] = 0;
    if(w[0x341c]) or16(w + 0x3a5a, mask_of(w, y));
    return 1;
}

/* Devolve 1 = errou, 0 = acertou. O original sempre usa a esquiva magica
 * ($3B55), mesmo em golpes fisicos: o carry que escolheria $3B54 ja foi
 * perdido em C2:2324. Os ajustes de C2:234A-2386 nunca sao executados. */
unsigned mg_c2_hit_check(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    uint8_t dodge = w[0x3b55 + y], kind = w[0x11a4], rem;
    w[0xfe] = 0;
    if((w[0xb3] & 0x80) && (w[0x3ee4 + y] & 0x10)){
        if(!(kind & 0x40)) return w[0x11a2] & 1 ? missed(w, rom, y, 1) : 0;
        w[0x3dfc + y] |= 0x10;
    }
    if(!(w[0x11a3] & 2) && (w[0x3ef8 + y] & 0x80)){ or16(w + 0xa6, mask_of(w, y)); return 1; }
    if((w[0x11a2] & 2) && (w[0x3aa1 + y] & 4)) return missed(w, rom, y, 1);
    if((w[0x11a2] & 4) && !((w[0x3ee4 + y] ^ w[0x3c95 + y]) & 0x80)) return missed(w, rom, y, 1);
    if((w[0xb5] == 0 || w[0xb5] == 6) && !w[0x11a9] && w[0x3ec9] == 1 && y < 8){
        if((w[0x3ef9 + y] & 0x40) && mg_c2_rand_bit0(w, rom)){ w[0xfe] = 0x40; return missed(w, rom, y, 1); }
        if(w[0x3a36] | w[0x3a37]){ w[0xfe] = 0x20; return missed(w, rom, y, 1); }
    }
    if(kind & 0x20) return 0;                                                 /* nunca erra */
    if(kind & 0x40){                                                          /* nivel multiplo de N */
        mg_c2_div(w[0x3b18 + y], w[0x11a8], &rem);
        return rem ? missed(w, rom, y, 0) : 0;
    }
    if(kind & 0x10) return mg_c2_stamina_check(w, rom, y) ? missed(w, rom, y, 1) : 0;
    if(has_status(w, y, 0x8040, 0x0210) || (mask_of(w, y) & rd16(w + 0x3a54)) || w[0x11a8] == 0xff) return 0;
    w[0xee] = w[0x11a8];
    if(w[0x11a2] & 1){
        if(w[0x3e4c + y] & 1) return 0;
        if(w[0x3ee5 + y] & 4){                                                /* imagens */
            if(mg_c2_rand(w, rom) < 0x40) w[0x3dfd + y] |= 4;
            return missed(w, rom, y, 0);
        }
    }
    if((w[0x11a2] & 1) && mg_mod_dodge(rom)){                                 /* no original este trecho existe e nunca roda */
        dodge = w[0x3b54 + y];
        if(w[0x3ee4 + x] & 1) w[0xee] >>= 1;                                  /* cego */
        if(w[0x3c58 + y] & 4) w[0xee] >>= 1;
        if(has_status(w, y, 0x2003, 0x0404)) w[0xee] = sat8(w[0xee] + (w[0xee] >> 2) + (w[0xee] >> 1 & 1u));
        if(has_status(w, y, 0x4204, 0x0008)) w[0xee] = (uint8_t)(w[0xee] - (w[0xee] >> 2));
    }
    w[0xee] = (uint8_t)((dodge * (unsigned)w[0xee]) >> 8);
    return mg_c2_rand_below(w, rom, 100) >= w[0xee] ? missed(w, rom, y, 1) : 0;
}

/* ---- protecao de aliados ---- */
void mg_c2_cover_candidate(uint8_t *w, uint8_t x){
    if(!(w[0x3aa0 + x] & 1) || !(w[0x32b9 + x] & 0x80) || !(w[0x3359 + x] & 0x80)) return;
    if(has_status(w, x, 0xa0d2, 0x3210)) return;
    or16(w + 0xa6, mask_of(w, x));
    if(rd16(w + 0x3bf4 + x) < rd16(w + 0xf2)) return;
    wr16(w + 0xf2, rd16(w + 0x3bf4 + x));
    w[0xf4] = x;
}
void mg_c2_cover_assign(uint8_t *w, uint8_t y){
    uint8_t x = w[0xf4];
    if((x & 0x80) || y != w[0xf8]) return;
    w[0xf8] = x;
    w[0xa8] = y;
    wr16(w + 0xa8, rd16(w + 0xa8) >> 1);
    wr16(w + 0xb8, mask_of(w, x));
}
void mg_c2_cover_check(uint8_t *w, uint8_t x){
    uint8_t y, st;
    int i;
    if((w[0xb2] & 2) || !rd16(w + 0xb8)) return;
    w[0xf4] = 0xff;
    w[0xf8] = y = mg_c2_mask_to_actor(w, (uint16_t)rd16(w + 0xb8));
    wr16(w + 0xf2, 0);
    st = w[0x336c + y];
    if(!(st & 0x80)){ mg_c2_cover_candidate(w, st); mg_c2_cover_assign(w, y); }
    if(!(w[0x3ee5 + y] & 2) || (w[0x3ee4 + y] & 0x10) || !(w[0x3359 + y] & 0x80)) return;
    wr16(w + 0xf0, (y < 8 ? 0x000fu : 0x3f00u) & ~(mask_of(w, y) | mask_of(w, x)));
    for(i = 0x12; i >= 0; i -= 2)
        if((w[0x3c58 + i] & 0x40) && (mask_of(w, (uint8_t)i) & rd16(w + 0xf0))) mg_c2_cover_candidate(w, (uint8_t)i);
    if(rd16(w + 0xf2)) mg_c2_cover_assign(w, y);
}

/* ---- estados ---- */
void mg_c2_status_also_remove(uint8_t *w, uint16_t bits){ or16(w + 0xf4, (rd16(w + 0xf8) | rd16(w + 0xfc)) & bits); }
void mg_c2_status_mark_changed(uint8_t *w, uint8_t y){ w[0x3a4a] |= w[0x3018 + y]; }

void mg_c2_status_load(uint8_t *w, uint8_t y){
    unsigned low;
    wr16(w + 0xf4, rd16(w + 0x3dfc + y));
    wr16(w + 0xf6, rd16(w + 0x3e10 + y));
    wr16(w + 0xfc, rd16(w + 0x3dd4 + y) & rd16(w + 0x331c + y));
    wr16(w + 0xfe, rd16(w + 0x3de8 + y) & rd16(w + 0x3330 + y));
    wr16(w + 0xf8, rd16(w + 0x3ee4 + y));
    wr16(w + 0xfa, rd16(w + 0x3ef8 + y));
    w[0xfc] |= w[0xf8] & 0x40;
    low = (rd16(w + 0x3c1c + y) >> 3) >= rd16(w + 0x3bf4 + y);        /* vida <= 1/8 */
    if(low && !(w[0xf9] & 2)) w[0xfd] |= 2;
    if(!low && (w[0xf9] & 2)) w[0xf5] |= 2;
    if((w[0xfc] & 0x80) && (w[0x3e4d + y] & 2)){                      /* morte vira zumbi */
        w[0xfc] = (uint8_t)((w[0xfc] | 2) & 0x7f);
        w[0xf5] |= 1;
    }
    if(w[0x32e0 + y] & 0x80){                                         /* foto para contra-ataques */
        unsigned a = rd16(w + 0xfc), b = rd16(w + 0xfe);
        mg_c2_status_merge(w);
        wr16(w + 0x3e60 + y, rd16(w + 0xfc)); wr16(w + 0x3e74 + y, rd16(w + 0xfe));
        wr16(w + 0xfc, a); wr16(w + 0xfe, b);
    }
}
void mg_c2_status_store(uint8_t *w, uint8_t y){
    unsigned a = rd16(w + 0xfc);
    wr16(w + 0x3ee4 + y, a & 2 ? a & 0x4dfa : a);
    wr16(w + 0x3ef8 + y, rd16(w + 0xfe));
}

static void mark_dead16(uint8_t *w, uint8_t y){ or16(w + 0x3a56, mask_of(w, y)); }
static void stop_action(uint8_t *w, uint8_t y){ w[0x3aa0 + y] &= 0x7f; w[0x3204 + y] |= 0x40; }
static void redraw_commands(uint8_t *w, uint8_t y){ if(y < 8) wr16(w + 0x2f30 + y / 2, rd16(w + 0x2f30 + y / 2) + 1); }
static void petrify(uint8_t *w, uint8_t y){
    mark_dead16(w, y);
    mg_c2_status_also_remove(w, 0xfe15);
    or16(w + 0xf6, (rd16(w + 0xfa) | rd16(w + 0xfe)) & 0x9bff);
    w[0x3e4d + y] &= 0xbf;
    stop_action(w, y);
}

static void on_set1(uint8_t *w, uint8_t y, int bit){
    switch(bit){
        case 1: mg_c2_status_also_remove(w, 0x80); mark_dead16(w, y); mg_c2_status_mark_changed(w, y); break;
        case 4: w[0x2f44] |= w[0x3019 + y]; break;
        case 5: w[0x3204 + y] |= 0x88; redraw_commands(w, y); break;
        case 6: petrify(w, y); break;
        case 7: mg_c2_status_also_remove(w, 0x140); w[0xf4] &= 0x7f; petrify(w, y); break;
        case 8: w[0x3204 + y] |= 0x20; break;
        case 11: w[0x3204 + y] |= 8; break;
        case 13: or16(w + 0x2f53, mask_of(w, y)); mg_c2_status_mark_changed(w, y); break;
        case 14: w[0xf6] |= 2; break;
        case 15: w[0x3cf9 + y] = 0x12; stop_action(w, y); break;
    }
}
static void on_set2(uint8_t *w, uint8_t y, int bit){
    switch(bit){
        case 1: w[0xf5] |= 0x40; break;
        case 2: w[0xf6] |= 8; w[0x3204 + y] |= 4; break;
        case 3: w[0xf6] |= 4; w[0x3204 + y] |= 4; break;
        case 4: w[0x3af1 + y] = 0x12; break;
        case 7: w[0x3f0c + y] = 0x1a; break;
        case 9: w[0x3f0d + y] = 0x22; break;
        case 11: w[0x3204 + y] |= 2; break;
    }
}
static void on_clear1(uint8_t *w, uint8_t y, int bit){
    switch(bit){
        case 1: mg_c2_mark_monster_gone(w, y); mg_c2_status_mark_changed(w, y); break;
        case 4: w[0x2f44] = (uint8_t)(w[0x2f44] & ~w[0x3019 + y]); break;
        case 5: w[0x3204 + y] |= 0x88; redraw_commands(w, y); break;
        case 6: case 7: mg_c2_mark_monster_gone(w, y); w[0x3aa1 + y] |= 0x40; w[0x3204 + y] |= 0x40; break;
        case 8: w[0x3204 + y] |= 0x10; break;
        case 11: w[0x3204 + y] |= 8; break;
        case 13: and16(w + 0x2f53, ~mask_of(w, y)); mg_c2_status_mark_changed(w, y); break;
        case 15: w[0x3aa1 + y] |= 0x40; break;
    }
}
static void on_clear2(uint8_t *w, uint8_t y, int bit){
    switch(bit){
        case 2: case 3: w[0x3204 + y] |= 4; break;
        case 8: redraw_commands(w, y); break;
        case 11: w[0x3204 + y] |= 2; break;
    }
}
static void each_bit(uint8_t *w, uint8_t y, unsigned v, void (*f)(uint8_t *, uint8_t, int)){
    int k;
    if(!v) return;
    for(k = 15; k >= 0; k--) if(v >> k & 1u) f(w, y, k);
    wr16(w + 0xf0, 0);
}
void mg_c2_status_update_all(uint8_t *w){
    int y;
    for(y = 0x12; y >= 0; y -= 2){
        if(!(w[0x3aa0 + y] & 1)) continue;
        mg_c2_status_load(w, (uint8_t)y);
        each_bit(w, (uint8_t)y, rd16(w + 0xfc), on_set1);
        each_bit(w, (uint8_t)y, rd16(w + 0xfe), on_set2);
        and16(w + 0xf4, rd16(w + 0x331c + y));
        each_bit(w, (uint8_t)y, rd16(w + 0xf4), on_clear1);
        and16(w + 0xf6, rd16(w + 0x3330 + y));
        each_bit(w, (uint8_t)y, rd16(w + 0xf6), on_clear2);
        mg_c2_status_merge(w);
        mg_c2_status_store(w, (uint8_t)y);
        mg_c2_status_reset(w, (uint8_t)y);
    }
}

/* Agenda os estados do ataque; $3A48 marca o alvo que nao aceita nenhum. */
void mg_c2_status_attack(uint8_t *w, uint8_t y){
    unsigned add, add2, rem, rem2;
    wr16(w + 0xf8, rd16(w + 0x3ee4 + y));
    wr16(w + 0xfa, rd16(w + 0x3ef8 + y));
    mg_c2_status_plan(w);
    if(!(w[0xb3] & 0x80)) w[0xf4] &= 0xef;
    if((w[0x3c95 + y] & 0x80) && (w[0x11a2] & 8) && (w[0x11a4] & 4) && (w[0x11aa] & 0x82)) w[0xfc] |= 0x80;
    add = rd16(w + 0xfc); add2 = rd16(w + 0xfe); rem = rd16(w + 0xf4); rem2 = rd16(w + 0xf6);
    or16(w + 0x3dd4 + y, add); or16(w + 0x3de8 + y, add2);
    or16(w + 0x3dfc + y, rem); or16(w + 0x3e10 + y, rem2);
    if(!(w[0x11a7] & 1)) return;
    if(((add | rem) & rd16(w + 0x331c + y)) || ((add2 | rem2) & rd16(w + 0x3330 + y))) return;
    wr16(w + 0x3a48, mask_of(w, y));
    or16(w + 0x3a5a, mask_of(w, y));
}

void mg_c2_menu_magic(uint8_t *w, const uint8_t *rom, uint8_t attack){
    unsigned hp;
    mg_c2_attack_load(w, rom, attack);
    if(!(w[0x11a4] & 0x80)){ mg_c2_damage_magic(w); return; }
    w[0xe8] = w[0x11a6];
    hp = mg_c2_max_points(w, (uint16_t)rd16(w + 0x11b2));
    wr16(w + 0x11b0, mg_c2_ratio16(w, (uint16_t)(hp >= 10000 ? 9999 : hp)));
}

/* ---- preparo da batalha ---- */
void mg_c2_actors_clear(uint8_t *w){
    memset(w + 0x3ee4, 0, 0x60);
    memset(w + 0x3ed4, 0xff, 0x10);
    w[0x3f28] = w[0x3f24] = 0x12;
}
void mg_c2_gfx_queue_clear(uint8_t *w){
    w[0x3a72] = w[0x3a70] = 0;
    wr16(w + 0x3a32, 0); wr16(w + 0x3a34, 0); wr16(w + 0x3a30, 0); wr16(w + 0x3a4e, 0);
}

/* Ordem inicial: cada ator recebe um lugar sorteado de 0 a 9, sem repetir. */
void mg_c2_gauges_init(uint8_t *w, const uint8_t *rom){
    int y;
    uint8_t absent = 0;
    for(y = 0x12; y >= 0; y -= 2) if(!(w[0x3aa0 + y] & 1)) absent = (uint8_t)(absent + 0x10);
    w[0xf3] = absent;
    wr16(w + 0xf0, 0x3ff);
    for(y = 0x12; y >= 0; y -= 2){
        unsigned bit = mg_c2_rand_target(w, rom, (uint16_t)rd16(w + 0xf0)), v, carry, ally;
        uint8_t type = w[0x201f], first = w[0xb0] & 0x40;
        and16(w + 0xf0, ~bit);
        w[0xf2] = (uint8_t)(bit_index16(bit) << 3);
        if(w[0x3219 + y] != 0xff || w[0x3ee1] != 0xff) continue;
        ally = !(w[0x3018 + y] & w[0x3a40]) && y < 8;
        if(ally){
            if(first) continue;
            carry = w[0xb0] >> 7;
            if(!((type - 1u) & 0x80)){
                if(type == 3) continue;
                v = w[0xf2];
                goto store;
            }
        } else {
            if(first || type == 3){ v = 1; goto store; }
            carry = type >= 3;
        }
        v = mg_c2_rand_below(w, rom, w[0x3b19 + y]) + w[0x3b19 + y] + carry;
        if(v < 256) v += w[0xf2];
        if(v < 256) v += w[0xf3];
store:
        w[0x3219 + y] = sat8(v + 1);
    }
}

void mg_c2_immunity_fix(uint8_t *w, uint8_t x){
    uint8_t flags = w[0x3aa1 + x] & 0xfb, allow = w[0x331c + x];
    if(!(allow & 0x80)){ allow |= 0x80; flags |= 4; }                 /* imune a morte instantanea */
    w[0x3aa1 + x] = flags;
    w[0x331c + x] = w[0x3bcd + x] & 8 ? allow & 0xfb : allow;
}
void mg_c2_immunity_update(uint8_t *w, uint8_t x){
    unsigned v;
    if(w[0x3c6d + x] & 1) w[0x3331 + x] &= 0x7f;
    if(w[0x3ebb] & 4) w[0x3331 + x] &= 0xf7;
    v = w[0x331d + x] | (unsigned)w[0x3330 + x] << 8;
    wr16(w + 0xee, v);
    v &= ~(rd16(w + 0x3c6c + x) & 0xee78u);
    if((v & 0x240) != 0x240) v &= 0xfdbf;
    if((v & 0xc00) != 0xc00) v &= 0xf3ff;
    w[0x331d + x] = (uint8_t)v;
    w[0x3330 + x] = (uint8_t)(v >> 8);
}
void mg_c2_immunity_update_all(uint8_t *w){ int x; for(x = 0x12; x >= 0; x -= 2) mg_c2_immunity_update(w, (uint8_t)x); }

unsigned mg_c2_first_strike(uint8_t *w, uint8_t x){
    if(!(w[0x3c80 + x] & 2) || !(w[0x3aa0 + x] & 1)) return 0;
    w[0x3aa0 + x] |= 8;
    w[0x3219 + x] = 0;
    w[0x3ab5 + x] = 0xff;
    mg_c2_queue_prepare(w, x);
    return 1;
}

/* Fraquezas, estados fixos e ataque especial de um registro de inimigo. */
void mg_c2_monster_traits(uint8_t *w, const uint8_t *rom, uint16_t offset, uint8_t y){
    const uint8_t *m = rom + MONSTERS + offset;
    unsigned v = rd16(m + 0x1d);
    w[0x322d + y] = m[0x1f];
    w[0x3be0 + y] |= m[0x19];
    w[0x3330 + y] = (uint8_t)(w[0x3330 + y] & ~m[0x16]);
    wr16(w + 0x3dd4 + y, rd16(m + 0x1b));
    wr16(w + 0x3de8 + y, (v | (v & 1) << 15) & 0x84fe);
    if(v & 0x100) w[0x3c58 + y] |= 0x40;
    or16(w + 0x3c6c + y, rd16(m + 0x1c));
    and16(w + 0x331c + y, ~rd16(m + 0x14));
    or16(w + 0x3bcc + y, rd16(m + 0x17));
    wr16(w + 0x3c94 + y, rd16(m + 0x11));
}
void mg_c2_rage_set(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t id = w[0x33a8 + y];
    w[0x3c81 + y] = rom[MONSTERS + 0x37c0u + id];
    w[0x3ca8 + y] = w[0x3ca9 + y] = rom[MONSTERS + 0x1au + 32u * id];
    mg_c2_monster_traits(w, rom, (uint16_t)(32u * id), y);
}

void mg_c2_character_load(uint8_t *w, uint8_t x){
    uint8_t *c = w + 0x1600 + rd16(w + 0x3010 + x), st, relic;
    unsigned hp, mp;
    wr16(w + 0x3bf4 + x, rd16(c + 9));
    wr16(w + 0x3c08 + x, rd16(c + 13));
    hp = mg_c2_max_points(w, (uint16_t)rd16(c + 11));
    wr16(w + 0x3c1c + x, hp >= 10000 ? 9999 : hp);
    mp = mg_c2_max_points(w, (uint16_t)rd16(c + 15));
    wr16(w + 0x3c30 + x, mp >= 1000 ? 999 : mp);
    if(mask_of(w, x) & rd16(w + 0xb8)){                               /* entra curado */
        wr16(w + 0x3bf4 + x, rd16(w + 0x3c1c + x));
        wr16(w + 0x3c08 + x, rd16(w + 0x3c30 + x));
        c[0x14] &= 0x2d;
    }
    w[0x3dd5 + x] = w[0x3c6c + x];
    relic = w[0x3c6d + x];
    if(w[0x3c6c + x] & 1) w[0x3204 + x] &= 0xef;
    w[0x3dd4 + x] = c[0x14];
    if(c[0x14] & 8){ w[0x3f20] = 0x1d; w[0x3f21] = 0x83; }            /* armadura Magitek */
    st = c[0x15] & 0xc0;
    if(relic & 1) st |= 0x80;
    w[0x3de8 + x] = relic & 0xfe;
    w[0x3de9 + x] = st;
    w[0x3b18 + x] = c[8];
}

/* Copia o resultado de mg_c2_equip_update ($11A0-$11DF) para a batalha. */
void mg_c2_equip_to_battle(uint8_t *w, uint8_t x){
    static const uint16_t words[][2] = {
        {0x3b68,0xac},{0x3b7c,0xae},{0x3d34,0xb4},{0x3b90,0xb0},{0x3bb8,0xba},{0x3bcc,0xb6},
        {0x3be0,0xb8},{0x3cbc,0xbe},{0x3ca8,0xc6},{0x3cd0,0xca},{0x3ce4,0xd0}};
    uint8_t *e = w + 0x1100;
    unsigned i;
    if(e[0xc9] == 0x9f) w[0x2eae + ((x * 16u) & 255u)] = 0x0a;         /* Moogle Suit */
    w[0x2e6e + x / 2] = e[0xd8] & 0x10;
    w[0x3b2c + x] = sat8(e[0xa6] * 2u);
    w[0x3b2d + x] = w[0x3b19 + x] = e[0xa4];
    w[0x3b40 + x] = e[0xa2];
    w[0x3b41 + x] = e[0xa0];
    w[0x3b54 + x] = mg_c2_evade_convert(e[0xa8]);
    w[0x3b55 + x] = mg_c2_evade_convert(e[0xaa]);
    e[0xd8] = (uint8_t)(e[0xd8] & ~e[0xcf]);
    w[0x3c6c + x] = e[0xbc];
    w[0x3c6d + x] = e[0xd4];
    w[0x3d71 + x] = e[0xdc];
    w[0x3c95 + x] = (e[0xd9] & 0x80) | 0x10;
    w[0x3a6d] |= e[0xd6];
    w[0x3c44 + x] = (e[0xd5] & 0x7f) | (e[0xd6] & 0x80);
    w[0x3c45 + x] = e[0xd7];
    for(i = 0; i < sizeof words / sizeof *words; i++) wr16(w + words[i][0] + x, rd16(e + words[i][1]));
    if(!(e[0xd8] & 8)) and16(e + 0xda, 0xbfbf);
    wr16(w + 0x3ba4 + x, rd16(e + 0xda));
    wr16(w + 0x331c + x, ~rd16(e + 0xd2));
    wr16(w + 0x3c58 + x, rd16(e + 0xd8));
    w[0x3a21 + x] = (uint8_t)((w[0x3a21 + x] & 0x7f) | (e[0xd8] & 0x20 ? 0x80 : 0));
    mg_c2_immunity_fix(w, x);
}

/* ---- equipamento ---- */
uint8_t mg_c2_hp_boost_bits(const uint8_t *w, uint8_t bit){
    if(w[0x11d5] & bit) return 0x80;
    if(w[0x11d5] & (bit >> 1)) return 0x40;
    if(w[0x11d5] & (uint8_t)((bit >> 1) << 2)) return 0xc0;
    return 0;
}

void mg_c2_equip_item(uint8_t *w, const uint8_t *rom, uint8_t item, uint8_t slot){
    const uint8_t *t = rom + ITEMS + 30u * item;
    unsigned v = rd16(t + 0x10), n;
    uint8_t power = t[0x14], extra = t[0x1b];
    int y;
    w[0x11df] |= t[5];
    or16(w + 0x11d2, rd16(t + 6)); or16(w + 0x11d4, rd16(t + 8));
    or16(w + 0x11d6, rd16(t + 10)); or16(w + 0x11d8, rd16(t + 12));
    for(y = 6; y >= 0; y -= 2, v >>= 4){                              /* quatro atributos, -7..+7 */
        n = v & 7;
        wr16(w + 0x11a0 + y, rd16(w + 0x11a0 + y) + (v & 8 ? 0u - n : n));
    }
    wr16(w + 0x11a8, rd16(w + 0x11a8) + rd16(rom + 0x21105u + 2u * (t[0x1a] & 15)));
    wr16(w + 0x11aa, rd16(w + 0x11aa) + rd16(rom + 0x21105u + 2u * (t[0x1a] >> 4)));
    if(!((w[0xfe] ^ (t[2] & 0x40 ? 0 : 0x20)) & 0x20)) power = 1;     /* so vale (ou nao) como imp */
    w[0xfd] = power;
    if((t[0] & 7) != 1){
        w[0x11bc] |= t[0x19];
        w[0x11b8] |= t[0x18]; w[0x11b9] |= t[0x0f];
        or16(w + 0x11b6, rd16(t + 0x16));
        w[0x11ba] = sat8(w[0x11ba] + power);
        w[0x11bb] = sat8(w[0x11bb] + t[0x15]);
    } else if(slot < 2){
        w[0xff] = slot ? 2 : 4;
        if(w[0x11c6 + slot] == 0xff) w[0xff] = (uint8_t)(w[0xff] << 2);
        w[0x11ce] |= w[0xff];
        w[0x11b2 + slot] = t[0x16];
        w[0x11b0 + slot] = t[0x0f];
        w[0x11ac + slot] = sat8(w[0x11ac + slot] + power);
        w[0x11ae + slot] = t[0x15];
        w[0x11b4 + slot] = t[0x12];
        w[0x11da + slot] = t[0x13];
    } else w[0xff] = 2;
    if(w[0x11d5] & 2){                                                /* o segundo igual soma */
        if(!(w[0x11d7] & 2)) w[0x11d5] &= 0xfd;
        w[0x11d7] |= 2;
    }
    w[0x11be + slot] = extra;
    if(extra & 4) w[0x11d0] |= (uint8_t)(1u << (extra & 3));
    if(extra & 8) w[0x11d1] |= (uint8_t)(1u << (extra & 3));
}

void mg_c2_equip_update(uint8_t *w, const uint8_t *rom, uint8_t character){
    uint8_t *c = w + 0x15db + 37u * (uint8_t)(character + 1);   /* 255 cai antes da tabela */
    const uint8_t *t = rom + 0x2d7caau + 22u * c[0];
    int i;
    memset(w + 0x11a0, 0, 0x3f);
    w[0x11ac] = w[0x11ad] = t[0];
    w[0x11ba] = t[1]; w[0x11bb] = t[2];
    w[0x11a8] = t[3]; w[0x11aa] = t[4];
    w[0x11dc] = (uint8_t)((~t[11] & 3) + 2);
    for(i = 0; i < 4; i++) w[0x11a6 - 2 * i] = c[0x1a + i];
    w[0xfe] = c[0x14];
    if(mg_mod_espers(rom)) mg_mod_esper_sheet(w, rom, (unsigned)(c - w));
    for(i = 5; i >= 0; i--){
        w[0x11c6 + i] = c[0x1f + i];
        mg_c2_equip_item(w, rom, c[0x1f + i], (uint8_t)i);
    }
    c[0x10] = (c[0x10] & 0x3f) | mg_c2_hp_boost_bits(w, 0x40);
    w[0xff] = c[0x0c] & 0x3f;
    c[0x0c] = w[0xff] | mg_c2_hp_boost_bits(w, 8);
    for(i = 10; i >= 0; i -= 2) if(w[0x11a1 + i]) w[0x11a0 + i] = w[0x11a1 + i] & 0x80 ? 0 : 0xff;
    switch(w[0x11ce] >> 1){                                           /* combinacao das duas maos */
        case 1: case 4: w[0x11da] &= 0xbf; w[0x11db] &= 0xbf; w[0x11ac] = 0; break;
        case 2: case 8: case 12: w[0x11da] &= 0xbf; w[0x11db] &= 0xbf; w[0x11ad] = 0; break;
        case 3: w[0x11cf] |= 0x10; w[0x11da] &= 0xbf; w[0x11db] &= 0xbf; break;
        case 6: w[0x11ad] = 0; break;
        case 9: w[0x11ac] = 0; break;
    }
    if(w[0x11d7] & 0x80) wr16(w + 0x11a6, rd16(w + 0x11a6) + (rd16(w + 0x11a6) >> 1));
}

/* ---- atacante ---- */
/* `left` e o carry de entrada: 1 = segunda mao. */
void mg_c2_attacker_weapon(uint8_t *w, uint8_t x, unsigned left){
    unsigned h = x + (left ? 1u : 0u);
    w[0x11ae] = w[0x3b2c + x];
    mg_c2_attacker_level(w, x);
    if(w[0x3c45 + x] & 0x10) w[0x11a4] |= 0x20;
    if(w[0xb6] == 0xef && !(w[0x3ee4 + x] & 0x20)) w[0x3412] = 6;
    w[0xb6] = (uint8_t)(w[0xb6] >> 1 | (left ? 0x80 : 0));
    w[0x11a6] = w[0x3b68 + h];
    w[0xb3] |= 0x62;
    w[0xb3] = (uint8_t)(w[0xb3] & ~((w[0x3ba4 + h] & 0x60) ^ 0x20));
    w[0x11a1] = w[0x3b90 + h];
    w[0x11a8] = w[0x3b7c + h];
    w[0x3a89] = w[0x3d34 + h];
    w[0x11a9] = (w[0x3cbc + h] & 0xf0) >> 3;
    w[0xb7] = (uint8_t)(w[0x3ca8 + h] + 1);
    if(w[0x3c58 + x] & 1){
        w[0x11a4] |= 0x20; w[0xba] |= 0x40; w[0xb2] |= 2; w[0x3a89] = 0;
    }
    if(w[0x11a6] && x >= 8 && (w[0x3ee4 + x] & 0x20) && !(w[0x3c95 + x] & 0x40)) w[0x11a6] = 1;
}

/* Aqui o original chama o sorteio com X em 16 bits: $BF entra no indice. */
static uint8_t rand_wide(uint8_t *w, const uint8_t *rom){ w[0xbe]++; return rom[0xfd00u + rd16(w + 0xbe)]; }

static void tool_effect(uint8_t *w, const uint8_t *rom, unsigned tool){
    switch(tool){
        case 0: w[0x11ab] = 0x20; break;
        case 3:
            if(!(rand_wide(w, rom) & 3)){                            /* serra: golpe fatal, 1 em 4 */
                w[0xb6] = 8; w[0x11a6] = 0; w[0x11aa] |= 0x80; w[0x11a4] = 0x10; w[0x11a2] |= 2;
            }
            w[0x11a2] |= 0x20; break;
        case 4: w[0x11a9] = 0xac; break;
        case 5: w[0x11a2] |= 0x20; break;
        case 6: w[0x11a9] = 0xae; break;
        case 7: w[0x11a2] |= 0x40; break;
    }
}
void mg_c2_item_effect(uint8_t *w, const uint8_t *rom, uint8_t item, uint8_t x, unsigned thrown){
    const uint8_t *t = rom + ITEMS + 30u * item;
    uint8_t f = t[0x13];
    memset(w + 0x11a0, 0, 16);
    w[0x11a2] = 0x21; w[0x11a3] = 0x22; w[0x11a4] = 0x20;
    if(thrown){ w[0x11ae] = w[0x3b2c + x]; mg_c2_attacker_level(w, x); }
    w[0x11a6] = t[0x14];
    w[0x11a1] = t[0x0f];
    if(!thrown){
        w[0x11a2] = 0x20;
        if(!(t[0x1b] & 0x80)) w[0x11a9] = (uint8_t)(t[0x1b] * 2 + 0x90);
        memcpy(w + 0x11aa, t + 0x15, 4);
        if(f & 0x80) w[0x11a4] |= 0x80;
        if(f & 0x20) w[0x11a4] |= 4;
        if(f & 0x10) w[0x11a3] |= 0x80;
        if(f & 0x18) w[0x11a4] |= 1;
        if(f & 2) w[0x11a2] |= 8;
        if(w[0x11aa] & 0x80) w[0x11a2] |= 0x0c;
        w[0xfe] = (uint8_t)(f << 7);
    }
    if(item == 0xae) w[0x11aa] |= 0x10;
    else if(item == 0xaf) w[0x11ab] |= 4;
    if(!(t[0] & 7)){
        w[0x11a2] &= 0xdf; w[0x11a4] &= 0xdf;
        w[0x11a8] = t[0x15];
        tool_effect(w, rom, (item - 0xa3u) & 7u);
    }
}

/* ---- alvos ---- */
static void target_attack(uint8_t *w, const uint8_t *rom, uint8_t attack){            /* C2:2754 */
    uint8_t t;
    mg_c2_attack_load(w, rom, attack);
    if(w[0xbb] == 0xff) w[0xbb] = w[0x11a0];
    t = w[0x11a2];
    w[0xba] |= (uint8_t)((t & 4) << 1 | (t & 0x10) << 2 | (t & 0x80));
}
static uint8_t target_item(uint8_t *w, const uint8_t *rom, uint8_t item){             /* C2:271A */
    const uint8_t *t = rom + ITEMS + 30u * item;
    w[0x3411] = item;
    w[0xbb] = t[0x0e];
    if(!(t[0x15] & 0xc2)) w[0xba] &= 0xf7;
    return t[0x12];
}
/* $BA = regras de alvo do comando, $BB = tipo de alvo. */
void mg_c2_target_rules(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t attack){
    unsigned kind = 0, i;
    w[0xba] = 0;
    w[0xbb] = 0x40;
    if(command < 0x1e){
        uint8_t t = rom[0x2278au + command];
        w[0xba] = (uint8_t)((t & 0xe1) | (t & 0x18) >> 1);
        w[0xbb] = rom[0x0ffe01u + 2u * command];
        kind = (t & 6) >> 1;
    }
    if(kind == 0){ target_attack(w, rom, 0xee); return; }
    if(kind == 1){                                                     /* item; pode conjurar */
        uint8_t spell = target_item(w, rom, attack);
        if(attack >= 0xe6) return;
        if(!(spell & 0x80)) w[0xb1] |= 0x10;
        attack = spell & 0x3f;
    }
    if(kind == 3){                                                     /* ferramentas que sao magias */
        for(i = 5; i--;) if(attack == rom[0x22778u + i]) break;
        if(i == ~0u){ target_item(w, rom, attack); return; }
        attack = (uint8_t)(attack - rom[0x2277du + i]);
    }
    w[0x3410] = attack;
    target_attack(w, rom, attack);
}

void mg_c2_targets_allowed(uint8_t *w){
    unsigned m = w[0x3403] | (unsigned)w[0x2f46] << 8;
    and16(w + 0xb8, m & rd16(w + 0x3a78) & rd16(w + 0x3408));
    if(w[0x341b] & 0x80) and16(w + 0xb8, ~rd16(w + 0x3f2c));
}
void mg_c2_targets_filter(uint8_t *w, uint8_t x){
    if(w[0x3a46] & 2){ w[0x3a46] &= 0xfd; return; }
    mg_c2_targets_allowed(w);
    if(w[0xba] & 0x80) w[0xb8] = 0;
    if(w[0xba] & 1) and16(w + 0xb8, ~mask_of(w, x));
}
/* Lado padrao: bit 7 = inimigos, bit 6 = os dois lados. */
void mg_c2_targets_default(uint8_t *w, uint8_t x){
    uint8_t side = x >= 8 ? 0x80 : 0;
    if(w[0xba] & 0x10) side ^= 0x80;
    else {
        if(!(w[0x3395 + x] & 0x80)) side ^= 0x80;
        if(w[0x3018 + x] & w[0x3a40]) side ^= 0x80;
        if((w[0xbb] & 0x0c) == 4) side |= 0x40;
        side ^= (uint8_t)((w[0xbb] & 0x40) << 1);
        if(w[0x3ee4 + x] & 2) side |= 0x40;
        if(w[0x3ee5 + x] & 0x20) side ^= 0x80;
    }
    w[0xb8] = w[0xb9] = 0;
    if(side & 0xc0){ w[0xb9] = 0x3f; w[0xb8] = w[0x3a40]; }
    if((side & 0x40) || !(side & 0x80)) w[0xb8] |= 0x0f ^ w[0x3a40];
}
/* Em ataque pelos lados so um dos grupos pode ser atingido de uma vez. */
static void one_side(uint8_t *w, const uint8_t *rom, unsigned own, uint8_t a, uint8_t b, uint8_t *t){
    if(own < 256){ *t = (uint8_t)(*t & ~(own & a ? b : a)); return; }
    if((*t & a) && (*t & b)) *t = (uint8_t)(*t & ~(mg_c2_rand_bit0(w, rom) ? a : b));
}
void mg_c2_targets_split(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t kind = w[0xbb] & 0x0c;
    if(w[0xba] & 0x10){
        if((w[0xba] & 2) && !(w[0x3ee5 + x] & 0x20) && !mg_c2_rand_bit0(w, rom)){
            unsigned m = mask_of(w, (uint8_t)(w[0x2c5f + w[0x3a32]] * 2));
            if(m & rd16(w + 0xb8)) wr16(w + 0xb8, m);
        }
        return;
    }
    if(!(kind & 4)){
        if(w[0x201f] == 2) one_side(w, rom, x >= 8 ? w[0x3019 + x] : 256u, w[0x2eac], w[0x2ead], w + 0xb9);
        if(w[0x201f] == 3) one_side(w, rom, x < 8 ? w[0x3018 + x] : 256u, 0x03, 0x0c, w + 0xb8);
    }
    if(kind != 4 && w[0xb8] && w[0xb9]) w[0xb8 + (mg_c2_rand(w, rom) & 1)] = 0;
}
void mg_c2_targets_choose(uint8_t *w, const uint8_t *rom, uint8_t x){
    int fresh;
    if(w[0xbb] == 2){ wr16(w + 0xb8, mask_of(w, x)); return; }
    mg_c2_targets_filter(w, x);
    fresh = w[0xba] & 0x40;
    if(!fresh){
        if(!(w[0xba] & 8)) mg_c2_targets_present(w);
        if(rd16(w + 0xb8)){
            if(w[0xbb] & 0x2c) return;
            goto single;
        }
        fresh = !(w[0xba] & 4);
    }
    if(fresh){
        mg_c2_targets_default(w, x);
        mg_c2_targets_filter(w, x);
        if(!(w[0xba] & 8)) mg_c2_targets_present(w);
    }
    mg_c2_targets_split(w, rom, x);
    if((w[0xba] & 0x20) && !rd16(w + 0xb8)) wr16(w + 0xb8, rd16(w + 0x3a4e));
    if((w[0xbb] & 0x0c) || ((w[0xbb] & 0x20) && mg_c2_rand_bit0(w, rom))) return;
single:
    wr16(w + 0xb8, mg_c2_rand_target(w, rom, (uint16_t)rd16(w + 0xb8)));
}

/* ---- comandos e turnos ---- */
void mg_c2_command_delay(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t command, uint8_t attack){
    unsigned v;
    w[0x3a7a] = command;
    w[0x3a7b] = attack;
    if(command >= 0x1e) return;
    v = w[0x322c + x] + rom[0x2067bu + command];
    w[0x322c + x] = (uint8_t)(v > 254 ? 254 : v);
    mg_c2_target_rules(w, rom, command, attack);
    w[0xba] &= 0xfb;
    if(rd16(w + 0xb8)) return;
    wr16(w + 0x3a4e, 0);
    mg_c2_targets_choose(w, rom, x);
}
/* Comando e magia que correspondem a um numero de ataque (byte baixo/alto). */
uint16_t mg_c2_attack_command(const uint8_t *rom, uint8_t attack){
    int i;
    for(i = 10; i >= 0; i--) if(attack >= rom[0x21dd8u + i]) return (uint16_t)(rom[0x21de3u + i] | attack << 8);
    return (uint16_t)(2 | attack << 8);
}
uint16_t mg_c2_roulette_fix(uint16_t a){ return a == 0x8c0c ? 0x8c1e : a; }

uint8_t mg_c2_rand_known(uint8_t *w, const uint8_t *rom, uint8_t start, uint8_t known){
    uint8_t skip = mg_c2_rand_below(w, rom, known), y = start, v;
    unsigned base = rd16(w + 0xee);
    do {
        v = w[base + y];
        if(v != 0xff && (--skip & 0x80)) return v;
        y = (uint8_t)(y - 4);
    } while(y);
    return 0;
}
uint8_t mg_c2_rand_blitz(uint8_t *w, const uint8_t *rom){
    return (uint8_t)(mg_c2_bit_index((uint8_t)mg_c2_rand_target(w, rom, w[0x1d28])) + 0x5d);
}
uint8_t mg_c2_rand_tool(uint8_t *w, const uint8_t *rom){
    return (uint8_t)(mg_c2_bit_index((uint8_t)mg_c2_rand_target(w, rom, w[0x3a9b])) + 0xa3);
}
uint8_t mg_c2_rand_magitek(uint8_t *w, const uint8_t *rom){ return (uint8_t)(mg_c2_rand_below(w, rom, 3) + 0x83); }
uint8_t mg_c2_rand_dance(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t r;
    int i;
    if(w[0x32e1 + y] == 0xff) w[0x32e1 + y] = mg_c2_bit_index((uint8_t)mg_c2_rand_target(w, rom, w[0x1d4c]));
    w[0xee] = (uint8_t)(w[0x32e1 + y] << 2);
    r = mg_c2_rand(w, rom);
    for(i = 2; i >= 0; i--) if(r < rom[0x205ceu + i]) w[0xee]++;
    return rom[0x0ffe80u + w[0xee]];
}
uint8_t mg_c2_rand_rage(uint8_t *w, const uint8_t *rom, uint8_t y){
    uint8_t id = w[0x33a8 + y];
    unsigned i;
    w[0x33a9 + y] = 0;
    if(id == 0xff){
        w[0x33a8 + y] = 0;
        w[0xee] = (uint8_t)(mg_c2_rand_below(w, rom, w[0x3a9a]) + 1);
        for(i = 0; i < 256; i++){
            id = w[0x257e + i];
            if(id == 0xff) break;
            if(!--w[0xee]){ w[0x33a8 + y] = id; break; }
        }
    }
    return rom[MONSTERS + 0x4600u + 2u * id + mg_c2_rand_bit0(w, rom)];
}

void mg_c2_mimic_save(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t command = w[0x3a7c];
    uint8_t *slot = w + 0x3f24;
    if(x >= 8 || command >= 0x1e || !(rom[0x0ffe00u + 2u * command] & 2)) return;
    w[0x3f28] = 0x12;
    if(command != 0x17){ w[0x3f24] = 0x12; slot = w + 0x3f20; }
    wr16(slot, rd16(w + 0x3a7c));
    wr16(slot + 2, rd16(w + 0x3a30));
}
void mg_c2_control_check(uint8_t *w, uint8_t x){
    if(!has_status(w, x, 0xb0c2, 0x0311)) return;
    w[0x32b8 + x] |= 0x80;
    w[0x32b9 + x] |= 0x80;
}
void mg_c2_jump_landed(uint8_t *w, uint8_t x){
    if(!(mask_of(w, x) & rd16(w + 0x3f2c))) return;
    mg_c2_revive_status(w, x);
    w[0x3205 + x] &= 0xfb;
}
void mg_c2_reraise(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t status4){
    w[0x3ef9 + x] = status4 & 0xfb;
    w[0x2f2f] = (uint8_t)(w[0x2f2f] & ~w[0x3019 + x]);
    w[0xb8] = 0x30;
    mg_c2_action_immediate(w, rom, 0x26, x);
}
/* Desfaz os lacos de um ator que caiu: engolido, amor, encanto e palco. */
void mg_c2_links_release(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t v;
    if(x == w[0x33f9]){
        w[0xb9] = w[0x3019 + w[0x33f8]];
        w[0xb8] = 4; mg_c2_action_immediate(w, rom, 0x24, 0);
        w[0xb8] = 2; mg_c2_action_immediate(w, rom, 0x24, 8);
        w[0x33f8] = w[0x33f9] = 0xff;
    }
    if(!((v = w[0x336c + x]) & 0x80)) mg_c2_love_release(w, x, v);
    if(!((v = w[0x336d + x]) & 0x80)) mg_c2_love_release(w, v, x);
    if(!((v = w[0x3394 + x]) & 0x80)) mg_c2_charm_release(w, x, v);
    if(!((v = w[0x3395 + x]) & 0x80)) mg_c2_charm_release(w, v, x);
    if(x == w[0x3404]) w[0x3404] = w[0x3402] = 0xff;
}

void mg_c2_turn_cancel(uint8_t *w, uint8_t x){
    uint8_t keep = 0xf9;
    if(!(w[0x3ef9 + x] & 0x20) && !(w[0x3018 + x] & w[0x2f4c]) && (w[0x3aa0 + x] & 0x80)){
        keep = 0x79;
        mg_c2_queue_prepare(w, x);
    }
    mg_c2_flag0_clear(w, x, keep);
    if(x < 8){ w[0x10] = x >> 1; gfx_exec(w, 3); }
}
void mg_c2_turn_reset(uint8_t *w, uint8_t x){
    and16(w + 0x3aa0 + x, 0xbfd3);
    w[0x3219 + x] = 1;
    mg_c2_turn_cancel(w, x);
}
void mg_c2_turn_menu(uint8_t *w, uint8_t x){
    if(x >= 8){ mg_c2_queue_prepare(w, x); return; }
    if(!(w[0x3205 + x] & 0x80) || (w[0xb1] & 0x80)) return;
    mg_c2_flag0_set(w, x, 4);
    w[0x10] = (uint8_t)(x >> 1 | (w[0x3e4d + x] & 1) << 7);
    gfx_exec(w, 2);
}
void mg_c2_turn_release(uint8_t *w, uint8_t x){
    mg_c2_flag0_set(w, x, 0x50);
    if(!(w[0x3404] & 0x80) && x != w[0x3404]) return;
    if((w[0x3ee4 + x] & 0xc0) || (w[0x3ef8 + x] & 0x10)) return;
    mg_c2_flag0_clear(w, x, 0xef);
    if(!(w[0x32b9 + x] & 0x80) || (w[0x3ee5 + x] & 0x80) || (w[0x3ef9 + x] & 2) || !(w[0x3359 + x] & 0x80)) return;
    mg_c2_flag0_clear(w, x, 0xbf);
    if(!(w[0x3aa1 + x] & 0x80)) return;
    w[0x3aa1 + x] &= 0x7f;
    if(w[0x32cc + x] == 0xff) return;
    if(w[0x3aa1 + x] & 1) mg_c2_queue_execute(w, x);
    else mg_c2_queue_prepare(w, x);
}
void mg_c2_turn_check(uint8_t *w, uint8_t x){
    if(x >= 8 || w[0x3ed8 + x] == 0x0d || !(w[0x3255 + x] & 0x80) || w[0x3a97]) return;
    w[0xee] = x == w[0x3404] ? 0x8a : 2;
    mg_c2_flag0_set(w, x, w[0xee]);
    if((w[0x3018 + x] & w[0x2f4c]) || !(w[0x3359 + x] & w[0x3395 + x] & 0x80) || has_status(w, x, 0xb0c2, 0x2101)){
        mg_c2_turn_cancel(w, x);
        return;
    }
    if(!(w[0x3aa0 + x] & 0x80) || !(w[0x32cc + x] & 0x80)) return;
    w[0x3aa0 + x] |= 8;
    mg_c2_turn_menu(w, x);
}
void mg_c2_escape_queue(uint8_t *w, const uint8_t *rom, uint8_t x){
    if(!w[0x2f45] || !w[0x3a38] || w[0x3a97] || (w[0xb0] & 4)) return;
    w[0xb0] |= 4;
    mg_c2_action_immediate(w, rom, 0x2a, x);
}
/* Avanca a barra de tempo; quando transborda, o ator pode agir. */
void mg_c2_gauge_tick(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned v = rd16(w + 0x3218 + x) + rd16(w + 0x3ac8 + x);
    wr16(w + 0x3218 + x, v);
    if(v < 0x10000) return;
    if(x < 8) mg_c2_escape_queue(w, rom, x);
    w[0x3219 + x] = 0;
    w[0x3ab5 + x] = 0;
    w[0x322c + x] = 0xff;
    if(!(w[0x3aa0 + x] & 8)){
        mg_c2_flag0_set(w, x, 8);
        if(!(w[0x3aa0 + x] & 2)){ mg_c2_queue_prepare(w, x); return; }
    }
    mg_c2_flag0_set(w, x, 0x80);
    mg_c2_turn_menu(w, x);
}
void mg_c2_morph_tick(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned v = rd16(w + 0x3f30), d = rd16(w + 0x3f32);
    wr16(w + 0x3f30, v - d);
    if(v < d){
        w[0x3f31] = 0;
        mg_c2_morph_save(w);
        w[0x3ee2] = 0xff;
        w[0x3a7a] = 4;
        mg_c2_action_retaliate(w, rom, x);
    }
    w[0x3b04 + x] = w[0x3f31];
}
void mg_c2_extra_turn(uint8_t *w, uint8_t x){
    uint8_t y = w[0x3a66];
    or16(w + 0x3f2c, mask_of(w, x));
    w[0x3aa0 + x] = (w[0x3aa0 + x] & 0x9b) | 8;
    do { if(w[0x3820 + y] == x) w[0x3820 + y] = 0xff; y++; } while(y < w[0x3a67]);
    w[0x3205 + x] &= 0x7f;
    w[0x3ab5 + x] = 0;
    w[0x322c + x] = 0xe0;
}

/* Quem ainda conta como alvo e quantos restam de cada lado. */
void mg_c2_living_update(uint8_t *w){
    int x;
    and16(w + 0x2f4e, ~rd16(w + 0x2f4c));
    wr16(w + 0x3a78, rd16(w + 0x2f4e));
    wr16(w + 0x3a74, 0); wr16(w + 0x3a42, 0);
    for(x = 0x12; x >= 0; x -= 2){
        unsigned e = x >= 8;
        uint8_t m = w[0x3018 + x + e];
        if(m & w[0x2f4c + e]) continue;
        if(!(m & w[0x2f4e + e])){
            if(!(w[0x3aa0 + x] & 1)) continue;
            w[0x3a78 + e] |= m;
            if((e && (m & w[0x3a3a])) || (w[0x3ee4 + x] & 0xc2)) continue;
        }
        m &= w[0x3408 + e];
        w[0x3a74 + e] |= m;
        if(!e){ m &= w[0x3a40]; w[0x3a42] |= m; w[0x3a74] = (uint8_t)(w[0x3a74] & ~m); }
    }
    w[0x3a76] = mg_c2_count_bits(w[0x3a74]);
    w[0x3a77] = mg_c2_count_bits((uint16_t)(w[0x3a42] | w[0x3a75] << 8));
}

/* ---- tipo de batalha: 0 normal, 1 pelas costas, 2 cercado, 3 pelos lados ---- */
void mg_c2_formation_pick(uint8_t *w, const uint8_t *rom){
    uint8_t m = w[0x2f48];
    if(w[0x3a6d] & 2){ if(m & 0xb0) m &= 0xb0; if(m & 0xd0) m &= 0xd0; }
    if(w[0x3a76] < 3 && (m & 0x70)) m &= 0x70;
    w[0x201f] = mg_c2_rand_weighted(w, rom, m, 0x10);
}
void mg_c2_no_escape_menu(uint8_t *w){ w[0xb1] |= 0x20; }
/* x = 2 x tipo. */
void mg_c2_preemptive_roll(uint8_t *w, const uint8_t *rom, uint8_t x){
    if((w[0xb1] & 0x80) || (w[0x2f4b] & 4)) return;
    w[0xee] = (uint8_t)((x << 2) | 0x20);
    if(w[0x3a6d] & 1) w[0xee] = (uint8_t)(w[0xee] << 1);
    if(mg_c2_rand(w, rom) < w[0xee]) w[0xb0] |= 0x40;
}
void mg_c2_formation_apply(uint8_t *w, const uint8_t *rom){
    uint8_t type = w[0x201f];
    int x;
    if(type) w[0x11e4] &= 0xfe;
    if(type == 0 || type == 3) mg_c2_preemptive_roll(w, rom, (uint8_t)(type * 2));
    else {
        for(x = 6; x >= 0; x -= 2) w[0x3aa1 + x] = type == 1 ? w[0x3aa1 + x] ^ 0x20 : w[0x3aa1 + x] & 0xdf;
        mg_c2_no_escape_menu(w);
    }
    for(x = 6; x >= 0; x -= 2) w[0x2ec5 + x * 16] = w[0x3aa1 + x] & 0x20;
}

/* ---- magias disponiveis ---- */
unsigned mg_c2_magic_blocked(const uint8_t *w, uint16_t entry){
    uint8_t id = w[entry];
    if((id & 0x80) || ((w[0xef] & 0x80) && id != 0x23)) return 1;     /* imp so usa a magia Imp */
    return w[entry + 3u] >= w[0x3a4c];
}
void mg_c2_magic_enable(uint8_t *w, uint8_t x){
    unsigned p, i, blocked;
    if(x >= 8) return;
    w[0x3a4c] = w[0x3c09 + x] || w[0x3c08 + x] == 0xff ? 0xff : (uint8_t)(w[0x3c08 + x] + 1);
    w[0xef] = (uint8_t)(w[0x3ee4 + x] << 2);
    p = rd16(w + 0x302c + x);
    blocked = w[0x3018 + x] & w[0x3f2e] ? 1u : mg_c2_magic_blocked(w, (uint16_t)p);
    for(i = 0;; ){
        w[p + 1] = (uint8_t)(w[p + 1] >> 1 | blocked << 7);
        if(i++ == 78) break;
        p += 4;
        blocked = mg_c2_magic_blocked(w, (uint16_t)p);
    }
}

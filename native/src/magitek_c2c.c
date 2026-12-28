/* Terceiro grupo de rotinas do banco C2: execucao do ataque, do golpe ao
 * efeito especial de cada arma ou magia. Ver magitek_c2.h. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void or16(uint8_t *p, unsigned v){ wr16(p, rd16(p) | v); }
static void and16(uint8_t *p, unsigned v){ wr16(p, rd16(p) & v); }
static unsigned mask_of(const uint8_t *w, uint8_t x){ return rd16(w + 0x3018 + x); }
static unsigned has_status(const uint8_t *w, uint8_t x, unsigned first, unsigned second){  /* C2:5864 */
    return (rd16(w + 0x3ee4 + x) & first) || (rd16(w + 0x3ef8 + x) & second);
}
static void copy16(uint8_t *w, unsigned to, unsigned from){ wr16(w + to, rd16(w + from)); }

/* ---- partes comuns ---- */
/* O golpe nao afeta o alvo: marca "errou". */
void mg_c2_effect_miss(uint8_t *w, uint8_t y){
    unsigned m = mask_of(w, y);
    wr16(w + 0x3a48, m);
    or16(w + 0x3a5a, m);
    and16(w + 0xa4, ~m);
}
void mg_c2_mark_hidden(uint8_t *w, uint8_t y){
    or16(w + 0x2f4c, mask_of(w, y));
    or16(w + 0x3a39, mask_of(w, y));
}
void mg_c2_mp_restore_max(uint8_t *w, uint8_t y){ copy16(w, 0x3c08u + y, 0x3c30u + y); }
void mg_c2_no_targets(uint8_t *w){ w[0xa4] = 0; w[0xa5] = 0; }
void mg_c2_message(uint8_t *w, uint8_t n){ w[0x3401] = n; }

/* Agenda outro ataque logo depois deste. */
void mg_c2_follow_attack(uint8_t *w, uint8_t attack){ w[0x3400] = attack; w[0x3a70]++; }
/* Um unico alvo escolhido por acaso recebe `hits` golpes em sequencia. */
void mg_c2_bounce_hits(uint8_t *w, uint8_t y, uint8_t hits){
    w[0x3405] = hits;
    wr16(w + 0xa6, mask_of(w, y));
}

/* Gasta MP do atacante (custo + 0..7) e garante o golpe critico. */
void mg_c2_mp_critical(uint8_t *w, const uint8_t *rom, uint8_t y, uint8_t cost){
    unsigned mp;
    w[0xee] = cost;
    if((w[0xb2] & 2) || !w[0x3ec9]) return;
    wr16(w + 0xee, ((mg_c2_rand(w, rom) & 7u) + cost) & 255u);
    mp = rd16(w + 0x3c08 + y);
    if(mp < rd16(w + 0xee)) return;
    wr16(w + 0x3c08 + y, mp - rd16(w + 0xee));
    and16(w + 0xb2, 0xfdff);
}

/* Dados da animacao: quem ataca ($A1), em quem ($A2) e em quem acerta ($A4). */
void mg_c2_gfx_actors(uint8_t *w, uint8_t x){
    w[0xa1] = x >> 1;
    w[0xa0] = x >= 8 ? 0x80 : 0;
    w[0xa3] = w[0xa5] = w[0xb9];
    w[0xa2] = w[0xa4] = w[0xb8];
    if(!w[0xb8]) w[0xa0] |= 0x40;
    if(((w[0xa0] >> 7) ^ (w[0xa0] >> 6)) & 1) w[0xba] |= 2;
    if(!(w[0xb0] & 0x10)) w[0xa0] |= 0x10;
    w[0xb0] &= 0xef;
    if(w[0x3a70] && w[0x3a8e]){ w[0xa0] |= 2; w[0xba] |= 0x60; }
}

/* Morte instantanea; `sure` pula a chance de 1/4 e a defesa por vigor. */
void mg_c2_instant_death(uint8_t *w, const uint8_t *rom, uint8_t y, uint8_t animation, unsigned chance){
    if(w[0x3aa1 + y] & 4) return;
    if(chance || !(w[0x3c95 + y] & 0x80)){
        if(mg_c2_rand(w, rom) >= 0x40) return;
        w[0xee] = mg_c2_rand(w, rom) & 0x7f;
        if(w[0x3b40 + y] >= w[0xee]) return;
    }
    if(w[0x3a70] && w[0xb5] == 0x16) return;
    or16(w + 0xa4, mask_of(w, y));
    and16(w + 0x3a4e, ~mask_of(w, y));
    w[0xa0] |= 0x10;
    mg_c2_status1_set(w, y, 0x80);
    w[0x341d] = 0;
    w[0x11a6] = 0;
    w[0xb5] = 2;
    w[0xb6] = animation;
    if(animation == 0xee && y >= 8) w[0x3de9 + y] |= 0x20;
    mg_c2_gfx_append(w);
    mg_c2_gfx_store_targets(w);
}

/* Compara os niveis. Devolve 1 se o alvo resistiu. */
unsigned mg_c2_level_check(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned harder){
    unsigned level = w[0x3b18 + y], q;
    if(harder) level = (level * 0xaau) >> 8;
    q = mg_c2_div((uint16_t)(w[0x3b18 + x] << 8), (uint8_t)level, 0);
    if(q >> 8) return 0;
    return mg_c2_rand(w, rom) >= q;
}

/* Menu de golpes de um monstro controlado (y), na janela do personagem x. */
void mg_c2_control_menu(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y){
    unsigned to = (rd16(rom + 0x2544a + x) + 0x30u) & 0xffffu;
    unsigned from = (rd16(w + 0x1ff9 + y) * 4u) & 0xffffu, i;
    wr16(w + 0xee, rd16(w + 0x3c08 + y) + 1);
    for(i = 0; i < 4; i++, to += 3){
        uint8_t attack = rom[0xf3d00u + ((from + i) & 0xffffu)], use = 0xff, aim = 0;
        if(attack != 0xff){
            const uint8_t *data = rom + 0x46ac0u + 14u * attack;
            aim = data[0];
            if(w[0xef]) use = w[0xef] >> 1;
            else use = (uint8_t)((data[5] >> 1) | (data[5] >= w[0xee] ? 0x80 : 0));
        }
        w[to] = attack; w[to + 1] = use; w[to + 2] = aim;
    }
}

/* Coloca um dos estados do ataque, sorteado entre os dois grupos. */
void mg_c2_random_status(uint8_t *w, const uint8_t *rom, uint8_t y){
    unsigned first = mg_c2_count_bits((uint16_t)rd16(w + 0x11aa)), total, second;
    w[0xee] = (uint8_t)first;
    total = first + mg_c2_count_bits((uint16_t)rd16(w + 0x11ac));
    second = mg_c2_rand_below(w, rom, (uint8_t)total) >= first;
    or16(w + (second ? 0x3de8 : 0x3dd4) + y,
         mg_c2_rand_target(w, rom, (uint16_t)rd16(w + (second ? 0x11ac : 0x11aa))));
}

/* ---- efeitos em cada alvo atingido (tabela C2:3DCD, indice $11A9) ----
 * x = quem ataca, y = alvo, c = carry recebido (so a morte o usa). */
#define FX(name) static void name(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned c)
#define UNUSED (void)w; (void)rom; (void)x; (void)y; (void)c

FX(fx_kill){ UNUSED; mg_c2_instant_death(w, rom, y, 0xee, 1); }
FX(fx_strong_vs_10){ UNUSED; if(w[0x3c95 + y] & 0x10) w[0xbc] = (uint8_t)(w[0xbc] + 2); }
FX(fx_strong_vs_air){
    UNUSED;
    if(!mg_c2_rand_bit0(w, rom)) return;
    w[0xbc]++;
    if(!(w[0x3ef9 + y] & 0x80) || w[0xb5]) return;
    w[0xbc] = (uint8_t)(w[0xbc] + 3);
    w[0xb5] = 8;
    w[0xb6] = (uint8_t)(w[0xb7] - 1);
    mg_c2_gfx_replace_params(w);
}
FX(fx_same_level){ UNUSED; if(w[0x3b18 + x] == w[0x3b18 + y]) w[0xbc] = (uint8_t)(w[0xbc] + 0x0e); }
FX(fx_run_away){
    uint8_t head = w[0x32cc + y], node;
    unsigned at;
    UNUSED;
    mg_c2_char_flag_set(w, y, 1);
    node = mg_c2_node_alloc(w);
    w[0x32cc + y] = node;
    if(head != 0xff) w[0x3184 + node] = head;
    at = (node * 2u) & 255u;
    w[0x3620 + at] = 0;
    wr16(w + 0x3520 + at, 0);
    wr16(w + 0x3420 + at, 0x16);
}
FX(fx_hide){ UNUSED; mg_c2_mark_hidden(w, y); }
FX(fx_escape_monster){ UNUSED; w[0x3a88] |= w[0x3018 + y]; mg_c2_mark_hidden(w, y); }
FX(fx_escape_party){ UNUSED; w[0x3a8a] |= w[0x3018 + y]; mg_c2_mark_hidden(w, y); }
FX(fx_halve_level){ UNUSED; w[0x3b18 + y] = (uint8_t)(w[0x3b18 + y] + 1) >> 1; }
FX(fx_change_row){ UNUSED; w[0x3aa1 + y] ^= 0x20; }
FX(fx_change_weakness){
    uint8_t weak = (uint8_t)mg_c2_rand_target(w, rom, 0xff);
    UNUSED;
    w[0x3be0 + y] = weak;
    w[0x3bcd + y] = (uint8_t)~weak;
    w[0x3bcc + y] = (uint8_t)mg_c2_rand_target(w, rom, (uint8_t)~weak);
}
static void steal_failed(uint8_t *w, uint8_t y){ w[0x3d48 + y] = 0; }
FX(fx_steal){
    unsigned v, stock = 0x3308u + y;
    UNUSED;
    w[0x3401] = 1;
    if(x >= 8){                                               /* monstro rouba gil */
        w[0x2f3a] = 0;
        w[0x3401]++;
        if(mg_c2_rand(w, rom) >= 0xc0){ steal_failed(w, y); return; }
        w[0x3401]--;
        v = mg_c2_take_gil(w, (uint16_t)(w[0x3b18 + x] << 8 | 0x14));
        if(!v){ steal_failed(w, y); return; }
        wr16(w + 0x2f38, v);
        v += rd16(w + 0x3d98 + x);
        wr16(w + 0x3d98 + x, v > 0xffff ? 0xffff : v);
        w[0x3401] = 0x3f;
        return;
    }
    if(rd16(w + stock) == 0xffff){ steal_failed(w, y); return; }
    w[0x3401]++;
    v = w[0x3b18 + x] + 0x33u;
    if(v < 256){                                              /* nivel alto demais: sempre consegue */
        int chance = (int)v - w[0x3b18 + y] - 1;
        if(chance < 0){ steal_failed(w, y); return; }
        if(chance < 0x80){
            w[0xee] = (uint8_t)chance;
            if(w[0x3c45 + x] & 1) w[0xee] = (uint8_t)(w[0xee] << 1);
            if(mg_c2_rand_below(w, rom, 100) >= w[0xee]){ steal_failed(w, y); return; }
        }
    }
    v = w[stock + (mg_c2_rand(w, rom) >= 0x20)];
    if(v == 0xff){ steal_failed(w, y); return; }
    w[0x2f35] = w[0x32f4 + x] = (uint8_t)v;
    w[0x3a8c] |= w[0x3018 + x];
    wr16(w + stock, 0xffff);
    w[0x3401]++;
}
FX(fx_morph_item){
    uint8_t group;
    unsigned v;
    UNUSED;
    if(y < 8){ mg_c2_effect_miss(w, y); return; }
    group = w[0x3c94 + y];
    v = (group & 0x1f) << 1 | mg_c2_rand_bit0(w, rom);
    v = v << 1 | mg_c2_rand_bit0(w, rom);
    w[0x2f35] = rom[0x47f40u + (v & 255u)];
    w[0x3a28] = 2;
    w[0x3a29] = 0x1d;
    mg_c2_gfx_replace(w);
    mg_c2_gfx_append(w);
    if(mg_c2_rand(w, rom) >= rom[0x23dc5u + (group >> 5)]){ mg_c2_effect_miss(w, y); return; }
    w[0x32f4 + x] = w[0x2f35];
    w[0x3a8c] |= w[0x3018 + x];
    mg_c2_status1_set(w, y, 0x80);
}
FX(fx_reveal_weakness){
    uint8_t m = (uint8_t)~(w[0x3be0 + y] | w[0x3ec8]);
    UNUSED;
    if(!m){ mg_c2_effect_miss(w, y); return; }
    m = (uint8_t)mg_c2_rand_target(w, rom, m);
    w[0x3401] = (uint8_t)(mg_c2_bit_index(m) + 0x0b);
    w[0x3be0 + y] |= m;
    w[0x3be1 + y] &= (uint8_t)~m;
    w[0x3bcc + y] &= (uint8_t)~m;
    w[0x3bcd + y] &= (uint8_t)~m;
}
FX(fx_control){
    UNUSED;
    if(y < 8 || (w[0x3c80 + y] & 0x80) || has_status(w, y, 0xb0d2, 0x2900) || !(w[0x32b9 + y] & 0x80)){
        w[0x3401] = 4;
        mg_c2_effect_miss(w, y);
        return;
    }
    if(mg_c2_level_check(w, rom, x, y, w[0x3c45 + x] & 8)){ mg_c2_effect_miss(w, y); return; }
    w[0x32b8 + x] = y;
    w[0x32b9 + y] = x;
    w[0x2f54] |= w[0x3019 + y];
    w[0x3e4d + x] |= 1;
    w[0x3ef9 + x] |= 0x10;
    w[0x3aa1 + y] |= 0x40;
    mg_c2_control_menu(w, rom, x, y);
}
FX(fx_sketch){
    unsigned v;
    UNUSED;
    if(y < 8){ mg_c2_effect_miss(w, y); return; }
    if(w[0x3c80 + y] & 0x20){ w[0x3401] = 0x1f; mg_c2_effect_miss(w, y); return; }
    if(mg_c2_level_check(w, rom, x, y, w[0x3c45 + x] & 4)){ mg_c2_effect_miss(w, y); return; }
    w[0x3417] = y;
    w[0xb7] = (uint8_t)(y - 8) >> 1;
    mg_c2_gfx_replace_params(w);
    v = mg_c2_rand(w, rom) >= 0x40;
    v |= rd16(w + 0x1ff9 + y) << 1;
    w[0x3400] = rom[0xf4300u + (v & 0xffffu)];
}
FX(fx_miss_air){ UNUSED; if(w[0x3ef9 + y] & 0x80) mg_c2_effect_miss(w, y); }
FX(fx_leap){
    UNUSED;
    if((w[0x2f49] & 8) || w[0x3a76] < 2){ w[0x3401] = 5; mg_c2_effect_miss(w, y); return; }
    w[0x3de9 + x] |= 0x20;
    w[0x3a6e] = 4;
}
FX(fx_leave_together){
    UNUSED;
    w[0x2f4c] |= w[0x3018 + x];
    w[0x3a88] |= w[0x3018 + x];
    mg_c2_kill_and_hide(w, x, y, c);
    mg_c2_kill_and_hide(w, y, y, c);
    mg_c2_last_attacker_pick(w, rom, y, x);
}
FX(fx_one_status){ UNUSED; mg_c2_status_reset(w, y); mg_c2_random_status(w, rom, y); }
FX(fx_many_status){
    unsigned m = mask_of(w, y);
    int i;
    UNUSED;
    mg_c2_status_reset(w, y);
    for(i = 6; i >= 0; i -= 2) if(m & rd16(w + 0x3a5c + i)) mg_c2_random_status(w, rom, y);
}
FX(fx_swap_status){
    unsigned g;
    UNUSED;
    for(g = 0; g < 0x28; g += 0x14){
        unsigned a = rd16(w + 0x3ee4 + g + x), b = rd16(w + 0x3ee4 + g + y), only = ~(a & b) & 0xffffu;
        wr16(w + 0xee, only);
        wr16(w + 0x3dd4 + g + y, a & only); wr16(w + 0x3dfc + g + x, a & only);
        wr16(w + 0x3dd4 + g + x, b & only); wr16(w + 0x3dfc + g + y, b & only);
    }
}
FX(fx_not_self){ UNUSED; w[0xee] = x; if(x == y) w[0xa4] = (uint8_t)(w[0xa4] & ~w[0x3018 + x]); }
FX(fx_scan){
    UNUSED;
    if(w[0x3c80 + y] & 0x10) w[0x3401] = 0x2c;
    else mg_c2_action_immediate(w, rom, 0x27, y);
}
FX(fx_miss_flag04){ UNUSED; if(w[0x3c80 + y] & 4) mg_c2_effect_miss(w, y); }
FX(fx_no_miss_text){ UNUSED; w[0x341a] = 0; }
FX(fx_drop_anchor){
    UNUSED;
    if(w[0x3aa1 + y] & 4){ mg_c2_effect_miss(w, y); return; }
    w[0x3401] = 0x13;
    w[0x3205 + y] &= 0xfb;
    w[0x341a] = 0;
}
FX(fx_charm){
    UNUSED;
    if(!(w[0x3394 + x] & 0x80)){ mg_c2_effect_miss(w, y); return; }
    w[0x3394 + x] = y;
    w[0x3395 + y] = x;
}
FX(fx_revive_full){
    UNUSED;
    if(!(w[0x3ee5 + y] & 0x80)){ mg_c2_effect_miss(w, y); return; }
    copy16(w, 0x3bf4u + y, 0x3c1cu + y);
    mg_c2_mp_restore_max(w, y);
}
FX(fx_sacrifice){
    UNUSED;
    mg_c2_kill_and_hide(w, x, y, c);
    or16(w + 0x2f4c, mask_of(w, x));
    wr16(w + 0x3bf4 + x, 0);
    wr16(w + 0x3c08 + x, 0);
    mg_c2_mp_restore_max(w, y);
}
FX(fx_seize){
    UNUSED;
    if(!(w[0x3358 + x] & 0x80) || y >= 8){ mg_c2_effect_miss(w, y); return; }
    w[0x3358 + x] = y;
    w[0x3359 + y] = x;
    w[0x3dac + x] |= 0x80;
    w[0x3403] &= (uint8_t)~w[0x3018 + y];
    w[0x3aa0 + y] &= 0x7f;
    mg_c2_char_flag_set(w, y, 0x40);
}
FX(fx_let_go){
    UNUSED;
    w[0x3dac + x] &= 0x7f;
    w[0x3358 + x] = 0xff;
    w[0x3359 + y] = 0xff;
    w[0x3403] |= w[0x3018 + y];
}
FX(fx_restore_mp){ UNUSED; mg_c2_char_flag_set(w, y, 0x80); mg_c2_mp_restore_max(w, y); }
FX(fx_flag_3e4d_02){ UNUSED; w[0x3e4d + y] |= 2; }
FX(fx_flag_3e4d_40){ UNUSED; w[0x3e4d + y] |= 0x40; }
FX(fx_swallow){ UNUSED; w[0x33f8] = x; w[0x33f9] = y; w[0x2f4d] |= w[0x3019 + x]; }
FX(fx_guard){ UNUSED; w[0x336c + x] = y; w[0x336d + y] = x; }
FX(fx_drain_undead){
    UNUSED;
    if(!(w[0x3c95 + y] & 0x80)) return;
    if(y < 8){
        w[0x3dd4 + y] &= 0x7f;
        copy16(w, 0x3bf4u + y, 0x3c1cu + y);
        return;
    }
    w[0x3de9 + y] |= 0x20;
    wr16(w + 0xb8, w[0x3019 + y] << 8);
    mg_c2_action_immediate(w, rom, 0x24, 0x0a);
}
FX(fx_kill_drain){ mg_c2_instant_death(w, rom, y, 0x7e, 0); fx_drain_undead(w, rom, x, y, c); }
FX(fx_cancel_status){
    UNUSED;
    if(mg_c2_rand(w, rom) < w[0x11a8]) return;
    and16(w + 0x3dd4 + y, ~rd16(w + 0x11aa));
    and16(w + 0x3de8 + y, ~rd16(w + 0x11ac));
}
FX(fx_aim_at){ UNUSED; w[0x32f5 + x] = y; }
FX(fx_one_hp){ UNUSED; wr16(w + 0x3bf4 + y, 1); }
FX(fx_random_damage){ UNUSED; w[0x11b1] = (uint8_t)((mg_c2_rand(w, rom) & 7) + 1); w[0x11b0] = 0; }

typedef void Effect(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned c);
static Effect *const HIT[88] = {
    [3] = fx_kill_drain, [4] = fx_strong_vs_10, [8] = fx_strong_vs_air, [13] = fx_kill, [16] = fx_scan,
    [18] = fx_morph_item, [19] = fx_run_away, [23] = fx_revive_full, [25] = fx_not_self, [31] = fx_halve_level,
    [32] = fx_sacrifice, [33] = fx_swap_status, [34] = fx_same_level, [35] = fx_no_miss_text, [37] = fx_miss_air,
    [38] = fx_change_weakness, [39] = fx_hide, [40] = fx_many_status, [43] = fx_change_row, [45] = fx_guard,
    [46] = fx_seize, [47] = fx_aim_at, [48] = fx_miss_flag04, [51] = fx_escape_monster, [52] = fx_charm,
    [53] = fx_drain_undead, [55] = fx_flag_3e4d_02, [56] = fx_hide, [57] = fx_escape_party, [58] = fx_swallow,
    [59] = fx_one_status, [62] = fx_flag_3e4d_40, [63] = fx_cancel_status, [64] = fx_one_hp, [68] = fx_let_go,
    [74] = fx_random_damage, [75] = fx_hide, [76] = fx_restore_mp, [80] = fx_leave_together, [82] = fx_steal,
    [83] = fx_control, [84] = fx_leap, [85] = fx_sketch, [86] = fx_reveal_weakness, [87] = fx_drop_anchor
};
/* `effect` e o valor de $11A9: indice em bytes, sempre par. */
void mg_c2_hit_effect(uint8_t *w, const uint8_t *rom, uint8_t effect, uint8_t x, uint8_t y, unsigned carry){
    if(effect / 2 < 88 && HIT[effect / 2]) HIT[effect / 2](w, rom, x, y, carry);
}
void mg_c2_hit_effect_run(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned carry){
    mg_c2_hit_effect(w, rom, w[0x11a9], x, y, carry);
}

/* ---- efeitos antes do golpe (tabela C2:42E1) ---- y = quem ataca */
#define PRE(name) static void name(uint8_t *w, const uint8_t *rom, uint8_t y, unsigned c)
#undef UNUSED
#define UNUSED (void)w; (void)rom; (void)y; (void)c
static void saturating_damage(uint8_t *w, unsigned v){ wr16(w + 0x11b0, v > 0xffff ? 0xffff : v); }

PRE(pre_random_wind){
    UNUSED;
    if(mg_c2_rand_bit0(w, rom)) return;
    w[0x11a9] = 0xa4;
    if(!w[0xb5]) w[0xb5] = 6;
}
PRE(pre_steps_damage){                                        /* (passos >> 8 bits) / potencia */
    uint8_t rem;
    unsigned q;
    UNUSED;
    w[0x3414] = 0;
    wr16(w + 0x11b0, 0xffff);
    q = mg_c2_div((uint16_t)rd16(w + 0x1867), w[0x11a6], &rem);
    if(q >> 8) return;
    w[0x11b1] = (uint8_t)q;
    w[0x11b0] = (uint8_t)mg_c2_div((uint16_t)(rem << 8 | w[0x1866]), w[0x11a6], 0);
}
PRE(pre_mp_critical){ UNUSED; mg_c2_mp_critical(w, rom, y, 0x0c); }
PRE(pre_mp_critical_big){ UNUSED; mg_c2_mp_critical(w, rom, y, 0x1c); }
PRE(pre_fragile_weapon){                                      /* a arma pode quebrar: quanto menos PV, mais facil */
    uint8_t rem, slot = y >> 1, at, hand = y;
    UNUSED;
    if(!(w[0xb1] & 1) && !(w[0x3aa0 + y] & 4)){
        mg_c2_div((uint16_t)rd16(w + 0x3bf4 + y), 10, &rem);
        if(!mg_c2_rand_below(w, rom, (uint8_t)(rem + 1))){
            w[0x2f30 + slot]++;
            at = (uint8_t)(slot * 5);
            if(!(w[0x3a70] & 1)){ hand++; at = (uint8_t)(at + 0x14); }
            w[0xee] = at;
            w[0x3b68 + hand] = 0;
            if(w[0x2b86 + at] == 0x17){
                w[0x2b86 + at] = 0xff;
                w[0x2b87 + at] = 0xff;
                w[0x2b89 + at] = 0;
                w[0x3401] = 0x44;
            }
        }
    }
    mg_c2_mp_critical(w, rom, y, 0x0c);
}
PRE(pre_hp_damage){ UNUSED; w[0x11a2] |= 0x60; w[0x3414] = 0; copy16(w, 0x11b0, 0x3bf4u + y); }
PRE(pre_golem){ UNUSED; copy16(w, 0x3a36, 0x3bf4u + y); }
PRE(pre_drain_hp){ UNUSED; w[0x11a2] |= 8; w[0x11a4] |= 2; }
PRE(pre_drain_mp){ w[0x11a3] |= 0x80; pre_drain_hp(w, rom, y, c); }
PRE(pre_heal){ UNUSED; w[0x11a2] |= 0x20; w[0x11a4] |= 1; }
PRE(pre_lost_hp_added){
    UNUSED;
    w[0x11a2] |= 0x20;
    wr16(w + 0x11b0, rd16(w + 0x3c1c + y) - rd16(w + 0x3bf4 + y) + rd16(w + 0x11b0));
}
PRE(pre_lost_hp){ UNUSED; w[0x3414] = 0; wr16(w + 0x11b0, rd16(w + 0x3c1c + y) - rd16(w + 0x3bf4 + y)); }
PRE(pre_follow_65){ UNUSED; if(mg_c2_rand(w, rom) < 0x80){ w[0x11a6] = 0; mg_c2_follow_attack(w, 0x65); } }
PRE(pre_follow_esper){ UNUSED; mg_c2_follow_attack(w, mg_c2_rand_esper(w, rom)); }
PRE(pre_throw_gil){
    unsigned gil = 0x1eu * w[0x3b18 + y], have;
    UNUSED;
    if(y < 8) have = gil = mg_c2_take_gil(w, (uint16_t)gil);
    else {
        wr16(w + 0xee, gil);
        have = rd16(w + 0x3d98 + y);
        if(have){
            if(have < gil) wr16(w + 0xee, have);
            wr16(w + 0x3d98 + y, have < gil ? 0 : have - gil);
        }
        gil = rd16(w + 0xee);
    }
    if(!have){ wr16(w + 0xa4, 0); w[0x3401] = 8; return; }
    w[0xe8] = 2;
    mg_c2_mul24(w, (uint16_t)gil);
    wr16(w + 0x11b0, mg_c2_div((uint16_t)rd16(w + 0xe8), w[0x3ec9], 0));
}
PRE(pre_self_destruct){
    unsigned targets = rd16(w + 0xa4);
    UNUSED;
    w[0xbc] = 0;
    w[0xb0] |= 0x10;
    w[0x3414] = 0;
    copy16(w, 0xb8, 0x3018u + y);
    mg_c2_gfx_actors(w, y);
    mg_c2_gfx_store_targets(w);
    wr16(w + 0xb8, targets);
    mg_c2_gfx_actors(w, y);
    wr16(w + 0xa4, targets | mask_of(w, y));
    copy16(w, 0x11b0, 0x3bf4u + y);
    mg_c2_gfx_append(w);
}
PRE(pre_bounce_random){ UNUSED; w[0xb6] = 0x7d; mg_c2_bounce_hits(w, y, mg_c2_rand(w, rom) & 3); }
PRE(pre_bounce_seven){ UNUSED; mg_c2_bounce_hits(w, y, 7); }
PRE(pre_critical_mp_dead){ UNUSED; w[0x11a2] |= 0x20; w[0xb2] |= 2; }
PRE(pre_warp){
    UNUSED;
    if(!(w[0xb1] & 4)) w[0x3a6e] = 2;
    else { w[0x3401] = 0x0a; mg_c2_no_targets(w); }
}
PRE(pre_help_friend){
    int i;
    UNUSED;
    w[0xee] = 0;
    for(i = 6; i >= 0; i -= 2)
        if((w[0x3aa0 + i] & 1) && (w[0x3ee4 + i] & 0xc2) && !(w[0x3018 + i] & w[0x3f2c])) w[0xee] = w[0x3018 + i];
    if(w[0xee]){ wr16(w + 0xb8, w[0xee]); mg_c2_gfx_actors(w, y); }
    else if(w[0x3a76] < 2) mg_c2_no_targets(w);
}
PRE(pre_may_fail){ UNUSED; if(mg_c2_rand(w, rom) >= 0x96) mg_c2_no_targets(w); }
PRE(pre_gil_digit){
    unsigned gil = w[0x1860] | rd16(w + 0x1861) << 8;
    UNUSED;
    w[0x11a8] = (uint8_t)(gil % 10);
}
PRE(pre_weapon_animation){ UNUSED; if(y < 8){ w[0xb5] = 0x22; w[0xa0] |= 0x10; } }
PRE(pre_no_escape){
    UNUSED;
    if(!(w[0xb1] & 4)) return;
    mg_c2_no_targets(w);
    w[0x11a9] = 0;
    w[0x3401] = 9;
}
PRE(pre_nullify_element){
    uint8_t m = (uint8_t)~w[0x3ec8];
    UNUSED;
    if(!m){ mg_c2_no_targets(w); return; }
    m = (uint8_t)mg_c2_rand_target(w, rom, m);
    w[0x3ec8] |= m;
    w[0x3401] = (uint8_t)(mg_c2_bit_index(m) + 0x37);
}
PRE(pre_four_hits){ UNUSED; w[0x3a70] = 3; w[0xba] |= 0x40; w[0x11a9] = 0; }
PRE(pre_thousand){ UNUSED; w[0x11a2] |= 0x60; w[0x3414] = 0; wr16(w + 0x11b0, 1000); }
PRE(pre_level_shared){                                        /* nivel x potencia / numero de alvos */
    uint16_t targets = (uint16_t)rd16(w + 0xa2);
    uint8_t who;
    UNUSED;
    w[0x3414] = 0;
    who = mg_c2_mask_to_actor(w, mg_c2_rand_target(w, rom, targets));
    wr16(w + 0x11b0, mg_c2_div((uint16_t)(w[0x3b18 + who] * w[0x11a6]), mg_c2_count_bits(targets), 0));
}
PRE(pre_not_reflectable){ UNUSED; w[0x11a3] &= 0x7f; }
PRE(pre_four_random_targets){
    int i;
    UNUSED;
    for(i = 6; i >= 0; i -= 2) wr16(w + 0x3a5c + i, mg_c2_rand_target(w, rom, (uint16_t)rd16(w + 0xa4)));
}
PRE(pre_drop_targets){ UNUSED; w[0xa4] &= (uint8_t)~mg_c2_rand(w, rom); w[0xa5] &= (uint8_t)~mg_c2_rand(w, rom); }
PRE(pre_dice){
    unsigned r, dice, product, extra = 0, v;
    UNUSED;
    w[0x3414] = 0;
    w[0x11a4] |= 0x20;
    w[0xb6] = 0x0f;
    r = mg_c2_rand(w, rom);
    dice = (r & 15) % 6;
    product = dice + 1;
    dice |= (r % 0x60) & 0xf0;
    w[0xb7] = (uint8_t)dice;
    product *= (dice >> 4) + 1;
    if(w[0x11a8] >= 3){                                       /* terceiro dado */
        w[0xb6] = w[0x021e] % 6;
        product = (product * (w[0xb6] + 1u)) & 255u;
    }
    if((uint8_t)(w[0xb6] << 4 | w[0xb6]) == dice) extra = w[0xb6];   /* tres iguais */
    v = product * (uint8_t)(w[0x11af] << 1);
    wr16(w + 0xee, v);
    saturating_damage(w, v);
    while(extra--) saturating_damage(w, rd16(w + 0x11b0) + v);
    if(!w[0xb5]) w[0xb5] = 0x26;
}
PRE(pre_only_awake){
    int i;
    UNUSED;
    w[0x3a46] |= 0x10;
    for(i = 0x12; i >= 0; i -= 2) if(has_status(w, (uint8_t)i, 0x8040, 0x2210)){
        and16(w + 0xa2, ~mask_of(w, (uint8_t)i));
        and16(w + 0xa4, ~mask_of(w, (uint8_t)i));
    }
}
PRE(pre_toggle_reflect){
    UNUSED;
    w[0x11a3] ^= 0x80;
    if(w[0x11a3] & 0x80) w[0xb5] = 0x12;
    else { w[0x3a70]++; w[0x11a6] >>= 2; }
}
PRE(pre_leave){
    uint8_t m = w[0x3018 + y];
    UNUSED;
    w[0xa2] &= (uint8_t)~m;
    w[0xa4] &= (uint8_t)~m;
    w[0x2f4c] |= m;
    mg_c2_kill_and_hide(w, y, y, c);
    wr16(w + 0x3bf4 + y, 0);
    wr16(w + 0x3c08 + y, 0);
}
PRE(pre_seized_only){
    uint8_t held = w[0x3358 + y];
    UNUSED;
    mg_c2_no_targets(w);
    w[0x11a4] |= 0x20;
    if(held & 0x80) return;
    wr16(w + 0xb8, w[0x3018 + held]);
    mg_c2_gfx_actors(w, y);
}
PRE(pre_share_hp){
    UNUSED;
    w[0x11a2] |= 0x60;
    w[0x3414] = 0;
    and16(w + 0xa4, ~mask_of(w, y));
    wr16(w + 0x11b0, mg_c2_div((uint16_t)rd16(w + 0x3bf4 + y), (uint8_t)(w[0x3ec9] - 1), 0));
}
PRE(pre_half_damage){ UNUSED; wr16(w + 0x11b0, rd16(w + 0x11b0) >> 1); }
PRE(pre_quarter_damage){ UNUSED; wr16(w + 0x11b0, rd16(w + 0x11b0) >> 2); }
PRE(pre_prefer_plain){
    int i;
    unsigned m = rd16(w + 0xa2);
    UNUSED;
    w[0xb0] |= 0x10;
    for(i = 0x0a; i >= 0; i -= 2) if(w[0x3c88 + i] & 4) m &= ~rd16(w + 0x3020 + i);
    wr16(w + 0xb8, mg_c2_rand_target(w, rom, (uint16_t)(m ? m : rd16(w + 0xa2))));
    mg_c2_gfx_actors(w, y);
}
PRE(pre_only_flag80){
    int i;
    UNUSED;
    for(i = 0x12; i >= 0; i -= 2) if(!(w[0x3ef8 + i] & 0x80)) and16(w + 0xa4, ~mask_of(w, (uint8_t)i));
}
PRE(pre_countdown){
    UNUSED;
    if(w[0x3402] & 0x80){ w[0x3404] = y; w[0x3402] = 2; }
    else or16(w + 0x3a5a, mask_of(w, y));
}

typedef void PreEffect(uint8_t *w, const uint8_t *rom, uint8_t y, unsigned c);
static PreEffect *const BEFORE[88] = {
    [1] = pre_random_wind, [2] = pre_critical_mp_dead, [5] = pre_drain_hp, [6] = pre_drain_mp, [7] = pre_mp_critical,
    [9] = pre_dice, [10] = pre_lost_hp_added, [11] = pre_follow_65, [12] = pre_heal, [14] = pre_fragile_weapon,
    [15] = pre_mp_critical_big, [17] = pre_golem, [19] = pre_only_awake, [21] = pre_share_hp, [22] = pre_leave,
    [24] = pre_warp, [25] = pre_self_destruct, [26] = pre_thousand, [27] = pre_hp_damage, [28] = pre_only_flag80,
    [29] = pre_gil_digit, [30] = pre_steps_damage, [39] = pre_weapon_animation, [40] = pre_four_random_targets,
    [41] = pre_drop_targets, [42] = pre_level_shared, [44] = pre_bounce_seven, [48] = pre_prefer_plain,
    [49] = pre_nullify_element, [50] = pre_four_hits, [51] = pre_help_friend, [54] = pre_toggle_reflect,
    [61] = pre_lost_hp, [65] = pre_half_damage, [66] = pre_quarter_damage, [67] = pre_countdown,
    [68] = pre_seized_only, [73] = pre_follow_esper, [74] = pre_bounce_random, [75] = pre_no_escape,
    [76] = pre_not_reflectable, [77] = pre_warp, [80] = pre_may_fail, [81] = pre_throw_gil
};
void mg_c2_pre_effect(uint8_t *w, const uint8_t *rom, uint8_t effect, uint8_t x, unsigned carry){
    if(effect / 2 < 88 && BEFORE[effect / 2]) BEFORE[effect / 2](w, rom, x, carry);
}
void mg_c2_pre_effect_run(uint8_t *w, const uint8_t *rom, uint8_t x, unsigned carry){
    mg_c2_pre_effect(w, rom, w[0x11a9], x, carry);
}

/* ---- execucao ---- */
/* Pinca ou ataque pelas costas: marca os alvos atingidos por tras. Devolve o
 * carry final, que a morte do atacante usa mais adiante. */
unsigned mg_c2_side_attack(uint8_t *w, uint8_t x){
    int y;
    uint8_t side, mine;
    if(!(w[0x11a2] & 1)) return 0;
    if(x < 8){
        if(w[0x201f] != 3) return w[0x201f] > 3;
        mine = w[0x3018 + x];
        w[0xee] = side = mine & w[0x2f50];
        for(y = 0x0a; y >= 0; y -= 2)
            if(!(side ^ (w[0x3021 + y] & w[0x2f51] ? mine : 0))) w[0x3a55] |= w[0x3021 + y];
    } else {
        if(w[0x201f] != 2) return w[0x201f] > 2;
        mine = w[0x3019 + x];
        w[0xee] = side = mine & w[0x2f51];
        for(y = 6; y >= 0; y -= 2)
            if(!(side ^ (w[0x3018 + y] & w[0x2f50] ? mine : 0))) w[0x3a54] |= w[0x3018 + y];
    }
    return 1;
}

/* Ataque escolhido em $3400 (roteiro, arma que lanca magia, golpe seguinte). */
void mg_c2_follow_load(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint16_t c;
    if(w[0x3400] == 0xff) return;
    w[0xb6] = w[0x3400];
    c = mg_c2_attack_command(rom, w[0xb6]);
    w[0xb5] = (uint8_t)c;
    mg_c2_target_rules(w, rom, (uint8_t)c, (uint8_t)(c >> 8));
    mg_c2_attacker_init(w, x);
    w[0x11a5] = 0;
    w[0x3400] = 0xff;
    w[0xb2] |= 2;
    if(w[0xb2] & 0x10){ w[0x3415] = 0; w[0x11a4] |= 0x20; }
    else {
        w[0x11a3] &= 0xf3;
        w[0xba] |= 0x0c;
        w[0xbb] = 0x40;
        if(w[0x11a4] & 0x10) w[0x341c] = 0;
        else w[0x11a4] |= 0x20;
    }
    w[0x11a3] |= 2;
}

/* Magia que a arma lanca sozinha: 1 chance em 4. */
void mg_c2_weapon_spell(uint8_t *w, const uint8_t *rom){
    if((w[0xb5] == 0x16 && w[0x3a70]) || !(w[0x3a89] & 0x40) || mg_c2_rand(w, rom) >= 0x40) return;
    w[0x3400] = w[0x3a89] & 0x3f;
    w[0xb2] &= 0xef;
    w[0x3a70]++;
}

/* Nome do golpe no alto da tela. */
void mg_c2_show_attack_name(uint8_t *w, uint8_t x){
    uint8_t kind = w[0x3412], v = 1;
    unsigned pending = w[0xb2] & 1;
    w[0xb2] &= 0xfe;
    if(!pending || (kind & 0x80)) return;
    w[0x3a29] = kind;
    w[0x3a28] = 1;
    switch(kind){
    case 0: case 4: v = w[0xb6]; break;
    case 1: v = w[0x3a7d]; break;
    case 2: v = (uint8_t)(w[0xb6] - 0x36); break;
    case 3: break;                                            /* o proprio 1 que estava em A */
    case 5: v = w[0xb5]; break;
    case 6: w[0x3a28] = 0x11; w[0x3a29] = w[0x33a8 + x]; v = w[0x33a9 + x]; break;
    case 7:
        w[0x3a46] |= 2; w[0x11a2] &= 0xfd; w[0x11a4] |= 0x20;
        w[0x3a29] = 0; v = 0x55; break;
    case 8: w[0x3a29] = 0; v = w[0x3a7d]; break;
    }
    w[0x3a2a] = v;
    mg_c2_gfx_push(w);
}

/* Lores que Strago ve o inimigo usar. */
void mg_c2_learn_lore(uint8_t *w){
    uint8_t y = w[0x3007], i, bit;
    if(!(w[0x11a3] & 4) || (y & 0x80) || has_status(w, y, 0xb0c3, 0x2310)) return;
    bit = mg_c2_bit_position((uint8_t)(w[0xb6] - 0x8b), 0, &i);
    if(i < 3 && !(w[0x1d29 + i] & bit)) w[0x3a84 + i] |= bit;
}

/* Efeito que tira a forma de esper de quem estiver marcado em $3E4C. */
void mg_c2_dispel_marked(uint8_t *w){
    unsigned found = 0;
    int y;
    uint8_t n;
    if(!(w[0x11a3] & 8)) return;
    for(y = 0x12; y >= 0; y -= 2){
        if(!(w[0x3aa0 + y] & 1) || !(w[0x3e4c + y] & 6)) continue;
        w[0x3e4c + y] &= 0xfb;
        if(!has_status(w, (uint8_t)y, 0x80c0, 0x2210)) found |= mask_of(w, (uint8_t)y);
    }
    wr16(w + 0xee, found);
    if(!found) return;
    mg_c2_sync_targets(w);
    w[0x3415] = 0;
    wr16(w + 0xb8, found);
    n = mg_c2_count_bits((uint16_t)found);
    memset(w + 0x11aa, 0, 4);
    wr16(w + 0x11a3, 0x2182);
    w[0x11a2] = 0x60;
    w[0x11a6] = (uint8_t)mg_c2_div(w[0x11a5], n, 0);
    mg_c2_no_damage(w);
    w[0x3414] = 0;
    w[0xb2] &= 0xbf;
    w[0xba] = 4;
    w[0x11a7] &= 0xfc;
    w[0x11a9] = 0;
}

/* Golpe especial de cada monstro ($322D: potencia ou estado; $3C81: animacao). */
static void monster_special(uint8_t *w, uint8_t x){
    uint8_t v = w[0x322d + x], n = v & 0x3f, i, bit;
    w[0xb2] |= 2;
    w[0xa0] |= 1;
    w[0xb7] = w[0x3c81 + x];
    if(v & 0x40){ w[0x11a6] = 0; w[0x11a7] |= 1; }
    if(v & 0x80) w[0x11a4] |= 0x20;
    if(n >= 0x30 && n < 0x32){
        w[0x11a4] |= 2;
        if(n & 1) w[0x11a3] |= 0x80;
        return;
    }
    if(n >= 0x32){ w[0x11a4] |= 4; n = 0x17; }
    if(n >= 0x20){ w[0xbc] = (uint8_t)(w[0xbc] + n - 0x1f); return; }
    bit = mg_c2_bit_position(n, 0, &i);
    w[0x11aa + i] |= bit;
}

static int critical_hit(uint8_t *w, const uint8_t *rom, uint8_t x){
    if((w[0x3c95 + x] & 0x40) && (w[0x3ee4 + x] & 0x20)) return 1;
    if(!(w[0xb3] & 2)) return 1;
    if((w[0xb2] & 2) || !(w[0xba] & 2)) return 0;      /* so contra o outro lado */
    return mg_c2_rand(w, rom) < 8 && w[0x3ec9];
}

/* Um golpe completo: alvos, cobertura, MP, acerto, estados e dano. */
void mg_c2_attack_once(uint8_t *w, const uint8_t *rom, uint8_t x){
    int y;
    unsigned cost, mp, carry;
    wr16(w + 0x3a5a, 0);
    wr16(w + 0x3a54, 0);
    mg_c2_gfx_clear(w);
    mg_c2_targets_choose(w, rom, x);
    w[0x3ec9] = mg_c2_count_bits((uint16_t)rd16(w + 0xb8));
    mg_c2_cover_check(w, x);
    mg_c2_gfx_actors(w, x);
    mg_c2_sync_targets(w);
    if((cost = rd16(w + 0x3a4c)) != 0){
        mp = rd16(w + 0x3c08 + x);
        wr16(w + 0x3a4c, 0);
        if(mp < cost){                                        /* MP insuficiente */
            if(x >= 8) w[0xb5] = 0x12;
            mg_c2_gfx_append(w);
            wr16(w + 0xa2, 0); wr16(w + 0xa4, 0);
            w[0x11a7] &= 0xfd;
            mg_c2_gfx_command16(w, 0x2802);
            mg_c2_gfx_store_targets(w);
            return;
        }
        wr16(w + 0x3c08 + x, mp - cost);
        w[0x3204 + x] |= 0x80;
    }
    if(w[0x3412] == 6) monster_special(w, x);
    if(!(w[0xb2] & 0x40)){
        w[0xb2] |= 0x40;
        mg_c2_gfx_command16(w, 0x2506);
        mg_c2_gfx_store_targets(w);
        w[0xa0] &= 0xef;
    }
    if(w[0x3ef9 + x] & 8) w[0xbc] = (uint8_t)(w[0xbc] + 2);
    if((w[0x11a2] & 1) && (w[0x3ee5 + x] & 0x10)) w[0xbc]++;
    if(!(w[0x11a2] & 0x40) && w[0x3ec9] >= 2) wr16(w + 0x11b0, rd16(w + 0x11b0) >> 1);
    if(!(w[0xb3] & 0x20) && (w[0x3aa1 + x] & 0x20)) wr16(w + 0x11b0, rd16(w + 0x11b0) >> 1);
    carry = mg_c2_side_attack(w, x);
    mg_c2_pre_effect_run(w, rom, x, carry);
    if(!(w[0x3405] & 0x80)) return;                           /* golpes em sequencia: ver attack_bounce */
    for(y = 0x12; y >= 0; y -= 2){
        unsigned m = mask_of(w, (uint8_t)y);
        if((m & rd16(w + 0xa4)) && mg_c2_hit_check(w, rom, x, (uint8_t)y)) and16(w + 0xa4, ~m);
    }
    if(!(w[0x341c] & 0x80) && !rd16(w + 0xa4)) w[0xb5] = 0x12;
    if(!(w[0x341d] & 0x80) && !rd16(w + 0xa2)) w[0xb5] = 0x12;
    if(critical_hit(w, rom, x)){ w[0xbc] = (uint8_t)(w[0xbc] + 2); w[0xa0] |= 0x20; }
    mg_c2_gfx_append(w);
    wr16(w + 0x11b0, mg_c2_damage_multiplier(w, (uint16_t)rd16(w + 0x11b0)));
    if(w[0x11a3] & 0x40) mg_c2_kill_actor(w, x, x, w[0x11a3] >> 7);
    if(!(w[0x32b9 + x] & 0x80)) mg_c2_control_menu(w, rom, w[0x32b9 + x], w[0x32b8 + w[0x32b9 + x]]);
    for(y = 0x12; y >= 0; y -= 2){
        unsigned m = mask_of(w, (uint8_t)y);
        if(!(m & rd16(w + 0xa4))) continue;
        and16(w + 0xa4, ~m);
        if(m & rd16(w + 0x3a54)) wr16(w + 0xbc, rd16(w + 0xbc) + 1);
        mg_c2_record_attack(w, rom, x, (uint8_t)y);
        if(y == w[0x33f8]) continue;
        wr16(w + 0x3a48, 0);
        mg_c2_status_attack(w, (uint8_t)y);
        mg_c2_hit_effect_run(w, rom, x, (uint8_t)y, y >= w[0x33f8]);
        if(rd16(w + 0x3a48)) continue;
        or16(w + 0xa4, m);
        mg_c2_damage_target(w, rom, x, (uint8_t)y);
    }
    mg_c2_damage_apply_all(w, x);
    mg_c2_learn_lore(w);
    if(!rd16(w + 0xa4)) w[0x11a7] &= 0xfd;
    mg_c2_gfx_store_targets(w);
}

/* Magia refletida (cada refletor de `from` devolve) ou golpes em sequencia. */
void mg_c2_attack_bounce(uint8_t *w, const uint8_t *rom, uint8_t x, uint16_t from){
    int y;
    mg_c2_gfx_clear(w);
    wr16(w + 0x3a5a, 0);
    w[0x11a3] |= 0x22;
    w[0xbb] = 0x40;
    w[0xba] |= 0x50;
    w[0x3a2a] = w[0xb6];
    if(!(w[0x3405] & 0x80)){ w[0xba] &= 0xef; mg_c2_gfx_command(w, 0x15); }
    else mg_c2_gfx_command(w, 9);
    memset(w + 0xa0, 0xff, 10);
    wr16(w + 0x11b0, rd16(w + 0x11b0) >> 1);
    for(y = 0x12; y >= 0; y -= 2){
        uint8_t who = (uint8_t)y, target, slot;
        if(!(mask_of(w, who) & from)) continue;
        do {
            mg_c2_targets_choose(w, rom, who);
            if(!rd16(w + 0xb8)) break;
            target = mg_c2_mask_to_actor(w, (uint16_t)rd16(w + 0xb8));
            slot = who >> 1;
            if(!(w[0x3405] & 0x80)) slot = w[0x3405]--;
            w[0xa0 + slot] = target >> 1;
            if(mg_c2_hit_check(w, rom, who, target)) continue;
            wr16(w + 0x3a48, 0);
            mg_c2_record_attack(w, rom, who, target);
            mg_c2_status_attack(w, target);
            mg_c2_hit_effect_run(w, rom, who, target, 0);
            if(rd16(w + 0x3a48)) continue;
            or16(w + 0xae, mask_of(w, who));
            mg_c2_damage_target(w, rom, who, target);
        } while(!(w[0x3405] & 0x80));
    }
    if(!(w[0xba] & 0x10)){
        wr16(w + 0xae, mask_of(w, x));
        wr16(w + 0xaa, 0);
        wr16(w + 0xac, 0);
    }
    mg_c2_damage_apply_all(w, x);
    mg_c2_gfx_store_targets(w);
}

static void attack_step(uint8_t *w, const uint8_t *rom, uint8_t x){
    w[0xbc] = w[0xbd];
    w[0x3a82] = w[0x3a83] = 0xff;
    if(w[0x3400] == 0xff && !(w[0x3413] & 0x80)){             /* golpe comum: uma mao de cada vez */
        w[0xb5] = w[0x3413];
        mg_c2_target_rules(w, rom, w[0xb5], 0);
        mg_c2_attacker_weapon(w, x, !(w[0x3a70] & 1));
        if(!w[0x11a6]) return;
        if(w[0xb5] == 6) w[0x11a9] = 0xa4;
    }
    mg_c2_follow_load(w, rom, x);
    if(!(w[0xb2] & 0x20) || !(w[0x11a3] & 0x20)) w[0xba] |= 4;
    w[0xb2] &= 0xdf;
    if(!rd16(w + 0xb8) && (w[0xb3] & 4)) w[0xba] &= 0xfb;
    if(!(w[0x3415] & 0x80)) w[0xba] |= 0x40;
    if(!(w[0xb3] & 1)){ w[0xba] |= 4; wr16(w + 0xb8, 0); }
    mg_c2_show_attack_name(w, x);
    if(!(w[0x3417] & 0x80)) x = w[0x3417];
    if(w[0x3a7c] == 0x1e){ wr16(w + 0xb8, 0); w[0xba] = 4; }
    if(w[0x11a5] && ((w[0x3ee5 + x] & 8) || ((w[0x3ee4 + x] & 0x20) && w[0x3410] != 0x23))){
        mg_c2_gfx_command16(w, (uint16_t)((x >> 1) << 8 | 0x0e));   /* mudo ou imp: nao lanca */
        return;
    }
    mg_c2_dispel_marked(w);
    mg_c2_air_anchor(w, x);
    mg_c2_damage_base(w, x);
    mg_c2_damage_relics(w, x);
    if(mg_mod_espers(rom)) mg_mod_esper_damage(w, rom, x);
    mg_c2_attack_once(w, rom, x);
    if(!(w[0x11a2] & 1) && rd16(w + 0xa6)) mg_c2_attack_bounce(w, rom, x, (uint16_t)rd16(w + 0xa6));
    copy16(w, 0xb8, 0x3a30);
    mg_c2_status_update_all(w);
    mg_c2_weapon_spell(w, rom);
    if(w[0x3401] != 0xff){
        mg_c2_gfx_command16(w, (uint16_t)(w[0x3401] << 8 | 2));
        w[0x3401] = 0xff;
    }
    if((w[0x11a7] & 2) && x >= 8) mg_c2_gfx_command16(w, (uint16_t)(w[0xb6] << 8 | 2));
}
/* Executa o ataque e suas repeticoes ($3A70 + 1 vezes). */
void mg_c2_attack_run(uint8_t *w, const uint8_t *rom, uint8_t x){
    do {
        attack_step(w, rom, x);
        w[0x3414] = w[0x3415] = w[0x341c] = 0xff;
        if(!(w[0x3a83] & 0x80)) w[0x3416] = w[0x3a83];
        w[0x3a70]--;
    } while(!(w[0x3a70] & 0x80));
}
/* O mesmo, mirando em quem ataca. */
void mg_c2_attack_self(uint8_t *w, const uint8_t *rom, uint8_t x){
    w[0xb3] &= 0x7f;
    w[0xba] |= 0x0c;
    w[0x341b] = 0;
    copy16(w, 0xb8, 0x3018u + x);
    mg_c2_attack_run(w, rom, x);
}

/* Setimo grupo de rotinas do banco C2: o laco principal da batalha. Escolhe
 * de qual fila sai a proxima acao (imediata, revide, preparo ou execucao) e
 * a conduz ate o fim. O que cabe a quem esta confuso tambem mora aqui. */
#include <string.h>
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static unsigned mask_of(const uint8_t *w, uint8_t x){ return rd16(w + 0x3018 + x); }
/* Apaga os bits v e diz se algum estava aceso. */
static unsigned take(uint8_t *p, unsigned v){ unsigned had = *p & v; *p = (uint8_t)(*p & ~v); return had; }
static unsigned take16(uint8_t *p, unsigned v){ unsigned had = rd16(p) & v; wr16(p, rd16(p) & ~v); return had; }

/* ---- escolha automatica ---- */
/* Os sorteios abaixo devolvem o golpe; 0 em *ok = nada a escolher. */
static uint8_t known_magic(uint8_t *w, const uint8_t *rom, uint8_t y, int *ok){
    if((w[0x3ee5 + y] & 8) || !w[0x3cf8 + y]){ *ok = 0; return 0; }
    wr16(w + 0xee, rd16(w + 0x302c + y));
    return mg_c2_rand_known(w, rom, 0xd8, w[0x3cf8 + y]);
}
static uint8_t known_lore(uint8_t *w, const uint8_t *rom, uint8_t y, int *ok){
    if((w[0x3ee5 + y] & 8) || !w[0x3a87]){ *ok = 0; return 0; }
    wr16(w + 0xee, rd16(w + 0x302c + y) + 0xd8u);
    return (uint8_t)(mg_c2_rand_known(w, rom, 0x60, w[0x3a87]) + 0x8b);
}
static uint8_t known_sword(uint8_t *w, const uint8_t *rom, uint8_t y, int *ok){
    if(!((w[0x3ba4 + y] | w[0x3ba5 + y]) & 2)){ *ok = 0; return 0; }
    return (uint8_t)(mg_c2_rand_below(w, rom, (uint8_t)(w[0x2020] + 1)) + 0x55);
}
static uint8_t pick_attack(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t y, int *ok){
    *ok = 1;
    switch(command){
    case 0x02: case 0x17: return known_magic(w, rom, y, ok);
    case 0x07: return known_sword(w, rom, y, ok);
    case 0x0a: return mg_c2_rand_blitz(w, rom);
    case 0x10: return mg_c2_rand_rage(w, rom, y);
    case 0x13: return mg_c2_rand_dance(w, rom, y);
    case 0x0c: return known_lore(w, rom, y, ok);
    case 0x03: *ok = w[0x1cf6] > 0x0f; return 0;
    case 0x1d: return mg_c2_rand_magitek(w, rom);
    case 0x09: return mg_c2_rand_tool(w, rom);
    default: return 0;
    }
}
/* Um dos comandos do menu, por sorteio; devolve golpe << 8 | comando. */
uint16_t mg_c2_confused_choice(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned from = 0x202eu + ((x * 6u) & 255u);
    uint8_t v = w[0x3ee5 + x], n;
    int i;
    w[0xfe] = w[0xff] = 0;
    for(i = 0; i < 4; i++) w[0xf6 + 2 * i] = w[from + 3 * i];
    w[0xf5] = 5;
    w[0xf4] = v & 0x10 ? 0 : (uint8_t)(v << 2 | (w[0x3395 + x] ^ 0x80) | w[0x3a97]);
    for(i = 6; i >= 0; i -= 2){
        uint8_t command = w[0xf6 + i], at, bit, attack = 0;
        int ok = 0;
        if(!(command & 0x80)){
            bit = mg_c2_bit_position(command, 0, &at);
            ok = (rom[0x204d0u + at] & bit) && ((w[0xf4] & 0x80) || (rom[0x204d4u + at] & bit));
        }
        if(ok) attack = pick_attack(w, rom, command, x, &ok);
        if(!ok){ command = 0xff; w[0xf5]--; }
        w[0xf6 + i] = command;
        w[0xf7 + i] = attack;
    }
    n = mg_c2_rand_below(w, rom, w[0xf5]);
    for(i = 8; i >= 0; i -= 2)
        if(!(w[0xf6 + i] & 0x80) && !n--) return (uint16_t)rd16(w + 0xf6 + i);
    return 0;
}
/* Decide o que x vai fazer: roteiro, ordem ja dada ou, sem controle, sorteio. */
void mg_c2_action_choose(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t node, command, attack;
    wr16(w + 0xb8, 0);
    if(w[0x322c + x] == 0xff) w[0x322c + x] = 0;
    mg_c2_defend_clear(w, x);
    w[0x3e4c + x] &= 0xfa;
    node = w[0x32cc + x];
    if(x >= 8){
        if(node & 0x80){ w[0x3a7a] = 0x1f; mg_c2_action_normal(w, rom, x); return; }
    } else {
        take(w + 0x3a4a, w[0x3018 + x]);
        if(!(w[0x3255 + x] & 0x80)){ mg_c2_ai_turn(w, rom, x); return; }
    }
    if(!(node & 0x80)){
        for(;;){
            unsigned at = (node * 2u) & 255u;
            wr16(w + 0xb8, rd16(w + 0x3520 + at));
            mg_c2_command_delay(w, rom, x, w[0x3420 + at], w[0x3421 + at]);
            wr16(w + 0x3520 + at, rd16(w + 0xb8));
            if(w[0x3184 + node] == node) return;
            node = w[0x3184 + node];
        }
    }
    if(w[0x3ef8 + x] & 1){ command = 0x13; attack = mg_c2_rand_dance(w, rom, x); }
    else if(w[0x3ef9 + x] & 1){ command = 0x10; attack = mg_c2_rand_rage(w, rom, x); }
    else if(w[0x3ee4 + x] & 8){ command = 0x1d; attack = mg_c2_rand_magitek(w, rom); }
    else {
        uint16_t what = mg_c2_confused_choice(w, rom, x);
        if((what & 0xff) == 0x17){                                         /* duas magias */
            int ok = 1;
            attack = known_magic(w, rom, x, &ok);
            if(!ok) w[0xf5]--;
            mg_c2_command_delay(w, rom, x, 2, attack);
            mg_c2_action_normal(w, rom, x);
            wr16(w + 0xb8, 0);
        }
        what = mg_c2_roulette_fix(what);
        command = (uint8_t)what;
        attack = (uint8_t)(what >> 8);
    }
    mg_c2_command_delay(w, rom, x, command, attack);
    mg_c2_action_normal(w, rom, x);
}

/* ---- as filas ---- */
/* Quem recebeu a vez se prepara: escolhe a acao e assume a pose. */
void mg_c2_turn_prepare(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned at;
    uint8_t command;
    mg_c2_flag1_set(w, x, 0x80);
    if(w[0x3aa0 + x] & 0x50) return;
    w[0x3aa1 + x] = (uint8_t)((w[0x3aa1 + x] & 0x7f) | 1);
    mg_c2_action_choose(w, rom, x);
    if(w[0x32cc + x] & 0x80) return;
    at = (w[0x32cc + x] * 2u) & 255u;
    command = w[0x3420 + at];
    if(command >= 0x1e) return;
    w[0x2d6f] = command;
    if(command == 0x16){                                                   /* o salto tira da tela */
        if(!(w[0x3205 + x] & 0x80)) return;
        if(x < 8){ wr16(w + 0x3f28, 0x16); wr16(w + 0x3f2a, rd16(w + 0x3520 + at)); }
        wr16(w + 0x3f2c, rd16(w + 0x3f2c) | mask_of(w, x));
        w[0x3ef9 + x] |= 0x20;
        mg_c2_panel_copy(w);
        at = 0xfe;                                  /* descuido do original: le os alvos do no 127 */
    } else if(x >= 8) return;
    mg_c2_gfx_queue_clear(w);
    mg_c2_gfx_clear(w);
    wr16(w + 0xb8, rd16(w + 0x3520 + at));
    w[0x2d6e] = 0x0c;
    w[0x2d72] = 0xff;
    mg_c2_gfx_actors(w, x);
    mg_c2_gfx_store_targets(w);
    mg_c2_gfx_call(w, 4);
}
static void turn_done(uint8_t *w){ w[0x2d6e] = 0x0d; w[0x2d72] = 0xff; mg_c2_gfx_call(w, 4); }
/* Mimica: troca a ordem pela ultima acao do grupo. */
static void mimic_load(uint8_t *w, const uint8_t *rom, uint8_t x, unsigned at){
    int jump = w[0x3f28] == 0x16;
    wr16(w + 0x3420 + at, rd16(w + (jump ? 0x3f28 : 0x3f20)));
    wr16(w + 0x3520 + at, rd16(w + (jump ? 0x3f2a : 0x3f22)));
    if(jump || w[0x3f24] == 0x12) return;
    wr16(w + 0x3a7a, rd16(w + 0x3f24));
    wr16(w + 0xb8, rd16(w + 0x3f26));
    w[0xb1] |= 0x40;
    mg_c2_action_normal(w, rom, x);
}
/* A vez de x na fila de execucao: uma acao da sua lista. */
void mg_c2_turn_run(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t node, next, command;
    w[0x3406] = 0x80 | w[0x3406] >> 1;
    for(;;){
        w[0xb5] = w[0x3a7c] = 0x12;
        node = w[0x32cc + x];
        if(node & 0x80) break;
        if(w[0x3420 + 2 * node] == 0x12) mimic_load(w, rom, x, 2u * node);
        command = mg_c2_action_load(w, rom, x, node, 1);
        if(command == 0x1f){
            mg_c2_action_remove(w, x);
            if(w[0x3a97] || !(w[0x3395 + x] & 0x80) || (w[0x3ee5 + x] & 0x30)) mg_c2_control_attack(w, rom, x);
            else mg_c2_ai_turn(w, rom, x);
            continue;
        }
        if(command == 0x16 && !take16(w + 0x3f2c, mask_of(w, x))){          /* ainda vai saltar */
            wr16(w + 0x3f2c, rd16(w + 0x3f2c) | mask_of(w, x));
            w[0x3aa0 + x] = (uint8_t)((w[0x3aa0 + x] | 8) & 0xdf);
            w[0x3ab5 + x] = 0;
            mg_c2_queue_prepare(w, x);
            return;
        }
        node = w[0x32cc + x];
        next = w[0x3184 + node];
        if(next == node){
            w[0xb1] &= 0x7f;
            next = 0xff;
            if(x == w[0x3404] && !--w[0x3402]) w[0x3404] = 0xff;
        }
        if(w[0x3aa0 + x] & 0x50){ mg_c2_flag1_set(w, x, 0x80); return; }
        w[0x3184 + node] = 0xff;
        w[0x32cc + x] = next;
        break;
    }
    w[0x3aa0 + x] = (uint8_t)((w[0x3aa0 + x] & 0xd7) | 0x40);
    if(w[0x3aa0 + x] & 1){
        w[0x3204 + x] |= 4;
        w[0x3205 + x] |= 0x80;
        mg_c2_action_run(w, rom, x);
        mg_c2_mimic_save(w, rom, x);
    }
    w[0xb0] |= 0xa0;
    if(!take(w + 0x3a46, 0x10) && w[0x32cc + x] != 0xff){ w[0x3406] = x; return; }
    if(!(w[0x3aa0 + x] & 8) && w[0x3219 + x] != 0xff) w[0x3219 + x]++;
    w[0x322c + x] = 0xff;
    w[0x3ab5 + x] = 0;
    w[0xb0] &= 0x7f;
    turn_done(w);
}
/* Segunda metade do roteiro do inimigo: o que ele faz quando e atacado. */
static void counter_script(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned mask = mask_of(w, x), again;
    wr16(w + 0x3a98, 0);
    if(!take16(w + 0x33fc, mask)) return;
    if(take16(w + 0x3a56, mask)){                                          /* acabou de morrer */
        again = rd16(w + 0x33fe) & mask;
        wr16(w + 0x33fe, rd16(w + 0x33fe) | mask);
    } else again = !(w[0x3404] & 0x80) && x != w[0x3404];
    if(again || (rd16(w + 0x3e60 + x) & 0xb000) || (rd16(w + 0x3e74 + x) & 0x0210) || !(w[0x3395 + x] & 0x80))
        wr16(w + 0x3a98, 0xffff);                                          /* so os comandos internos */
    wr16(w + 0xf0, rd16(w + 0x3268 + x));
    wr16(w + 0xf2, rd16(w + 0x3d20 + x));
    wr16(w + 0xf4, rd16(w + 0x3241 + x));
    mg_c2_ai_run(w, rom, x);
    wr16(w + 0x3d20 + x, rd16(w + 0xf2));
    w[0x3241 + x] = w[0xf5];
}
/* Revide de x. */
void mg_c2_counter_run(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t node, next;
    int run = 1;
    w[0x3407] = 0x80 | w[0x3407] >> 1;
    w[0xb1] |= 1;
    for(;;){
        node = w[0x32cd + x];
        if(node & 0x80) return;
        if(mg_c2_action_load(w, rom, x, node, 0) != 0x1f) break;
        mg_c2_action_remove(w, (uint8_t)(x + 1));
        counter_script(w, rom, x);
    }
    node = w[0x32cd + x];
    next = w[0x3184 + node];
    w[0x32cd + x] = next == node ? 0xff : next;
    w[0x3184 + node] = 0xff;
    if(w[0xb5] < 0x1e && x < 8){
        uint8_t m = w[0x3018 + x];
        if(w[0x3a39] & m) run = 0;
        else if(!(w[0x3a40] & m)) run = w[0x3a77] && !(w[0x3aa0 + x] & 0x50);
    }
    if(run){
        w[0x3204 + x] |= 4;
        mg_c2_action_run(w, rom, x);
        mg_c2_mimic_save(w, rom, x);
    }
    if(w[0x32cd + x] != 0xff) w[0x3407] = x;
    else if(!(w[0xb0] & 0x80)) turn_done(w);
}

/* ---- o laco ---- */
/* Depois de um menu fechado com equipamento trocado, refaz os atributos. */
void mg_c2_equip_changed(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 3; i >= 0; i--){
        uint8_t x = (uint8_t)(2 * i);
        unsigned c;
        if(!w[0x2f30 + i]) continue;
        w[0x2f30 + i] = 0;
        w[0xee] = (uint8_t)i;
        w[0xef] = x;
        c = rd16(w + 0x3010 + x);
        w[0x1620 + c] = w[0x2b9a + 5 * i];
        w[0x161f + c] = w[0x2b86 + 5 * i];
        w[0x1614 + c] = w[0x3ee4 + x];
        mg_c2_equip_update(w, rom, w[0x3ed9 + x]);
        mg_c2_equip_to_battle(w, x);
        mg_c2_menu_commands(w, rom, x);
        mg_c2_immunity_update(w, x);
    }
}
static void menus_refresh(uint8_t *w){
    int i;
    for(i = 6; i >= 0; i -= 2)
        if(take(w + 0x3a58, w[0x3018 + i])){ w[0x10] = (uint8_t)(i >> 1); mg_c2_gfx_call(w, 0x0b); }
}
/* Nomes e quantidade dos inimigos na tela, e se da para fugir. */
void mg_c2_enemy_list(uint8_t *w){
    unsigned i, k;
    memset(w + 0x200d, 0xff, 8);
    memset(w + 0x2015, 0, 8);
    w[0xb1] &= 0xf9;
    if(w[0x201f] == 2 && (w[0x2eac] & w[0x2f2f]) && (w[0x2ead] & w[0x2f2f])) w[0xb1] |= 2;
    w[0x3a3b] = w[0x3eca] = 0;
    for(i = 0; i < 12; i += 2){
        uint8_t m = w[0x3021 + i], v = w[0x3c88 + i];
        unsigned kind = rd16(w + 0x3388 + i);
        if(!(w[0x3aa8 + i] & 1) || (w[0x3a3a] & m) || !(w[0x3409] & m) || (w[0x3eec + i] & 0xc2)) continue;
        if(v & 8) w[0xb1] |= 6;
        w[0x3a3b] = (uint8_t)(w[0x3a3b] + (v & 1 ? 6 : 2));
        if(w[0x3c9d + i] & 4) continue;                                    /* nome escondido */
        for(k = 0; k < 8; k += 2){
            if(rd16(w + 0x200d + k) & 0x8000){ wr16(w + 0x200d + k, kind); wr16(w + 0x3eca, rd16(w + 0x3eca) + 1); }
            if(rd16(w + 0x200d + k) == kind){ wr16(w + 0x2015 + k, rd16(w + 0x2015 + k) + 1); break; }
        }
    }
    if(w[0x201f] == 3 || (w[0xb0] & 0x40)) w[0x3a3b] = 0;
    if(w[0x3a42]) w[0xb1] |= 2;
}
/* Primeira metade de uma volta: tudo que vem antes de testar o fim da luta.
 * Devolve 1 quando algo aconteceu e a volta recomeca. */
unsigned mg_c2_loop_before_end(uint8_t *w, const uint8_t *rom){
    uint8_t v;
    w[0xbe]++;
    if(!w[0x3402]) w[0x3402] = 0xff;
    mg_c2_gfx_call(w, 1);
    mg_c2_equip_changed(w, rom);
    v = w[0x3a58] ? 0xfe : 0xff;                                           /* X que sobra dos lacos acima */
    if(w[0x3a58]) menus_refresh(w);
    if(w[0x340a] != 0xff){ mg_c2_immediate_run(w, rom, v, w[0x340a]); return 1; }
    if(take(w + 0x3a46, 4)){ mg_c2_veldt_reset(w, rom); return 1; }
    v = w[0x3407];
    while((v & 0x80) && w[0x3a68] != w[0x3a69]) v = w[0x3920 + w[0x3a68]++];
    if(!(v & 0x80)){ mg_c2_counter_run(w, rom, v); return 1; }
    if(take(w + 0x2f2f, w[0x3a3a])) return 1;
    if(take(w + 0xb0, 0x20)){ mg_c2_enemy_list(w); mg_c2_gfx_call(w, 6); }
    w[0xb0] &= 0xfb;
    return 0;
}
/* Segunda metade: preparo e execucao. Devolve 0 se ninguem tinha o que fazer. */
unsigned mg_c2_loop_after_end(uint8_t *w, const uint8_t *rom){
    uint8_t v;
    memset(w + 0x33fc, 0xff, 4);
    w[0xb1] &= 0xfe;
    while(w[0x3a64] != w[0x3a65]){
        v = w[0x3720 + w[0x3a64]++];
        if(!(v & 0x80)){ mg_c2_turn_prepare(w, rom, v); return 1; }
    }
    v = w[0x3406];
    while(v & 0x80){
        if(w[0x3a66] == w[0x3a67]){ w[0x3a95] = 0; return 0; }
        v = w[0x3820 + w[0x3a66]++];
    }
    mg_c2_turn_run(w, rom, v);
    return 1;
}

/* ---- o relogio ---- */
/* Ajusta a ordem vinda do menu: sorteia o que o menu nao decide e soma o
 * numero do primeiro golpe de cada comando. Devolve golpe << 8 | comando. */
uint16_t mg_c2_command_fix(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t command, uint8_t attack){
    uint8_t at, bit;
    unsigned sum;
    int i;
    if(command == 0x17) command = 2;
    switch(command){
    case 0x19: if(attack == 0xff) attack = w[0x3344 + x]; w[0x3f2e] |= w[0x3018 + x]; break;
    case 0x01: case 0x08: w[0x32f4 + x] = attack; break;
    case 0x0f:                                                             /* cacamniqueis */
        i = attack;
        attack = rom[0x24e4au + i];
        if(i < 2){ w[0xb8 + i] = rom[0x24e52u + i]; w[0xb8] ^= w[0x3a40]; }
        if(attack == 0xff) attack = mg_c2_rand_esper(w, rom);
        break;
    case 0x13: w[0x32e1 + x] = w[0x3a6f] = attack; attack = mg_c2_rand_dance(w, rom, x); break;
    case 0x10: w[0x33a8 + x] = attack; attack = mg_c2_rand_rage(w, rom, x); break;
    case 0x0a: if(!(attack & 0x80) && !(w[0x1d28] & mg_c2_bit_from_index(attack))) attack = 0xff; break;
    default: break;
    }
    for(i = 4; i >= 0; i--)
        if(command == rom[0x24e3cu + i]){
            sum = attack + rom[0x24e41u + i];
            attack = sum > 0xff ? 0xee : (uint8_t)sum;
        }
    bit = mg_c2_bit_position(command, 0, &at);
    if(rom[0x24e46u + at] & bit) wr16(w + 0xb8, 0);
    return (uint16_t)(attack << 8 | command);
}
static void menu_order(uint8_t *w, const uint8_t *rom, uint8_t x, uint16_t what){
    wr16(w + 0x3a7a, what);
    if(rd16(w + 0x3ee4 + x) & 0x2002) wr16(w + 0xb8, 0);
    mg_c2_action_normal(w, rom, x);
}
/* Passa para as filas as ordens que o jogador deu nos menus. */
void mg_c2_menu_orders(uint8_t *w, const uint8_t *rom){
    for(;;){
        uint8_t y = w[0x3a6a], x = (uint8_t)(w[0x2bae + y] << 1);
        if(w[0x2bae + y] & 0x80) return;
        mg_c2_queue_prepare(w, x);
        mg_c2_flag0_clear(w, x, 0x7b);
        w[0x2bae + y] = 0xff;
        w[0x3a6a] = (uint8_t)((y + 8) & 0x18);
        wr16(w + 0xb8, rd16(w + 0x2bb1 + y));
        menu_order(w, rom, x, mg_c2_command_fix(w, rom, x, w[0x2baf + y], w[0x2bb0 + y]));
        if(w[0x2baf + y] != 0x17) continue;
        y = (uint8_t)(y + 3);                                              /* a segunda magia */
        wr16(w + 0xb8, rd16(w + 0x2bb1 + y));
        menu_order(w, rom, x, (uint16_t)(w[0x2bb0 + y] << 8 | 0x17));
    }
}
/* Pose de espera entre dar a ordem e agir. */
void mg_c2_wait_tick(uint8_t *w, uint8_t x){
    unsigned v = rd16(w + 0x3ab4 + x) + (rd16(w + 0x3ac8 + x) >> 1);
    wr16(w + 0x3ab4 + x, v);
    if(v < 0x10000 && (v >> 8) < w[0x322c + x]) return;
    w[0x322c + x] = 0xff;
    mg_c2_queue_execute(w, x);
    mg_c2_flag0_set(w, x, 0x20);
}
static void condemn(uint8_t *w, const uint8_t *rom, uint8_t x){
    w[0xb8] = 0x0d;
    mg_c2_action_immediate(w, rom, 0x26, x);
}
/* Estados que acabam sozinhos: parar, refletir, congelar e dormir. */
static void status_timers(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t ended){
    if(w[0x3f0c + x] && !--w[0x3f0c + x]) ended |= 2;
    if(w[0x3f0d + x] && !--w[0x3f0d + x]) ended |= 4;
    if(w[0x3cf9 + x] && !--w[0x3cf9 + x]) ended |= 8;
    w[0xb8] = ended;
    if(ended) mg_c2_action_immediate(w, rom, 0x29, x);
}
/* Tentativa de fuga de um personagem. */
static void escape_try(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t m = w[0x3018 + x];
    if(x >= 8 || !w[0x2f45] || ((w[0x3a39] | w[0x3a40]) & m)) return;
    if(!w[0x3a3b]){ w[0x3a38] |= m; mg_c2_escape_queue(w, rom, x); return; }
    w[0x3d70 + x] = (uint8_t)(w[0x3d70 + x] + mg_c2_rand_below(w, rom, w[0x3d71 + x]) + 1);
    if(w[0x3d70 + x] >= w[0x3a3b]) w[0x3a38] |= m;
}
/* Veneno, regeneracao, sugar e o dreno de quem agarrou. */
static void drains(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t what;
    if(w[0x3aa1 + x] & 0x10) return;
    if(take(w + 0x3e4c + x, 0x10)){ what = w[0x3ee4 + x] & 4; if(!what) return; }
    else if(take(w + 0x3e4c + x, 8)){
        what = (w[0x3ee5 + x] | w[0x3e4d + x]) & 0x40;
        if(!what) what = w[0x3ef8 + x] & 2;
        if(!what) return;
    } else {
        if(w[0x3358 + x] & 0x80) return;
        wr16(w + 0xb8, mask_of(w, w[0x3358 + x]));
        wr16(w + 0x3a7a, 0x2d);
        mg_c2_action_retaliate(w, rom, x);
        mg_c2_flag1_set(w, x, 0x10);
        return;
    }
    w[0x3a7b] = what;
    w[0x3a7a] = 0x22;
    mg_c2_action_retaliate(w, rom, x);
    mg_c2_flag1_set(w, x, 0x10);
}
/* Um dezesseis avos da ronda: dez casas para os atores e seis para o resto. */
void mg_c2_counters_tick(uint8_t *w, const uint8_t *rom){
    uint8_t n = w[0x3a91]++ & 15, x = (uint8_t)(2 * n);
    unsigned v;
    int i;
    if(n == 10){                                                           /* roleta parou em alguem */
        if(w[0x2f43] & 0x80) return;
        x = mg_c2_mask_to_actor(w, (uint16_t)rd16(w + 0x2f42));
        wr16(w + 0x2f42, 0xffff);
        condemn(w, rom, x);
    } else if(n == 11){
        wr16(w + 0x3a44, rd16(w + 0x3a44) + 1);
        for(i = 0; i < 20; i += 2)
            if((w[0x3aa0 + i] & 1) && !(w[0x3ee4 + i] & 0xc0)) wr16(w + 0x3dc0 + i, rd16(w + 0x3dc0 + i) + 1);
    } else if(n == 15){                                                    /* grupo segurando L+R */
        if(!w[0x2f45]) return;
        if(w[0xb1] & 2){
            if(w[0xb0] & 4) return;
            w[0xb0] |= 4;
            mg_c2_action_immediate(w, rom, 0x2a, 0x0a);
        } else if(!(w[0x3a91] & 0x70)) mg_c2_escape_queue(w, rom, 0x0a);
    }
    if(n >= 10 || !(w[0x3aa0 + x] & 1)) return;
    v = w[0x3adc + x] + w[0x3add + x];
    w[0x3adc + x] = (uint8_t)v;
    if(v < 0x100) return;
    if(w[0x3af1 + x]){ if(!--w[0x3af1 + x]) status_timers(w, rom, x, 1); return; }
    if(w[0x3aa0 + x] & 0x10) return;
    if(w[0x3b05 + x] >= 2 && --w[0x3b05 + x] == 1) condemn(w, rom, x);
    escape_try(w, rom, x);
    drains(w, rom, x);
    status_timers(w, rom, x, 0);
    v = ++w[0x3af0 + x] & 7;
    if(v == 2) w[0x3e4c + x] |= 0x10;
    else if(!(v & 3)) w[0x3e4c + x] |= 8;
}
/* Medidores que o painel desenha. */
void mg_c2_gauges_copy(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++){
        w[0x2022 + i] = (uint8_t)(w[0x3219 + 2 * i] - 1);
        w[0x2026 + i] = w[0x3b04 + 2 * i];
        w[0x202a + i] = w[0x3b05 + 2 * i];
    }
}
/* Chamada a cada quadro; o tempo so anda se passaram dois quadros ($0E). */
void mg_c2_clock(uint8_t *w, const uint8_t *rom){
    int i;
    mg_c2_menu_orders(w, rom);
    if(w[0x2f41] & w[0x3a8f]){ w[0x3a6c] = w[0x0e]; return; }              /* menu aberto no modo de espera */
    if(w[0x3a6c] == w[0x0e] || (uint8_t)(w[0x3a6c] + 1) == w[0x0e]) return;
    if(!++w[0x3a3e]) w[0x3a3f]++;
    mg_c2_counters_tick(w, rom);
    for(i = 0x12; i >= 0; i -= 2){
        uint8_t x = (uint8_t)i, v, m = w[0x3018 + i];
        if(x == w[0x3ee2]) mg_c2_morph_tick(w, rom, x);
        v = w[0x3aa0 + x];
        if(!(v & 1) || x == w[0x33f8] || (v & 0x74)) continue;
        if((v & 8) && (!w[0x2f45] || (w[0x3ee4 + x] & 2) || !m || (m & (w[0x3f2c] | w[0x3a40])))) mg_c2_wait_tick(w, x);
        if(w[0x3219 + x]) mg_c2_gauge_tick(w, rom, x);
    }
    mg_c2_gauges_copy(w);
    w[0x3a6c] = w[0x0e];
}

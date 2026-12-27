/* Sexto grupo de rotinas do banco C2: o ciclo completo de uma acao (comando,
 * consequencias, revides, menus) e a montagem da formacao de inimigos. */
#include <string.h>
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void and16(uint8_t *p, unsigned v){ wr16(p, rd16(p) & v); }
static unsigned mask_of(const uint8_t *w, uint8_t x){ return rd16(w + 0x3018 + x); }
static void clear_bits(uint8_t *p, unsigned v){ *p = (uint8_t)(*p & ~v); }
static unsigned shift_left(uint8_t *p){ unsigned c = *p >> 7; *p = (uint8_t)(*p << 1); return c; }

/* ---- depois de cada acao ---- */
/* Copia PV, PM e estados do grupo para a area que o painel mostra. */
void mg_c2_panel_copy(uint8_t *w){
    static const uint16_t FROM[6] = {0x3bf4, 0x3c1c, 0x3c08, 0x3c30, 0x3ee4, 0x3ef8};
    unsigned i;
    for(i = 0; i < 6; i++) memcpy(w + 0x2e78 + 8 * i, w + FROM[i], 8);
}
/* Mortos, petrificados e zumbis: solta lacos, revive com a reliquia etc. */
void mg_c2_after_action(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 0x12; i >= 0; i -= 2){
        uint8_t x = (uint8_t)i;
        if(!(w[0x3aa0 + x] & 1) || (mask_of(w, x) & rd16(w + 0x2f4e))) continue;
        mg_c2_control_check(w, x);
        if(w[0x3ee4 + x] & 0x82) wr16(w + 0x3bf4 + x, 0);
        if(w[0x3ee4 + x] & 0xc2){ w[0x3a3a] |= w[0x3019 + x]; mg_c2_links_release(w, rom, x); }
        if(!(w[0x3ee4 + x] & 0x80)) continue;
        if(x < 8 && w[0x3ed8 + x] == 0x0e) w[0x3a6e] = 6;
        mg_c2_jump_landed(w, x);
        if(w[0x3ee4 + x] & 2) mg_c2_revive_status(w, x);
        if((w[0x3ee4 + x] & 0x80) && (w[0x3ef9 + x] & 4)) mg_c2_reraise(w, rom, x, w[0x3ef9 + x]);
    }
    for(i = 0x12; i >= 0; i -= 2) mg_c2_control_release_all(w, (uint8_t)i);
    mg_c2_panel_copy(w);
}

/* Quais dos quatro comandos do menu estao apagados (bit 7 do segundo byte). */
void mg_c2_menu_commands(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned at = rd16(rom + 0x2544a + x), n, off;
    int i;
    uint8_t c;
    w[0x3a58] |= w[0x3018 + x];
    w[0xef] = (uint8_t)((w[0x3ee4 + x] & 0x20) | (~(w[0x3ba4 + x] | w[0x3ba5 + x]) & 0x82));
    for(n = 0; n < 4; n++, at += 3){
        c = w[at];
        off = 0;
        if((c & 0x80) || ((w[0xef] & 0x20) && !(rom[0xffe00u + 2u * c] & 4))) off = 1;   /* vazio ou imp */
        else {
            for(i = 7; i >= 0 && rom[0x252e9u + i] != c; i--) {}
            switch(i){
            case 0: off = w[0x1cf6] <= 0x0f; break;                   /* sem tempo de transformacao */
            case 1: off = w[0xef] >> 7; break;                        /* arma sem a marca $80 */
            case 2: off = w[0xef] >> 1 & 1; break;                    /* arma sem a marca $02 */
            case 3: case 4: case 5: off = w[0x3ee5 + x] >> 3 & 1; break;   /* mudo */
            case 6: case 7: if(w[0x3c58 + x] & 1) w[at + 2] = 0x4e; break;
            default: break;
            }
        }
        w[at + 1] = (uint8_t)(w[at + 1] >> 1 | off << 7);
    }
    w[0xee] = 0;
}

/* Entrada ou saida da forma de esper: troca o comando e calcula a duracao. */
void mg_c2_morph_change(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned leaving = !(w[0x3ef9 + x] & 8), i, at = (x * 6u) & 255u, v;
    if(!(w[0xb1] & 1) && !w[0x3219 + x]) mg_c2_flag0_set(w, x, 0x88);
    w[0xee] = (uint8_t)(3 + leaving);
    for(i = 0; i < 4; i++, at = (at + 3) & 255u) if(w[0x202e + at] == w[0xee]) w[0x202e + at] ^= 7;
    if(leaving){
        mg_c2_morph_save(w);
        w[0x3ee2] = 0xff;
        w[0x3b04 + x] = 0;
        if(x < 8) mg_c2_menu_commands(w, rom, x);
        wr16(w + 0x3f30, 0);
        return;
    }
    if(!(w[0x3ee2] & 0x80) || (w[0x3ebb] & 4)) return;
    w[0x3ee2] = x;
    wr16(w + 0x3f30, 0xffff);
    v = mg_c2_div(0xffff, w[0x1cf6], 0);
    if(w[0x3ebb] & 2) v >>= 1;
    v >>= 3;
    if(v >= 0x800) v = 0x7ff;
    wr16(w + 0x3f32, v + 1);
}

/* Pedidos pendentes de cada ator em $3204, do bit 7 ao bit 0. */
void mg_c2_pending_updates(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 0x12; i >= 0; i -= 2){
        uint8_t x = (uint8_t)i, *ask = w + 0x3204 + x;
        if(!(w[0x3aa0 + x] & 1)) continue;
        w[0x32e0 + x] &= 0x7f;
        if((w[0x3ee4 + x] & 0x80) || (w[0x3aa1 + x] & 0x40)) mg_c2_turn_reset(w, x);
        if(*ask){
            if(*ask & 1) mg_c2_extra_turn(w, x);
            if(shift_left(ask)) mg_c2_magic_enable(w, x);
            if(shift_left(ask)){ mg_c2_action_remove_all(w, rom, x); mg_c2_flag1_set(w, x, 0x80); }
            if(shift_left(ask)) mg_c2_condemn_start(w, rom, x);
            if(shift_left(ask)) mg_c2_condemn_stop(w, x);
            if(shift_left(ask) && x < 8) mg_c2_menu_commands(w, rom, x);
            if(shift_left(ask)) mg_c2_speed_rates(w, x);
            if(shift_left(ask)) mg_c2_morph_change(w, rom, x);
            shift_left(ask);
        }
        mg_c2_turn_check(w, x);
        mg_c2_turn_release(w, x);
        if(w[0x3aa0 + x] & 0x50) mg_c2_defend_clear(w, x);
        mg_c2_near_fatal(w, rom, x);
    }
}

/* Quem chega ($2F4E) e quem sai ($2F4C) da luta. */
void mg_c2_actors_enter(uint8_t *w){
    int i;
    for(i = 0x12; i >= 0; i -= 2){
        unsigned m = mask_of(w, (uint8_t)i), had = rd16(w + 0x2f4e) & m;
        and16(w + 0x2f4e, ~m);
        if(!had) continue;
        w[0x2f2f] |= (uint8_t)(m >> 8);
        mg_c2_flag0_set(w, (uint8_t)i, 1);
        w[0x3ee4 + i] &= 0x1d;
        w[0x3ef9 + i] &= 0xdf;
        mg_c2_first_strike(w, (uint8_t)i);
    }
}
void mg_c2_actors_leave(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 0x12; i >= 0; i -= 2){
        unsigned m = mask_of(w, (uint8_t)i), had = rd16(w + 0x2f4c) & m;
        and16(w + 0x2f4c, ~m);
        if(!had) continue;
        clear_bits(w + 0x2f2f, m >> 8);
        mg_c2_flag0_clear(w, (uint8_t)i, 0xfe);
        w[0x3ef9 + i] |= 0x20;
        mg_c2_links_release(w, rom, (uint8_t)i);
    }
}
/* Inimigo morto que ainda tem algo a fazer continua na tela. */
void mg_c2_keep_dead(uint8_t *w){
    int i;
    for(i = 0x0a; i >= 0; i -= 2){
        uint8_t m = w[0x3021 + i];
        if(!(m & w[0x3a3a])) continue;
        if((w[0x3f01 + i] & 0x20) || (w[0x3e54 + i] & 0x80) || w[0x32d5 + i] == 0xff) clear_bits(w + 0x2f2f, m);
    }
}

/* Ficha de um item para o menu: tipo, alvo e quem pode usar. */
void mg_c2_item_entry(uint8_t *w, const uint8_t *rom, uint8_t item){
    const uint8_t *r = rom + 0x185000u + 0x1eu * item;
    uint8_t kind;
    int x;
    unsigned who = 0;
    w[0x2e73] = 0x80;
    w[0x2e76] = 0xff;
    w[0x2e72] = item;
    if(item == 0xff) return;
    w[0x2e74] = r[0x0e];
    clear_bits(w + 0x2e73, (r[0] << 2) & 0x80);
    w[0x2e73] |= (r[0] << 1) & 0x20;
    kind = rom[0x25549u + (r[0] & 7)];
    w[0x2e73] |= (uint8_t)(kind << 1);
    if(kind & 0x80) return;
    for(x = 6; x >= 0; x -= 2) who = who << 1 | !(rd16(w + 0x3a20 + x) & rd16(r + 1));
    wr16(w + 0xee, who);
    w[0x2e76] = (uint8_t)who;
}
/* Devolve ao inventario o que foi roubado ou nao foi gasto. */
void mg_c2_items_return(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 6; i >= 0; i -= 2){
        uint8_t had = w[0x3a8c] & w[0x3018 + i];
        clear_bits(w + 0x3a8c, w[0x3018 + i]);
        if(!had || w[0x32f4 + i] == 0xff) continue;
        mg_c2_item_entry(w, rom, w[0x32f4 + i]);
        w[0x2e75] = 1;
        mg_c2_gfx_call(w, 5);
        w[0x32f4 + i] = 0xff;
    }
}

/* ---- revides ---- */
void mg_c2_party_counter(uint8_t *w, const uint8_t *rom, uint8_t x){
    uint8_t r;
    if(w[0x3e4c + x] & 1){ w[0x3a7a] = 7; w[0x3a7b] = 0x56; mg_c2_action_retaliate(w, rom, x); return; }
    if(!w[0xb9]) return;
    if(x == w[0x3416] && ((r = mg_c2_rand(w, rom)) & 1)){     /* o cao interceptou o golpe */
        w[0x3a7b] = (uint8_t)(0xfc + (r >> 1 & 1));
        w[0x3a7a] = 2;
        mg_c2_action_retaliate(w, rom, x);
        return;
    }
    if((w[0x3018 + x] & w[0x3419]) || !(w[0x3c58 + x] & 2) || mg_c2_rand(w, rom) >= 0xc0) return;
    if((rd16(w + 0x3ee4 + x) & 0xa0ca) || (rd16(w + 0x3ef8 + x) & 0x3211)) return;
    w[0x3a7a] = 0;
    w[0x3a7b] = 0;
    mg_c2_action_retaliate(w, rom, x);
}
void mg_c2_counters(uint8_t *w, const uint8_t *rom){
    int i;
    for(i = 0x12; i >= 0; i -= 2){
        uint8_t x = (uint8_t)i;
        if(!(w[0x3aa0 + x] & 1) || !w[0x341a]) continue;
        wr16(w + 0xb8, 0);
        if(w[0x32e0 + x] & 0x80){
            uint8_t from = (uint8_t)(w[0x32e0 + x] << 1);
            w[0xee] = from;
            if(x != from){
                wr16(w + 0xb8, mask_of(w, from));
                and16(w + 0x33fe, ~mask_of(w, x));
            }
        }
        if(!(mask_of(w, x) & rd16(w + 0x3a56)) && ((w[0xb1] & 1) || !rd16(w + 0xb8))) continue;
        if(!(w[0x3269 + x] & 0x80) && (w[0x32cd + x] & 0x80)){           /* roteiro de revide */
            w[0x3a7a] = 0x1f;
            mg_c2_action_retaliate(w, rom, x);
        } else if(x < 8 && (w[0x11a2] & 1)) mg_c2_party_counter(w, rom, x);
    }
}

/* ---- a acao inteira ---- */
/* Le o no `node` da fila; devolve o comando. `turn` = veio da fila normal. */
uint8_t mg_c2_action_load(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t node, unsigned turn){
    unsigned at = (node * 2u) & 255u, side;
    uint8_t command;
    wr16(w + 0xb8, rd16(w + 0x3520 + at));
    wr16(w + 0x3a7c, rd16(w + 0x3420 + at));
    wr16(w + 0xb5, rd16(w + 0x3420 + at));
    command = w[0x3420 + at];
    if(turn && command < 0x1d){
        uint8_t had = w[0x3a4a] & w[0x3018 + x];
        clear_bits(w + 0x3a4a, w[0x3018 + x]);
        if(had) wr16(w + 0xb8, 0);
    }
    w[0x3a4c] = w[0x3620 + at];
    if(!(w[0x3ee4 + x] & 0x20) || command >= 0x1e || (rom[0xffe00u + 2u * command] & 4)) return command;
    w[0x3a4c] = 0;                                            /* imp: so sabe lutar */
    side = x >= 8;
    w[0xb8 + side] &= w[0x3a40 + side];
    wr16(w + 0x3a7c, 0);
    wr16(w + 0xb5, 0);
    wr16(w + 0xb8, mg_c2_rand_target(w, rom, (uint16_t)rd16(w + 0xb8)));
    return command;
}
/* Executa o comando em $B5 e todas as consequencias. */
void mg_c2_action_run(uint8_t *w, const uint8_t *rom, uint8_t x){
    mg_c2_gfx_queue_clear(w);
    w[0xb0] |= 0x10;
    w[0xb4] = 6;
    w[0xbd] = 0;
    w[0x3a89] = w[0x3ec9] = w[0x3a8e] = 0;
    w[0xb2] = w[0xb3] = 0xff;
    memset(w + 0x3410, 0xff, 16);
    mg_c2_command(w, rom, w[0xb5], x);
    w[0x3417] = 0xff;
    mg_c2_gfx_command(w, 0xff);
    mg_c2_after_action(w, rom);
    mg_c2_counters(w, rom);
    mg_c2_keep_dead(w);
    mg_c2_gfx_call(w, 4);
    mg_c2_living_update(w);
    mg_c2_actors_enter(w);
    mg_c2_pending_updates(w, rom);
    mg_c2_actors_leave(w, rom);
    mg_c2_items_return(w, rom);
}
/* Proxima acao imediata da fila $340A. */
void mg_c2_immediate_run(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t node){
    uint8_t next;
    mg_c2_action_load(w, rom, x, node, 0);
    next = w[0x3184 + node];
    w[0x340a] = next == w[0x340a] ? 0xff : next;
    w[0x3184 + node] = 0xff;
    w[0xb1] |= 1;
    mg_c2_action_run(w, rom, x);
}

/* ---- montagem da formacao ---- */
void mg_c2_formation_load(uint8_t *w, const uint8_t *rom){
    unsigned bits = rd16(w + 0x3eb9), id;
    const uint8_t *r;
    int i;
    for(i = 0x1c; i >= 0; i -= 4, bits <<= 1)
        if((bits & 0x8000) && rd16(rom + 0xf3780 + i) == rd16(w + 0x11e0)) wr16(w + 0x11e0, rd16(rom + 0xf3782 + i));
    wr16(w + 0xee, bits);
    if(w[0x11e1] & 0x80){                                     /* uma de quatro, por acaso */
        w[0x11e1] &= 0x7f;
        wr16(w + 0x11e0, rd16(w + 0x11e0) + (mg_c2_rand(w, rom) & 3u));
    }
    id = rd16(w + 0x11e0);
    if(w[0x3ed5] & 0x80) wr16(w + 0x3ed4, id);
    r = rom + 0xf5900u + ((id * 4u) & 0xffffu);
    wr16(w + 0x2f4a, rd16(r + 2));
    wr16(w + 0x2f48, rd16(r) ^ 0xf0);
    memcpy(w + 0x3f44, rom + 0xf6200u + ((id * 15u) & 0xffffu), 16);
}
/* Enderecos do roteiro principal ($3254) e do de revide ($3268). */
void mg_c2_monster_script(uint8_t *w, const uint8_t *rom, uint16_t monster, uint8_t y){
    uint16_t at = (uint16_t)rd16(rom + 0xf8400u + ((monster * 2u) & 0xffffu));
    wr16(w + 0x3254 + y, at);
    while(mg_c2_ai_skip(rom, at, &at) != 0xff) {}
    if(rom[0xf8700u + at] != 0xff) wr16(w + 0x3268 + y, at);
}
void mg_c2_monster_load(uint8_t *w, const uint8_t *rom, uint16_t monster, uint8_t y){
    const uint8_t *name = rom + 0xfc050u + ((monster * 8u) & 0xffffu), *r = rom + 0xf0000u + ((monster * 32u) & 0xffffu);
    unsigned v;
    int i;
    wr16(w + 0x1ff9 + y, monster);
    wr16(w + 0x33a8 + y, monster);
    mg_c2_monster_script(w, rom, monster, y);
    wr16(w + 0x3308 + y, rd16(rom + 0xf3000u + ((monster * 4u) & 0xffffu)));
    wr16(w + 0x3380 + y, monster);
    memcpy(w + 0xf8, name, 8);
    for(i = 0x12; i >= 8; i -= 2){                            /* nomes iguais dividem a mesma linha */
        unsigned other = rd16(w + 0x1ff9 + i);
        if((other & 0x8000) || memcmp(name, rom + 0xfc050u + ((other * 8u) & 0xffffu), 8)) continue;
        wr16(w + 0x3380 + y, other);
        break;
    }
    wr16(w + 0x3bb8 + y, rd16(r + 5));
    wr16(w + 0x3d84 + y, rd16(r + 0x0c));
    wr16(w + 0x3d98 + y, rd16(r + 0x0e));
    if(!(w[0x3a47] & 0x80)){
        wr16(w + 0x3c08 + y, rd16(r + 0x0a));
        wr16(w + 0x3c30 + y, rd16(r + 0x0a));
        wr16(w + 0x3bf4 + y, rd16(r + 8));
        wr16(w + 0x3c1c + y, rd16(r + 8));
        if(rd16(w + 0x3ed4) == 0x01cf){                       /* este guarda os PV entre as lutas */
            wr16(w + 0x33fa, y);
            if(rd16(w + 0x3ebe)) wr16(w + 0x3bf4 + y, rd16(w + 0x3ebe));
        }
    }
    v = w[0x3c1d + y] >> 1;
    w[0x3b40 + y] = (uint8_t)(v < 0x19 ? v + 0x10 : 0x28);
    w[0x3b68 + y] = r[1];
    w[0x3ca8 + y] = r[0x1a];
    w[0x3b54 + y] = mg_c2_evade_convert(r[3]);
    w[0x3b55 + y] = mg_c2_evade_convert(r[4]);
    w[0x3b7c + y] = r[2];
    w[0x3b18 + y] = r[0x10];
    w[0x3b19 + y] = r[0];
    w[0x3b41 + y] = mg_c2_add_half(r[7]);
    w[0x3e4c + y] |= r[0x1e] & 0x82;
    w[0x3c80 + y] = r[0x13];
    mg_c2_monster_traits(w, rom, (uint16_t)(monster * 32u), y);
    w[0x3c81 + y] = rom[0xf37c0u + rd16(w + 0x33a8 + y)];
    if(mg_c2_first_strike(w, y)) w[0xb1] |= 0x80;
    w[0x3b2c + y] = (uint8_t)((mg_c2_rand(w, rom) & 7) + 0x38);
    mg_c2_immunity_fix(w, y);
}
void mg_c2_monsters_load(uint8_t *w, const uint8_t *rom){
    unsigned extra = (w[0x3f45] << 2) & 255u, high = (w[0x3f52] << 2) & 255u;
    int i;
    for(i = 5; i >= 0; i--, extra <<= 1) w[0x3aa8 + 2 * i] = extra >> 7 & 1;
    for(i = 5; i >= 0; i--){
        unsigned hi = high >> 7 & 1;
        uint8_t id = w[0x3f46 + i];
        high <<= 1;
        w[0xee] = (uint8_t)high;
        w[0x3a73] = (uint8_t)(w[0x3a73] << 1);
        if(w[0x3a97] & 0x80){ id = w[0x0206]; if(hi) continue; }          /* coliseu */
        else if(id == 0xff && hi) continue;                                /* lugar vazio */
        mg_c2_monster_load(w, rom, (uint16_t)(hi << 8 | id), (uint8_t)(8 + 2 * i));
        w[0x3a73]++;
    }
}
/* Acao $20: a luta vira outra formacao ($B8). */
void mg_c2_formation_change(uint8_t *w, const uint8_t *rom, uint8_t x){
    int i;
    (void)x;
    w[0x11e0] = w[0xb8];
    w[0x3a47] = (uint8_t)((w[0x3a47] & 0x7f) | (~w[0xb9] & 0x80));         /* bit 7: conserva os PV */
    w[0x11e1] = w[0xb9] & 0x7f;
    mg_c2_formation_load(w, rom);
    for(i = 0x0a; i >= 0; i -= 2){
        wr16(w + 0x3aa8 + i, 0);
        wr16(w + 0x3e54 + i, 0);
        wr16(w + 0x2001 + i, 0xffff);
        wr16(w + 0x320c + i, 0xffbc);
    }
    mg_c2_monsters_load(w, rom);
    mg_c2_status_update_all(w);
    mg_c2_after_action(w, rom);
    mg_c2_pending_updates(w, rom);
    mg_c2_living_update(w);
    mg_c2_immunity_update_all(w);
    mg_c2_formation_pick(w, rom);
    w[0x3a2b] = w[0x3a75];
    w[0x3a2a] = w[0x201e];
    mg_c2_gfx_command16(w, (uint16_t)(w[0xb6] << 8 | 0x12));
}

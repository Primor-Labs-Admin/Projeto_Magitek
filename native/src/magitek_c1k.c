/* Batalha na tela (banco C1), decima primeira parte: os comandos proprios de
 * cada golpe. O roteiro da peca pede um deles pelo numero (duas listas, a de
 * C1:C88B e a de C2:C08C); quando o comando comeca, $5B aponta para o numero e
 * os dados vem logo depois. Cada um serve a um ou a poucos golpes. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

static unsigned from_byte(unsigned v){ return v & 0x80 ? v | 0xff00 : v; }
static unsigned row_of(unsigned who){ return who << 5 & 0xff; }                /* a fileira do personagem em $61B7 */
static unsigned foe_low(unsigned who){ return foe_of(who & 0xf); }
static void put(uint8_t *w, unsigned to, unsigned from){ memmove(w + to, w + from, 2); }

/* ---- o personagem ---- */
void mg_c1_own_end_ally(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c1_piece_ally(w);
    (void)rom;
    wr16(piece(w, END_X), rd16(w + 0x61b7 + y) + rd16(w + 0x61d4 + y));
    wr16(piece(w, END_Y), rd16(w + 0x61b9 + y));
}
void mg_c1_own_ally_home(uint8_t *w, const uint8_t *rom){ (void)rom; memset(w + 0x61c5 + mg_c1_piece_ally(w), 0, 4); memset(piece(w, MOVE_X), 0, 4); }
void mg_c1_own_side_keep(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x60b2] = w[0x61be + mg_c1_piece_ally(w)]; w[0x60b1] = w[0x7b10 + *piece(w, FROM)]; }
void mg_c1_own_side_back(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x61be + mg_c1_piece_ally(w)] = w[0x60b2]; w[0x7b10 + *piece(w, FROM)] = w[0x60b1]; }
void mg_c1_own_orbit_start(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c1_piece_ally(w);
    (void)rom;
    memmove(piece(w, MOVE_X), w + 0x61c5 + y, 4);
    piece(w, AT_X)[0] = w[0x7b10 + *piece(w, FROM)] ? 0 : 0x80;
    piece(w, AT_X)[1] = 4;
    *piece(w, AT_Y) = (uint8_t)(*piece(w, WIDE) * 4 + 8);
}
static void at_figure(uint8_t *w, unsigned y){
    wr16(piece(w, AT_X), rd16(w + 0x61b7 + y) + rd16(w + 0x61c5 + y) + rd16(w + 0x61d4 + y) + 8);
    wr16(piece(w, AT_Y), rd16(w + 0x61b9 + y) + rd16(w + 0x61c7 + y));
}
void mg_c1_own_at_actor(uint8_t *w, const uint8_t *rom){ (void)rom; at_figure(w, mg_c1_piece_ally(w)); }
void mg_c1_own_at_target(uint8_t *w, const uint8_t *rom){ (void)rom; at_figure(w, row_of(*piece(w, TO))); }
/* Quem esta mais baixo na tela que a peca fica na frente dela. */
void mg_c1_own_behind(uint8_t *w, const uint8_t *rom){
    unsigned i;
    (void)rom;
    mg_c1_allies_priority(w, 0x30);
    wr16(w + 0x24, rd16(piece(w, AT_Y)) + rd16(piece(w, MOVE_Y)) + 0x46);
    for(i = 0; i < 4; i++) if(rd16(w + 0x24) >= rd16(w + 0x8043 + 2 * i)) w[0x61bd + 32 * i] = 0x20;
    for(i = 0; i < 6; i++) w[0x80dc + 2 * i] = rd16(w + 0x24) >= rd16(w + 0x8027 + 2 * i) ? 0x21 : 0x31;
}
void mg_c1_own_allies_priority(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x10] = (uint8_t)order(w, rom, 1);
    for(i = 0; i < 4; i++) w[0x61bd + 32 * i] = (uint8_t)((w[0x61bd + 32 * i] & 0xcf) | w[0x10]);
    skip(w, 1);
}
/* A figura `who` e todas as que vem depois dela na fila passam para tras. */
void mg_c1_figures_below(uint8_t *w, uint8_t who){
    unsigned x;
    for(x = 0; x < 40 && w[0x7a21 + x] != (who & 0x7f); x += 4);
    for(; x < 40; x += 4){
        unsigned v = w[0x7a21 + x];
        if(v >= 4) w[0x80dc + 2 * ((v - 4) & 7)] = 0x21; else w[0x61bd + 32 * v] = 0x20;
    }
}
void mg_c1_own_below_target(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_figures_front(w); mg_c1_figures_below(w, *piece(w, TO)); }
void mg_c1_own_below_actor(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_figures_front(w); mg_c1_figures_below(w, *piece(w, FROM)); }
void mg_c1_own_foe_behind(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); (void)rom; if(who & 0x80) w[0x80dc + foe_of(who & 0x7f)] &= 0xcf; }
void mg_c1_own_target_flip(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); (void)rom; if(!(who & 0x80)) w[0x61be + row_of(who)] ^= 0x80; }
static uint8_t *colors_of(uint8_t *w, unsigned who){ return who & 0x80 ? w + 0x80db + foe_low(who) : w + 0x61bc + row_of(who); }
void mg_c1_own_target_colors(uint8_t *w, const uint8_t *rom){ uint8_t *p = colors_of(w, *piece(w, TO)); (void)rom; *p = (uint8_t)((*p & 0xf1) | 6); }
void mg_c1_own_target_colors_back(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); (void)rom; *colors_of(w, who) = w[0x616e + (who & 0x80 ? who & 0xf : who)]; }
void mg_c1_own_target_mark(uint8_t *w, const uint8_t *rom){                    /* $6191: quem o golpe ja pegou */
    unsigned who = *piece(w, TO);
    if(!(who & 0x80)) return;
    w[0x10] = (uint8_t)mg_c1_bit(rom, ((who & 0xf) - 4) & 0xff);
    skip(w, 1);
    if(order(w, rom, 0) & 1) w[0x6191] |= w[0x10]; else w[0x6191] &= w[0x10] ^= 0xff;
}
void mg_c1_own_foe_gone(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO);
    if(who & 0x80) w[0xe9e6] &= w[0x22] = (uint8_t)~mg_c1_bit(rom, ((who & 0x7f) - 4) & 0xff);
}
static void flash_mark(uint8_t *w, const uint8_t *rom, unsigned who){
    if(who & 0x80) w[0x619d] = (uint8_t)mg_c1_bit(rom, ((who & 0x7f) - 4) & 0xff);
    else w[0x619c] = (uint8_t)mg_c1_bit(rom, who & 3);
}
void mg_c1_own_flash(uint8_t *w, const uint8_t *rom){                          /* os dois lados piscam juntos */
    if(order(w, rom, 1)) w[0x619c] = w[0x619d] = 0;
    else{ flash_mark(w, rom, *piece(w, FROM)); flash_mark(w, rom, *piece(w, TO)); }
    skip(w, 1);
}
static void look_again(uint8_t *w, const uint8_t *rom, unsigned who){ w[0x7b78] = (uint8_t)who; mg_c1_ally_check(w, rom); }
void mg_c1_own_target_status(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO);
    if(who & 0x80) return;
    w[0x10] = who & 3;
    w[0x2ebd + row_of(who & 3)] |= 0x10;
    look_again(w, rom, who & 3);
}
void mg_c1_own_target_imp(uint8_t *w, const uint8_t *rom){                     /* vira ou desvira sapo */
    unsigned who = *piece(w, TO);
    if(!(who & 0x80)){
        w[0x10] = who & 3;
        w[0x2ebd + row_of(who & 3)] ^= 0x20;
        look_again(w, rom, who & 3);
        return;
    }
    w[0x62c2 + ((who & 0x7f) - 4)] ^= 1;
    mg_c1_foes_load(w, rom);
    wr16(w + 0x10, 0x2000);
    mg_c1_video_copy(w, rom, 0x7e, 0xae3f, 0x3000);
}
void mg_c1_own_actor_status(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, FROM), i;
    if(!(who & 0x80)){
        for(i = 0; i < 4; i++){ w[0x10 + i] = (uint8_t)order(w, rom, 1 + i); w[0x2ebd + row_of(who & 3) + i] ^= w[0x10 + i]; }
        look_again(w, rom, who & 3);
    }
    skip(w, 4);
}
void mg_c1_own_target_row(uint8_t *w, const uint8_t *rom){ unsigned y = row_of(*piece(w, TO)); (void)rom; if(!(*piece(w, TO) & 0x80)){ w[0x2ec5 + y] ^= 1; w[0x61c0 + y] = 0; } }
void mg_c1_own_target_row_step(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO), y = row_of(who & 3);
    if(who & 0x80) return;
    wr16(w + 0x10, from_byte(rom[C2(w[0x2ec5 + y] & 1 ? 0xa87f : 0xa86f) + ((4 * w[0x201f] + (who & 3)) & 0xff)]));
    w[0x61c0 + y] = 4;
    add16(w + 0x61c9 + y, rd16(w + 0x10));
}
void mg_c1_own_allies_present(uint8_t *w, const uint8_t *rom){ (void)rom; memset(w + 0x61ae, 0, 4); }
void mg_c1_own_foes_hide(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x61ab] = 0; }
void mg_c1_own_foes_shift(uint8_t *w, const uint8_t *rom){ unsigned i; wr16(w + 0x10, from_byte(order(w, rom, 1))); for(i = 0; i < 12; i += 2) add16(w + 0x80c3 + i, rd16(w + 0x10)); skip(w, 1); }
void mg_c1_own_foe_back(uint8_t *w, const uint8_t *rom){ (void)rom; put(w, 0x80cf + rd16(w + 0xecb6), 0xecb4); }
void mg_c1_own_foe_up(uint8_t *w, const uint8_t *rom){                         /* o alvo sai por cima da tela */
    unsigned who = *piece(w, TO), x = foe_low(who);
    (void)rom;
    memset(w + 0x8057, 0, 12);
    if(!(who & 0x80)) return;
    wr16(w + 0x8057 + x, 0xfff8);
    put(w, 0xecb4, 0x80cf + x);
    add16(w + 0x80cf + x, 0u - 0x100);
    wr16(w + 0xecb6, x);
}
void mg_c1_own_foe_place(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, FROM), y = foe_of(who & 0x7f);
    (void)rom;
    if(!(who & 0x80)) return;
    memmove(piece(w, KEEP_X), w + 0x80c3 + y, 2);
    memmove(piece(w, KEEP_Y), w + 0x80cf + y, 2);
    wr16(w + 0x80b7 + y, 0);
    wr16(w + 0x80ab + y, 0);
}
static void foes_art(uint8_t *w, unsigned add){ unsigned i; for(i = 0; i < 12; i += 2) w[0x80db + i] = (uint8_t)(w[0x80db + i] + add); }
void mg_c1_own_foes_colors_other(uint8_t *w, const uint8_t *rom){ (void)rom; foes_art(w, 0x0a); }
void mg_c1_own_foes_colors_same(uint8_t *w, const uint8_t *rom){ (void)rom; foes_art(w, 0u - 0x0a); }
void mg_c1_own_sides_swap(uint8_t *w, const uint8_t *rom){ unsigned i; (void)rom; for(i = 0; i < 4; i++){ w[0x61c0 + 32 * i] = 0; w[0x61be + 32 * i] ^= 0x40; w[0x7b10 + i] ^= 1; } }
static void allies_run(uint8_t *w, unsigned by, uint8_t pose){
    unsigned i;
    for(i = 0; i < 0x80; i += 32){ add16(w + 0x61c9 + i, by); if(!(w[0x2ebd + i] & 0xc0)) w[0x61c0 + i] = pose; }
}
void mg_c1_own_allies_left(uint8_t *w, const uint8_t *rom){ (void)rom; allies_run(w, 0u - 4, 4); }
void mg_c1_own_allies_right(uint8_t *w, const uint8_t *rom){ (void)rom; allies_run(w, 4, 3); }
void mg_c1_own_swap_ends(uint8_t *w, const uint8_t *rom){
    uint8_t who = *piece(w, FROM), keep[4];
    (void)rom;
    *piece(w, FROM) = *piece(w, TO);
    *piece(w, TO) = who;
    memcpy(keep, piece(w, START_X), 4);
    memmove(piece(w, START_X), piece(w, END_X), 4);
    memcpy(piece(w, END_X), keep, 4);
}
static unsigned target_row(uint8_t *w){ unsigned y = row_of(*piece(w, TO)); wr16(w + 0x7af8, y); return y; }
/* Volta ao lugar guardado, sem nenhum desvio. */
static void place_ally(uint8_t *w, unsigned y, unsigned px, unsigned py){
    wr16(w + 0x61b7 + y, px);
    wr16(w + 0x61b9 + y, py);
    memset(w + 0x61c5 + y, 0, 4);
    memset(w + 0x61d2 + y, 0, 4);
}
void mg_c1_own_target_catch(uint8_t *w, const uint8_t *rom){
    unsigned y = target_row(w), x = *piece(w, TO) << 1 & 0xff;
    (void)rom;
    put(w, 0x6256 + x, 0x61b7 + y);
    put(w, 0x625e + x, 0x61b9 + y);
    wr16(w + 0x61b7 + y, rd16(piece(w, START_X)));
    wr16(w + 0x61b9 + y, rd16(piece(w, START_Y)) - 0x30);
}
void mg_c1_own_target_drop(uint8_t *w, const uint8_t *rom){
    unsigned y = target_row(w), x = *piece(w, TO) << 1 & 0xff;
    (void)rom;
    place_ally(w, y, rd16(w + 0x6256 + x), rd16(w + 0x625e + x));
}

/* ---- saltos no roteiro ---- */
static void go_one(uint8_t *w, const uint8_t *rom, unsigned which){ wr16(w + 0x22, 2 * which); skip(w, 1 + 2 * which); go_to(w, rom); }
void mg_c1_own_go_flip(uint8_t *w, const uint8_t *rom){ go_one(w, rom, *piece(w, FLIP) ? 1 : 0); }
/* 0 a 3 pela disposicao da luta; no ataque pelos lados, conforme o lugar de quem age. */
unsigned mg_c1_battle_side(uint8_t *w){
    unsigned v = w[0x201f] & 3, who = *piece(w, FROM);
    if(v != 3) return v;
    return who & 0x80 || who < 2 ? 2 : 1;
}
void mg_c1_own_go_side(uint8_t *w, const uint8_t *rom){ go_one(w, rom, mg_c1_battle_side(w)); }
static void skip_by(uint8_t *w, unsigned n){ wr16(w + 0x22, n); skip(w, n); }
void mg_c1_own_skip_present(uint8_t *w, const uint8_t *rom){ unsigned who = *piece(w, TO); if(who & 0x80 || w[0x61ae + who]) skip_by(w, order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_skip_last(uint8_t *w, const uint8_t *rom){ skip(w, 1); if(w[0xec10]) skip_by(w, order(w, rom, 0)); }
void mg_c1_own_skip_side(uint8_t *w, const uint8_t *rom){ skip(w, 1); if(!(*piece(w, SIDE) & 0x80)) skip_by(w, order(w, rom, 0)); }
void mg_c1_own_wait_wall(uint8_t *w, const uint8_t *rom){                      /* repete ate a peca 5 encostar */
    unsigned x = *piece(w, START_X);
    (void)rom;
    w[0x10] = (uint8_t)(x >> 3);
    w[0x12] = (uint8_t)(((0u - x) & 0xff) >> 3);
    w[0x14] = (w[0x201f] & 3) == 2 ? 0 : 8;
    if(!(w[0x6f3b] & 1)){
        x = ((w[0x6f3a] - w[0x14]) & 0xff) >> 3;
        if(x == w[0x10] || x == w[0x12]) return;
    }
    add16(w + 0x5b, 0u - 3);
}

/* ---- andar ---- */
void mg_c1_own_angles_random(uint8_t *w, const uint8_t *rom){ *piece(w, ANGLE) = (uint8_t)mg_c1_random(w, rom); *piece(w, RADIUS) = (uint8_t)mg_c1_random(w, rom); }
void mg_c1_own_angle_random(uint8_t *w, const uint8_t *rom){ wr16(piece(w, ANGLE), mg_c1_random(w, rom)); }
void mg_c1_own_angle_zero(uint8_t *w, const uint8_t *rom){ (void)rom; wr16(piece(w, ANGLE), 0); }
void mg_c1_own_keep_zero(uint8_t *w, const uint8_t *rom){ (void)rom; wr16(piece(w, KEEP_X), 0); }
void mg_c1_own_move_zero(uint8_t *w, const uint8_t *rom){ (void)rom; memset(piece(w, MOVE_X), 0, 4); }
void mg_c1_own_along(uint8_t *w, const uint8_t *rom){ mg_c1_piece_along(w, rom); }
void mg_c1_own_art_first(uint8_t *w, const uint8_t *rom){ (void)rom; *piece(w, ART) = 0; }
void mg_c1_own_at_end(uint8_t *w, const uint8_t *rom){ (void)rom; memmove(piece(w, AT_X), piece(w, END_X), 4); }
void mg_c1_own_at(uint8_t *w, const uint8_t *rom){ wr16(piece(w, AT_X), order(w, rom, 1)); wr16(piece(w, AT_Y), order(w, rom, 2)); skip(w, 2); }
void mg_c1_own_follow_first(uint8_t *w, const uint8_t *rom){                   /* vai junto com a primeira do grupo de oito */
    unsigned x = rd16(w + 0x7af6), y = x & 0xff80;
    (void)rom;
    memmove(w + AT_X + x, w + AT_X + y, 4);
    memmove(w + MOVE_X + x, w + MOVE_X + y, 4);
}
void mg_c1_own_copy_last(uint8_t *w, const uint8_t *rom){                      /* igual a peca anterior */
    (void)rom;
    memmove(piece(w, START_X), piece(w, START_X - 0x10), 8);
    memmove(piece(w, FLIP), piece(w, FLIP - 0x10), 2);
    memmove(piece(w, AT_X), piece(w, AT_X - 0x10), 4);
    memmove(piece(w, MOVE_X), piece(w, MOVE_X - 0x10), 4);
}
static void wave_to(uint8_t *w, const uint8_t *rom, unsigned angle, unsigned field, int add){
    mg_c1_wave(w, rom, (uint8_t)angle);
    wr16(piece(w, field), rd16(w + 0x22) + (add ? rd16(piece(w, field)) : 0));
}
void mg_c1_own_orbit_eight(uint8_t *w, const uint8_t *rom){                    /* raio fixo, girando em oito */
    w[0x24] = 0x30;
    wave_to(w, rom, *piece(w, ANGLE) ^ *piece(w, RADIUS), MOVE_Y, 0);
    wave_to(w, rom, *piece(w, ANGLE) + 0x20u, MOVE_X, 0);
    *piece(w, ANGLE) -= 4;
}
void mg_c1_own_orbit_open(uint8_t *w, const uint8_t *rom){                     /* o circulo se abre ate $30 */
    w[0x24] = *piece(w, RADIUS);
    wave_to(w, rom, *piece(w, ANGLE), MOVE_Y, 0);
    wave_to(w, rom, *piece(w, ANGLE) + 0x40u, MOVE_X, 0);
    *piece(w, ANGLE) -= 4;
    if((uint8_t)(*piece(w, RADIUS) + 2) < 0x30) *piece(w, RADIUS) += 2;
}
static void drift(uint8_t *w, const uint8_t *rom, unsigned size, unsigned angle){
    w[0x24] = (uint8_t)size;
    wave_to(w, rom, angle, MOVE_X, 1);
    wave_to(w, rom, angle + 0x40, MOVE_Y, 1);
}
void mg_c1_own_drift(uint8_t *w, const uint8_t *rom){ drift(w, rom, 0x20, 8u * w[0x0e]); }
void mg_c1_own_drift_small(uint8_t *w, const uint8_t *rom){ drift(w, rom, 0x10, 32u * w[0x0e]); }
void mg_c1_own_bob(uint8_t *w, const uint8_t *rom){ w[0x24] = 0x18; wave_to(w, rom, 4u * *piece(w, KEEP_X), MOVE_Y, 1); ++*piece(w, KEEP_X); }
static void swing(uint8_t *w, const uint8_t *rom, unsigned size){
    w[0x24] = (uint8_t)size;
    wave_to(w, rom, piece(w, KEEP_X)[1], MOVE_Y, 0);
    piece(w, KEEP_X)[1] = (uint8_t)(piece(w, KEEP_X)[1] + order(w, rom, 1));
    skip(w, 1);
}
void mg_c1_own_swing(uint8_t *w, const uint8_t *rom){ swing(w, rom, 0x50); }
void mg_c1_own_swing_small(uint8_t *w, const uint8_t *rom){ swing(w, rom, 0x20); }
/* tamanho, passo e fase vem do roteiro; o angulo fica em $64E8 */
static void ride(uint8_t *w, const uint8_t *rom, unsigned field, int add){
    w[0x24] = (uint8_t)order(w, rom, 1);
    wave_to(w, rom, *piece(w, KEEP_X) | order(w, rom, 3), field, add);
    w[0x22] = (uint8_t)order(w, rom, 2);
    *piece(w, KEEP_X) += w[0x22];
    skip(w, 3);
}
void mg_c1_own_ride_x(uint8_t *w, const uint8_t *rom){ ride(w, rom, MOVE_X, 0); }
void mg_c1_own_ride_y(uint8_t *w, const uint8_t *rom){ ride(w, rom, MOVE_Y, 0); }
void mg_c1_own_ride_near(uint8_t *w, const uint8_t *rom){                      /* o quadro mostra se vem ou se vai */
    unsigned a = *piece(w, KEEP_X) | 0x80;
    *piece(w, ART) = a < 0x90 ? 1 : a < 0xa0 ? 2 : 0;
    ride(w, rom, MOVE_Y, 1);
}
void mg_c1_own_far_end(uint8_t *w, const uint8_t *rom){                        /* pula para o fim da linha */
    unsigned n = rd16(piece(w, RADIUS));
    do n = (n + 8) & 0xffff; while(n < rd16(piece(w, FAR)));
    wr16(piece(w, RADIUS), n - 8);
    mg_c1_piece_ally_along(w, rom);
}
static void slow_turn(uint8_t *w, const uint8_t *rom){ w[0x60af] = 8; w[0x60b0] = 0; w[0x22] = mg_c1_random(w, rom) & 7; }
void mg_c1_own_aim_side(uint8_t *w, const uint8_t *rom){ slow_turn(w, rom); *piece(w, AIM) = (uint8_t)((*piece(w, FLIP) ? 0xfc : 0x7c) + w[0x22]); }
void mg_c1_own_aim_near(uint8_t *w, const uint8_t *rom){
    unsigned v;
    slow_turn(w, rom);
    v = (*piece(w, FLIP) ? (0xfc + order(w, rom, 2)) & 0xff : 0x7c) + w[0x22];
    *piece(w, AIM) = (uint8_t)(v + (v >> 8) + order(w, rom, 1));              /* o original deixa o vai-um entrar */
    skip(w, 2);
}
void mg_c1_own_chase_start(uint8_t *w, const uint8_t *rom){
    unsigned who = *piece(w, TO), y, x;
    mg_c1_piece_ally(w);
    w[0x26] = *piece(w, FLIP) & 0x40 ? 0xe8 : 0x18;
    if(who & 0x80){
        y = foe_of(who);
        *piece(w, END_X) = (uint8_t)(w[0x800f + y] + w[0x26]);
        *piece(w, END_Y) = (uint8_t)(w[0x8027 + y] - 8);
    }else{
        y = 2 * (who & 3);
        x = w[0x8033 + y] + w[0x26];
        *piece(w, END_X) = (uint8_t)(x > 0xff ? w[0x8033 + y] : x);
        *piece(w, END_Y) = (uint8_t)(w[0x8043 + y] - 8);
    }
    mg_c1_ally_aim(w, rom);
    *piece(w, AIM) = (uint8_t)(w[0x85] + 0x28);
    w[0x60af] = 4;
    w[0x60b0] = 0;
}
void mg_c1_own_from_triangle(uint8_t *w, const uint8_t *rom){
    w[0x7d] = w[0x6154];
    wr16(piece(w, START_X), w[0x6154]);
    w[0x7e] = w[0x6155];
    wr16(piece(w, START_Y), w[0x6155]);
    w[0x7f] = *piece(w, END_X);
    w[0x80] = *piece(w, END_Y);
    mg_c1_aim(w, rom);
    *piece(w, LEFT) = w[0x88];
    *piece(w, AIM) = w[0x85];
    memmove(piece(w, FAR), w + 0x86, 2);
    wr16(piece(w, RADIUS), 0);
}
static void place_now(uint8_t *w, unsigned to){ wr16(w + to, rd16(piece(w, AT_X)) + rd16(piece(w, MOVE_X))); wr16(w + to + 2, rd16(piece(w, AT_Y)) + rd16(piece(w, MOVE_Y))); }
void mg_c1_own_triangle_here(uint8_t *w, const uint8_t *rom){ (void)rom; place_now(w, 0x10); w[0x6154] = w[0x10]; w[0x6155] = w[0x12]; }
void mg_c1_own_circle_here(uint8_t *w, const uint8_t *rom){ (void)rom; place_now(w, 0x22); w[0x9614] = w[0x22]; w[0x9615] = w[0x24]; }
void mg_c1_own_hide_back(uint8_t *w, const uint8_t *rom){ uint8_t *p = piece(w, HIDDEN); (void)rom; *p = (uint8_t)((*p & 0xfe) | ((uint8_t)(*piece(w, ANGLE) + 0x40) >> 7)); }
void mg_c1_own_rise(uint8_t *w, const uint8_t *rom){                           /* a invocacao assenta na altura do desenho */
    unsigned n = (0x10u - w[0x616c]) & 0xff;
    (void)rom;
    wr16(w + 0x24, n ? 0x2c : 0x34);
    wr16(w + 0x22, 8 * n);
    add16(piece(w, AT_Y), rd16(w + 0x22) - rd16(w + 0x24));
    mg_c1_figures_front(w);
    mg_c1_figures_below(w, *piece(w, FROM));
    w[0x61bd + row_of(*piece(w, FROM))] = 0x30;
}
static void lean(uint8_t *w, int up){                                          /* meia altura do alvo menos a da peca */
    wr16(w + 0x10, 4 * *piece(w, TALL));
    wr16(w + 0x12, 8 * *piece(w, 0x6a30));
    add16(piece(w, AT_Y), up ? rd16(w + 0x12) - rd16(w + 0x10) : rd16(w + 0x10) - rd16(w + 0x12));
}
void mg_c1_own_foot_up(uint8_t *w, const uint8_t *rom){ (void)rom; lean(w, 1); }
void mg_c1_own_foot_down(uint8_t *w, const uint8_t *rom){ (void)rom; lean(w, 0); }
void mg_c1_own_art_ally(uint8_t *w, const uint8_t *rom){ *piece(w, ART) = rom[C1(0xcb15) + w[0xebfb + order(w, rom, 1)]]; skip(w, 1); }

/* ---- a espiral e as linhas da tela ---- */
void mg_c1_own_spiral_center(uint8_t *w, const uint8_t *rom){ (void)rom; memmove(w + 0x5f9e, piece(w, MOVE_X), 2); memmove(w + 0x5f8e, piece(w, MOVE_Y), 2); }
void mg_c1_own_spiral_start(uint8_t *w, const uint8_t *rom){
    memset(w + 0x5f6d, 0, 0x40);
    mg_c1_random(w, rom);
    w[0x5f7d] = 0x10;
    w[0x24] = w[0x1a] = 8;
    wr16(w + 0x1c, 0x100);
    mg_c1_waves_row_sparse(w, rom, 0x44f5, 0);
    memset(w + 0x63b0, 0, 0x100);
}
static void lines_fill(uint8_t *w, unsigned to, unsigned count, unsigned value){ unsigned i; for(i = 0; i < count; i++) wr16(w + to + 4 * i, value); }
void mg_c1_own_front_lines_zero(uint8_t *w, const uint8_t *rom){ (void)rom; memset(w + 0x4af5, 0, 0x25c); }
void mg_c1_own_back_lines_zero(uint8_t *w, const uint8_t *rom){ (void)rom; memset(w + 0x43f5, 0, 0x25c); }
static void lines_up(uint8_t *w, unsigned to){ unsigned i; for(i = 0; i < 151; i++) add16(w + to + 4 * i, 0xffff); }
void mg_c1_own_back_lines_up(uint8_t *w, const uint8_t *rom){ (void)rom; lines_up(w, 0x43f7); }
void mg_c1_own_front_lines_up(uint8_t *w, const uint8_t *rom){ (void)rom; lines_up(w, 0x4af7); }
/* A camada se dobra: cada linha se repete tantas vezes quanto manda a tabela, ate o meio e de volta. */
static void lines_fold(uint8_t *w, const uint8_t *rom, unsigned to, unsigned at, unsigned back){
    unsigned x = 0, y = 0, half, a;
    wr16(w + 0x10, rd16(w + at) - rd16(w + at + 7));
    for(half = 0; half < 2; half++) for(;;){
        wr16(w + 0x12, rom[C2(0xd39f) + (x & 0xffff)]);
        a = rd16(w + 0x10);
        do{
            wr16(w + to + y, a--);
            y += 4;
            if(y == (half ? 0x25c : 0x12c)) break;
            add16(w + 0x12, 0xffff);
        }while(rd16(w + 0x12));
        if(half && y == 0x25c) return;
        wr16(w + 0x10, a - 1);
        if(!half && y == 0x12c) break;
        add16(w + 0x14, half ? 0xffff : 1);
        x += half ? 0u - back : 1;
    }
}
void mg_c1_own_back_lines_fold(uint8_t *w, const uint8_t *rom){ lines_fold(w, rom, 0x43f7, 0x7b18, 0); }
void mg_c1_own_front_lines_fold(uint8_t *w, const uint8_t *rom){ lines_fold(w, rom, 0x4af7, 0x7b24, 1); }
void mg_c1_own_lines_circle(uint8_t *w, const uint8_t *rom){                   /* o contorno de um circulo entorta a camada */
    uint8_t kind = w[0x961b];
    unsigned x;
    w[0x9613] = w[0x9615] = 0x4c;
    w[0x9614] = 0x80;
    w[0x961b] = 0;
    mg_c1_cut_circle(w, rom);
    for(x = 0; x < 0x25c; x += 4) wr16(w + 0x4af5 + x, w[0x9a21 + x]);
    w[0x961b] = kind;
}
/* A camada de tras aparece ou some a partir de uma linha que anda. */
static void lines_side(uint8_t *w){ lines_fill(w, 0x43f5, 151, rd16(w + 0x64b4)); }
void mg_c1_own_lines_rise(uint8_t *w, const uint8_t *rom){
    unsigned i = 0, n, a = rd16(w + 0x64b6);
    if(order(w, rom, 1)){
        n = rd16(w + 0xe9d0);
        wr16(w + 0x10, 4 * n);
        a += n;
        do wr16(w + 0x43f7 + 4 * i, a--); while(++i != n);
        lines_fill(w, 0x43f7 + 4 * i, 151 - i, rd16(w + 0x64b6));
        add16(w + 0xe9d0, 0xffff);
        lines_side(w);
    }else wr16(w + 0xe9d0, 0x80);
    skip(w, 1);
}
void mg_c1_own_lines_fall(uint8_t *w, const uint8_t *rom){
    unsigned i, n, a = rd16(w + 0x64b6);
    if(order(w, rom, 1)){
        n = rd16(w + 0xe9d0);
        wr16(w + 0x10, 4 * n);
        lines_fill(w, 0x43f7, n, a);
        for(i = n; i < 151; i++) wr16(w + 0x43f7 + 4 * i, a--);
        add16(w + 0xe9d0, 1);
        lines_side(w);
    }else wr16(w + 0xe9d0, 1);
    skip(w, 1);
}
/* Linhas em desordem, cada vez mais: a forca vem do relogio $0E. */
static void lines_noise(uint8_t *w, const uint8_t *rom, unsigned to, unsigned invert){
    unsigned x, v;
    wr16(w + 0x12, 2 * rd16(w + 0x0e));
    wr16(w + 0x10, 4 * rd16(w + 0x12));
    if(!*piece(w, FLIP)) for(x = 0x10; x < 0x14; x += 2) wr16(w + x, (rd16(w + x) ^ invert) + 1);
    for(x = 0; x < 151; x++){
        v = rd16(rom + 0xfd00 + x);
        wr16(w + to + 4 * x, v - rd16(w + (v & 0x8000 ? 0x10 : 0x12)));
    }
}
void mg_c1_own_back_noise(uint8_t *w, const uint8_t *rom){ lines_noise(w, rom, 0x43f5, 0xffff); }
void mg_c1_own_front_noise(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x14, order(w, rom, 0) ? 0 : 0xffff);
    lines_noise(w, rom, 0x4af5, rd16(w + 0x14));
    skip(w, 1);
}
/* Um raio que se abre para um lado a partir da altura da peca. */
void mg_c1_own_lines_fan(uint8_t *w, const uint8_t *rom){
    unsigned x, total = 0, move = 0, i, flip;
    wr16(w + 0x10, from_byte(order(w, rom, 1)));
    skip(w, 1);
    add16(piece(w, RADIUS), rd16(w + 0x10));
    wr16(w + 0x10, rd16(piece(w, RADIUS)));
    flip = *piece(w, FLIP);
    x = 4 * *piece(w, START_Y);
    for(i = 0; i < 0x40; i++, x = (x - 4) & 0xffff){
        total = ((total & 0xff) + rd16(w + 0x10)) & 0xffff;
        move += flip ? 0u - (total >> 8) : total >> 8;
        wr16(w + 0x43f5 + x, move);
    }
    w[0x12] = (uint8_t)total;
    w[0x13] = w[0x14] = 0;
    wr16(w + 0x16, move);
    wr16(w + 0x18, 0);
}
void mg_c1_own_front_lines_flat(uint8_t *w, const uint8_t *rom){ (void)rom; lines_fill(w, 0x4af7, 32, rd16(w + 0x7b24) - rd16(w + 0x7b2b)); }
void mg_c1_own_quake_grow(uint8_t *w, const uint8_t *rom){                     /* soma $23 a cada 4 bytes de 64 KB, como o original */
    unsigned x;
    (void)rom;
    w[0x22] = 0;
    for(x = 0; x < 0x10000; x += 4) w[0x63b0 + x] += w[0x23];
}
/* Chuva: cada linha espera a sua vez e cai cada vez mais depressa. */
void mg_c1_own_rain_clear(uint8_t *w, const uint8_t *rom){ (void)rom; memset(w + 0x44f5, 0, 0x80); memset(w + 0x4475, 0, 0x80); memset(w + 0x63b0, 0, 0x80); }
void mg_c1_own_rain_start(uint8_t *w, const uint8_t *rom){ unsigned x; for(x = 0; x < 0x80; x += 4){ wr16(w + 0x44f5 + x, rom[0xfd00 + x] & 0x1f); wr16(w + 0x4475 + x, 0); } }
void mg_c1_own_rain_step(uint8_t *w, const uint8_t *rom){
    unsigned x;
    (void)rom;
    for(x = 0; x < 0x80; x += 4){
        if(rd16(w + 0x44f5 + x)){ add16(w + 0x44f5 + x, 0xffff); continue; }
        add16(w + 0x4475 + x, 0u - 8);
        add16(w + 0x63b0 + x, rd16(w + 0x4475 + x));
    }
}
/* Janela que se fecha por cima e por baixo, com $01 linhas a cada lado. */
void mg_c1_own_shutter(uint8_t *w, const uint8_t *rom){
    unsigned i, n = order(w, rom, 1);
    if(n){
        wr16(w + 0x10, 4 * n);
        for(i = 0; i < 0x4c; i++){
            wr16(w + 0x9a21 + 4 * i, i < n ? 0xff : 0xf708);
            wr16(w + 0x9a21 + 4 * (151 - i), i < n ? 0xff : 0xf708);
        }
    }else lines_fill(w, 0x9a21, 151, 0xf708);
    skip(w, 1);
    w[0x6197]++;
}

/* ---- faixas de cor por linha ($8996) ---- */
static uint8_t band(const uint8_t *w, const uint8_t *rom, unsigned x){ unsigned v = rom[C1(0xd29c) + x]; v = (v - w[0x12]) & 0xff; return (uint8_t)(v & 0x80 ? 0 : v); }
static void bands_rainbow(uint8_t *w, const uint8_t *rom, unsigned set){
    unsigned i, x;
    w[0x16] = (uint8_t)set;
    w[0x12] = (uint8_t)order(w, rom, 1);
    w[0x8996] = 0xe0;
    w[0x14] = (uint8_t)((w[0x62ae] >> 5) + set);
    w[0x10] = rom[C1(0xd2bc) + w[0x14]];
    x = w[0x62ad] & 0x1f;
    for(i = 1; i < 151; i++){
        w[0x8996 + 4 * i] = band(w, rom, x) | w[0x10];
        x = (x + 1) & 0x1f;
        if(!x){ w[0x14] = (w[0x14] + 1) & 7; w[0x10] = rom[C1(0xd2bc) + ((w[0x14] + set) & 0xff)]; }
    }
    skip(w, 1);
    w[0x62ad]++;
    w[0x62ae]++;
}
void mg_c1_own_bands_rainbow(uint8_t *w, const uint8_t *rom){ bands_rainbow(w, rom, 0); }
void mg_c1_own_bands_rainbow_other(uint8_t *w, const uint8_t *rom){ bands_rainbow(w, rom, 8); }
void mg_c1_own_bands_blue(uint8_t *w, const uint8_t *rom){
    unsigned y, x;
    w[0x16] = w[0x10] = 0x80;
    w[0x12] = w[0x62ae] = (uint8_t)(w[0x62ae] + order(w, rom, 1));
    w[0x8996] = 0xe0;
    x = w[0x62ad] & 0x1f;
    for(y = 4; y < 0x84; y += 4, x = (x + 1) & 0x1f) w[0x8996 + y] = w[0x8a16 + y] = w[0x8a96 + y] = w[0x8b16 + y] = band(w, rom, x) | 0x80;
    for(y = 4; y < 0x5c; y += 4) w[0x8b96 + y] = w[0x8996 + y];
    w[0x62ad]++;
    skip(w, 1);
}
void mg_c1_own_bands_middle(uint8_t *w, const uint8_t *rom){                   /* azul que cresce das bordas ao meio */
    unsigned v;
    w[0x12] = w[0x62ae] = (uint8_t)(w[0x62ae] + order(w, rom, 1));
    w[0x8996] = 0xe0;
    for(w[0x10] = 0; w[0x10] != 0x4c; w[0x10]++){
        v = ((w[0x10] >> 2) - w[0x12]) & 0xff;
        w[0x899a + 4 * w[0x10]] = w[0x8bf2 - 4 * w[0x10]] = (uint8_t)(v & 0x80 ? 0x80 : v | 0x80);
    }
    skip(w, 1);
    w[0x62ad]++;
}
void mg_c1_own_bands_level(uint8_t *w, const uint8_t *rom){ w[0x62ae] = (uint8_t)order(w, rom, 1); skip(w, 1); }
void mg_c1_own_bands_none(uint8_t *w, const uint8_t *rom){ unsigned i; (void)rom; for(i = 0; i < 151; i++) w[0x8996 + 4 * i] = 0xe0; }

/* ---- cores ---- */
static void colors_from(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to, unsigned count){ memcpy(w + to, rom + from, count); }
void mg_c1_own_colors_summon(uint8_t *w, const uint8_t *rom){ unsigned x = 0x127820 + rd16(w + 0x6169); colors_from(w, rom, x, 0x7e60, 0x20); colors_from(w, rom, x, 0x7c60, 0x20); }
void mg_c1_own_colors_summon_other(uint8_t *w, const uint8_t *rom){ unsigned x = 0x127840 + rd16(w + 0x6169); colors_from(w, rom, x, 0x7fe0, 0x20); colors_from(w, rom, x, 0x7de0, 0x20); }
void mg_c1_own_colors_allies_copy(uint8_t *w, const uint8_t *rom){ (void)rom; memcpy(w + 0x7fa0, w + 0x7f00, 0x60); }
void mg_c1_own_colors_allies_back(uint8_t *w, const uint8_t *rom){ (void)rom; memcpy(w + 0x7fa0, w + 0x7da0, 0x60); }
void mg_c1_own_colors_actor(uint8_t *w, const uint8_t *rom){ colors_from(w, rom, 0x126000 + 16 * order(w, rom, 1), 0x7f80, 0x10); skip(w, 1); }
void mg_c1_own_colors_blow(uint8_t *w, const uint8_t *rom){ mg_c1_blow_colors(w, rom, (uint8_t)order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_colors_blow_random(uint8_t *w, const uint8_t *rom){ mg_c1_blow_colors(w, rom, rom[C1(0xcf77) + (mg_c1_random(w, rom) & 7)]); }
void mg_c1_own_colors_ground(uint8_t *w, const uint8_t *rom){ mg_c1_blow_colors_ground(w, rom, (uint8_t)order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_colors_menu(uint8_t *w, const uint8_t *rom){ mg_c1_blow_colors_menu(w, rom, (uint8_t)order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_colors_foes_random(uint8_t *w, const uint8_t *rom){             /* a cada oito quadros */
    unsigned x;
    if(w[0x0e] & 7) return;
    x = 0x126000 + 16 * rom[C2(0xbbf2) + (mg_c1_random(w, rom) & 7)];
    colors_from(w, rom, x, 0x7f60, 0x10);
    colors_from(w, rom, x, 0x7f70, 0x10);
}
void mg_c1_own_colors_ground_flash(uint8_t *w, const uint8_t *rom){            /* 1 = sempre; outro = uma vez em oito */
    unsigned v;
    skip(w, 1);
    v = order(w, rom, 0);
    if(!v) colors_from(w, rom, C2(0xe288), 0x7ea0, 0x60);
    else if(v == 1 || !(mg_c1_random(w, rom) & 7)) colors_from(w, rom, C2(0xe2e8), 0x7ea0, 0x60);
}
void mg_c1_own_sprites_darker(uint8_t *w, const uint8_t *rom){
    unsigned part, n, to;
    skip(w, 1);
    mg_c1_tone_add(w, rom, 0x88cb);
    for(part = 0; part < 0x60; part += 0x20){
        n = order(w, rom, 1);
        to = (order(w, rom, 2) + part) & 0xff;
        w[0x12] = (uint8_t)n;
        wr16(w + 0x10, 0x100 | to);
        mg_c1_colors_dark(w);
    }
    skip(w, 2);
}
void mg_c1_own_sprites_tone_zero(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x88cb] = 0; }

/* ---- a camada que gira ---- */
void mg_c1_own_turn_shrink(uint8_t *w, const uint8_t *rom){
    w[0x12] = (uint8_t)(0u - 2 * w[0x0e]);
    w[0x24] = w[0xe9f0];
    mg_c1_polar(w, rom, w[0x12]);
    put(w, 0xe9c4, 0x28);
    put(w, 0xe9ca, 0x28);
    w[0x24] = w[0xe9f0];
    mg_c1_polar(w, rom, (uint8_t)(w[0x12] + 0x40));
    put(w, 0xe9c6, 0x28);
    wr16(w + 0xe9c8, 0u - rd16(w + 0x28));
    w[0xe9f0] -= 2;
}
void mg_c1_own_turn_add(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x10, from_byte(order(w, rom, 1)));
    add16(w + 0xe9c4, rd16(w + 0x10));
    wr16(w + 0x10, from_byte(order(w, rom, 2)));
    add16(w + 0xe9ca, rd16(w + 0x10));
    wr16(w + 0x10, from_byte(order(w, rom, 3)));
    wr16(w + 0x12, from_byte(order(w, rom, 4)));
    add16(w + 0xe9cc, rd16(w + 0x10));
    add16(w + 0xe9ce, rd16(w + 0x12));
    skip(w, 4);
}

/* ---- botoes e registradores ---- */
static void set_to(uint8_t *w, const uint8_t *rom, unsigned at){ w[at] = (uint8_t)order(w, rom, 1); skip(w, 1); }
static void port_to(uint8_t *w, const uint8_t *rom, uint16_t reg){ mg_hw_out(reg, (uint8_t)order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_foes_dark_on(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x62bf); }
void mg_c1_own_foes_dark_wait(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x62bd); }
void mg_c1_own_foes_dark_kind(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x62be); }
void mg_c1_own_lines_kind(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x898d); }
void mg_c1_own_circle_kind(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x961b); }
void mg_c1_own_window_kind(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x8971); }
void mg_c1_own_ground_still(uint8_t *w, const uint8_t *rom){ set_to(w, rom, 0x6285); }
void mg_c1_own_mosaic(uint8_t *w, const uint8_t *rom){ w[0x897d] = w[0x607d] = (uint8_t)order(w, rom, 1); w[0x62a9] = w[0x607d] & 0xf; skip(w, 1); }
void mg_c1_own_screen_mode(uint8_t *w, const uint8_t *rom){ w[0x896f] = (uint8_t)((w[0x896f] & 0xf8) | order(w, rom, 1)); skip(w, 1); }
void mg_c1_own_screen_front(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x896f] |= 8; }
void mg_c1_own_screen_small(uint8_t *w, const uint8_t *rom){ (void)rom; *piece(w, 0x6a37) = 0; w[0x896f] &= 0xef; }
void mg_c1_own_port_turn(uint8_t *w, const uint8_t *rom){ port_to(w, rom, 0x211a); }
void mg_c1_own_port_window(uint8_t *w, const uint8_t *rom){ port_to(w, rom, 0x2123); }
void mg_c1_own_port_window_front(uint8_t *w, const uint8_t *rom){ port_to(w, rom, 0x2124); }
void mg_c1_own_jump_alone(uint8_t *w, const uint8_t *rom){ (void)rom; w[0xebfa]++; }
void mg_c1_own_pause_less(uint8_t *w, const uint8_t *rom){ (void)rom; if(w[0xe9f9]) w[0xe9f9]--; }
void mg_c1_own_art_send(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x7b96]++; }
void mg_c1_own_ground_hold(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x628b]++; }
void mg_c1_own_sound_hold(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x6281]++; }
void mg_c1_own_map_clear(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_map_back_clear(w); }
/* O som sai do lado em que a peca esta. */
static void sound_at(uint8_t *w, const uint8_t *rom, uint8_t side){
    unsigned v = order(w, rom, 1);
    w[0x10] = side;
    mg_c1_sound_ask(w, (uint8_t)(v ? v : w[0xe9e7]));
    skip(w, 1);
}
void mg_c1_own_sound(uint8_t *w, const uint8_t *rom){ sound_at(w, rom, *piece(w, START_X)); }
void mg_c1_own_sound_middle(uint8_t *w, const uint8_t *rom){ sound_at(w, rom, 0x80); }
void mg_c1_own_sound_marked(uint8_t *w, const uint8_t *rom){ if(w[0xecbb]) sound_at(w, rom, *piece(w, START_Y)); else skip(w, 1); }
void mg_c1_own_summon(uint8_t *w, const uint8_t *rom){ mg_c1_summon_load(w, rom); memcpy(w + 0x7fc0, w + 0x7e60, 0x20); w[0x62b0]++; }

/* ---- a segunda lista ---- */
void mg_c1_scene_face(uint8_t *w, const uint8_t *rom){                         /* olha para um lado */
    unsigned who = *piece(w, FROM), side;
    skip(w, 1);
    side = order(w, rom, 0) ? 1 : 0;
    if((w[0x7b10 + who] != 0) == side) return;
    w[0x7b10 + who] = *piece(w, FLIP) = (uint8_t)side;
    w[0x61be + row_of(who)] ^= 0x40;
}
static void figure_at(const uint8_t *w, unsigned y, uint8_t *to){
    wr16(to, rd16(w + 0x61b7 + y) + rd16(w + 0x61c5 + y) + rd16(w + 0x61d4 + y));
    wr16(to + 2, rd16(w + 0x61b9 + y) + rd16(w + 0x61c7 + y) + rd16(w + 0x61d2 + y));
}
void mg_c1_scene_settle(uint8_t *w, const uint8_t *rom){                       /* o lugar de agora vira o lugar dele */
    unsigned y = mg_c1_piece_ally(w);
    (void)rom;
    figure_at(w, y, piece(w, START_X));
    place_ally(w, y, rd16(piece(w, START_X)), rd16(piece(w, START_Y)));
}
static unsigned kept(uint8_t *w){ return 0x6236 + (*piece(w, FROM) << 2 & 0xff); }
void mg_c1_scene_place_keep(uint8_t *w, const uint8_t *rom){ (void)rom; memmove(w + kept(w), w + 0x61b7 + mg_c1_piece_ally(w), 4); }
void mg_c1_scene_place_back(uint8_t *w, const uint8_t *rom){ unsigned y = mg_c1_piece_ally(w); (void)rom; place_ally(w, y, rd16(w + kept(w)), rd16(w + kept(w) + 2)); }
void mg_c1_scene_end_kept(uint8_t *w, const uint8_t *rom){ (void)rom; memmove(piece(w, END_X), w + kept(w), 4); }
void mg_c1_scene_end_person(uint8_t *w, const uint8_t *rom){                   /* vai ate um personagem pelo numero */
    unsigned i;
    w[0x10] = (uint8_t)order(w, rom, 1);
    for(i = 0; i < 4 && w[0x2ec6 + 32 * i] != w[0x10]; i++);
    figure_at(w, 32 * (i & 3), piece(w, END_X));
    skip(w, 1);
}
void mg_c1_scene_place(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x10, order(w, rom, 1));
    wr16(w + 0x12, order(w, rom, 2));
    place_ally(w, mg_c1_piece_ally(w), rd16(w + 0x10), rd16(w + 0x12));
    skip(w, 2);
}
static void pose_toward(uint8_t *w, const uint8_t *rom, unsigned table){       /* a pose conforme o rumo, em oito partes */
    unsigned y;
    mg_c1_piece_ends_near(w);
    mg_c1_aim(w, rom);
    y = mg_c1_piece_ally(w);
    w[0x10] = *piece(w, FLIP) ? 8 : 0;
    w[0x61c0 + y] = rom[table + (w[0x85] >> 5) + w[0x10]];
}
void mg_c1_scene_pose_walk(uint8_t *w, const uint8_t *rom){ pose_toward(w, rom, C2(0xc237)); }
void mg_c1_scene_pose_ride(uint8_t *w, const uint8_t *rom){ pose_toward(w, rom, C2(0xc1a3)); }
void mg_c1_scene_end_shift(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x10, from_byte(order(w, rom, 1)));
    wr16(w + 0x12, from_byte(order(w, rom, 2)));
    if(*piece(w, FLIP)) wr16(w + 0x10, 0u - rd16(w + 0x10));
    add16(piece(w, END_X), rd16(w + 0x10));
    add16(piece(w, END_Y), rd16(w + 0x12));
    skip(w, 2);
}
/* Escurece o cenario, troca e clareia. */
static void ground_grade(uint8_t *w, const uint8_t *rom, unsigned grade){
    w[0x14] = w[0x16] = w[0x18] = (uint8_t)grade;
    wr16(w + 0x10, 0xa0);
    w[0x12] = 0x30;
    mg_c1_colors_dark(w);
    mg_c1_frame(w, rom);
}
void mg_c1_ground_fade_to(uint8_t *w, const uint8_t *rom, uint8_t which){
    unsigned grade;
    mg_c1_colors_save(w);
    for(grade = 0; grade < 0x20; grade += 2) ground_grade(w, rom, grade);
    mg_c1_ground_change(w, rom, which);
    w[0xecb8] = which;
    memset(w + 0x64b0, 0, 4);
    for(grade = 0x1e; grade; grade -= 2) ground_grade(w, rom, grade);
}
void mg_c1_scene_ground(uint8_t *w, const uint8_t *rom){ mg_c1_ground_fade_to(w, rom, (uint8_t)order(w, rom, 1)); skip(w, 1); }
void mg_c1_scene_music(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0xe9ed]++;
    for(i = 0; i < 3; i++) w[0x1300 + i] = (uint8_t)order(w, rom, 1 + i);
    mg_hw_out(MG_HW_SOUND, w[0x1300]);
    w[0xe9ed] = 0;
    skip(w, 3);
}
void mg_c1_scene_person_art(uint8_t *w, const uint8_t *rom){                   /* um personagem passa a usar outro desenho */
    unsigned i;
    w[0x12] = (uint8_t)order(w, rom, 1);
    for(i = 0; i < 4 && w[0x2ec6 + 32 * i] != w[0x12]; i++);
    w[0x10] = (uint8_t)i;
    if(i < 4){ w[0x2eae + 32 * i] = (uint8_t)order(w, rom, 2); look_again(w, rom, i); }
    skip(w, 2);
}
void mg_c1_scene_colors(uint8_t *w, const uint8_t *rom){ colors_from(w, rom, C2(0xd499) + row_of(order(w, rom, 1)), 0x7f00, 0x20); skip(w, 1); }
void mg_c1_scene_ground_still(uint8_t *w, const uint8_t *rom){ w[0x6285] = (uint8_t)order(w, rom, 1); if(!w[0x6285]) memset(w + 0x64b0, 0, 4); skip(w, 1); }
void mg_c1_scene_escape_no(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x2f52] &= 0xfe; }
unsigned mg_c1_person_find(uint8_t *w, uint8_t person){
    w[0x10] = person;
    for(w[0x12] = 0; w[0x12] < 4; w[0x12]++) if(w[0x2ec6 + 32 * w[0x12]] == person) return w[0x12];
    return 0;
}
void mg_c1_scene_person_mark(uint8_t *w, const uint8_t *rom){ w[0x6192] |= mg_c1_bit(rom, mg_c1_person_find(w, (uint8_t)order(w, rom, 1))); skip(w, 1); }
void mg_c1_scene_magitek(uint8_t *w, const uint8_t *rom){ (void)rom; w[0x2f4b] |= 1; }

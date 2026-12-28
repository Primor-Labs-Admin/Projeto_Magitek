/* Mapa-mundi (banco EE), quinta parte: os lacos da nave, do chocobo e do andar a pe, as saidas
 * para o resto do jogo e as cenas vistas do alto. */
#include "magitek_ee.h"
#include "magitek_c0.h"
#include "magitek_c3.h"
#include "magitek_hw.h"
#include "magitek_ee_piece.h"

#define LINES 0x620e                                                           /* janela de cada linha da tela: 4 bytes por linha */

/* ---- pequenos ajudantes ---- */
static void video_off(unsigned light){ mg_hw_out(0x2100, (uint8_t)light); mg_hw_out(0x4200, 0); mg_hw_out(0x420c, 0); }
static void effect(unsigned number){ mg_hw_out(0x2142, 0x80); mg_hw_out(0x2141, (uint8_t)number); mg_hw_out(0x2140, 0x18); }
static void light_step(uint8_t *w){ if(w[LIGHT] != w[LIGHT_GOAL]) w[LIGHT] = (uint8_t)(w[LIGHT] + (w[LIGHT] > w[LIGHT_GOAL] ? -1 : 1)); }
static void light_show(const uint8_t *w){ mg_hw_out(0x2100, w[LIGHT] ? w[LIGHT] : 0x80); }
/* A espera do fim de cada quadro: nada mais esta em andamento. */
static void rest(uint8_t *w, const uint8_t *rom, unsigned place){ mg_hw_rest(place); mg_ee_wait(w, rom); mg_hw_rest(MG_HW_REST_NONE); }
static void light_wait(uint8_t *w, const uint8_t *rom){ mg_ee_wait(w, rom); light_step(w); light_show(w); }
static void ptr(uint8_t *w, const uint8_t *rom, unsigned from, unsigned bank){                              /* roteiro a seguir na volta ao campo */
    w[0x11fd] = rom[EE(from)];
    w[0x11fe] = rom[EE(from) + 1];
    w[0x11ff] = (uint8_t)(rom[EE(from) + 2] + bank);
}
static void ptr_here(uint8_t *w, const uint8_t *rom, unsigned from){                                       /* roteiro a comecar aqui mesmo */
    w[0xea] = rom[EE(from)];
    w[0xeb] = rom[EE(from) + 1];
    w[0xec] = (uint8_t)(rom[EE(from) + 2] + 0xca);
    w[0xed] = w[0xee] = 0;
    w[SCRIPT] |= 0x41;
}
static void camera(uint8_t *w, unsigned a, unsigned b, unsigned c){
    wr16(w + 0x8b, a);
    wr16(w + 0x8d, b);
    wr16(w + 0x8f, c);
}
static void horizon(uint8_t *w, unsigned line){ wr16(w + HORIZON, line); wr16(w + TOP, line); }
static void top_from_tilt(uint8_t *w){ unsigned v = rd16(w + TILT); wr16(w + TOP, ((minus(v) ? v ^ 0xffff : v) >> 1) + rd16(w + HORIZON)); }
static void ship_sky(const uint8_t *w){
    mg_hw_out(0x2105, 2);
    mg_hw_out(0x2131, w[WORLD] == 2 ? 0x83 : 3);
}
static void sky_line(const uint8_t *w){ mg_hw_out16(0x4209, 0xe0 - rd16(w + TOP)); }

/* ---- luz que apaga antes de uma troca ---- */
static void fade_ship_battle(uint8_t *w, const uint8_t *rom){
    effect(0xc1);
    mg_ee_wait(w, rom);
    for(w[0x66] = 0x28; w[0x66]; w[0x66]--){
        ship_sky(w);
        sky_line(w);
        if(w[LIGHT]) w[LIGHT]--;
        mg_ee_wait(w, rom);
    }
    w[STATE] &= 0x7f;
}
static void fade_trench_battle(uint8_t *w, const uint8_t *rom){                /* a tela se desfaz em quadrados */
    const uint8_t *size = rom + EE(0x1907);
    effect(0xc1);
    for(;; size++){
        w[0x66] = 0;
        w[0x66] = 1;
        mg_hw_out(0x2106, *size);
        if(*size == 0xff) return;
        mg_ee_wait_trench(w, rom, 1);
        w[0xfa] = 0;
    }
}
static void dim(uint8_t *w, unsigned by){ w[LIGHT] = (uint8_t)(w[LIGHT] > by ? w[LIGHT] - by : 0); }
static void fade_quick(uint8_t *w, const uint8_t *rom, unsigned by){
    do { dim(w, by); mg_ee_wait(w, rom); } while(w[LIGHT]);
    w[STATE] &= 0x7f;
}
static void fade_ship(uint8_t *w, const uint8_t *rom){
    mg_ee_wait(w, rom);
    do { ship_sky(w); sky_line(w); dim(w, 2); mg_ee_wait(w, rom); } while(w[LIGHT]);
    w[STATE] &= 0x7f;
}
/* Luta a pe: a camera desce e sobe enquanto a tela pisca. */
void mg_ee_zoom_out(uint8_t *w, const uint8_t *rom){
    unsigned x;
    effect(0xc1);
    mg_hw_out(0x212c, 3);
    mg_hw_out(0x212d, 0);
    for(x = 0; x < 0x44; x += 2){
        w[0x8c] = rom[EE(0x224e) + x];
        mg_hw_out(0x2100, rom[EE(0x224f) + x]);
        mg_ee_view_straight(w, rom);
        mg_ee_wait(w, rom);
    }
}

/* ---- subir na nave, pousar e montar ---- */
static void clipped_frame(uint8_t *w, const uint8_t *rom){ mg_ee_tasks(w, rom); mg_ee_things_draw_clipped(w); mg_ee_water(w); }
void mg_ee_board(uint8_t *w, const uint8_t *rom){                              /* quem anda some dentro da nave */
    wr16(w + TASKS, 6);
    wr16(w + 0xb660, 0x78);
    wr16(w + 0xb662, 0x100);
    wr16(w + 0xb664, 1);
    wr16(w + 0xb668, 10);
    wr16(w + 0xb666, 0);
    wr16(w + 0xb5d8, 0);
    do {
        clipped_frame(w, rom);
        if(rd16(w + 0xb662) == 0x3c0) w[LIGHT_GOAL] = 0;
        light_wait(w, rom);
    } while(w[LIGHT]);
}
static void swing_frame(uint8_t *w, const uint8_t *rom){                       /* a camera entre vista de cima e de frente */
    if(w[0x62] < 0xe0){ mg_hw_out(0x4209, (uint8_t)(0xe0 - w[TOP])); mg_hw_out(0x2105, 2); }
    else { mg_hw_out(0x4209, 1); mg_hw_out(0x2105, 7); }
    mg_hw_out(0x2131, 0x23);
    mg_ee_sky_edge(w);
    mg_ee_horizon_lines(w);
    wr16(w + TOP, rd16(w + HORIZON));
    mg_ee_haze(w);
    mg_ee_view_turned(w, rom);
    mg_ee_tasks(w, rom);
    mg_ee_things_draw(w);
    mg_ee_water(w);
}
#define SWING 0x98f1                                                           /* 32 passos de 7 bytes */
void mg_ee_swing_up(uint8_t *w, const uint8_t *rom){
    unsigned x;
    camera(w, 0x9000, 0x8fff, 0xffff);
    wr16(w + 0x62, 0xf2);
    wr16(w + 0x7d, 0x70);
    horizon(w, 0xe0);
    wr16(w + TASKS, 7);
    wr16(w + 0xb662, 0x640);
    wr16(w + 0xb664, 1);
    mg_ee_wait(w, rom);
    for(x = 0; x < 0xe0; x += 7){
        const uint8_t *step = rom + EE(SWING) + x;
        unsigned line;
        swing_frame(w, rom);
        add16(w + 0x8b, 0u - rd16(step));
        add16(w + 0x8d, 0u - rd16(step + 2));
        add16(w + 0x8f, 0u - step[4]);
        add16(w + 0x62, 0u - step[5]);
        line = rd16(w + 0x62);
        wr16(w + HORIZON, line < 0xe0 ? line : 0xe0);
        wr16(w + 0x58, step[5]);
        add16(w + 0x7d, step[5]);
        light_wait(w, rom);
    }
    w[ARGS] &= 0xef;
}
static void swing_from_front(uint8_t *w, unsigned task){
    camera(w, 0x3000, 0x1800, 0xfeff);
    wr16(w + 0x62, 0x92);
    wr16(w + 0x7d, 0xd0);
    horizon(w, 0x92);
    wr16(w + TASKS, task);
}
static void trail_hide(uint8_t *w){ wr16(w + 0x6b39, 0xe0); wr16(w + 0x6b3d, 0xe0); }
void mg_ee_swing_down(uint8_t *w, const uint8_t *rom){
    unsigned x = 0xd9;
    mg_ee_minimap_hide(w);
    mg_ee_minimap_dot_hide(w);
    swing_from_front(w, 8);
    wr16(w + 0xb660, 0x80);
    wr16(w + 0xb662, 0x100);
    trail_hide(w);
    mg_ee_wait(w, rom);
    do {
        swing_frame(w, rom);
        if(!minus(x)){
            const uint8_t *step = rom + EE(SWING) + x;
            unsigned line;
            add16(w + 0x8b, rd16(step));
            add16(w + 0x8d, rd16(step + 2));
            add16(w + 0x8f, step[4]);
            add16(w + 0x62, step[5]);
            line = rd16(w + 0x62);
            wr16(w + HORIZON, line < 0xe0 ? line : 0xe0);
            wr16(w + 0x58, step[6]);
            add16(w + 0x7d, 0u - step[6]);
            x = (x - 7) & 0xffff;
        }
        light_wait(w, rom);
        if(x == 0x69) w[LIGHT_GOAL] = 0;
    } while(w[LIGHT]);
}
void mg_ee_set_down(uint8_t *w, const uint8_t *rom){                           /* a nave pousada deixa o grupo no chao */
    camera(w, 0x9000, 0x8fff, 0xffff);
    wr16(w + 0x62, 0xf2);
    wr16(w + 0x7d, 0x70);
    horizon(w, 0xe0);
    wr16(w + TASKS, 9);
    wr16(w + 0xb660, 0xfda0);
    wr16(w + 0xb662, 0x2c8);
    wr16(w + 0xb664, 1);
    w[LIGHT_GOAL] = 15;
    mg_ee_wait(w, rom);
    do { mg_ee_view_straight(w, rom); clipped_frame(w, rom); light_wait(w, rom); } while(w[TASKS] != 3);
    w[ARGS] &= 0xef;
}
void mg_ee_dismount(uint8_t *w, const uint8_t *rom){                           /* desce do chocobo, que vai embora */
    swing_from_front(w, 10);
    wr16(w + 0xb660, 0xb8);
    wr16(w + 0xb66e, 0x8000);
    wr16(w + 0xb662, 0);
    wr16(w + 0xb664, 1);
    wr16(w + 0xb666, 0xfffd);
    wr16(w + 0xb668, 0xa8);
    wr16(w + 0xb66a, 0x78);
    wr16(w + 0xb66c, 0);
    trail_hide(w);
    mg_ee_wait(w, rom);
    do {
        swing_frame(w, rom);
        light_wait(w, rom);
        if(w[0xb66c] == 0x3c) w[LIGHT_GOAL] = 0;
    } while(w[TASKS] != 11);
    w[ARGS] &= 0xef;
}

/* ---- saidas ---- */
/* Entrar num lugar: o destino, o roteiro que comeca la e a posicao ficam onde o campo os procura. */
static void leave_to_place(uint8_t *w){
    uint8_t to[2], at[2], script[3], how = w[0xf1];
    memcpy(to, w + 0xf4, 2);
    memcpy(at, w + 0x1c, 2);
    memcpy(script, w + 0xea, 3);
    if((rd16(to) & 0x1ff) < 3){ if(w[SCRIPT] & 0x40) script[2] = (uint8_t)(script[2] - 0x80); }
    else if(w[SCRIPT] & 0x40){ script[0] = script[1] = 0; script[2] = 0xca; }
    mg_ee_field_restore(w);
    memcpy(w + WORLD, to, 2);
    memcpy(w + ((rd16(to) & 0x1ff) < 2 ? 0x1f60 : 0x1f66), at, 2);
    w[0x11fa] = how;
    memcpy(w + 0x11fd, script, 3);
}
unsigned mg_ee_leave_ship(uint8_t *w, const uint8_t *rom){
    if((w[ARGS] & 0x10) && w[MODE] == 2) mg_ee_dismount(w, rom);
    video_off(0x80);
    if(w[0x19] == 0xff){ leave_to_place(w); return LEAVE; }
    mg_ee_field_restore(w);
    w[0x11fa] = w[0x11fd] = w[0x11fe] = w[0x11ff] = 0;
    return AGAIN;
}
unsigned mg_ee_leave_walk(uint8_t *w){ video_off(0x80); leave_to_place(w); return LEAVE; }
unsigned mg_ee_leave_trench(uint8_t *w){ video_off(0x80); mg_ee_field_restore(w); return LEAVE; }
/* Derrota: o campo segue para o fim de jogo. */
unsigned mg_ee_leave_beaten(uint8_t *w){
    video_off(0x80);
    mg_ee_field_restore(w);
    w[WORLD] = 3;
    w[WORLD + 1] = 0;
    w[0x11ff] = 0xca;
    w[0x11fe] = 0;
    w[0x11fd] = 0x2e;
    w[ARGS] &= 0xfd;
    return LEAVE;
}
static void battle(uint8_t *w, const uint8_t *rom){
    mg_ee_page_save(w);
    video_off(0x80);
    mg_ee_battle(w, rom);
    video_off(0x80);
}

/* ---- nave e chocobo ---- */
static void script_begin(uint8_t *w){                                          /* o roteiro que o campo mandou seguir aqui */
    memcpy(w + 0xea, w + 0x11fd, 3);
    if(!(w[0xea] | w[0xeb] | w[0xec])) return;
    w[0xed] = w[0xee] = 0;
    if(w[0xec] & 0x80) w[SCRIPT] = (uint8_t)((w[SCRIPT] | 1) & 0xbf);
    else { w[0xec] |= 0x80; w[SCRIPT] |= 0x41; }
}
void mg_ee_ship_start(uint8_t *w, const uint8_t *rom){
    mg_ee_lines_flying(w);
    mg_ee_tilts_build(w);
    mg_ee_sky_colors();
    mg_ee_haze_start(w);
    mg_ee_sizes_flying(w);
    mg_ee_sky_clear();
    mg_ee_shapes_load(w, rom);
    mg_ee_things_clear(w);
    wr16(w + ROW_AT, 0x8000);
    wr16(w + COLUMN_AT, 0x8000);
    if((w[ARGS] & 0x42) != 2){                                                 /* de volta de uma luta tudo continua como estava */
        w[ARGS] &= 0xbf;
        wr16(w + 0x93, 0x20);
        if(w[0x11f3] & 0x80){
            wr16(w + HEADING, rd16(w + 0x11f2) & 0x7fff);
            wr16(w + 0x11f2, 0);
            memcpy(w + HEIGHT, w + 0x11f4, 2);
        } else wr16(w + HEADING, 0);
        camera(w, 0xa000, 0, 0xff00);
        wr16(w + 0x91, 0xa000);
        wr16(w + LIGHT_GOAL, 15);
        wr16(w + LIGHT, 0);
        top_from_tilt(w);
        script_begin(w);
    }
    mg_hw_out(0x4207, 0xc8);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out(0x4200, 0xb1);
    mg_ee_wait(w, rom);
    if(w[ARGS] & 0x10) mg_ee_swing_up(w, rom);
    w[ARGS] &= 0xfd;
    if(!(w[ARGS] & 1)) mg_ee_minimap_show(w);
    mg_hw_out(0x2105, 2);
    mg_ee_wait(w, rom);
}
/* Um quadro da nave, do chocobo ou do fundo do mar. */
unsigned mg_ee_ship_frame(uint8_t *w, const uint8_t *rom){
    ship_sky(w);
    mg_c3_pad_plain(w, rom);
    mg_hw_out_twice(0x210f, rd16(w + SPIN));
    mg_ee_sky_edge(w);
    mg_ee_horizon_lines(w);
    sky_line(w);
    mg_ee_ride_frame(w, rom);
    if(w[ARGS] & 2){
        fade_ship_battle(w, rom);
        battle(w, rom);
        if(w[0x1dd1] & 1) return mg_ee_leave_beaten(w);
        if(w[ARGS] & 0x20){                                                    /* Doom Gaze */
            if(w[0x1dd2] & 1) ptr(w, rom, 0xb27b, 0x4a);
            w[ARGS] = (uint8_t)((w[ARGS] & 0xdf) | 0x40);
        }
        return AGAIN;
    }
    top_from_tilt(w);
    mg_ee_haze(w);
    mg_ee_view_turned(w, rom);
    mg_ee_tasks(w, rom);
    mg_ee_things_draw(w);
    if(!(w[ARGS] & 1)) mg_ee_minimap_dot(w);
    if(rd16(w + MODE) != 4){ mg_ee_ground_edges(w); mg_ee_water(w); } else mg_ee_ground_edges_small(w);
    if(w[0x19] == 0xff){ fade_ship(w, rom); return mg_ee_leave_ship(w, rom); }
    if(w[0x19] & 1) mg_ee_settle_height(w);
    if(w[0x19] & 4){
        w[ARGS] |= 0x1c;
        if(w[MODE] != 2) mg_ee_swing_down(w, rom);
        return mg_ee_leave_ship(w, rom);
    }
    rest(w, rom, MG_HW_REST_SHIP);
    light_step(w);
    return STAY;
}

/* ---- a pe ---- */
void mg_ee_walk_start(uint8_t *w, const uint8_t *rom){
    unsigned v, who, place, first = 4;
    mg_ee_lines_walking(w);
    mg_ee_pieces_hide(w);
    mg_ee_sizes_walking(w);
    mg_ee_sky_clear();
    mg_ee_shapes_load(w, rom);
    mg_ee_things_clear(w);
    wr16(w + ROW_AT, 0x8000);
    wr16(w + COLUMN_AT, 0x8000);
    wr16(w + 0x93, 0x20);
    wr16(w + HEADING, 0);
    camera(w, 0x9000, 0x8fff, 0xffff);
    wr16(w + 0x91, 0x9000);
    wr16(w + LIGHT_GOAL, 15);
    wr16(w + LIGHT, 0);
    v = rd16(w + TILT);
    wr16(w + TOP, (((minus(v) ? 0u - v : v) & 0xffff) >> 1) + rd16(w + HORIZON));
    script_begin(w);
    if(w[0x205] == 2){ ptr_here(w, rom, 0xb26c); w[0x205] = 0; }
    for(who = 0; who < 16; who++){                                             /* quem vai na frente do grupo */
        uint8_t place_of = w[0x1850 + who];
        if(!(place_of & 0x40) || (place_of & 7) != w[0x1a6d]) continue;
        place = place_of >> 3 & 3;
        if(place < first){ first = place; wr16(w + 0x5a, who); }
    }
    w[0x58] = (uint8_t)first;
    w[0x11fb] = w[0x1601 + 37 * w[0x5a]];
    w[0x11fc] = w[0x1f70 + rd16(w + 0x5a)] >> 1;
    mg_hw_out(0x4207, 0xc8);
    mg_hw_out(0x4208, 0);
    mg_hw_out(0x4209, 0x90);
    mg_hw_out(0x420a, 0);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out(0x4200, 0xb1);
    mg_ee_wait(w, rom);
    if(w[ARGS] & 0x10) mg_ee_set_down(w, rom);
    if(!(w[ARGS] & 1)) mg_ee_minimap_show(w);
}
static void walk_place_keep(uint8_t *w){ w[0x1f60] = w[0xe0]; w[0x1f61] = w[0xe2]; }
unsigned mg_ee_foot_frame(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2131, w[MODE] == 4 ? 0xa3 : 0x63);
    mg_c3_pad_plain(w, rom);
    mg_ee_walk_frame(w, rom);
    if(!(w[FLAGS] & 0x10) && (w[STATE] & 1)){                                  /* menu */
        fade_quick(w, rom, 2);
        mg_hw_out(0x2100, 0x8f);
        mg_hw_out(0x420c, 0);
        w[0x200] = 0;
        w[0x201] = 0x80;
        mg_hw_out(0x4200, 0);
        memset(w + 0x11fd, 0, 3);
        walk_place_keep(w);
        w[0x1f68] = w[FACING];
        mg_ee_field_restore(w);
        mg_c0_module(w, 0xc30000);
        return AGAIN;
    }
    w[FLAGS] &= 0xef;
    if(w[STATE] & 0x40){                                                       /* entra na nave */
        w[ARGS] |= 0x10;
        mg_ee_board(w, rom);
        mg_hw_out(0x2100, 0x8f);
        mg_hw_out(0x420c, 0);
        memset(w + 0x11fd, 0, 3);
        walk_place_keep(w);
        mg_ee_field_restore(w);
        return SHIP;
    }
    if(w[STATE] & 0x10){                                                       /* volta de uma luta */
        if(w[0x1dd1] & 1) return mg_ee_leave_beaten(w);
        if(w[0x1dd1] & 0x80) ptr(w, rom, 0xb278, 0x4a);
        return AGAIN;
    }
    wr16(w + TOP, 0xe0);
    mg_ee_view_straight(w, rom);
    w[FLAGS] |= 4;
    mg_ee_tasks(w, rom);
    mg_ee_things_draw_clipped(w);
    if(!(w[ARGS] & 1)) mg_ee_minimap_dot(w);
    mg_ee_ground_edges(w);
    mg_ee_water(w);
    if(w[0x19]){ fade_quick(w, rom, w[0x19] & 0x80 ? 1 : 2); return mg_ee_leave_walk(w); }
    rest(w, rom, MG_HW_REST_FOOT);
    light_step(w);
    return STAY;
}

/* ---- o canal submarino ---- */
/* O trecho seguinte: a forma do fundo, o balanco, as cores e o que acontece nele. */
static void shape_copy(uint8_t *w, const uint8_t *rom, unsigned kind, unsigned from, unsigned to){ memcpy(w + HIGH + (to & 0xffff), rom + EE(from) + 32 * kind, 32); }
void mg_ee_trench_stretch(uint8_t *w, const uint8_t *rom){
    const uint8_t *next = rom + EE(0x2ef2) + rd16(w + 0x64);
    unsigned half = rd16(w + 0x58);
    wr16(w + 0x5a, next[0] << 5);
    shape_copy(w, rom, next[0], 0x2692, 0xb38 + half);
    shape_copy(w, rom, next[0], 0x2832, 0xb78 + half);
    shape_copy(w, rom, next[1], 0x2a32, 0xbb8 + half);
    shape_copy(w, rom, next[2], 0x2a92, 0xc18 + half);
    shape_copy(w, rom, next[3], 0x2a12, 0xbf8);
    w[0xf0] = next[4];
}
void mg_ee_trench_next(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x64, w + AT_X, 2);
    mg_ee_trench_stretch(w, rom);
    add16(w + AT_X, 5);
}
static unsigned scaled(unsigned by, unsigned v, int back){ v = by * v >> 8; return back ? 0u - v : v; }
static unsigned size_of(unsigned v, int *back){ v &= 0xff; *back = v >> 7; return *back ? 0x100 - v : v; }
/* Curva, altura e largura das 23 fatias visiveis e os cantos de cada uma. `high` e o que o original
 * deixa na metade alta de A; depois de certos comandos ele estraga a curva por um quadro. */
static void trench_shape(uint8_t *w, const uint8_t *rom, unsigned high){
    uint8_t *map = w + HIGH;
    unsigned at, x, y, by, turn, base;
    int back, twist;
    high = (high & 0xff) << 8;
    w[0x60] = 0;
    wr16(w + 0x38, w[0x36]);
    at = w[0x36];
    w[0x58] = (uint8_t)(map[0xb78 + at] + 0x28);
    by = size_of(0x32 - w[0x58], &back);
    base = map[0xb38 + at];
    for(y = 0x18; y; y--){
        turn = (map[0xb38 + at] - base) & 0xff;
        map[0xaf8 + at] = (uint8_t)(scaled(by, rom[EE(0x29f9) + y], back) - turn + w[0x58]);
        w[0x5e] = (uint8_t)turn;
        at = (at + 1) & 0x3f;
        if(!(high | at) || at == 0x20) base = (map[0xb38 + (high | at)] - turn) & 0xff;
    }
    w[0x5c] = (uint8_t)base;
    at = w[0x36];
    by = size_of(map[0xbb8 + at], &twist);
    for(y = 0; y < 0x18; y++){
        unsigned v = size_of(map[0xbf8 + y], &back);
        twist -= back;                                                         /* e o sinal fica para os seguintes */
        x = 0x7f0ab8 + (high | at);
        if(x < 0x800000) w[x & 0x1ffff] = (uint8_t)(scaled(by, v, (twist & 0xff) != 0) + 0x40);
        at = (at + 1) & 0x3f;
    }
    w[0x60] = (uint8_t)twist;
    at = (w[0x36] + 0x17) & 0x3f;
    mg_hw_wram_seek(HIGH + 0x1e0);
    for(wr16(w + 0x66, 0x16); w[0x66]; w[0x66]--){
        const uint8_t *corner = rom + EE(0x2b32) + 48 * map[0xc18 + at];
        unsigned i;
        by = rom[EE(0x29d1) + w[0x66]];
        w[0x58] = map[0xab8 + at];
        w[0x5a] = map[0xaf8 + at];
        wr16(w + 0x6a, map[0xc18 + at] << 5);
        for(i = 0; i < 12; i++, corner += 4){
            unsigned v;
            if(!rd16(corner)){ for(v = 0; v < 4; v++) mg_hw_wram_put(w, 0); continue; }
            v = size_of(corner[0] - w[0x58], &back);
            mg_hw_wram_put(w, (uint8_t)(scaled(by, v, back) + w[0x58]));
            v = size_of(corner[1] - w[0x5a], &back);
            mg_hw_wram_put(w, (uint8_t)(scaled(by, v, back) + w[0x5a]));
            w[0x5c] = (uint8_t)back;
            mg_hw_wram_put(w, corner[2]);
            mg_hw_wram_put(w, corner[3]);
        }
        at = (at - 1) & 0x3f;
    }
    wr16(w + 0x38, at);
}
/* O jogador so olha: o balanco de um lado para o outro e sorteado. */
static void trench_sway(uint8_t *w, const uint8_t *rom){
    unsigned v, speed;
    w[0x36]++;
    if(!w[HEADING]){
        v = rom[CHANCE + w[HEADING + 1]++];
        w[0x2c] = v & 0x80 ? 0xff : 0;
        w[HEADING] = (uint8_t)((v & 0x3f) + 1);
    }
    w[HEADING]--;
    speed = (rd16(w + 0x29) | (unsigned)w[0x2b] << 16) + (w[0x2c] ? 0u - 2 : 2);
    wr16(w + 0x29, speed);
    w[0x2b] = (uint8_t)(speed >> 16);
    v = w[0x3a] + w[0x29];
    w[0x3a] = (uint8_t)v;
    v = (rd16(w + 0x3b) + rd16(w + 0x2a) + (v >> 8)) & 0xffff;
    if(minus(v)) v += 0x168; else if(v >= 0x168) v -= 0x168;
    wr16(w + 0x3b, v);
}
static void trench_turn(uint8_t *w, const uint8_t *rom){
    unsigned angle = rd16(w + 0x3b), half = angle < 0xb4 ? angle : angle - 0xb4, sine, cosine;
    sine = rom[(SINE + half)];
    cosine = rom[(COSINE + half)];
    if(angle >= 0xb4) sine = 0u - sine;
    if(angle >= 0x5a && angle < 0x10e) cosine = 0u - cosine;
    wr16(w + 0x58, sine);
    wr16(w + 0x5a, cosine);
    wr16(w + 0x3d, 3 * cosine);
    wr16(w + 0x3f, 3 * sine);
    wr16(w + 0x41, 0u - 3 * sine);
}
/* O contador do sorteio e o de 7E:1F6D; no quadro em que um trecho acabou de entrar, o original le e soma
 * o de 7F:1F6D, porque a copia do trecho deixou o banco apontado para la. */
static void trench_battle(uint8_t *w, const uint8_t *rom, unsigned group, int chance, int entered){
    const uint8_t *who = rom + 0x0f5000 + 4 * group;
    if(chance){
        uint8_t *turn = w + (entered ? HIGH : 0) + 0x1f6d;
        memcpy(w + 0x64, rom + CHANCE + (*turn)++, 2);
        if(w[0x64] >= 0xc0) who += 2;
    }
    memcpy(w + 0x11e0, who, 2);
    w[0x11e2] = 0x2c;
    w[0x11e3] = 0;
    w[0x11e4] = chance ? 8 : 0;
    w[ARGS] |= 2;
}
/* A ordem do trecho. Devolve a metade alta de A que sobra dela. */
static unsigned trench_order(uint8_t *w, const uint8_t *rom, int entered){
    unsigned order = w[0xf0];
    if(!order) return 0;
    if(order < 0x80){                                                          /* salta trechos: um atalho, se o jogador o tomou */
        if(order >= 0x40 || (w[SCRIPT] & 1)){
            unsigned skip = order >= 0x40 ? order - 0x3f : order;
            wr16(w + 0x6a, skip);
            add16(w + AT_X, 5 * skip);
            order = w[AT_X + 1];
        } else order = w[STATE];
        w[0xf0] = 0;
        return order;
    }
    if(order < 0xc0){
        unsigned long_as = order >> 2 & 7;
        if(order < 0xa0){ w[0x29] = (uint8_t)((order & 3) + 1); w[0x2a] = 0; w[HEADING] = (uint8_t)(2 * (long_as + 1)); }
        else { w[0x29] = (uint8_t)((order & 3) ^ 0xff); w[0x2a] = 0xff; w[HEADING] = rom[EE(0x324f) + long_as]; }
        w[0xf0] = 0;
        return 0;
    }
    switch(order){
    case 0xe0: trench_battle(w, rom, 0x29, 1, entered); return 0;
    case 0xe1: trench_battle(w, rom, 0x90, 1, entered); return 0;
    case 0xe2: trench_battle(w, rom, 0x49, 0, entered); return 0;
    case 0xff: w[0xf0] = 0; w[LIGHT_GOAL] = 0; add16(w + 0x19, 1); break;
    }
    return 1;
}
void mg_ee_trench_step(uint8_t *w, const uint8_t *rom){
    int entered = !(w[0x36] & 0xdf);
    if(entered){ wr16(w + 0x58, 0x20 - rd16(w + 0x36)); mg_ee_trench_next(w, rom); }
    trench_shape(w, rom, trench_order(w, rom, entered));
    if(w[ARGS] & 0x80) trench_sway(w, rom);
    trench_turn(w, rom);
    w[0x36] = (uint8_t)((w[0x36] + 1) & 0x3f);
}
void mg_ee_trench_start(uint8_t *w){
    mg_ee_pieces_hide(w);
    mg_ee_sizes_trench(w);
    w[LIGHT_GOAL] = 15;
    w[LIGHT] = w[FRAME_DONE] = 0;
    w[ARGS] &= 0xfd;
    mg_hw_out16(0x4209, 0xd0);
    mg_hw_out16(0x4207, 0x40);
    mg_hw_out(0x212c, 1);
    mg_hw_out(0x212d, 0);
    mg_hw_out(0x2100, 0);
    mg_hw_out(0x4200, 0xb1);
}
unsigned mg_ee_trench_frame(uint8_t *w, const uint8_t *rom){
    mg_c3_pad_plain(w, rom);
    mg_ee_trench_step(w, rom);
    mg_ee_trench_draw(w);
    if(w[ARGS] & 2){
        fade_trench_battle(w, rom);
        battle(w, rom);
        return w[0x1dd1] & 1 ? mg_ee_leave_beaten(w) : TRENCH;
    }
    if(w[0x19] && !w[LIGHT]) return mg_ee_leave_trench(w);
    mg_ee_wait_trench(w, rom, 4);
    light_step(w);
    return STAY;
}

/* ---- as entradas ---- */
static void world_from_here(uint8_t *w, const uint8_t *rom){
    unsigned what;
    for(;;){
        do what = rd16(w + 0x1501) == 0xa728 ? mg_ee_foot_frame(w, rom) : mg_ee_ship_frame(w, rom); while(what == STAY);
        if(what == LEAVE) return;
        if(what == SHIP) mg_ee_load_ship(w, rom); else mg_ee_load_again(w, rom);
    }
}
void mg_ee_world(uint8_t *w, const uint8_t *rom){ mg_ee_load(w, rom); world_from_here(w, rom); }
/* Continua de um quadro que acabou de ser mostrado, a pe ou no ar. */
void mg_ee_world_resume(uint8_t *w, const uint8_t *rom){ mg_ee_wait_resume(w, rom); light_step(w); world_from_here(w, rom); }
void mg_ee_trench(uint8_t *w, const uint8_t *rom){
    unsigned what;
    do {
        mg_ee_load_trench(w, rom);
        do what = mg_ee_trench_frame(w, rom); while(what == STAY);
    } while(what == TRENCH);
}

/* ---- cenas ---- */
static void plain_window(void){ mg_hw_out(0x2123, 0); mg_hw_out(0x2124, 0); }
static void far_view(uint8_t *w, const uint8_t *rom){                          /* olhando para o horizonte, sem se mexer */
    horizon(w, 0xe0);
    camera(w, 0x5370, 0x22cd, 0xfeff);
    mg_ee_view_turned(w, rom);
}
static void scene_lines(void){ mg_hw_out16(0x4209, 0x40); mg_hw_out16(0x4207, 0xdc); }
static void fixed_place(void){ mg_hw_out_twice(0x2110, 0x30); }
/* A nave cai ao longe, ate sumir. */
void mg_ee_scene_glide(uint8_t *w, const uint8_t *rom){
    video_off(0x8f);
    mg_ee_lines_flying(w);
    mg_ee_haze_start(w);
    mg_ee_sizes_walking(w);
    mg_ee_shapes_load(w, rom);
    mg_ee_things_clear(w);
    wr16(w + ROW_AT, 0x8000);
    wr16(w + COLUMN_AT, 0x8000);
    wr16(w + HEADING, 0);
    far_view(w, rom);
    wr16(w + 0x75, 0x64);
    wr16(w + SPEED, 0x400);
    mg_ee_lines_glow(w);
    w[FLAGS] |= 1;
    w[LIGHT_GOAL] = 15;
    w[LIGHT] = 0;
    mg_hw_out(0x2123, 0);
    mg_hw_out(0x212d, 0);
    mg_hw_out(0x212f, 0);
    mg_hw_out(0x2130, 0);
    fixed_place();
    w[TASKS] = 0x17;
    mg_hw_out(0x2105, 7);
    w[0x1e] |= 0x20;
    mg_hw_out(0x4200, 0x81);
    mg_ee_wait(w, rom);
    do {
        scene_lines();
        mg_ee_tasks(w, rom);
        mg_ee_things_draw_clipped(w);
        mg_ee_move(w, rom);
        if(rd16(w + 0xb650) < 0x3800) w[LIGHT_GOAL] = 0;
        mg_ee_wait(w, rom);
        light_step(w);
    } while(w[LIGHT]);
    video_off(0x8f);
    mg_ee_field_restore(w);
}
/* A nave soltando fumaca. */
void mg_ee_scene_smoking(uint8_t *w, const uint8_t *rom){
    video_off(0x8f);
    mg_ee_pieces_hide_rest(w);
    memcpy(w + SHADES + 0x140, w + SHADES + 0x1c0, 0x20);
    memcpy(w + SHADES + 0x120, w + SHADES + 0x100, 0x20);
    far_view(w, rom);
    wr16(w + SPEED, 0x400);
    mg_hw_out(0x212d, 0);
    mg_hw_out(0x212f, 0);
    mg_hw_out(0x2130, 0);
    fixed_place();
    w[TASKS] = 14;
    mg_hw_out(0x2105, 7);
    w[0x1e] |= 0x20;
    mg_hw_out(0x4200, 0x81);
    mg_ee_wait(w, rom);
    do {
        scene_lines();
        clipped_frame(w, rom);
        mg_ee_move(w, rom);
        mg_ee_ground_edges(w);
        if(rd16(w + 0xb650) < 0x6000) w[LIGHT_GOAL] = 0;
        mg_ee_wait(w, rom);
        light_step(w);
    } while(w[LIGHT]);
    mg_hw_out(0x420c, 0);
}
/* A queda girando: a direcao treme conforme os bytes de um trecho qualquer do cartucho. */
void mg_ee_scene_spin(uint8_t *w, const uint8_t *rom){
    unsigned light;
    video_off(0x8f);
    mg_hw_out(0x212c, 1);
    mg_hw_out(0x212d, 1);
    wr16(w + 0xb660, 0x8000);
    wr16(w + 0xb662, 0x5000);
    wr16(w + 0x8f, 0xfeff);
    wr16(w + TOP, 0xe0);
    wr16(w + 0xb664, 0);
    wr16(w + 0xb666, 0);
    wr16(w + 0xb668, 2);
    wr16(w + 0xb66a, 0x100);
    wr16(w + 0xb66c, 0xf00);
    wr16(w + 0x7d, 0x100);
    mg_hw_out(0x4200, 0xb1);
    mg_hw_out(0x2105, 7);
    mg_ee_wait(w, rom);
    do {
        unsigned v = (rd16(w + 0xb660) - 0x42) & 0xffff, x = rd16(w + 0xb666), shake = 0;
        wr16(w + SPEED, 0x380);
        if(v < 0x300) v = 0, wr16(w + 0xb66c, 0); else wr16(w + 0xb660, v);
        wr16(w + 0x8b, v);
        memcpy(w + 0x8d, w + 0xb662, 2);
        v = rd16(w + 0xb664);
        if(x & 1) shake = 1;
        else {
            unsigned r = rom[0x200000 + x] & 3;
            v = (v + (r == 3 ? 2 : r) - 1) & 0xffff;
            if(minus(v)) v = (v + 0x168) & 0xffff; else if(v >= 0x168) v -= 0x168;
            wr16(w + 0xb664, v);
        }
        wr16(w + 0x58, shake);
        v += shake;
        wr16(w + HEADING, v >= 0x168 ? v - 0x168 : v);
        wr16(w + 0xb666, x + 1);
        mg_ee_view_turned(w, rom);
        mg_ee_ground_edges(w);
        mg_ee_move(w, rom);
        mg_ee_water(w);
        mg_ee_wait(w, rom);
        light = rd16(w + 0xb66a);
        if(light != rd16(w + 0xb66c)) light += light > rd16(w + 0xb66c) ? 0u - 0x40 : 0x40;
        wr16(w + 0xb66a, light);
        light = light >> 8 & 0xff ? light >> 8 & 0xff : 0x80;
        mg_hw_out(0x2100, (uint8_t)light);
    } while(light != 0x80);
    mg_hw_out(0x420c, 0);
    w[LIGHT_GOAL] = 15;
    w[LIGHT] = 0;
}

/* ---- raios e circulos de luz ---- */
/* A borda da janela entre dois pontos ($58,$59) e ($5A,$5B); o que fica acima e abaixo vai aberto ou fechado. */
static void ray(uint8_t *w){
    unsigned across = (w[0x58] - w[0x5a]) & 0xffff, down = (w[0x59] - w[0x5b]) & 0xffff, side = rd16(w + 0x60), x, end, n, pos = w[0x58], left;
    uint8_t *line = w + LINES, shut = side & 1 ? 0 : 0xff;
    w[0x5c] = across & 0x8000 ? 1 : 0xff;
    w[0x5d] = down & 0x8000 ? 1 : 0xff;
    across = across & 0x8000 ? 0x10000 - across : across;
    down = down & 0x8000 ? 0x10000 - down : down;
    w[0x5e] = (uint8_t)across;
    w[0x5f] = (uint8_t)down;
    x = (4 * w[0x59] + side) & 0xffff;
    if(down < across) for(n = across, left = across >> 1; n; n--){
        if(left < down){ left += across; line[x] = (uint8_t)pos; x = (x + 4) & 0xffff; }
        left -= down;
        pos += w[0x5c];
    } else {
        n = down;
        left = down >> 1;
        do {
            if(left < across){ left += down; pos += w[0x5c]; }
            left -= across;
            line[x] = (uint8_t)pos;
            x = (x + 4) & 0xffff;
            n = (n - 1) & 0xffff;
        } while(n);
    }
    end = (4 * w[0x59] + side) & 0xffff;
    for(x = side; x != end; x = (x + 4) & 0xffff) line[x] = shut;
    x = 4 * ((w[0x5b] + 1) & 0xff) + side;
    end = x + 0x37f;
    wr16(w + 0x62, end);
    do { line[x] = shut; x += 4; } while(x < end);
}
static void ray_to(uint8_t *w, unsigned x0, unsigned y0, unsigned x1, unsigned y1){
    w[0x58] = (uint8_t)x0;
    w[0x59] = (uint8_t)y0;
    w[0x5a] = (uint8_t)x1;
    w[0x5b] = (uint8_t)y1;
    ray(w);
}
void mg_ee_ray(uint8_t *w){ ray(w); }
/* Meia largura de cada linha de um circulo de raio $58 (em 1/256), em $BC62. */
void mg_ee_circle_widths(uint8_t *w){
    unsigned step = rd16(w + 0x58) >= 0x8000 ? 1 : rd16(w + 0x58) >= 0x4000 ? 2 : 4, left, wide = 0, drop;
    if(!w[0x59]) return;
    wr16(w + 0x6c, 0);
    left = rd16(w + 0x58);
    for(;;){
        wide = (wide + (left >> 8) * step) & 0xffff;
        drop = (wide >> 8) * step;
        if(step != 1) wr16(w + 0x5a, drop);
        if(left < drop) break;
        left -= drop;
        w[0xbc62 + (left >> 8)] = (uint8_t)(wide >> 8);
    }
    wr16(w + 0x6a, left);
    w[0x6d] = (uint8_t)wide;
    w[0x6e] = (uint8_t)(wide >> 8);
    wr16(w + 0x6f, 0);
}
static void circle_line(uint8_t *w, unsigned at, unsigned half){
    unsigned x = w[0x58];
    w[(LINES + at) & 0xffff] = (uint8_t)(x < half ? 0 : x - half);
    w[(LINES + 1 + at) & 0xffff] = (uint8_t)(x + half > 0xff ? 0xff : x + half);
}
/* Um circulo de centro ($58,$5A) e raio $5E na janela $5C; a metade de baixo e achatada. */
void mg_ee_circle(uint8_t *w){
    unsigned size = rd16(w + 0x5e), middle = rd16(w + 0x5a), start = 4 * middle + rd16(w + 0x5c), at, x, end;
    if(!size) return;
    end = size < middle ? size : middle;
    at = start;
    x = 0;
    do { circle_line(w, at, w[0xbc62 + x]); at -= 4; x = (x + 1) & 0xffff; } while(x != end);
    wr16(w + 0x62, 0xe0 - middle);
    end = size >> 1 < rd16(w + 0x62) ? size : 2 * rd16(w + 0x62);
    wr16(w + 0x60, end);
    at = start;
    x = 0;
    do { circle_line(w, at, w[0xbc62 + x]); at += 4; x += 2; } while(x < end);
}
static void windows_fill(uint8_t *w, unsigned from, unsigned n, unsigned v){ for(n = from + n; from < n; from += 2) wr16(w + LINES + from, v); }
static void windows_show(uint8_t *w, int second){                              /* duas janelas: uma na tela, outra em preparo */
    wr16(w + 0x6208, second ? 0x658e : 0x620e);
    wr16(w + 0x620b, second ? 0x677e : 0x63fe);
}
static void windows_on(const uint8_t *w){
    (void)w;
    mg_hw_out(0x2105, 7);
    plain_window();
    mg_hw_out(0x2125, 0xa0);
    mg_hw_out(0x212d, 0);
    mg_hw_out(0x212f, 0);
    mg_hw_out(0x2130, 0x10);
}
static void sky_view(uint8_t *w){ horizon(w, 0xe0); camera(w, 0x7000, 0x3000, 0xffff); }
/* O raio que varre o chao... */
void mg_ee_light_start(uint8_t *w, const uint8_t *rom){
    video_off(0x8f);
    mg_ee_pieces_hide_rest(w);
    windows_fill(w, 0, 0x700, 0);
    sky_view(w);
    wr16(w + 0xb660, 0xff00);
    wr16(w + 0xb662, 0xc000);
    wr16(w + 0xb664, 0xf800);
    wr16(w + 0xb666, 0x400);
    wr16(w + 0xb668, 0);
    windows_on(w);
    mg_hw_out(0x2132, 0xf0);
    w[FLAGS] |= 2;
    mg_hw_out(0x4200, 0x81);
    mg_ee_wait(w, rom);
    mg_ee_view_turned(w, rom);
}
unsigned mg_ee_light_sweep(uint8_t *w, const uint8_t *rom){
    unsigned v = (rd16(w + 0xb660) - 0xff0) & 0xffff;
    if(v >= 0x2000){ wr16(w + 0xb660, v); add16(w + 0xb662, 0u - 0xa00); add16(w + 0xb664, 0u - 0xc80); }
    wr16(w + 0x60, 0);
    ray_to(w, w[0xb661], w[0xb663], w[0xb665], 0xdf);
    w[0x60] = 1;
    ray_to(w, w[0xb661], w[0xb663] + w[0xb669], w[0xb665] + w[0xb667], 0xdf);
    light_wait(w, rom);
    if(rd16(w + 0xb660) >= 0x8800) return 0;
    if(rd16(w + 0xb666)){ add16(w + 0xb666, 0u - 0x20); return 0; }
    add16(w + 0xb668, 0x200);
    return rd16(w + 0xb668) == 0x4000;
}
/* ... e as nove explosoes que ficam se repetindo. O original nao sai mais daqui. */
void mg_ee_light_bursts(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0xb660, rom + EE(0x100e), 0x6c);
    wr16(w + 0xb650, 0);
    mg_hw_out(0x2132, 0x3f);
    mg_hw_out(0x2132, 0x50);
    mg_hw_out(0x2132, 0x80);
}
void mg_ee_light_frame(uint8_t *w, const uint8_t *rom){
    unsigned x, odd, base;
    add16(w + 0xb650, 1);
    odd = w[0xb650] & 1;
    base = odd ? 0 : 0x380;
    windows_show(w, (int)odd);
    windows_fill(w, base, 0x380, 0);
    wr16(w + 0x64, base);
    for(x = 0; x < 9; x++){
        uint8_t *burst = w + 0xb660 + 12 * x;
        unsigned v = rd16(burst + 10);
        wr16(w + 0xb652, x);
        if(v){ wr16(burst + 10, v - 1); continue; }
        v = (rd16(burst + 4) + rd16(burst + 6)) & 0xffff;
        if(v < rd16(burst + 8)) wr16(burst + 4, v);
        memcpy(w + 0x58, burst + 4, 2);
        mg_ee_circle_widths(w);
        memcpy(w + 0x58, burst, 4);
        wr16(w + 0x5c, (x & 1 ? 2 : 0) + base);
        wr16(w + 0x5e, burst[5]);
        mg_ee_circle(w);
    }
    wr16(w + 0xb652, 9);
    mg_ee_wait_frames(w, rom, 2);
}
void mg_ee_light_open(uint8_t *w, const uint8_t *rom){
    mg_ee_light_start(w, rom);
    while(!mg_ee_light_sweep(w, rom));
    mg_ee_light_bursts(w, rom);
}
void mg_ee_scene_light(uint8_t *w, const uint8_t *rom){
    for(mg_ee_light_open(w, rom);;) mg_ee_light_frame(w, rom);
}
/* As cores do mundo separadas em vermelho, verde e azul, para clarear ou escurecer aos poucos. */
void mg_ee_shades_split(uint8_t *w){
    unsigned y;
    for(y = 0; y < 0x80; y++){
        unsigned v = rd16(w + SHADES + 2 * y);
        w[0xbe62 + y] = v & 31;
        w[0xbee2 + y] = v >> 5 & 31;
        w[0xbf62 + y] = v >> 10 & 31;
    }
}
void mg_ee_shades_scale(uint8_t *w){
    unsigned y, by = w[0x58];
    for(y = 0; y < 0x80; y++){
        w[0x5a] = (uint8_t)(by * w[0xbe62 + y] >> 8);
        w[0x5b] = (uint8_t)((by * w[0xbf62 + y] >> 8) << 2);
        wr16(w + SHADES + 2 * y, (by * w[0xbee2 + y] & 0x1f00) >> 3 | rd16(w + 0x5a));
    }
}
/* O mundo se parte: dois circulos crescem ate engolir a tela. */
void mg_ee_scene_split(uint8_t *w, const uint8_t *rom){
    video_off(0x8f);
    mg_ee_pieces_hide_rest(w);
    windows_fill(w, 0, 0x700, 0xff);
    wr16(w + 0xb650, 0);
    wr16(w + 0xb652, 0);
    wr16(w + 0xb654, 0);
    wr16(w + 0xb658, 0xf0);
    wr16(w + 0xb65a, 0x10);
    sky_view(w);
    mg_ee_view_turned(w, rom);
    windows_on(w);
    mg_hw_out(0x2132, 0x3f);
    mg_hw_out(0x2132, 0xd4);
    w[FLAGS] |= 2;
    w[LIGHT] = 3;
    mg_ee_shades_split(w);
    mg_hw_out(0x4200, 0x81);
    mg_ee_wait(w, rom);
    do {
        if(w[0xb65a]){ if(!--w[0xb65a]) effect(0x74); }
        else {
            unsigned v = (rd16(w + 0xb658) - 12) & 0xffff, odd, base;
            if(v >= 0x80) wr16(w + 0xb658, v);
            v = rd16(w + 0xb658);
            if(v >= 0x90){ wr16(w + 0x58, v); mg_ee_shades_scale(w); }
            add16(w + 0xb654, 1);
            odd = w[0xb654] & 1;
            base = odd ? 0 : 0x380;
            windows_show(w, (int)odd);
            windows_fill(w, base, 0x380, 0xff);
            wr16(w + 0x64, base);
            wr16(w + 0x58, 0x30);
            wr16(w + 0x5a, 0x90);
            wr16(w + 0x5c, base);
            memcpy(w + 0x5e, w + 0xb651, 2);
            mg_ee_circle(w);
            wr16(w + 0x58, 0xa0);
            wr16(w + 0x5a, 0x60);
            wr16(w + 0x5c, 2 + base);
            mg_ee_circle(w);
            add16(w + 0xb650, 0x200);
            memcpy(w + 0x58, w + 0xb650, 2);
            mg_ee_circle_widths(w);
        }
        mg_ee_wait_frames(w, rom, 2);
        light_step(w);
        light_show(w);
        if(w[0xb651] >= 0xe0) w[LIGHT_GOAL] = (uint8_t)((0xff - w[0xb651]) >> 1);
    } while(w[LIGHT]);
    mg_hw_out(0x420c, 0);
}
/* O raio persegue a nave; de que lado, diz o bit 3 das marcas. */
void mg_ee_scene_chase(uint8_t *w, const uint8_t *rom){
    static const uint16_t START[2][4] = {{0x2000, 0xa000, 0x2000, 0xe000}, {0xd000, 0x7000, 0xf000, 0xe000}};
    static const int16_t PACE[2][3] = {{0x180, -0x100, 0xe0}, {-0x180, -0x60, -0x120}};
    int side = w[FLAGS] >> 3 & 1, i;
    video_off(0x8f);
    w[0x1f6d] = 0x40;
    mg_ee_pieces_hide_rest(w);
    windows_fill(w, 0, 0x700, 1);
    memcpy(w + SHADES + 0x142, w + SHADES + 0x1d6, 10);
    horizon(w, 0xe0);
    camera(w, 0x7370, 0x3000, 0xffff);
    mg_ee_view_turned(w, rom);
    wr16(w + SPEED, 0x400);
    wr16(w + 0x75, side ? 0x3c : 0x136);
    for(i = 0; i < 4; i++) wr16(w + 0xb650 + 2 * i, START[side][i]);
    wr16(w + 0xb658, 0);
    wr16(w + 0xb65a, 0x80);
    plain_window();
    mg_hw_out(0x2125, 0x30);
    mg_hw_out(0x212d, 0);
    mg_hw_out(0x212e, 0);
    mg_hw_out(0x212f, 0);
    mg_hw_out(0x2130, 0x20);
    mg_hw_out(0x2131, 3);
    mg_hw_out(0x2132, 0x68);
    mg_hw_out(0x2132, 0x8f);
    fixed_place();
    w[TASKS] = 0x15;
    mg_hw_out(0x2105, 7);
    effect(0x51);
    w[0x1e] |= 0x20;
    w[FLAGS] |= 2;
    mg_hw_out(0x4200, 0x81);
    mg_ee_wait(w, rom);
    do {
        unsigned shake;
        mg_hw_out(0x2132, (rom[CHANCE + w[0x1f6d]] & 15) | 0x60);
        for(i = 0; i < 3; i++) add16(w + 0xb650 + 2 * i, (unsigned)PACE[w[FLAGS] >> 3 & 1][i]);
        wr16(w + 0x60, 0);
        wr16(w + 0xb658, (rd16(w + 0xb658) + 1) & 0xff);
        shake = rom[CHANCE + w[0xb658]] & 3;
        if(shake == 3) shake = 0;
        w[0xb659] = (uint8_t)shake;
        ray_to(w, w[0xb651] - shake, w[0xb653], w[0xb655] - shake - 1, w[0xb657]);
        w[0x60] = 1;
        ray_to(w, w[0xb651] + shake, w[0xb653], w[0xb655] + shake + 1, w[0xb657]);
        clipped_frame(w, rom);
        mg_ee_move(w, rom);
        mg_ee_ground_edges(w);
        add16(w + 0xb65a, 0xffff);
        if(rd16(w + 0xb65a) < 8) w[LIGHT_GOAL] = (uint8_t)(2 * w[0xb65a]);
        mg_ee_wait(w, rom);
        light_step(w);
        light_step(w);
    } while(w[0xb65a]);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out(0x420c, 0);
}

/* ---- o final ---- */
/* A nave voa sobre o mundo refeito, com brilhos que giram. */
void mg_ee_scene_ending(uint8_t *w, const uint8_t *rom){
    static const uint16_t SPARKS[16] = {0, 0x64, 3, 7, 0x1e, 0x8c, 2, 7, 0x28, 0xa0, 4, 4, 0x19, 0x6e, 2, 3};
    static const uint8_t TILES[8] = {0x65, 0x67, 0x8a, 0x8c, 0x9a, 0x9b, 0x70, 0x71};
    unsigned i, x, a, b;
    video_off(0x8f);
    memcpy(w + 0xd2, rom + EE(0xb236), 3);
    memcpy(w + SHADES + 0xe0, rom + ((rd16(w + 0xd2) | (unsigned)w[0xd4] << 16) & 0x3fffff), 0x20);
    mg_ee_unpack_at(w, rom, 0xdfb8, 0x2000);
    mg_ee_send_sky();
    mg_ee_unpack_at(w, rom, 0xe5bf, 0x2000);
    mg_ee_send_sky_map();
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x4800);
    for(i = 0; i < 0x400; i++) mg_hw_out16(0x2118, 0);
    mg_ee_pieces_hide_rest(w);
    memset(w + 0x6007, 0, 0x9d);
    for(x = 0x9c, a = 0x700, b = 0xa00; x != 0x1c0; x += 2){
        a -= 7;
        b -= 10;
        w[0x6007 + x] = (uint8_t)((a >> 8 & 0xff) | 0x20);
        w[0x6008 + x] = (uint8_t)((b >> 8 & 0xff) | 0xc0);
    }
    wr16(w + 0x58, a);
    wr16(w + 0x5a, b);
    wr16(w + HORIZON, 0x92);
    wr16(w + HEADING, 0xb4);
    camera(w, 0x3000, 0x1800, 0xfeff);
    wr16(w + 0x91, 0x3000);
    wr16(w + HEIGHT, 0x3300);
    wr16(w + 0x6b2e, 0x980);
    wr16(w + 0x64, 0xf000);
    wr16(w + 0x31, 0);
    for(i = 0; i < 16; i++) wr16(w + 0xb660 + 2 * i, SPARKS[i]);
    for(i = 0; i < 8; i++){ w[0x6b0f + 4 * i] = 0; w[0x6b11 + 4 * i] = 0x4e; w[0x6b10 + 4 * i] = TILES[i]; }
    w[FLAGS] |= 3;
    plain_window();
    mg_hw_out(0x2125, 0xa0);
    mg_hw_out(0x212d, 2);
    mg_hw_out(0x212f, 0);
    mg_hw_out(0x4200, 0xb1);
    wr16(w + 0x1505, 0xa707);
    w[0x1507] = 0xee;
    mg_ee_wait(w, rom);
    for(;;){
        unsigned v, half;
        uint8_t *spark;
        mg_hw_out16(0x4209, 0x4e);
        mg_hw_out16(0x4207, 0xc8);
        mg_hw_out(0x2130, 0x12);
        mg_hw_out(0x2105, 1);
        mg_hw_out(0x2131, 3);
        mg_hw_out(0x2110, w[0x65]);
        mg_hw_out(0x2110, 0);
        v = rd16(w + 0x64) + 7;
        if(below(v, 0x3000)) wr16(w + 0x64, v);
        memcpy(w + TOP, w + HORIZON, 2);
        v = rd16(w + 0x37) + 0x60;
        wr16(w + 0x37, v);
        add16(w + 0x39, v >> 16);
        wr16(w + AT_Y, rd16(w + AT_Y) & 0xfff);
        add16(w + PASSED_Y, 0x60);
        mg_ee_view_turned(w, rom);
        mg_ee_tasks(w, rom);
        mg_ee_things_draw(w);
        mg_ee_ground_edges(w);
        i = (rd16(w + 0x31) + 1) & 3;
        wr16(w + 0x31, i);
        for(x = 0; x < 2; x++){
            memcpy(w + 0x58, w + 0x6b0e + 8 * i + 4 * x, 4);
            wr16(w + 0x60, (2 * i & 2) + x);
            ray(w);
        }
        spark = w + 0xb660 + 8 * i;
        wr16(w + 0x60, 0);
        v = rd16(spark) + rd16(spark + 4);
        if(v >= 0x168) v -= 0x168;
        wr16(spark, v);
        if(v >= 0xb4){ v -= 0xb4; wr16(w + 0x60, 0xffff); }
        half = rom[SINE + v] >> 3;
        w[0x5c] = (uint8_t)(w[0x60] & 0x80 ? 0u - half : half);
        w[0x5d] = (uint8_t)(spark[2] + w[0x5c]);
        v = w[0x5d] + spark[6];
        w[0x6b12 + 8 * i] = (uint8_t)v;
        w[0x6b0e + 8 * i] = (uint8_t)(w[0x5d] - spark[6] - (v > 0xff ? 0 : 1));
        light_wait(w, rom);
        v = (rd16(w + 0x6b2e) - 1) & 0xffff;
        wr16(w + 0x6b2e, v);
        if(!v) break;
        if(v < 0x80) w[LIGHT_GOAL] = (uint8_t)(v >> 4);
    }
    mg_hw_out(0x2100, 0x8f);
    mg_hw_out(0x420c, 0);
}

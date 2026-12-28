/* Mapa-mundi (banco EE), terceira parte: os controles da nave, do chocobo e de quem anda a pe,
 * e o roteiro que os conduz quando o jogo assume o comando. */
#include "magitek_ee.h"
#include "magitek_c0.h"
#include "magitek_hw.h"
#include "magitek_ee_piece.h"

enum { ORDER = 0xf0, COUNT = 0xef, SCRIPT_AT = 0xea, SCRIPT_POS = 0xed, PAD = 0x04, PAD_NEW = 0x08, PAD_BEFORE = 0x31, SWITCHES = 0x1e80 };

/* ---- roteiro ---- */
static unsigned script_byte(const uint8_t *w, const uint8_t *rom, unsigned n){
    return rom[((rd16(w + SCRIPT_AT) | (unsigned)w[SCRIPT_AT + 2] << 16) + ((rd16(w + SCRIPT_POS) + n) & 0xffff)) & 0x3fffff];
}
static unsigned script_word(const uint8_t *w, const uint8_t *rom, unsigned n){ return script_byte(w, rom, n) | script_byte(w, rom, n + 1) << 8; }
static unsigned next(uint8_t *w, const uint8_t *rom){ unsigned v = script_byte(w, rom, 0); add16(w + SCRIPT_POS, 1); return v; }
static unsigned next16(uint8_t *w, const uint8_t *rom){ unsigned v = script_word(w, rom, 0); add16(w + SCRIPT_POS, 2); return v; }
/* Comeca um roteiro cujo endereco esta no banco EE. */
void mg_ee_script_start(uint8_t *w, const uint8_t *rom, unsigned at){
    memcpy(w + SCRIPT_AT, rom + EE(at), 2);
    w[SCRIPT_AT + 2] = (uint8_t)(rom[EE(at + 2)] + 0xca);
    wr16(w + SCRIPT_POS, 0);
    w[SCRIPT] |= 0x41;
}
static void script_jump(uint8_t *w, const uint8_t *rom){
    unsigned to = script_word(w, rom, 0);
    w[SCRIPT_AT + 2] = (uint8_t)(script_byte(w, rom, 2) + 0xca);
    wr16(w + 0x6a, to);
    wr16(w + SCRIPT_AT, to);
    wr16(w + SCRIPT_POS, 0);
}
static unsigned bit_at(uint8_t *w, const uint8_t *rom, unsigned v){
    wr16(w + 0x5a, v);
    wr16(w + 0x5c, rd16(rom + EE(0x7cfa) + (v & 7)));
    return v >> 3;
}
/* De uma a oito condicoes: basta uma para desviar, ou precisam valer todas. */
static void script_if(uint8_t *w, const uint8_t *rom, int all){
    unsigned i, n = (w[ORDER] & 7u) + 1, jump = all;
    for(i = 0, w[0x58] = (uint8_t)n; i < n; i++){
        unsigned v = script_word(w, rom, 2 * i), at = bit_at(w, rom, v) & 0xfff;
        int ok = ((w[SWITCHES + at] & w[0x5c]) != 0) == (v >> 15);
        if(ok != all){ jump = !all; break; }
        w[0x58]--;
    }
    add16(w + SCRIPT_POS, 2 * n);
    if(jump) script_jump(w, rom); else add16(w + SCRIPT_POS, 3);
}
static void script_switch(uint8_t *w, const uint8_t *rom, int on){
    unsigned at = bit_at(w, rom, next16(w, rom));
    if(on) w[SWITCHES + at] |= w[0x5c];
    else { w[0x5c] ^= 0xff; w[SWITCHES + at] &= w[0x5c]; }
}
/* Sai do mapa-mundi para outro lugar; o roteiro continua la. */
static void script_leave(uint8_t *w, const uint8_t *rom, unsigned flag, int walking){
    uint32_t at;
    unsigned place = script_word(w, rom, 0);
    wr16(w + 0xf4, place);
    if(place & 0x200){
        wr16(w + 0x1f69, rd16(w + WORLD) & 0x1ff);
        if(walking){ w[0x1f6b] = w[0xe0]; w[0x1f6c] = w[0xe2]; w[0x1fd2] = w[FACING]; }
        else {
            wr16(w + 0x58, rd16(w + AT_X) >> 4 & 0xff);
            wr16(w + 0x1f6b, (rd16(w + AT_Y) << 4 & 0xff00) + rd16(w + 0x58));
        }
    }
    wr16(w + 0x1c, script_word(w, rom, 2));
    wr16(w + 0xf1, script_word(w, rom, 4) | flag);
    add16(w + SCRIPT_POS, 5);
    add16(w + 0x19, 0xffff);
    at = (rd16(w + SCRIPT_AT) | (uint32_t)w[SCRIPT_AT + 2] << 16) + rd16(w + SCRIPT_POS);
    wr16(w + SCRIPT_AT, (unsigned)(at & 0xffff));
    w[SCRIPT_AT + 2] = (uint8_t)(at >> 16);
}
static void script_wait(uint8_t *w, const uint8_t *rom){
    if(!w[COUNT]){ w[COUNT] = (uint8_t)next(w, rom); w[0xf1] = 15; w[SCRIPT] |= 4; }
    if(--w[0xf1]) return;
    if(--w[COUNT]) w[0xf1] = 4; else w[SCRIPT] &= 0xfb;
}
static void minimap_off(uint8_t *w){ w[ARGS] |= 1; mg_ee_minimap_hide(w); mg_ee_minimap_dot_hide(w); }
static void minimap_on(uint8_t *w){ w[ARGS] &= 0xfe; mg_ee_minimap_show(w); }
static void script_battle(uint8_t *w, const uint8_t *rom){
    unsigned at = 4 * script_byte(w, rom, 0) + (w[0x21e] >= 0x2d ? 2 : 0);
    memcpy(w + 0x11e0, rom + 0xf5000 + at, 2);
    w[0x11e2] = (uint8_t)script_byte(w, rom, 1);
    w[0x11e3] = w[0x11e4] = 0;
    add16(w + SCRIPT_POS, 2);
    w[ARGS] |= 2;
}
/* Os botoes que o roteiro finge apertar, por tantos quadros. */
static void script_steer(uint8_t *w, const uint8_t *rom){
    unsigned order = w[ORDER];
    if(!(w[SCRIPT] & 4)){ w[COUNT] = (uint8_t)next(w, rom); w[SCRIPT] |= 4; }
    w[0x60] = (uint8_t)((order & 1 ? 0x30 : 0) | (order & 4 ? 0x80 : 0));
    w[0x61] = (uint8_t)((order & 2 ? 0x80 : 0) | (order >> 3 & 15));
    if(w[COUNT]) w[COUNT]--; else w[SCRIPT] &= 0xfb;
}
/* Uma ordem do roteiro da nave. Devolve 1 quando a seguinte vale no mesmo quadro. */
static int ship_order(uint8_t *w, const uint8_t *rom){
    static const uint8_t WORDS[] = {HEADING, 0x75, TILT, HORIZON, HEIGHT, SPEED};
    unsigned order = w[ORDER];
    if(order < 0x80){ script_steer(w, rom); return 0; }
    if(order < 0xc0){ script_if(w, rom, order >= 0xb8); return 1; }
    if(order >= 0xc1 && order <= 0xc6){ wr16(w + WORDS[order - 0xc1], next16(w, rom)); return 1; }
    if(order >= 0xca && order <= 0xcf){ script_battle(w, rom); return 0; }
    if(order >= 0xe1 && order <= 0xf2){ mg_ee_scene_glide(w, rom); return 1; }      /* no original a volta se perde e o console trava */
    switch(order){
    case 0xc0: w[0x1e] = (uint8_t)next(w, rom); return 1;
    case 0xc7: w[0x1f62] = (uint8_t)next(w, rom); w[0x1f63] = (uint8_t)next(w, rom); return 1;
    case 0xc8: script_switch(w, rom, 1); return 1;
    case 0xc9: script_switch(w, rom, 0); return 1;
    case 0xd0: w[SCRIPT] &= 0xdf; return 1;
    case 0xd1: w[SCRIPT] |= 0x20; return 1;
    case 0xd2: script_leave(w, rom, 0, 0); return 0;
    case 0xd3: script_leave(w, rom, 0x40, 0); return 0;
    case 0xd9: w[LIGHT_GOAL] = 0; return 1;
    case 0xda: w[STATE] |= 6; w[0xb660] = 0; return 1;
    case 0xdb: w[STATE] &= 0xfb; return 1;
    case 0xdc: w[STATE] &= 0xfd; return 1;
    case 0xdd: minimap_off(w); return 0;
    case 0xde: w[0x7b] = (uint8_t)next(w, rom); w[0x7d] = (uint8_t)next(w, rom); return 1;
    case 0xdf: minimap_on(w); return 1;
    case 0xe0: script_wait(w, rom); return 0;
    case 0xf3: w[FLAGS] |= 8; mg_ee_scene_chase(w, rom); return 0;
    case 0xf4: mg_ee_scene_ruined_sky(w, rom); return 0;
    case 0xf5: w[FLAGS] &= 0xf7; mg_ee_scene_chase(w, rom); return 0;
    case 0xf6: mg_ee_shades_split(w); return 1;
    case 0xf7: w[TASKS] = 0x12; return 1;
    case 0xf8: mg_ee_scene_split(w, rom); return 1;
    case 0xf9: mg_ee_scene_light(w, rom); return 1;
    case 0xfa: mg_ee_scene_smoking(w, rom); return 1;
    case 0xfb: w[TASKS] = 0x10; return 1;
    case 0xfc: w[TASKS] = 1; mg_ee_scene_spin(w, rom); return 1;
    case 0xfd: w[TASKS] = 12; return 1;
    case 0xfe: mg_ee_scene_ending(w, rom); return 1;
    case 0xff: w[SCRIPT] &= 0xfc; return 0;
    }
    w[LIGHT_GOAL] = 15;                                                        /* D4 a D8 */
    return 1;
}
void mg_ee_ship_script(uint8_t *w, const uint8_t *rom){
    if(!(w[SCRIPT] & 4)) w[ORDER] = (uint8_t)next(w, rom);
    while(ship_order(w, rom)) w[ORDER] = (uint8_t)next(w, rom);
}
/* Que chao ha a tantas casas daqui. */
unsigned mg_ee_ground_near(uint8_t *w, const uint8_t *rom, uint16_t dx, uint16_t dy){
    unsigned row = (w[0xe2] + dy) & 0xff;
    wr16(w + 0x64, (unsigned)w[WORLD] << 9);
    wr16(w + 0x58, (w[0xe0] + dx) & 0xff);
    return rd16(rom + EE(0x9b14) + 2 * w[HIGH + (row << 8) + rd16(w + 0x58)] + rd16(w + 0x64));
}
static void on_deck_check(uint8_t *w, const uint8_t *rom, unsigned dx, unsigned dy){
    if(!(mg_ee_ground_near(w, rom, (uint16_t)dx, (uint16_t)dy) & 0x20)) w[SCRIPT] &= 0xef;
}
static void step_by(uint8_t *w, unsigned axis, int times){
    w[axis] = (uint8_t)(w[0xf3] * times);
    w[axis + 1] = times < 0 ? 0xff : 0;
}
static void walk_step(uint8_t *w, const uint8_t *rom, int dx, int dy, unsigned facing){
    step_by(w, STEP_X, dx);
    step_by(w, STEP_Y, dy);
    w[FACING] = (uint8_t)facing;
    on_deck_check(w, rom, (unsigned)dx, (unsigned)dy);
}
static void pose(uint8_t *w, const uint8_t *rom, unsigned facing){ w[FACING] = (uint8_t)facing; mg_ee_person_pose(w, rom); }
/* As duas cenas em que uma nave sobe ou desce atras de quem esta em terra. */
static void ship_behind(uint8_t *w, const uint8_t *rom, int down){
    unsigned i, r;
    if(!(w[SCRIPT] & 4)){
        wr16(w + 0xf1, down ? 0x8b00 : 0x6400);
        w[COUNT] = 0;
        memcpy(w + 0xb660, rom + EE(0x8066), 0x24);
        w[SCRIPT] |= 4;
        mg_ee_sizes_walking(w);
    }
    w[0xb61c] = w[0xf2];
    r = rom[SINE + ++w[COUNT]] & 3;
    w[0xb61a] = (uint8_t)((r == 3 ? 1 : r) + 0x76);
    w[0xb618] = (uint8_t)(((uint8_t)(w[0xf2] - 0x64) >> 3) + 0x2e);
    for(i = 0; i < 6; i++){
        uint8_t *puff = w + 0xb660 + 6 * i, *thing = w + THINGS + 8 + 8 * i;
        unsigned t = puff[3] + puff[4];
        thing[2] = (uint8_t)(puff[0] + puff[5]);
        thing[4] = puff[1];
        thing[0] = (uint8_t)(puff[2] + 0x33);
        puff[3] = (uint8_t)t;
        if(t > 0xff){ puff[2] = (puff[2] + 1) & 3; puff[5] = rom[SINE + w[COUNT]] & 1; }
    }
    add16(w + 0xf1, down ? 0u - 0x20 : 0x20);
    if(down ? rd16(w + 0xf1) >= 0x6400 : rd16(w + 0xf1) < 0x8c00) return;
    w[SCRIPT] &= 0xfb;
    if(down) for(i = 0; i < 6; i++) wr16(w + THINGS + 8 + 8 * i, 0);
    else { mg_ee_sizes_trench(w); mg_ee_things_clear(w); }
    for(i = 0xd0; i != 0x12c; i += 4) w[OAM + 1 + i] = 0xe0;
}
/* Uma ordem do roteiro de quem anda a pe. */
static int walk_order(uint8_t *w, const uint8_t *rom){
    static const int8_t SLANTED[][3] = {{1, -1, 0}, {1, 1, 2}, {-1, 1, 2}, {-1, -1, 0}, {1, -2, 0}, {2, -1, 1}, {2, 1, 1}, {1, 2, 2}, {-1, 2, 2}, {-2, 1, 3}, {-2, -1, 3}, {-1, -2, 0}};
    static const int8_t STRAIGHT[][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    unsigned order = w[ORDER];
    if(order < 0x80){ w[0xf7] = (uint8_t)order; mg_ee_person_draw(w, rom); return 1; }
    if(order < 0xa0){
        if(!w[COUNT]){ w[COUNT] = (uint8_t)((order >> 2 & 7) + 1); w[SCRIPT] |= 4; }
        walk_step(w, rom, STRAIGHT[order & 3][0], STRAIGHT[order & 3][1], order & 3);
        if(!--w[COUNT]) w[SCRIPT] &= 0xfb;
        return 0;
    }
    if(order < 0xac){ const int8_t *way = SLANTED[order - 0xa0]; walk_step(w, rom, way[0], way[1], (unsigned)way[2]); return 0; }
    if(order < 0xc0){ script_if(w, rom, order >= 0xb8); return 1; }
    if(order < 0xc5){ w[0xf3] = (uint8_t)(4 << (order - 0xc0)); return 1; }
    if(order >= 0xe1 && order <= 0xfc){ w[TASKS] = 5; return 1; }
    switch(order){
    case 0xc5: case 0xc6: case 0xc7: w[0x1f62] = (uint8_t)next(w, rom); w[0x1f63] = (uint8_t)next(w, rom); return 1;
    case 0xc8: script_switch(w, rom, 1); return 1;
    case 0xc9: script_switch(w, rom, 0); return 1;
    case 0xca: case 0xcb: case 0xcc: pose(w, rom, 0); return 1;
    case 0xcd: pose(w, rom, 1); return 1;
    case 0xce: pose(w, rom, 2); return 1;
    case 0xcf: pose(w, rom, 3); return 1;
    case 0xd0: w[SCRIPT] &= 0xdf; return 1;
    case 0xd1: w[SCRIPT] |= 0x20; return 1;
    case 0xd2: script_leave(w, rom, 0, 1); return 0;
    case 0xd3: script_leave(w, rom, 0x40, 1); return 0;
    case 0xd4: if(w[PAD_NEW] & 0x80) add16(w + SCRIPT_POS, 3); else script_jump(w, rom); return 1;
    case 0xd5:
        if(next(w, rom) == w[FACING]) add16(w + SCRIPT_POS, 3);
        else { unsigned bank = script_byte(w, rom, 2); script_jump(w, rom); w[SCRIPT_AT + 2] = (uint8_t)bank; }
        return 1;
    case 0xd9: w[LIGHT_GOAL] = 0; return 1;
    case 0xda: case 0xdb: case 0xdc: case 0xdd: minimap_off(w); return 1;
    case 0xde: case 0xdf: minimap_on(w); return 1;
    case 0xe0: script_wait(w, rom); return 0;
    case 0xfd: ship_behind(w, rom, 0); return 0;
    case 0xfe: ship_behind(w, rom, 1); return 0;
    case 0xff: w[SCRIPT] &= 0xfc; return 0;
    }
    w[LIGHT_GOAL] = 15;                                                        /* D6 a D8 */
    return 1;
}
void mg_ee_walk_script(uint8_t *w, const uint8_t *rom){
    wr16(w + STEP_X, 0);
    wr16(w + STEP_Y, 0);
    if(!(w[SCRIPT] & 4)) w[ORDER] = (uint8_t)next(w, rom);
    while(walk_order(w, rom)) w[ORDER] = (uint8_t)next(w, rom);
}

/* ---- os comandos da nave ---- */
static void turn_by(uint8_t *w, int by){                                       /* 24 bits e o resto, como o original guarda */
    uint32_t v = rd16(w + TURN) | (uint32_t)rd16(w + TURN + 2) << 16;
    v += (uint32_t)by;
    wr16(w + TURN, (unsigned)(v & 0xffff));
    wr16(w + TURN + 2, (unsigned)(v >> 16));
}
static void turn_fade(uint8_t *w, int by){ unsigned v = rd16(w + TURN); if(v) turn_by(w, minus(v) ? by : -by); }
static void steer(uint8_t *w, unsigned pad, int fade){
    if(pad & 1){ turn_by(w, -0x20); if(!minus(0xfe00 - rd16(w + TURN))) wr16(w + TURN, 0xfe00); }
    else if(pad & 2){ turn_by(w, 0x20); if(minus(0x201 - rd16(w + TURN))) wr16(w + TURN, 0x200); }
    else turn_fade(w, fade);
}
static void faster(uint8_t *w, unsigned limit){ unsigned v = rd16(w + SPEED) + 0x40; if(below(v, limit)) wr16(w + SPEED, v); }
static void slower(uint8_t *w){ unsigned v = rd16(w + SPEED) - 0x80; wr16(w + SPEED, minus(v) ? 0 : v); }
static void climb_fade(uint8_t *w){
    unsigned v = rd16(w + CLIMB);
    if(minus(v)) wr16(w + CLIMB, v + 0x10); else if(v >= 0x10) wr16(w + CLIMB, v - 0x10);
}
static void climb(uint8_t *w, unsigned pad){
    unsigned v = rd16(w + CLIMB);
    if(pad & 8){ if(!below(v - 0x20, 0xfe00)) wr16(w + CLIMB, v - 0x20); }
    else if(pad & 4){ if(below(v + 0x20, 0x201)) wr16(w + CLIMB, v + 0x20); }
    else climb_fade(w);
}
static void turn_quick(uint8_t *w, unsigned pad){                              /* direcao com L ou R: vira no lugar */
    unsigned v = rd16(w + HEADING);
    if((pad & 0x220) == 0x220){ v += 2; wr16(w + HEADING, below(v, 0x168) ? v : v - 0x168); }
    v = rd16(w + HEADING);
    if((pad & 0x110) == 0x110){ v -= 2; wr16(w + HEADING, minus(v) ? v + 0x168 : v); }
}
static void minimap_button(uint8_t *w){
    if(!(rd16(w + PAD_BEFORE + 1) & 0x10) && (rd16(w + PAD + 1) & 0x10)){
        unsigned v = rd16(w + ARGS);
        wr16(w + ARGS, v ^ 1);
        if(v & 1) mg_ee_minimap_show(w); else { mg_ee_minimap_hide(w); mg_ee_minimap_dot_hide(w); }
    }
    memcpy(w + PAD_BEFORE, w + PAD, 2);
}
static unsigned square_here(const uint8_t *w){ return (rd16(w + AT_X) >> 4 & 0xff) | (rd16(w + AT_Y) << 4 & 0xff00); }
void mg_ee_land(uint8_t *w, const uint8_t *rom){
    if(w[MODE] != 2){
        if(w[TILE] & 2) return;
        if(w[WORLD] == 1){
            if(w[TILE + 1] & 0x80){ mg_ee_script_start(w, rom, 0xb275); return; }      /* a torre dos fanaticos */
            if(w[TILE + 1] & 0x40){ mg_ee_script_start(w, rom, 0xb272); return; }      /* a torre de Kefka */
        }
    }
    if(w[TILE + 1] & 0x20) w[FOUND] |= 8;
    w[0x19] = 3;
    w[0x1e] |= 1;
    memset(w + SPEED, 0, 9);
    wr16(w + 0x1f60, square_here(w));
    if(w[MODE] == 1) wr16(w + 0x1f62, square_here(w));
}
/* O lugar do ceu em que Doom Gaze passa agora. */
static void sky_hunter(uint8_t *w, const uint8_t *rom){
    unsigned x, column = rd16(w + AT_X) >> 6 & 0xff, row = rd16(w + AT_Y) >> 6 & 0xff;
    if(w[WORLD] != 1 || !(w[PAD] & 0x80) || w[0x1dd2] & 1) return;
    wr16(w + 0x58, column);
    wr16(w + 0x5a, row);
    for(x = 0; x < 8; x += 4) if(rd16(w + 0xb00 + x) == column && rd16(w + 0xb02 + x) == row){
        memset(w + SPEED, 0, 9);
        memcpy(w + 0x11e0, rom + 0xf5174, 2);
        wr16(w + 0x11e2, 0x29);
        w[0x11e4] = 0;
        w[ARGS] |= 0x22;
        w[0x11fa] |= 1;
        return;
    }
}
static void ship_buttons(uint8_t *w, const uint8_t *rom){
    minimap_button(w);
    if(!rd16(w + 0x19) && (w[PAD_NEW] & 0x40)){                                /* entrar na nave */
        memcpy(w + 0x11f4, w + HEIGHT, 2);
        wr16(w + 0x11f2, rd16(w + HEADING) | 0x8000);
        mg_ee_script_start(w, rom, 0xb269);
    }
    sky_hunter(w, rom);
}
static void slide(uint8_t *w, unsigned at, unsigned passed, unsigned wave, int back){
    uint32_t v = rd16(w + at) | (uint32_t)rd16(w + at + 2) << 16;
    unsigned by = wave * 2;
    wr16(w + 0x6a, by);
    v = back ? v - by : v + by;
    wr16(w + at, (unsigned)(v & 0xffff));
    wr16(w + at + 2, (unsigned)(v >> 16));
    add16(w + passed, back ? 0u - by : by);
}
/* Com X apertado a nave desliza para os lados sem virar. */
static void ship_slide(uint8_t *w, const uint8_t *rom){
    unsigned way = w[PAD + 1] & 15, angle, half;
    if(way){
        angle = (rd16(rom + EE(0x6d2f) + 2 * way) + rd16(w + HEADING)) & 0xffff;
        if(angle >= 0x168) angle -= 0x168;
        wr16(w + 0x58, angle);
        half = angle >= 180 ? angle - 180 : angle;
        wr16(w + 0x5e, rd16(rom + SINE + half));
        wr16(w + 0x60, rd16(rom + COSINE + half));
        w[0x5b] = angle < 180;
        w[0x5a] = angle >= 270 || angle < 90;
        wr16(w + 0x6b, 0);
        slide(w, 0x37, PASSED_Y, w[0x60], w[0x5a]);
        slide(w, 0x33, PASSED_X, w[0x5e], w[0x5b]);
        wr16(w + AT_X, rd16(w + AT_X) & 0xfff);
        wr16(w + AT_Y, rd16(w + AT_Y) & 0xfff);
    }
    turn_fade(w, 0x10);
    climb_fade(w);
    slower(w);
}
static void chocobo_controls(uint8_t *w, const uint8_t *rom){
    steer(w, w[PAD + 1], 0x20);
    if(rd16(w + PAD) & 0x880) faster(w, 0x101); else slower(w);
    turn_quick(w, rd16(w + PAD));
    if(w[PAD + 1] & 0x80) mg_ee_land(w, rom);
    minimap_button(w);
}
void mg_ee_ride_controls(uint8_t *w, const uint8_t *rom){
    if(w[MODE] == 2){ chocobo_controls(w, rom); return; }
    if(w[PAD + 1] & 0x40) ship_slide(w, rom);
    else {
        steer(w, w[PAD + 1], 0x10);
        if(w[PAD] & 0x80) faster(w, 0x801); else slower(w);
        climb(w, w[PAD + 1]);
        turn_quick(w, rd16(w + PAD));
        if(w[PAD + 1] & 0x80) mg_ee_land(w, rom);
    }
    ship_buttons(w, rom);
}
/* O mesmo com os botoes do roteiro. */
void mg_ee_ride_script_controls(uint8_t *w){
    steer(w, w[0x61], 0x10);
    if(w[0x60] & 0x80) faster(w, 0x801);
    if(w[0x61] & 0x80) slower(w);
    climb(w, w[0x61]);
    turn_quick(w, rd16(w + 0x60));
}

/* ---- o quadro da nave e do chocobo ---- */
static unsigned ground_here(uint8_t *w, unsigned set){
    unsigned kind;
    wr16(w + 0x64, set);
    wr16(w + 0x58, rd16(w + AT_Y) << 4 & 0xff00);
    kind = w[HIGH + (((rd16(w + AT_X) >> 4) + rd16(w + 0x58)) & 0xffff)];
    return kind;
}
static unsigned ground_ahead(uint8_t *w, const uint8_t *rom){
    unsigned kind, set = rd16(w + WORLD) & 0x1ff ? 0x200 : 0;
    wr16(w + 0x64, set);
    wr16(w + 0x58, rd16(w + AT_Y) << 4 & 0xff00);
    kind = w[HIGH + (((rd16(w + AT_X) >> 4 & 0xff) + rd16(w + 0x58)) & 0xffff)];
    return rd16(rom + EE(0x9b14) + 2 * kind + set);
}
unsigned mg_ee_ground_ahead(uint8_t *w, const uint8_t *rom){ return ground_ahead(w, rom); }
void mg_ee_step_back(uint8_t *w){
    memcpy(w + 0x33, w + 0x48, 8);
    memcpy(w + 0x3c, w + 0x50, 6);                                             /* o byte mais alto fica como estava */
}
/* O chocobo bate de lado e escorrega pela parede, se um dos lados estiver livre. */
static int slide_blocked(uint8_t *w, const uint8_t *rom, unsigned angle){
    wr16(w + HEADING, angle);
    mg_ee_move(w, rom);
    if(!(ground_ahead(w, rom) & 1)) return 0;
    mg_ee_step_back(w);
    return 1;
}
void mg_ee_slide(uint8_t *w, const uint8_t *rom){
    unsigned angle = rd16(w + HEADING), right, left;
    if(angle == 0 || angle == 90 || angle == 180 || angle == 270) return;
    right = angle + 90 >= 360 ? angle + 90 - 360 : angle + 90;
    left = angle < 90 ? angle + 270 : angle - 90;
    if(angle < 315 && angle % 90 < 45){ if(slide_blocked(w, rom, right)) slide_blocked(w, rom, left); }
    else if(slide_blocked(w, rom, left)) slide_blocked(w, rom, right);
    wr16(w + HEADING, angle);
}
static unsigned turn_width(const uint8_t *w, unsigned at){ unsigned v = rd16(w + at); return (minus(v) ? v ^ 0xffff : v) >> 3; }
void mg_ee_ride_frame(uint8_t *w, const uint8_t *rom){
    unsigned kind = ground_here(w, (rd16(w + WORLD) & 0x1ff) == 1 ? 0x200 : 0), keep;
    wr16(w + 0xc4, kind);
    wr16(w + TILE, rd16(rom + EE(0x9b14) + 2 * kind + rd16(w + 0x64)));
    memcpy(w + 0xc6, w + AT_X, 2);
    memcpy(w + 0xc8, w + AT_Y, 2);
    if(w[SCRIPT] & 1){ wr16(w + 0x60, 0); mg_ee_ship_script(w, rom); mg_ee_ride_script_controls(w); }
    else if(!(w[0x1e] & 1)) mg_ee_ride_controls(w, rom);
    if(w[STATE] & 4){
        if(w[PAD + 1] & 1) w[SHOWN] &= 0x7f; else if(w[PAD + 1] & 2) w[SHOWN] |= 0x80;
    }
    keep = w[0x1e];
    if(!(keep & 2)){
        unsigned low = w[0x72] + w[TURN], v;
        w[0x72] = (uint8_t)low;
        v = (rd16(w + HEADING) + rd16(w + TURN + 1) + (low >> 8)) & 0xffff;
        wr16(w + HEADING, minus(v) ? v + 0x168 : v >= 0x168 ? v - 0x168 : v);
    }
    if(!(keep & 4)){                                                           /* o ceu gira com o rumo */
        unsigned v;
        wr16(w + 0x6a, w[HEADING] * 0x6c >> 8);
        v = w[HEADING + 1] * 0x6c + rd16(w + 0x6a) + rd16(w + HEADING);
        wr16(w + 0x58, v << 1 & 0x1ff);
        wr16(w + SPIN, 0x1ff - rd16(w + 0x58));
    }
    if(!(keep & 8)){                                                           /* e o horizonte pende na curva */
        unsigned v = (uint8_t)turn_width(w, TURN) * (uint8_t)(rd16(w + SPEED) >> 4) >> 8;
        v = v * 0xf0 >> 8;
        if(minus(rd16(w + TURN))) wr16(w + TILT, v); else { wr16(w + 0x58, v); wr16(w + TILT, 0u - v); }
    }
    if(!(keep & 0x10)){                                                        /* sobe e desce com a nave */
        unsigned v;
        wr16(w + 0x58, turn_width(w, CLIMB));
        v = ((uint8_t)(rd16(w + SPEED) >> 4) * w[0x58] >> 8) * 0xf0 >> 8;
        w[HORIZON] = (uint8_t)(w[CLIMB + 1] & 0x80 ? 0x92 + v : 0x92 - v);
    }
    memcpy(w + 0x48, w + 0x33, 8);
    memcpy(w + 0x50, w + 0x3c, 8);
    mg_ee_move(w, rom);
    if(rd16(w + MODE) == 2 && (ground_ahead(w, rom) & 1)){ mg_ee_step_back(w); mg_ee_slide(w, rom); }
    if(!(w[0x1e] & 0x40)){
        unsigned v = rd16(w + CLIMB) + rd16(w + HEIGHT);
        if(!minus(v) && below(v, 0x7e01)) wr16(w + HEIGHT, v);
        wr16(w + 0x8b, rd16(w + HEIGHT) + 0x3000);
        wr16(w + 0x8d, w[HEIGHT + 1] * 0x4f + 0x1800);
    }
}
/* A nave desce para pousar, e o chocobo se vira para o norte. */
void mg_ee_settle_height(uint8_t *w){
    unsigned v = rd16(w + HEIGHT) + rd16(w + CLIMB);
    if(minus(v)){ wr16(w + CLIMB, 0); wr16(w + 0x19, (rd16(w + 0x19) & 0xfe) | 4); return; }
    v = rd16(w + CLIMB) - 0x20;
    if(!below(v, 0xfe00)) wr16(w + CLIMB, v);
}
void mg_ee_settle_heading(uint8_t *w){
    unsigned v = rd16(w + HEADING);
    if(!v) wr16(w + 0x19, (rd16(w + 0x19) & 0xfd) | 8);
    else if(v < 180) wr16(w + HEADING, (v - 2) & 0xffe);
    else { v = (v + 2) & 0xffe; wr16(w + HEADING, v == 0x168 ? 0 : v); }
}

/* ---- a pe ---- */
void mg_ee_count_step(uint8_t *w){
    unsigned v = rd16(w + 0x1866) + 1;
    if(rd16(w + 0x1866) == 0x967f && w[0x1868] == 0x98) return;
    wr16(w + 0x1866, v);
    w[0x1868] = (uint8_t)(w[0x1868] + (v >> 16));
}
/* A casa em que se parou e a entrada de outro mapa, ou chama uma cena. */
void mg_ee_doors(uint8_t *w, const uint8_t *rom){
    const uint8_t *doors = rom + 0x1fbb00, *door, *end;
    unsigned at = w[0xf4] * 2;
    memcpy(w + 0x58, doors + at, 4);
    if(rd16(w + 0x5a) == rd16(w + 0x58)) return;
    for(door = doors + rd16(w + 0x58), end = doors + rd16(w + 0x5a); door != end; door += 6){
        if(door[0] != w[0xe0] || door[1] != w[0xe2]) continue;
        memcpy(w + 0xf4, door + 2, 2);
        if(rd16(w + 0xf4) & 0x200){
            wr16(w + 0x1f69, rd16(w + WORLD) & 0x1ff);
            w[0x1f6b] = w[0xe0];
            w[0x1f6c] = w[0xe2];
            w[0x1fd2] = w[FACING];
        }
        memcpy(w + 0x1c, door + 4, 2);
        wr16(w + 0xf1, 0x80);
        wr16(w + 0xea, 0);
        wr16(w + 0xeb, 0xca00);
        add16(w + 0x19, 1);
        w[FLAGS] |= 0x10;
        w[STATE] |= 8;
        return;
    }
}
void mg_ee_triggers(uint8_t *w, const uint8_t *rom){
    const uint8_t *all = rom + 0x40000, *one, *end;
    memcpy(w + 0x58, all + w[0xf4] * 2, 4);
    if(rd16(w + 0x5a) == rd16(w + 0x58)) return;
    for(one = all + rd16(w + 0x58), end = all + rd16(w + 0x5a); one != end; one += 5){
        if(one[0] != w[0xe0] || one[1] != w[0xe2]) continue;
        memcpy(w + SCRIPT_AT, one + 2, 2);
        w[SCRIPT_AT + 2] = (uint8_t)(one[4] + 0xca);
        w[SCRIPT] |= 0x41;
        wr16(w + SCRIPT_POS, 0);
        w[FLAGS] |= 0x10;
        w[STATE] |= 8;
        return;
    }
}
void mg_ee_walk_controls(uint8_t *w, const uint8_t *rom){
    static const uint8_t FACES[] = {1, 3, 2, 0};
    static const int8_t WAY[][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    unsigned i, pad = rd16(w + PAD);
    wr16(w + STEP_X, 0);
    wr16(w + STEP_Y, 0);
    w[SCRIPT] &= 0x7f;
    for(i = 0; i < 4; i++) if(pad & 0x100u << i){
        int free = 1;
        pose(w, rom, FACES[i]);
        if(!(w[SCRIPT] & 0x80)){
            unsigned ground = mg_ee_ground_near(w, rom, (uint16_t)WAY[i][0], (uint16_t)WAY[i][1]);
            if(ground & 0x10) free = 0;
            else { if(!(ground & 0x20)) w[SCRIPT] &= 0xef; w[SCRIPT] |= 2; }
        }
        if(free){
            wr16(w + (WAY[i][0] ? STEP_X : STEP_Y), (unsigned)(WAY[i][0] + WAY[i][1]) * 0x10u);
            w[STATE] &= 0xf7;
            mg_ee_count_step(w);
        }
        break;
    }
    w[0xf3] = 0x10;
    if(!rd16(w + STEP_Y) && !rd16(w + STEP_X) && !(w[FLAGS] & 0x10) && (w[PAD_NEW] & 0x40)){ w[STATE] |= 1; w[ARGS] |= 4; }      /* menu */
    minimap_button(w);
    if((w[STATE] & 1) || !(w[FLAGS] & 4) || !(w[FOUND] & 2) || !(w[PAD_NEW] & 0x80) || w[0xe0] != w[0x1f62] || w[0xe2] != w[0x1f63]) return;
    if(w[FOUND] & 4) mg_ee_script_start(w, rom, 0xb26f);                       /* a nave ainda esta quebrada */
    else { w[STATE] |= 0x40; w[ARGS] |= 0x0c; }
}
static void dark_and_still(void){ mg_hw_out(0x2100, 0x80); mg_hw_out(0x4200, 0); mg_hw_out(0x420c, 0); }
/* Uma luta no meio do caminho. Devolve 1 se houve. */
static int walk_encounter(uint8_t *w, const uint8_t *rom){
    unsigned ground = mg_ee_ground_near(w, rom, 0, 0);
    if(!(ground & 0x40)) return 0;
    w[0x11f9] = (uint8_t)(ground >> 8);
    mg_ee_page_save(w);
    if(!mg_c0_world_encounter(w, rom)){ mg_ee_page_restore(w); return 0; }
    mg_ee_page_restore(w);
    w[0x11fd] = w[0x11fe] = w[0x11ff] = 0;
    w[0x1f60] = w[0xae0];
    w[0x1f61] = w[0xae2];
    w[STATE] |= 0x20;
    mg_ee_zoom_out(w, rom);
    mg_ee_field_restore(w);
    dark_and_still();
    w[0x1f68] = w[FACING];
    mg_ee_battle(w, rom);
    dark_and_still();
    w[STATE] = (w[STATE] & 0xbe) | 0x10;
    w[0x11fa] = 0;
    return 1;
}
void mg_ee_walk_frame(uint8_t *w, const uint8_t *rom){
    unsigned kind = ground_here(w, rd16(w + 0x64)), steps;
    wr16(w + 0xc4, kind);
    wr16(w + TILE, rd16(rom + EE(0x9b14) + 2 * kind));
    memcpy(w + 0xc6, w + AT_X, 2);
    memcpy(w + 0xc8, w + AT_Y, 2);
    if(w[0xdf] || w[0xe1]) mg_ee_mosaic_step(w);                               /* ainda entre duas casas */
    else {
        if(mg_ee_ground_near(w, rom, 0, 0) & 0x20) w[SCRIPT] |= 0x10;
        if(w[SCRIPT] & 2){
            w[SCRIPT] &= 0xfd;
            if(!(w[SCRIPT] & 1)){
                mg_ee_triggers(w, rom);
                mg_ee_doors(w, rom);
                if(!(w[STATE] & 8)){
                    w[STATE] |= 8;
                    if(!(w[0x1eb9] & 0x20) && walk_encounter(w, rom)) return;
                }
            }
        }
        if(w[SCRIPT] & 1) mg_ee_walk_script(w, rom);
        if(!(w[SCRIPT] & 1)){
            mg_ee_walk_controls(w, rom);
            if(w[SCRIPT] & 2){
                w[0x11f0] = 0;
                mg_c0_step_health(w);
                if(w[0x11f0]){ w[0xff] = 0x78; mg_hw_out(0x2142, 0x80); mg_hw_out(0x2141, 0xec); mg_hw_out(0x2140, 0x18); }
            }
        }
    }
    add16(w + 0xdf, rd16(w + STEP_X));
    add16(w + 0xe1, rd16(w + STEP_Y));
    steps = rd16(w + STEP_X) | rd16(w + STEP_Y);
    w[SCRIPT] = (uint8_t)((w[SCRIPT] & 0xf7) | (steps ? 8 : 0));
    add16(w + PASSED_X, rd16(w + STEP_X) << 4);
    add16(w + PASSED_Y, rd16(w + STEP_Y) << 4);
    wr16(w + AT_X, rd16(w + 0xdf) >> 4);
    wr16(w + AT_Y, rd16(w + 0xe1) >> 4);
}

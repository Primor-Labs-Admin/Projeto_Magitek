/* Mapa-mundi (banco EE), segunda parte: o que anda por cima do chao. Cada tarefa cuida de uma ou
 * mais das oito casas de 8 bytes em 7E:B5D0 (desenho, x, y) e no fim elas viram pecas na tela. */
#include "magitek_ee.h"
#include "magitek_hw.h"
#include "magitek_ee_piece.h"

enum {                                                                         /* memoria das tarefas; as cenas usam B660 em diante a seu modo */
    POSE = 0xb650, POSE_WAIT = 0xb652, POSE_TIME = 0xb654, WORK = 0xb660,
    SMOKE = 0xb660                                                             /* baforadas: desenho, demora, espera, y, x, ... */
};
#define GONE 0xe0                                                              /* abaixo da tela */

/* ---- pecas na tela ---- */
/* Quinze colunas de nevoa e o resto da lista escondido. */
void mg_ee_haze_start(uint8_t *w){
    unsigned i, row;
    for(i = 0; i < 15; i++){
        w[0x58] = (uint8_t)(8 + 0x10 * i);
        for(row = 0; row < 5; row++) w[0x6c00 + 0x3c * row + 4 * i] = w[0x58];
        w[0x6c03 + 4 * i] = w[0x6c3f + 4 * i] = 0x16;
        w[0x6c7b + 4 * i] = w[0x6cb7 + 4 * i] = w[0x6cf3 + 4 * i] = 8;
    }
    mg_ee_pieces_hide(w);
}
void mg_ee_pieces_hide(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x80; i++) w[OAM + 1 + 4 * i] = GONE;
}
static void sizes(uint8_t *w, unsigned small, unsigned large){
    unsigned i;
    mg_hw_wram_seek(0x6d30);
    for(i = 0; i < 5; i++) mg_hw_wram_put(w, 0xaa);
    for(i = 0; i < small; i++) mg_hw_wram_put(w, 0);
    for(i = 0; i < large; i++) mg_hw_wram_put(w, 0xaa);
}
void mg_ee_sizes_flying(uint8_t *w){ sizes(w, 8, 0x13); }
void mg_ee_sizes_trench(uint8_t *w){ sizes(w, 8, 0x13); }
void mg_ee_sizes_walking(uint8_t *w){ sizes(w, 0x1b, 0); }
void mg_ee_pieces_hide_rest(uint8_t *w){
    unsigned x, row;
    for(x = 0xd0; x != 0x10c; x += 4) for(row = 0; row < 5; row++) w[OAM + 1 + 0x3c * row + x] = GONE;
}
void mg_ee_things_clear(uint8_t *w){ memset(w + THINGS, 0, 0x80); }
/* O mapa pequeno no canto: dezesseis pecas, e o ponto e a mira da nave. */
void mg_ee_minimap_show(uint8_t *w){
    unsigned x, y = 0, row;
    for(x = 0; x < 0x40; x += 4){ w[0x6b42 + x] = (uint8_t)y; w[0x6b43 + x] = 0x0b; y = (y + 0x12) & 0x2e; }
    for(x = 0, y = 0xb0; x < 0x10; x += 4, y += 0x10) for(row = 0; row < 4; row++) w[0x6b40 + 0x10 * row + x] = (uint8_t)y;
    for(x = 0, y = 0x9c; x < 0x40; x += 0x10, y += 0x10) for(row = 0; row < 4; row++) w[0x6b41 + 4 * row + x] = (uint8_t)y;
}
void mg_ee_minimap_hide(uint8_t *w){
    unsigned x, row;
    for(x = 0; x < 0x40; x += 0x10) for(row = 0; row < 4; row++) w[0x6b41 + 4 * row + x] = GONE;
}
void mg_ee_minimap_dot(uint8_t *w){
    unsigned x = (rd16(w + AT_X) >> 6) + 0xaf, y = (rd16(w + AT_Y) >> 6) + 0x9b, angle = rd16(w + HEADING), dx, dy;
    wr16(w + 0x6a, x);
    wr16(w + 0x6b30, x);
    wr16(w + 0x6d, y);
    wr16(w + 0x6b31, y);
    wr16(w + 0x6b32, 0x1b80);
    if(w[MODE] == 3) return;
    dy = rd16(w + 0x9d) >> 6 & 3;
    dx = rd16(w + 0x9b) >> 6 & 3;
    wr16(w + 0x58, dy);
    wr16(w + 0x5a, dx);
    wr16(w + 0x6b34, (angle >= 180 ? x + dx : x - dx) + 1);
    wr16(w + 0x6b35, (angle >= 90 && angle < 270 ? y + dy : y - dy) + 1);
    wr16(w + 0x6b36, 0x1b82);
}
void mg_ee_minimap_dot_hide(uint8_t *w){ wr16(w + 0x6b31, GONE); wr16(w + 0x6b35, GONE); }
/* As casas ocupadas viram pecas: cada desenho e uma lista de peca, y, ladrilho e cores. */
static const uint8_t *thing_open(uint8_t *w, unsigned at){
    unsigned shape;
    wr16(w + 0x58, rd16(w + THINGS + 2 + at));
    wr16(w + 0x5a, rd16(w + THINGS + 4 + at));
    shape = rd16(w + THINGS + at);
    if(!shape) return 0;
    shape = rd16(w + 0x93d0 + (shape * 2 & 0xffff));
    w[0x68] = w[0x95d0 + shape];
    return w + 0x95d1 + shape;
}
static void things_end(uint8_t *w, unsigned limit){
    unsigned at;
    for(at = rd16(w + 0x5c); at < limit; at += 4) wr16(w + OAM + at, 0xe000);
}
void mg_ee_things_draw(uint8_t *w){
    unsigned at;
    wr16(w + 0x66, 8);
    wr16(w + 0x5c, 0x50);
    for(at = 0; at < 0x40; at += 8){
        const uint8_t *shape = thing_open(w, at);
        uint8_t *piece = w + OAM + rd16(w + 0x5c);
        if(!shape) continue;
        do {
            piece[0] = (uint8_t)(shape[0] + w[0x58]);
            piece[1] = (uint8_t)(shape[1] + w[0x5a]);
            piece[2] = shape[2];
            piece[3] = shape[3];
            shape += 4;
            piece += 4;
        } while(--w[0x68]);
        wr16(w + 0x5c, (unsigned)(piece - w) - OAM);
    }
    things_end(w, 0xd0);
}
/* A coluna da peca, ou zero quando ela cai fora da tela. */
static uint8_t clipped(const uint8_t *w, uint8_t at){
    unsigned x = at + w[0x58];
    uint8_t page = w[0x59];
    if(!page) return at & 0x80 ? (uint8_t)x < w[0x58] ? (uint8_t)x : 0 : x > 0xff ? 0 : (uint8_t)x;
    if(page & 0x80) return at & 0x80 || x & 0x80 ? 0 : (uint8_t)x;
    return at & 0x80 && x & 0x80 ? (uint8_t)x : 0;
}
void mg_ee_things_draw_clipped(uint8_t *w){
    unsigned at;
    wr16(w + 0x5c, 0x50);
    for(at = 0; at < 0x50; at += 8){
        const uint8_t *shape = thing_open(w, at);
        uint8_t *piece = w + OAM + rd16(w + 0x5c);
        if(!shape) continue;
        do {
            piece[0] = clipped(w, shape[0]);
            piece[1] = (uint8_t)(shape[1] + w[0x5a]);
            piece[2] = shape[2];
            piece[3] = shape[3];
            shape += 4;
            piece += 4;
        } while(--w[0x68]);
        wr16(w + 0x5c, (unsigned)(piece - w) - OAM);
    }
    things_end(w, 0x200);
}
void mg_ee_shapes_load(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x93d0, rom + EE(0x573e), 0xd8);
    memcpy(w + 0x95d0, rom + EE(0x5816), 0x13d6);
}

/* ---- pedacos comuns ---- */
static void thing(uint8_t *w, unsigned n, unsigned shape, unsigned x, unsigned y){
    w[THINGS + 8 * n] = (uint8_t)shape;
    w[THINGS + 2 + 8 * n] = (uint8_t)x;
    w[THINGS + 4 + 8 * n] = (uint8_t)y;
}
/* Que lado a nave mostra, conforme vira. */
static unsigned leaning(const uint8_t *w, unsigned at, unsigned none, unsigned more, unsigned less){
    unsigned v = rd16(w + at);
    return !below(v, 0xaa) ? more : below(v, 0xff56) ? less : none;
}
static void hide_pointer(uint8_t *w){ w[0x6b39] = w[0x6b3d] = GONE; }
static unsigned scaled(const uint8_t *w, unsigned by){ return w[HEIGHT + 1] * by >> 8; }
static void colors(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){ memcpy(w + to, rom + 0x260000 + 0x8000 + from, 0x20); }
/* As duas poses das helices, trocadas mais depressa quanto maior a velocidade. */
static unsigned rotor(uint8_t *w, unsigned base){
    w[POSE_TIME] = (uint8_t)(((uint8_t)(base - w[SPEED + 1]) >> 1) + 1);
    if((uint8_t)(w[POSE_WAIT] - 1)) w[POSE_WAIT]--;
    else { w[POSE]--; w[POSE_WAIT] = w[POSE_TIME]; }
    return w[POSE] & 1;
}
/* A sombra que pisca: quatro poses, quatro quadros cada. */
static unsigned blinking(uint8_t *w){
    if(++w[WORK + 1] >= 4){ w[WORK + 1] = 0; w[WORK] = w[WORK] + 1 >= 4 ? 0 : (uint8_t)(w[WORK] + 1); }
    return w[WORK];
}
/* A mira embaixo da nave balanca com o terreno. */
static void pointer_place(uint8_t *w, int hidden){
    unsigned y;
    w[0x58] = (w[TILE] & 0x0c) >> 1;
    y = (scaled(w, 0x10) & 0xfe) + 0x28 - w[0x58];
    w[0x6b3a] = w[0x6b3e] = (uint8_t)y;
    w[0x6b38] = 0x74;
    w[0x6b3c] = 0x7c;
    w[0x6b39] = w[0x6b3d] = hidden ? 0xf0 : 0xc8;
    w[0x6b3b] = 0x10;
    w[0x6b3f] = 0x50;
}

/* ---- tarefas ---- */
/* 1: a nave de Setzer, com a porta que abre quando ha onde pousar. */
void mg_ee_task_airship(uint8_t *w, const uint8_t *rom){
    unsigned side = leaning(w, TURN, 1, 9, 5), up, hidden = w[SCRIPT] & 0x20;
    wr16(w + 0x58, side);
    up = leaning(w, CLIMB, 0, 1, 2);
    thing(w, 0, rotor(w, 8) + rom[EE(0x4566) + side + up], 0x80, hidden ? 0xf0 : 0x80 - scaled(w, 0x51));
    pointer_place(w, hidden != 0);
    if(!(w[STATE] & 2)){ w[THINGS + 0x10] = 0; return; }
    {
        unsigned pose = blinking(w), right = w[SHOWN] & 0x80;
        thing(w, 2, pose ? pose + (right ? 0x41 : 0x3e) : 0, right ? 0x60 : 0x98, 0xff - w[HORIZON]);
    }
}
/* 2: o chocobo. */
void mg_ee_task_chocobo(uint8_t *w){
    unsigned side = leaning(w, TURN, 0, 6, 12), pose;
    int turn = 1;
    wr16(w + 0x5a, side);
    if(!rd16(w + TURN) && !rd16(w + SPEED)){ wr16(w + POSE, 0x25); pose = 0x25; }
    else {
        wr16(w + 0x58, rd16(w + TURN) ? 0 : rd16(w + SPEED) << 2);
        w[POSE_TIME] = (uint8_t)(7 - w[0x59]);
        pose = (uint8_t)(w[POSE_WAIT] - 1);
        if(!(pose & 0x80)){ w[POSE_WAIT] = (uint8_t)pose; turn = 0; }
        else { pose = (uint8_t)(w[POSE] + 1); if(pose >= 0x19) pose = 0x13; }
    }
    if(turn){
        w[POSE] = (uint8_t)pose;
        w[THINGS] = (uint8_t)(pose + w[0x5a]);
        w[POSE_WAIT] = w[POSE_TIME];
    }
    w[THINGS + 4] = 0xb8;
    w[THINGS + 2] = 0x80;
}
/* Que desenho um personagem usa: ele, e nos barrancos so a metade de cima. */
static unsigned person_shape(const uint8_t *rom, unsigned pose){
    return 0x26 + (rom[EE(0x4852) + pose] ? 2 : 0) + (rom[EE(0x48d2) + pose] ? 1 : 0);
}
void mg_ee_person_pose(uint8_t *w, const uint8_t *rom){
    w[0xf7] = rom[EE(0x4842) + (uint8_t)(w[FACING] * 4 + w[POSE])];
    mg_ee_person_draw(w, rom);
}
void mg_ee_person_draw(uint8_t *w, const uint8_t *rom){
    w[0x60] = (uint8_t)person_shape(rom, w[0xf7]);
    thing(w, 0, w[0x60] + (w[SCRIPT] & 0x10 ? 4 : 0), 0x80, w[SCRIPT] & 0x20 ? 0xf8 : 0x80);
}
/* 3: a pe, e a nave parada ao longe quando esta por perto. */
static int parked_ship(uint8_t *w, const uint8_t *rom){
    unsigned y = (w[0x1f63] << 4) - rd16(w + AT_Y), x, column = w[0x1f62] << 4, q;
    if(!(w[FOUND] & 2) || below(y, 0xff86) || !below(y, 0x38)) return 0;
    wr16(w + 0x58, rom[EE(0x4952) + ((y + 0x7a) & 0xffff)]);
    wr16(w + 0x60, 0);
    x = (column - rd16(w + AT_X) - 8 - (column < rd16(w + AT_X))) & 0xffff;
    if(minus(x)){ wr16(w + 0x60, 0xffff); x = 0x10000 - x; }
    wr16(w + 0x5a, x);
    q = w[0x5a] * 0xc7;                                                        /* mais longe, mais perto do meio da tela */
    wr16(w + 0x6a, q);
    wr16(w + 0x6a, w[0x58] * w[0x6a]);
    q = divided(w[0x58] * (q >> 8) + w[0x6b], 0xeb);
    x = ((q & 0xff) + rd16(w + 0x5a)) & 0xffff;
    if(x >= 0xa0) return 0;
    wr16(w + THINGS + 10, (minus(rd16(w + 0x60)) ? 0u - x : x) + 0x80);
    w[THINGS + 12] = (uint8_t)(w[0x58] - 8);
    w[THINGS + 8] = (uint8_t)(w[0x58] / 0x3c + 0x45 + w[0x64]);
    return 1;
}
static void walk_cycle(uint8_t *w, unsigned poses){
    unsigned t = (uint8_t)(w[POSE_WAIT] + w[0xf3]);
    w[POSE_WAIT + 1] = 2;
    if(t >= 0x80){ w[POSE] = (w[POSE] + 1) & (poses - 1); t = 0; }
    w[POSE_WAIT] = (uint8_t)t;
}
void mg_ee_task_walker(uint8_t *w, const uint8_t *rom){
    unsigned colors_at = (w[0x11fc] & 7u) << 5;
    if(w[SCRIPT] & 8){ walk_cycle(w, 4); mg_ee_person_pose(w, rom); }
    else mg_ee_person_draw(w, rom);
    wr16(w + 0x64, rd16(w + WORLD) & 0x1ff ? 0x1d : 0);
    if(!parked_ship(w, rom)){ w[THINGS + 8] = 0; w[THINGS + 11] = 0; }
    colors(w, rom, colors_at, 0xe100);
    colors(w, rom, colors_at, 0xe180);
}
/* 4: a seta que mostra para que lado virar. */
void mg_ee_task_arrow(uint8_t *w){
    unsigned pose, right = w[SHOWN] & 0x80;
    if(!(w[STATE] & 2)){ w[THINGS + 0x10] = w[THINGS + 0x18] = 0; return; }
    pose = blinking(w);
    thing(w, 3, right ? 0x6a : 0x6b, right ? 0x98 : 0x60, 0xff - w[HORIZON]);
    thing(w, 2, pose ? pose + (right ? 0x41 : 0x3e) : 0, right ? 0x60 : 0x98, 0xff - w[HORIZON]);
}
/* 5: o barco do canal. */
void mg_ee_task_swimmer(uint8_t *w, const uint8_t *rom){
    walk_cycle(w, 2);
    thing(w, 0, w[FACING] * 2 + w[POSE] + 0x37 + (w[FACING] >> 7), 0x80, 0x80);
    colors(w, rom, 0x80, 0xe100);
    colors(w, rom, 0x80, 0xe180);
}
/* 6: a nave que pousa, e 9: a que decola, a pe na tela. */
static unsigned ship_shape(uint8_t *w){
    int second = (rd16(w + WORLD) & 0x1ff) != 0;
    wr16(w + 0x5a, second ? 0x64 : 0x47);
    wr16(w + 0x5c, second ? 2 : 6);
    return rd16(w + 0x5a);
}
void mg_ee_task_landing(uint8_t *w){
    unsigned y, shape = ship_shape(w), t = rd16(w + WORK + 4) - 1;
    if(!(t & 0xffff)){
        wr16(w + WORK + 6, rd16(w + WORK + 6) ? 0 : rd16(w + 0x5c));
        if(rd16(w + WORK + 8) >= 2) add16(w + WORK + 8, 0xffff);
        t = rd16(w + WORK + 8);
    }
    wr16(w + WORK + 4, t);
    y = rd16(w + WORK);
    if(rd16(w + WORK + 8) < 2){
        wr16(w + 0x58, w[WORK + 3]);
        add16(w + WORK + 2, 0x20);
        y -= rd16(w + 0x58);
        if(below(y, 0xfff8)) y = 0xfff8;
        wr16(w + WORK, y);
    }
    thing(w, 0, shape + w[WORK + 6], 0x75, y);
}
static unsigned rotor_slow(uint8_t *w){
    unsigned t = rd16(w + WORK + 4) - 1;
    if(!(t & 0xffff)){ wr16(w + WORK + 6, rd16(w + WORK + 6) ? 0 : 1); t = 5; }
    wr16(w + WORK + 4, t);
    return 1u + w[WORK + 6];
}
/* 7: a nave desce na tela ate o meio e vira a tarefa 1. */
void mg_ee_task_descend(uint8_t *w){
    unsigned y, shape = rotor_slow(w);
    add16(w + WORK + 2, 0u - 0x20);
    wr16(w + 0x58, w[WORK + 3]);
    y = rd16(w + WORK) + rd16(w + 0x58);
    wr16(w + WORK, y);
    if(!below(y, 0x80)){ wr16(w + TASKS, 1); y = 0x80; }
    thing(w, 0, shape, 0x80, y);
}
/* 8: a nave sobe ate sair da tela e vira a tarefa 9. */
void mg_ee_task_ascend(uint8_t *w){
    unsigned y, shape = rotor_slow(w);
    wr16(w + 0x58, w[WORK + 3]);
    add16(w + WORK + 2, 0x20);
    y = rd16(w + WORK) - rd16(w + 0x58);
    wr16(w + WORK, y);
    if(below(y, 0xfff8)){
        wr16(w + WORK, 0xfff8);
        wr16(w + TASKS, 9);
        wr16(w + WORK + 2, 0x640);
        y = 0x40;
    }
    thing(w, 0, shape, 0x80, y);
}
void mg_ee_task_takeoff(uint8_t *w){
    unsigned y, shape = ship_shape(w), t = rd16(w + WORK + 4) - 1;
    if(!(t & 0xffff)){
        unsigned step = rd16(w + WORK + 8);
        wr16(w + WORK + 6, rd16(w + WORK + 6) || step >= 15 ? 0 : rd16(w + 0x5c));
        if(step < 0x13) wr16(w + WORK + 8, step + 1);
        t = rd16(w + WORK + 8);
    }
    wr16(w + WORK + 4, t);
    y = rd16(w + WORK);
    if(!below(rd16(w + WORK + 2), 0x10)){
        add16(w + WORK + 2, 0u - 8);
        y += rd16(w + WORK + 2);
        wr16(w + WORK, y);
        if(!below(y, 0x7800)) y = 0x7800;
    }
    thing(w, 0, shape + w[WORK + 6], 0x75, y >> 8);
    if(w[WORK + 8] == 0x11) w[TASKS] = 3;
}
/* 10: alguem salta da nave. */
void mg_ee_task_jump(uint8_t *w, const uint8_t *rom){
    unsigned clock;
    if(w[WORK + 12] == 0x28){ mg_hw_out(0x2142, 0x80); mg_hw_out(0x2141, 0xd9); mg_hw_out(0x2140, 0x18); }
    clock = rd16(w + WORK + 12);
    if(clock >= 0x20 && clock < 0x30) wr16(w + WORK + 2, 4);
    else if(clock >= 0x30){
        wr16(w + WORK + 2, (rd16(w + WORK + 2) + 1) & 3);
        add16(w + WORK + 14, 0x60);
        add16(w + WORK, 2);
        if(!below(rd16(w + WORK), 0xf0)) wr16(w + TASKS, 11);
    }
    if(rd16(w + WORK + 8) < 0xb8){
        add16(w + WORK + 8, rd16(w + WORK + 6));
        add16(w + WORK + 6, 1);
        add16(w + WORK + 10, 0xffff);
    }
    w[0xf7] = clock < 9 ? 15 : clock < 0x10 ? 9 : 1;
    thing(w, 0, rom[EE(0x4de3) + w[WORK + 2]], w[WORK + 15], w[WORK]);
    w[THINGS + 10] = w[WORK + 10];
    w[THINGS + 12] = w[WORK + 8];
    w[THINGS + 8] = (uint8_t)person_shape(rom, w[0xf7]);
    add16(w + WORK + 12, 1);
    colors(w, rom, (w[0x11fc] & 7u) << 5, 0xe100);
}
/* 11: ninguem. */
void mg_ee_task_nobody(uint8_t *w){ wr16(w + THINGS, 0); wr16(w + THINGS + 8, 0); }
/* 12 e 13: a Falcon. */
void mg_ee_task_falcon(uint8_t *w){
    int hidden = w[SCRIPT] & 0x20;
    unsigned shape = leaning(w, TURN, 0x4e, 0x50, 0x52);
    wr16(w + 0x58, shape);
    thing(w, 0, rotor(w, 12) + shape, 0x80, hidden ? 0xf0 : 0x80 - scaled(w, 0x51));
}
void mg_ee_task_falcon_start(uint8_t *w, const uint8_t *rom){
    unsigned from;
    memcpy(w + 0xd2, rom + EE(0xb23c), 3);
    from = (rd16(w + 0xd2) | w[0xd4] << 16) - 0xc00000;
    w[WORK] = 1;
    memcpy(w + 0xe140, rom + from, 0x20);
    w[TASKS] = 13;
    hide_pointer(w);
    mg_ee_task_falcon(w);
}

/* ---- baforadas ---- */
/* Cada baforada muda de desenho a cada poucos quadros e some no ultimo. */
static unsigned puff_pose(uint8_t *w, unsigned at, unsigned poses){
    uint8_t *puff = w + SMOKE + at;
    if(puff[0]){
        if(!--puff[2]){ puff[0] = puff[0] + 1u >= poses ? 0 : (uint8_t)(puff[0] + 1); puff[2] = puff[1]; }
    }
    return puff[0];
}
static unsigned chance(uint8_t *w, const uint8_t *rom, int by){ w[0x5a] = (uint8_t)(w[0x5a] + by); return rom[CHANCE + rd16(w + 0x5a)]; }
/* A casa vaga seguinte, a contar da metade da vez. */
static int puff_free(uint8_t *w, unsigned *at){
    for(*at = rd16(w + 0xb65c); w[SMOKE + *at]; ){ *at = (*at + 8) & 0xff; if(*at == 0x28) return 0; }
    return 1;
}
static void puffs_other_half(uint8_t *w){ w[0xb65c] = (uint8_t)(0x28 - w[0xb65c]); }
static void puffs_draw(uint8_t *w, const uint8_t *rom, unsigned from){
    unsigned x = rd16(w + 0xb65c), y;
    for(y = 0; y != 0x28; y += 8, x += 8){
        w[THINGS + y] = rom[EE(0x5196) + (uint8_t)(puff_pose(w, x, 7) + from)];
        w[THINGS + 4 + y] = w[SMOKE + 3 + x];
        add16(w + SMOKE + 4 + x, rd16(w + 0xb666));
        memcpy(w + THINGS + 2 + y, w + SMOKE + 4 + x, 2);
    }
}
static void puff_new(uint8_t *w, const uint8_t *rom){
    unsigned y;
    wr16(w + 0x5a, ++w[0x1f6d]);
    if(puff_free(w, &y)){
        uint8_t *puff = w + SMOKE + y;
        w[0xb666] = (chance(w, rom, 1) & 3) + 6;
        puff[1] = puff[2] = (chance(w, rom, 1) & 1) + 1;
        puff[3] = (chance(w, rom, 1) & 7) + 0x8c;
        puff[4] = (uint8_t)(w[0xb651] + w[0xb658]);
        puff[0] = 1;
    }
    puffs_other_half(w);
}
static void puffs_clear(uint8_t *w, unsigned count){ unsigned i; for(i = 0; i < count; i++) w[SMOKE + 8 * i] = 0; }
/* As duas poses de uma nave ao longe. */
static void far_ship(uint8_t *w){
    w[0xb602] = w[0xb651];
    w[0xb604] = w[0xb653];
    w[0xb600] = (uint8_t)(0x64 + w[0xb65a]);
}
static void far_ship_pose(uint8_t *w, unsigned slow, unsigned fast, int is_fast){
    if(--w[0xb65b]) return;
    w[0xb65a] = (w[0xb65a] + 2) & 2;
    w[0xb65b] = (uint8_t)(is_fast ? fast : slow);
}
/* 14, 15 e 20: uma nave desce ao longe soltando fumaca, para e vai embora. */
void mg_ee_task_smoking_start(uint8_t *w, const uint8_t *rom){
    hide_pointer(w);
    mg_ee_sizes_walking(w);
    wr16(w + 0xb650, 0x8000);
    wr16(w + 0xb652, 0xa700);
    wr16(w + 0xb65a, 0x100);
    wr16(w + 0xb65c, 0);
    puffs_clear(w, 16);
    w[TASKS] = 15;
    mg_ee_task_smoking(w, rom);
}
void mg_ee_task_smoking(uint8_t *w, const uint8_t *rom){
    unsigned y;
    far_ship_pose(w, 4, 4, 0);
    far_ship(w);
    y = (rd16(w + 0xb652) - 0x20) & 0xffff;
    if(rd16(w + 0xb652) < 0x20 || y < 0x7800) y = y < 0x7800 ? 0x7800 : y;
    wr16(w + 0xb652, y);
    w[0xb654] = (uint8_t)(w[0xb653] >= 0x90 ? ((w[0xb653] - 0x90) >> 3) + 0x67 : 0);
    w[0x58] = ((w[0xb653] - 0x78) & 0xf8) >> 1;
    w[0xb656] = (uint8_t)((w[0x58] >> 1) + w[0x58]);
    w[0xb658] = (uint8_t)(0xa7 - w[0xb653] - 0x14 - (w[0xb653] > 0xa7));
    w[0xb5fa] = w[0xb651];
    w[0xb5fc] = 0x90;
    w[0xb5f8] = w[0xb654];
    puffs_draw(w, rom, w[0xb656]);
    puff_new(w, rom);
    if(rd16(w + 0xb652) != 0x7800) return;
    wr16(w + 0xb65c, 0);
    wr16(w + 0xb654, 0);
    wr16(w + 0xb656, 0);
    wr16(w + 0xb658, 0);
    wr16(w + TASKS, 20);
}
void mg_ee_task_leaving(uint8_t *w, const uint8_t *rom){
    unsigned angle = rd16(w + 0xb65c);
    uint32_t x = rd16(w + 0xb650) | (uint32_t)rd16(w + 0xb658) << 16;
    if(angle < 0xb4){ angle += 2; wr16(w + 0xb65c, angle); }
    w[0x58] = (uint8_t)(rom[SINE + angle] * 0xc0 >> 8);
    w[0x59] = 0;
    x += w[0x58];
    if(angle == 0xb4){
        unsigned pull = rd16(w + 0xb654), drop = rd16(w + 0xb656), y = rd16(w + 0xb652);
        add16(w + 0xb654, x >= pull ? 0x11 : 0x10);                            /* o vai-um da subtracao entra na soma seguinte */
        x -= pull;
        wr16(w + 0xb652, y - drop);
        add16(w + 0xb656, y >= drop ? 5 : 4);
    }
    wr16(w + 0xb650, (unsigned)(x & 0xffff));
    wr16(w + 0xb658, (unsigned)(x >> 16));
    far_ship_pose(w, 6, 2, w[0xb65c] == 0xb4);
    far_ship(w);
    w[0xb603] = w[0xb658];
}
/* 16 e 17: a nave treme no meio da tempestade, com os destrocos em volta. */
void mg_ee_task_storm_start(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0xe140, w + 0xe1c0, 0x20);
    wr16(w + 0xb65c, 0);
    w[0xb652] = 10;
    w[0xb658] = w[0xb659] = w[0xb654] = 0;
    w[0xb656] = 2;
    w[0xb65b] = 0x59;
    puffs_clear(w, 6);
    w[TASKS] = 17;
    mg_ee_task_storm(w, rom);
}
void mg_ee_task_storm(uint8_t *w, const uint8_t *rom){
    unsigned x, y, at;
    if(!--w[0xb656]){
        add16(w + 0xb65a, 0x20);
        at = rd16(w + 0xb654);
        wr16(w + 0xb654, at + 2);
        w[0xb658] = (uint8_t)((rom[0x50000 + at] & 3) - 1);
        w[0xb659] = (uint8_t)((rom[0x50001 + at] & 3) - 1);
        w[0xb656] = 3;
    }
    if(!--w[0xb652]){ w[0xb650]--; w[0xb652] = 8; }
    w[0xb600] = (w[0xb650] & 1) + 1;
    w[0xb602] = (uint8_t)(w[0xb658] + 0x80);
    w[0xb604] = (uint8_t)(w[0xb659] + w[0xb65b]);
    x = w[0xb65c];
    for(y = 0; y != 0x28; y += 8){
        uint8_t *piece = w + SMOKE + x;
        w[THINGS + y] = (uint8_t)puff_pose(w, x, 0x5f);
        piece[7] = (uint8_t)(piece[7] + 3);
        w[THINGS + 4 + y] = piece[7];
        add16(piece + 5, rd16(piece + 3));
        w[THINGS + 2 + y] = piece[6];
        x += 8;
        if(x >= 0x28) x = 0;
    }
    x = rd16(w + 0xb65c) + 8;
    if(x >= 0x28) x = 0;
    wr16(w + 0xb65c, x);
    at = rd16(w + 0xb654);
    {
        uint8_t *piece = w + SMOKE + (x < 0x10 ? 0x20 : x - 0x10);
        if(piece[0] || rom[0x20000 + at] < 0x20) return;
        piece[0] = 0x5b;
        piece[1] = piece[2] = (rom[EE(at)] & 3) + 1;
        wr16(w + 0x58, rd16(rom + 0x10000 + at) & 0x1ff);
        wr16(piece + 3, 0x100 - rd16(w + 0x58));
        wr16(piece + 5, 0x8400);
        piece[7] = w[0xb604];
    }
}
/* 18 e 19: o esper que voa. */
void mg_ee_task_esper(uint8_t *w, const uint8_t *rom){
    if(!--w[WORK + 2]){ w[WORK] = (w[WORK] + 1) & 3; w[WORK + 2] = 3; }
    thing(w, 0, rom[EE(0x5350) + w[WORK]], 0x80, 0x80 - scaled(w, 0x51));
}
void mg_ee_task_esper_start(uint8_t *w, const uint8_t *rom){
    w[TASKS] = 0x13;
    hide_pointer(w);
    colors(w, rom, 0x80, 0xe140);
    wr16(w + WORK, 0);
    wr16(w + WORK + 2, 1);
    mg_ee_task_esper(w, rom);
}
/* 21 e 22: a fumaca que sobe do meio da tela e vai para um dos lados. */
void mg_ee_task_fumes_start(uint8_t *w, const uint8_t *rom){
    unsigned i;
    hide_pointer(w);
    mg_ee_sizes_walking(w);
    wr16(w + 0xb65c, 0);
    for(i = 0; i < 16; i++) w[SMOKE + 8 * i] = w[SMOKE + 5 + 8 * i] = 0;
    w[TASKS] = 0x16;
    mg_ee_task_fumes(w, rom);
}
void mg_ee_task_fumes(uint8_t *w, const uint8_t *rom){
    unsigned x = rd16(w + 0xb65c), y;
    int right = w[FLAGS] & 8;
    for(y = 0; y != 0x28; y += 8, x += 8){
        w[THINGS + y] = rom[EE(0x51a8) + puff_pose(w, x, 7)];
        w[SMOKE + 3 + x] = (uint8_t)(w[SMOKE + 3 + x] + (right ? 4 : 6));
        w[THINGS + 4 + y] = w[SMOKE + 3 + x];
        add16(w + SMOKE + 4 + x, right ? rd16(w + 0xb666) : 0u - rd16(w + 0xb666));
        memcpy(w + THINGS + 2 + y, w + SMOKE + 4 + x, 2);
    }
    wr16(w + 0x5a, --w[0x1f6d]);
    if(puff_free(w, &y)){
        uint8_t *puff = w + SMOKE + y;
        w[0xb666] = (chance(w, rom, -1) & 3) + 5;
        puff[1] = puff[2] = (chance(w, rom, -1) & 1) + 1;
        w[0x5c] = (chance(w, rom, -1) & 7) + 7;
        puff[3] = (uint8_t)(w[0xb653] - w[0x5c] - 1);
        wr16(puff + 4, w[0xb651] + (right ? 0u - 8 : 8));
        puff[0] = 1;
    }
    puffs_other_half(w);
}
/* 23 e 24: a nave ao longe da uma volta e cai. */
void mg_ee_task_falling_start(uint8_t *w, const uint8_t *rom){
    hide_pointer(w);
    mg_ee_sizes_walking(w);
    wr16(w + 0xb650, 0xc000);
    wr16(w + 0xb652, 0x8000);
    wr16(w + 0xb654, 0x60);
    wr16(w + 0xb656, 0xff00);
    wr16(w + 0xb65a, 0x100);
    wr16(w + 0xb65c, 0);
    wr16(w + 0xb65e, 0);
    puffs_clear(w, 16);
    w[TASKS] = 0x18;
    mg_ee_task_falling(w, rom);
}
void mg_ee_task_falling(uint8_t *w, const uint8_t *rom){
    unsigned clock;
    add16(w + 0xb65e, 1);
    clock = rd16(w + 0xb65e);
    if(clock >= 0x98 && clock < 0xb8) wr16(w + SPEED, ((clock - 0x98) << 5) + 0x400);
    far_ship_pose(w, 4, 2, clock >= 0x98);
    far_ship(w);
    add16(w + 0xb650, rd16(w + 0xb654));
    add16(w + 0xb652, rd16(w + 0xb656));
    add16(w + 0xb654, 0xffff);
    if(clock >= 0x78){ add16(w + 0xb654, 0u - 3); add16(w + 0xb656, 0u - 6); }
    else add16(w + 0xb656, rd16(w + 0xb652) >= 0x8000 ? 0u - 2 : 5);
    puffs_draw(w, rom, 0);
    puff_new(w, rom);
}

/* ---- a vez de cada tarefa ---- */
void mg_ee_tasks(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 8; i += 2) switch(rd16(w + TASKS + i)){
    case 0: break;
    case 1: mg_ee_task_airship(w, rom); break;
    case 2: mg_ee_task_chocobo(w); break;
    case 3: mg_ee_task_walker(w, rom); break;
    case 4: mg_ee_task_arrow(w); break;
    case 5: mg_ee_task_swimmer(w, rom); break;
    case 6: mg_ee_task_landing(w); break;
    case 7: mg_ee_task_descend(w); break;
    case 8: mg_ee_task_ascend(w); break;
    case 9: mg_ee_task_takeoff(w); break;
    case 10: mg_ee_task_jump(w, rom); break;
    case 11: mg_ee_task_nobody(w); break;
    case 12: mg_ee_task_falcon_start(w, rom); break;
    case 13: mg_ee_task_falcon(w); break;
    case 14: mg_ee_task_smoking_start(w, rom); break;
    case 15: mg_ee_task_smoking(w, rom); break;
    case 16: mg_ee_task_storm_start(w, rom); break;
    case 17: mg_ee_task_storm(w, rom); break;
    case 18: mg_ee_task_esper_start(w, rom); break;
    case 19: mg_ee_task_esper(w, rom); break;
    case 20: mg_ee_task_leaving(w, rom); break;
    case 21: mg_ee_task_fumes_start(w, rom); break;
    case 22: mg_ee_task_fumes(w, rom); break;
    case 23: mg_ee_task_falling_start(w, rom); break;
    case 24: mg_ee_task_falling(w, rom); break;
    }
}

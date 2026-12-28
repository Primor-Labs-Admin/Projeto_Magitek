/* Movimento no campo (banco C0): o passo do jogador, os roteiros curtos dos
 * outros objetos, quem encosta em quem, conversar, bau e porta.
 *
 * Objeto `o` (41 bytes a partir de $0867+o): 0 aparece (80), existe (40),
 * grupo; 1 anda mexendo as pernas (01), prioridade (06), ritmo ou montaria
 * (60); 2-4 e 5-7 posicao com fracao; 8 altura do pulo; 0A e 0C velocidade;
 * 0E ritmo; 0F/10 pose na tela e pose pedida; 13/14 casa; 15/16 quem o move;
 * 17 direcao do passo; 18 para onde olha; 19/1A prioridade de cima e de baixo;
 * 1B espera; 1C roteiro; 1F passos que faltam; 20 pulo; 21 andar; 22 cena. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define OBJECT 41u
#define CAMERA 0x7b0u
#define NOBODY 0x7d9u
#define MAP 0x10000u                                                       /* blocos do primeiro plano */
#define WHO 0x2000u                                                        /* quem ocupa cada casa: numero vezes 2, FF ninguem */
#define KIND 0x7600u                                                       /* como se passa por cada bloco */
#define KIND2 0x7700u
static unsigned lead_of(const uint8_t *w){ return rd16(w + 0x803); }
static uint8_t who_code(unsigned o){ return (uint8_t)(o / OBJECT * 2); }
static void stop(uint8_t *w, unsigned o){ memset(w + 0x871 + o, 0, 4); }
static unsigned in_scene(const uint8_t *w){ return rd16(w + 0xe5) || w[0xe7] != 0xca; }
static unsigned on_bridge(const uint8_t *w){ return w[0xb8] & 4 && w[0xb2] == 2; }   /* passando por baixo da ponte */
static void upper(uint8_t *w, unsigned o, uint8_t v){ w[0x880 + o] = (uint8_t)((w[0x880 + o] & 0xcf) | v); }
static void lower(uint8_t *w, unsigned o, uint8_t v){ w[0x881 + o] = (uint8_t)((w[0x881 + o] & 0xcf) | v); }

/* ---- casas ---- */
void mg_c0_object_place(uint8_t *w, uint16_t object){
    w[0x87a + object] = (uint8_t)(rd16(w + 0x86a + object) >> 4) & w[0x86];
    w[0x87b + object] = (uint8_t)(rd16(w + 0x86d + object) >> 4) & w[0x87];
}
/* Casa vizinha em $1E: direcao 1 cima, 2 direita, 3 baixo, 4 esquerda. */
void mg_c0_object_next(uint8_t *w, const uint8_t *rom, uint16_t object, uint8_t side){
    mg_c0_object_place(w, object);
    w[0x1e] = (uint8_t)(w[0x87a + object] + rom[0x7d20 + side]) & w[0x86];
    w[0x1f] = (uint8_t)(w[0x87b + object] + rom[0x7d25 + side]) & w[0x87];
}
/* Os 12 blocos em volta do grupo em $A3 (tres por linha) e o tipo do de cima e do de baixo. */
void mg_c0_around(uint8_t *w){
    unsigned lead = lead_of(w), x, y;
    w[0x23] = (uint8_t)(rd16(w + 0x86d + lead) >> 4);
    w[0x21] = (uint8_t)(w[0x23] - 1) & w[0x87];
    w[0x1f] = (uint8_t)(w[0x21] - 1) & w[0x87];
    w[0x25] = (uint8_t)(w[0x23] + 1) & w[0x87];
    w[0x1e] = w[0x20] = w[0x22] = w[0x24] = 0;
    w[0x1a] = (uint8_t)((rd16(w + 0x86a + lead) >> 4) - 1) & w[0x86];
    w[0x1b] = (uint8_t)(w[0x1a] + 1) & w[0x86];
    w[0x1c] = (uint8_t)(w[0x1b] + 1) & w[0x86];
    for(y = 0; y < 4; y++) for(x = 0; x < 3; x++) w[0xa3 + 3 * y + x] = w[MAP + ((unsigned)w[0x1f + 2 * y] << 8) + w[0x1a + x]];
    w[0xb6] = w[KIND + w[0xa7]];
    w[0xb7] = w[KIND2 + w[0xa7]];
    w[0xb8] = w[KIND + w[0xaa]];
    w[0xb9] = w[KIND2 + w[0xaa]];
}
/* Marca em $2000 a casa de cada um. */
void mg_c0_object_map(uint8_t *w){
    unsigned o, lead = lead_of(w);
    w[0x1b] = 0;
    for(o = 0; o < CAMERA; o += OBJECT, w[0x1b] += 2){
        if(o == lead || rd16(w + 0x88d + o) != rd16(w + 0x82) || !(w[0x867 + o] & 0x80) || w[0x87c + o] & 0x80
           || (w[0x868 + o] & 0xe0) == 0x80 || w[0x88c + o] & 0xc0) continue;
        mg_c0_object_place(w, (uint16_t)o);
        w[WHO + rd16(w + 0x87a + o)] = w[0x1b];
    }
    if(on_bridge(w)) return;
    mg_c0_object_place(w, (uint16_t)lead);
    w[WHO + rd16(w + 0x87a + lead)] = who_code(lead);
}

/* ---- na frente ou atras do cenario ---- */
static void priority_free(uint8_t *w, unsigned o){ upper(w, o, 0x20); lower(w, o, 0x20); }
static unsigned priority_fixed(uint8_t *w, unsigned o){                    /* pedida pela cena */
    unsigned how = (w[0x868 + o] & 6) >> 1;
    if(!how) return 0;
    upper(w, o, how == 3 ? 0x20 : 0x30);
    lower(w, o, how == 2 ? 0x30 : 0x20);
    return 1;
}
/* Onde o objeto esta: so poe na frente. */
void mg_c0_object_front(uint8_t *w, uint16_t object){
    uint8_t kind;
    if(priority_fixed(w, object)) return;
    kind = w[KIND + w[MAP + rd16(w + 0x87a + object)]];
    if(kind & 4){ priority_free(w, object); return; }
    if(kind & 8) upper(w, object, 0x30);
    if(kind & 0x10) lower(w, object, 0x30);
}
/* Para onde ele vai: so tira da frente. */
void mg_c0_object_back(uint8_t *w, uint16_t object, uint8_t tile){
    uint8_t kind = w[KIND + tile];
    if(priority_fixed(w, object)) return;
    if(kind & 4){ priority_free(w, object); return; }
    if(!(kind & 8)) upper(w, object, 0x20);
    if(!(kind & 0x10)) lower(w, object, 0x20);
}
void mg_c0_object_level(uint8_t *w, uint16_t object){
    uint8_t level = w[KIND + w[MAP + rd16(w + 0x87a + object)]] & 7;
    lower(w, object, 0x20);
    w[0x888 + object] = level;
    upper(w, object, level >= 1 && level <= 3 ? 0x20 : 0x30);
}

/* ---- velocidade e camera ---- */
void mg_c0_object_velocity(uint8_t *w, const uint8_t *rom, uint16_t object){
    unsigned side = (uint8_t)((w[0x87e + object] - 1) * 2), axis, v;
    w[0x1b] = rom[0x7eca + w[0x875 + object]];
    for(axis = 0; axis < 2; axis++){
        v = (unsigned)rom[0x7ed4 + 0x40 * axis + side] * w[0x1b] ^ rd16(rom + 0x7ef4 + 0x40 * axis + side);
        wr16(w + 0x871 + 2 * axis + object, v & 0x8000 ? v + 1 : v);
    }
}
/* Velocidade dos planos 2 e 3: a fracao da camera pedida pelo mapa ($0553). */
void mg_c0_camera_speed(uint8_t *w){
    unsigned axis, plane;
    for(axis = 0; axis < 2; axis++){
        unsigned v = rd16(w + 0x73 + 2 * axis), back = v & 0x8000;
        uint8_t much = (uint8_t)((back ? (0x10000 - v) & 0xffff : v) >> 4);
        for(plane = 0; plane < 2; plane++){
            unsigned part = (unsigned)much * w[0x553 + axis + 2 * plane];
            wr16(w + 0x77 + 2 * axis + 4 * plane, back ? 0u - part : part);
        }
    }
}
void mg_c0_camera_follow(uint8_t *w, uint16_t object){
    unsigned lead = lead_of(w), axis;
    if(w[0x559]){                                                          /* a cena soltou a camera */
        if(object != CAMERA) return;
        memmove(w + 0x73, w + 0x871 + CAMERA, 4);
        mg_c0_camera_speed(w);
        return;
    }
    for(axis = 0; axis < 2; axis++){
        const uint8_t *edge = w + 0x62c + 2 * axis, *v = w + 0x871 + 2 * axis + lead;
        uint8_t at = (uint8_t)(w[0xaf + axis] - (v[1] >> 7));
        if(edge[1] == 0xff || (at >= edge[0] && at < edge[1])) memmove(w + 0x73 + 2 * axis, v, 2);
        else{
            wr16(w + 0x73 + 2 * axis, 0);
            wr16(w + 0x77 + 2 * axis, 0);
            wr16(w + 0x7b + 2 * axis, 0);
        }
    }
    mg_c0_camera_speed(w);
}
/* Devolve o objeto em que o original continua: com a camera presa ao grupo, o
 * que vinha sendo feito com o objeto camera segue com o personagem da frente. */
static unsigned follow_if_seen(uint8_t *w, unsigned o){
    if(o != CAMERA && o != lead_of(w)) return o;
    mg_c0_camera_follow(w, (uint16_t)o);
    return w[0x559] ? o : lead_of(w);
}

/* ---- a cada quadro: anda e escolhe a pose ---- */
static void slide(uint8_t *w, uint8_t *at, unsigned v){
    uint32_t place = (at[0] | (uint32_t)rd16(at + 1) << 8) + v;
    if(v & 0x8000){
        wr16(w + 0x1a, ~v);
        place -= 0x10000;
    }
    at[0] = (uint8_t)place;
    wr16(at + 1, place >> 8);
}
static unsigned aligned(const uint8_t *w, unsigned o){                     /* bem no meio de uma casa */
    return !w[0x869 + o] && !(w[0x86a + o] & 15) && !w[0x86c + o] && !(w[0x86d + o] & 15);
}
void mg_c0_object_pose(uint8_t *w, const uint8_t *rom, uint16_t object){
    const uint8_t *o = w + object;
    unsigned mode = o[0x868] & 0x60, vx = rd16(o + 0x871), vy = rd16(o + 0x873), step;
    if(o[0x88c] & 0x20){                                                   /* bichos e coisas que se mexem sozinhos */
        step = (unsigned)w[0x45] >> 2 >> (mode >> 5);
        switch(o[0x88c] & 0x18){
        case 0: w[0x1b] = 0; break;
        case 8: w[0x1b] = step & 1 ? 0x40 : 0; break;
        case 0x10: w[0x1b] = step & 1; break;
        default: w[0x1b] = step & 3;
        }
        w[0x877 + object] = (uint8_t)(rom[0x5831 + (o[0x88c] & 7)] + w[0x1b]);
        return;
    }
    w[0x1a] = object == lead_of(w) && w[0xb9] != 0xff && w[0xb9] & 0x40 ? 0 : (uint8_t)(o[0x87f] << 2);   /* escada: de costas */
    if(mode == 0x60){ w[0x877 + object] = rom[0x581d + w[0x1a]]; return; }
    step = vx ? o[0x86a] >> 3 : vy ? o[0x86d] >> 3 : 0;
    if(mode){ w[0x877 + object] = rom[0x580d + (step & 3) + w[0x1a]]; return; }
    if(!(o[0x868] & 1) || (!vx && !vy)) return;
    if(w[0xb8] & 0xc0 && vx && vy) step = w[0x46] >> 2;                    /* escadaria, na diagonal */
    w[0x877 + object] = rom[0x581d + (step & 3) + w[0x1a]];
}
void mg_c0_objects_move(uint8_t *w, const uint8_t *rom){
    w[0xdc] = 0;
    for(w[0xde] = 24; w[0xde]; w[0xde]--, w[0xdc] += 2){
        unsigned o;
        if(w[0xdc] >= w[0xdd]) continue;
        o = rd16(w + 0x803 + w[0xdc]);
        wr16(w + 0xda, o);
        slide(w, w + 0x869 + o, rd16(w + 0x871 + o));
        slide(w, w + 0x86c + o, rd16(w + 0x873 + o));
        if(w[0x887 + o] & 0x3f){
            uint8_t jump = w[0x887 + o]--;
            w[0x86f + o] = rom[0x59ad + jump];
        }else w[0x86f + o] = 0;
        mg_c0_object_pose(w, rom, (uint16_t)o);
        if(aligned(w, o)) stop(w, o);
    }
}

/* ---- comecar uma cena ---- */
static void scene_at(uint8_t *w, unsigned at, uint8_t bank){
    wr16(w + 0xe5, at);
    wr16(w + 0x5f4, at);
    w[0xe7] = w[0x5f6] = bank;
    wr16(w + 0x594, 0);
    w[0x596] = 0xca;
    w[0x5c7] = 1;
    wr16(w + 0xe8, 3);
}
static void scene_of(uint8_t *w, unsigned o){ scene_at(w, rd16(w + 0x889 + o), (uint8_t)(w[0x88b + o] + 0xca)); }
static void held(uint8_t *w, unsigned o){                                  /* fica parado enquanto a cena corre */
    w[0x87d + o] = w[0x87c + o];
    w[0x87c + o] = (w[0x87c + o] & 0xf0) | 4;
}
static void face(uint8_t *w, const uint8_t *rom, unsigned o, uint8_t side){
    w[0x87f + o] = side;
    w[0x877 + o] = rom[0x582d + side];
}
static void face_keep(uint8_t *w, unsigned o){ w[0x868 + o] = (uint8_t)((w[0x868 + o] & 0xe7) | w[0x87f + o] << 3); }

/* ---- alguem encosta no grupo ---- */
/* Devolve quem segue a vez: ao encostar, o original continua com o personagem tocado. */
unsigned mg_c0_object_touch(uint8_t *w, uint16_t object){
    unsigned i;
    if(w[0x59] || !(w[0x87c + object] & 0x40) || in_scene(w) || w[0x84] || w[0x55e] || object < 0x290) return object;
    w[0x1e] = w[0x22] = w[0x87a + object];
    w[0x20] = (uint8_t)(w[0x87a + object] + 1) & w[0x86];
    w[0x24] = (uint8_t)(w[0x87a + object] - 1) & w[0x86];
    w[0x21] = w[0x25] = (uint8_t)(w[0x87b + object] + 0x20);
    w[0x1f] = (uint8_t)(((w[0x87b + object] - 1) & w[0x87]) + 0x20);
    w[0x23] = (uint8_t)(((w[0x87b + object] + 1) & w[0x87]) + 0x20);
    for(i = 0; i < 4; i++){
        uint8_t who = w[rd16(w + 0x1e + 2 * i)];
        w[0x1b] = (uint8_t)i;
        if(who >= 0x20) continue;                                          /* so os 16 personagens */
        w[0x1a] = who;
        wr16(w + 0x562, object);
        memmove(w + 0x560, w + 0x799 + who, 2);
        w[0x55f] = (uint8_t)i;
        w[0x55e] = 1;
        return rd16(w + 0x560);
    }
    return object;
}
/* Depois do encontro: a camera desliza ate o personagem tocado e a cena comeca. */
void mg_c0_object_meet(uint8_t *w, const uint8_t *rom){
    unsigned o, axis, lead = lead_of(w);
    if(w[0x55e] != 1 || !aligned(w, lead)) return;
    w[0x55e] = 2;
    o = rd16(w + 0x560);
    for(axis = 0; axis < 2; axis++){                                       /* distancia em $26/$28, lado em $27/$29 */
        uint8_t at = (uint8_t)(rd16(w + 0x86a + 3 * axis + o) >> 4), far = (uint8_t)(at - w[0x541 + axis]);
        w[0x557 + axis] = at;
        w[0x27 + 2 * axis] = far >> 7;
        w[0x26 + 2 * axis] = far & 0x80 ? (uint8_t)-far : far;
    }
    if(w[0x28] >= 2 || w[0x26] >= 2){
        unsigned big = w[0x28] < w[0x26] ? 0 : 1;
        wr16(w + 0x547 + 2 * big, 0x200);
        wr16(w + 0x549 - 2 * big, w[0x28 - 2 * big] * 0x200u / w[0x26 + 2 * big]);
        for(axis = 0; axis < 2; axis++){
            uint8_t *v = w + 0x547 + 2 * axis;
            if(w[0x27 + 2 * axis]) wr16(v, 0u - rd16(v));
            memcpy(v + 4, v, 2);
            memcpy(v + 8, v, 2);
        }
        memset(w + 0x73, 0, 12);
    }
    w[0x1a] = (uint8_t)(w[0x87f + o] << 3);
    face_keep(w, o);
    face(w, rom, o, (w[0x55f] + 2) & 3);
    w[0x55d] = w[0x1a6d];
    w[0x1a6d] = w[0x867 + o] & 7;
    w[0x87c + o] = w[0x87d + o] = (w[0x87c + o] & 0xf0) | 4;
    wr16(w + 0x7fd, NOBODY);
    wr16(w + 0x7ff, NOBODY);
    wr16(w + 0x801, NOBODY);
    o = rd16(w + 0x562);
    w[0x882 + o] = 0;
    face(w, rom, o, w[0x55f]);
    held(w, o);
    scene_of(w, o);
    held(w, lead);
    w[0xe1] |= 0x20;
    w[0x798] = 1;
    mg_c0_title_close(w);
}

/* ---- roteiros dos objetos ---- */
static void script_move(uint8_t *w, unsigned o, uint32_t by){
    uint32_t at = (w[0x883 + o] | (uint32_t)rd16(w + 0x884 + o) << 8) + by;
    w[0x883 + o] = (uint8_t)at;
    wr16(w + 0x884 + o, at >> 8);
}
/* Anda sozinho, para um lado qualquer, se a casa estiver livre e for do mesmo andar. */
void mg_c0_object_wander(uint8_t *w, const uint8_t *rom, uint16_t object){
    uint8_t side = w[0xb3] = (uint8_t)((mg_c0_rand(w, rom) & 3) + 1), tile, kind;
    unsigned at;
    mg_c0_object_next(w, rom, object, side);
    at = rd16(w + 0x1e);
    tile = w[MAP + at];
    kind = w[KIND + tile] & 7;
    if(!(w[WHO + at] & 0x80) || !(w[KIND2 + tile] & 0x80) || !(w[0x888 + object] == 1 ? kind == 1 || kind == 4 : kind == 2)){ stop(w, object); return; }
    mg_c0_object_back(w, object, tile);
    w[WHO + at] = who_code(object);
    w[0x87e + object] = side;
    w[0x87f + object] = side - 1;
    mg_c0_object_velocity(w, rom, object);
}
static unsigned ghost(const uint8_t *w, unsigned o){                       /* atravessa tudo */
    return w[0x87c + o] & 0x80 || (w[0x868 + o] & 0xe0) == 0x80 || w[0x88c + o] & 0xc0;
}
static void placed(uint8_t *w, unsigned o){                                /* posto em outra casa por uma cena */
    w[0x86c + o] = w[0x869 + o] = 0;
    mg_c0_object_place(w, (uint16_t)o);
    mg_c0_object_level(w, (uint16_t)o);
}
static void walk(uint8_t *w, const uint8_t *rom, unsigned o){              /* mais uma casa do passo pedido */
    uint8_t side = w[0x87e + o];
    if(o != CAMERA){
        w[0xb3] = side;
        if(side < 5){
            unsigned at;
            mg_c0_object_next(w, rom, (uint16_t)o, side);
            at = rd16(w + 0x1e);
            if(!(w[0x87c + o] & 0x90) && !(w[WHO + at] & 0x80)){           /* ocupada: espera */
                stop(w, o);
                follow_if_seen(w, o);
                return;
            }
            if(!ghost(w, o)){
                w[WHO + at] = who_code(o);
                mg_c0_object_back(w, (uint16_t)o, w[MAP + at]);
            }
        }
    }
    mg_c0_object_velocity(w, rom, (uint16_t)o);
    w[0x886 + follow_if_seen(w, o)]--;
}
/* Um comando do roteiro; devolve 1 se o seguinte e lido no mesmo quadro. Alguns
 * comandos voltam ao dono da vez ($DA), mesmo que o roteiro seja de quem foi tocado. */
static unsigned script_command(uint8_t *w, const uint8_t *rom, unsigned *now, uint32_t at, uint8_t c){
    static const uint16_t flags[3] = {0x1e80, 0x1ea0, 0x1ec0};
    uint8_t arg = mg_c0_peek(w, rom, at + 1);
    unsigned o = *now, who = o / OBJECT, lead = lead_of(w), turn = rd16(w + 0xda);
    wr16(w + 0x2d, rd16(rom + 0x7807 + 2 * (c - 0xc6)));
    switch(c){
    case 0xc6: w[0x868 + o] |= 1; break;
    case 0xc7: w[0x868 + o] &= 0xfe; break;
    case 0xc8: *now = o = turn; w[0x1a] = (uint8_t)(arg * 2); w[0x868 + o] = (w[0x868 + o] & 0xf9) | w[0x1a]; script_move(w, o, 1); break;
    case 0xc9: *now = o = turn; w[0x1a] = arg & 0xe0; w[0x868 + o] |= w[0x1a]; script_move(w, o, 1); break;
    case 0xcc: case 0xcd: case 0xce: case 0xcf: face(w, rom, o, c & 3); break;
    case 0xd0:                                                             /* aparece */
        if(w[0x867 + o] & 0x80) break;                                     /* o original se perde aqui; nenhuma cena faz isso */
        w[0x867 + o] |= 0x80;
        w[0x868 + o] &= 0xf9;
        priority_free(w, o);
        if(who < 16) w[0x1850 + who] |= 0x80;
        break;
    case 0xd1:                                                             /* some */
        w[0x867 + o] &= 0x7f;
        w[0x87d + o] = 0;
        w[0x87c + o] &= 0xf0;
        w[WHO + rd16(w + 0x87a + o)] = 0xff;
        if(who < 16) w[0x1850 + who] &= 0x7f;
        break;
    case 0xd5:                                                             /* vai para outra casa */
        w[WHO + rd16(w + 0x87a + o)] = 0xff;
        wr16(w + 0x1e, arg * 16u);
        o = turn;
        wr16(w + 0x86d + o, mg_c0_peek(w, rom, at + 2) * 16u);
        wr16(w + 0x86a + o, arg * 16u);
        placed(w, o);
        script_move(w, o, 3);
        return 0;
    case 0xd7:                                                             /* vai para onde o grupo esta */
        w[WHO + rd16(w + 0x87a + o)] = 0xff;
        memmove(w + 0x86a + o, w + 0x86a + lead, 2);
        memmove(w + 0x86d + o, w + 0x86d + lead, 2);
        placed(w, o);
        script_move(w, o, 1);
        return 0;
    case 0xdc: w[0x887 + o] = 0x0f; break;                                 /* pulinho e pulo */
    case 0xdd: w[0x887 + o] = 0x5f; break;
    case 0xe0:
        stop(w, o);
        o = follow_if_seen(w, o);
        w[0x882 + o] = arg;
        script_move(w, o, 2);
        return 0;
    case 0xe1: case 0xe2: case 0xe3: w[flags[c - 0xe1] + (arg >> 3)] |= (uint8_t)(1u << (arg & 7)); script_move(w, o, 1); break;
    case 0xe4: case 0xe5: case 0xe6: w[flags[c - 0xe4] + (arg >> 3)] &= (uint8_t)~(1u << (arg & 7)); script_move(w, o, 1); break;
    case 0xf9:                                                             /* chama uma cena, se nenhuma corre */
        if(w[0x55e] || in_scene(w)) return 0;
        w[0xe5] = arg;
        w[0xe6] = mg_c0_peek(w, rom, at + 2);
        w[0xe7] = (uint8_t)(mg_c0_peek(w, rom, at + 3) + 0xca);
        wr16(w + 0xe8, 3);
        script_move(w, o, 4);
        return 0;
    case 0xfa: case 0xfb:                                                  /* desvio na sorte */
        if(mg_c0_rand(w, rom) < 0x80){ script_move(w, o, 1); break; }
        /* fall through */
    case 0xfc: case 0xfd:
        w[0x1a] = arg;
        *now = o = turn;
        script_move(w, o, c & 1 ? arg : 0u - arg);
        return 1;
    case 0xff:
        w[0x87c + o] &= 0xf0;
        stop(w, o);
        memset(w + 0x883 + o, 0, 3);
        follow_if_seen(w, o);
        return 0;
    }
    script_move(w, o, 1);
    return 1;
}
static void script_run(uint8_t *w, const uint8_t *rom, unsigned o){
    for(;;){
        uint32_t at;
        uint8_t c;
        if(w[0x882 + o]){ w[0x882 + o]--; return; }
        if(w[0x886 + o] && w[0x87e + o]){ walk(w, rom, o); return; }
        memmove(w + 0x2a, w + 0x883 + o, 3);
        at = w[0x2a] | (uint32_t)rd16(w + 0x2b) << 8;
        c = mg_c0_peek(w, rom, at);
        if(c >= 0xc6){ if(!script_command(w, rom, &o, at, c)) return; continue; }
        if(c < 0x80) w[0x877 + o] = c;
        else if(c < 0xa0){                                                 /* um a oito passos */
            w[0x1a] = c - 0x80;
            w[0x87f + o] = c & 3;
            w[0x87e + o] = (c & 3) + 1;
            w[0x886 + o] = (uint8_t)((w[0x1a] >> 2) + 1);
        }else if(c < 0xb0){                                                /* um passo na diagonal */
            w[0x1a] = (uint8_t)(c - 0x9c);
            w[0x87e + o] = w[0x1a] + 1;
            w[0x87f + o] = rom[0x7f54 + w[0x1a]];
            w[0x886 + o] = 1;
        }else w[0x875 + o] = (uint8_t)(c - 0xc0);
        script_move(w, o, 1);
    }
}
/* Vez do proximo objeto da volta. */
static void turn_over(uint8_t *w){ w[0xdc] += 2; w[0xde]--; }
void mg_c0_object_script(uint8_t *w, const uint8_t *rom, uint16_t object){
    script_run(w, rom, object);
    turn_over(w);
}
static void scene_over(uint8_t *w, const uint8_t *rom, unsigned o){        /* parado pela cena: volta ao que fazia */
    uint8_t before = w[0x87d + o];
    stop(w, o);
    if(in_scene(w)) return;
    if(o == lead_of(w) && (w[0x867 + o] & 7) == w[0x1a6d]){
        w[0x1a] = 2;
        w[0x87c + o] = (w[0x87c + o] & 0xf0) | 2;
        return;
    }
    if((before & 15) == 2){
        w[0x1a] = 0;
        w[0x87c + o] &= 0xf0;
        return;
    }
    w[0x1a] = before & 15;
    w[0x87c + o] = (w[0x87c + o] & 0xf0) | w[0x1a];
    if(!(w[0x87c + o] & 0x20)) face(w, rom, o, w[0x868 + o] >> 3 & 3);
}
/* Seis dos 24 objetos por quadro; so decide quem esta bem no meio de uma casa. */
void mg_c0_objects_step(uint8_t *w, const uint8_t *rom){
    w[0xdc] = rom[0x730a + (w[0x47] & 3)];
    for(w[0xde] = 6; w[0xde]; turn_over(w)){
        unsigned o = rd16(w + 0x803 + w[0xdc]), at, look = 1;
        wr16(w + 0xda, o);
        if(w[0xdc] >= w[0xdd] || !aligned(w, o)) continue;
        if(!ghost(w, o)){
            if(o == CAMERA) look = 0;
            else{
                at = rd16(w + 0x87a + o);
                if(w[WHO + at] == who_code(o)) w[WHO + at] = 0xff;
                if(!(w[0x867 + o] & 0x80)) look = 0;
                else{
                    mg_c0_object_place(w, (uint16_t)o);
                    at = rd16(w + 0x87a + o);
                    w[0x888 + o] = w[KIND + w[MAP + at]] & 3;
                    if(!w[0xdc] && (w[0x87c + o] & 15) == 2) look = 0;     /* o jogador cuida do resto */
                    if(look || !on_bridge(w)) w[WHO + at] = who_code(o);
                }
            }
        }
        if(look){
            mg_c0_object_front(w, (uint16_t)o);
            o = mg_c0_object_touch(w, (uint16_t)o);
        }
        switch(w[0x87c + o] & 15){
        case 1: script_run(w, rom, o); break;
        case 2: if(!(w[0x1eb9] & 0x80)) mg_c0_player(w, rom); break;
        case 3: mg_c0_object_wander(w, rom, (uint16_t)o); break;
        case 4: scene_over(w, rom, o); break;
        default: if(o == lead_of(w)) scene_over(w, rom, o);
        }
    }
}

/* ---- o passo do jogador ---- */
void mg_c0_steps_add(uint8_t *w){
    uint32_t steps = w[0x1866] | (uint32_t)rd16(w + 0x1867) << 8;
    if(steps == 9999999) return;
    w[0x1866] = (uint8_t)++steps;
    wr16(w + 0x1867, steps >> 8);
}
/* A cada passo: a reliquia E5 cura e o veneno fere (nunca mata). */
void mg_c0_step_health(uint8_t *w){
    uint8_t keep[8];
    unsigned i;
    memcpy(keep, w + 0x1e, 8);
    for(i = 0; i < 16; i++){
        uint8_t *s = w + 0x1600 + 37 * i;
        unsigned hp;
        if(!(w[0x1850 + i] & 0x40) || (w[0x1850 + i] & 7) != w[0x1a6d]) continue;
        if(!(s[0x14] & 0xc2) && (s[0x23] == 0xe5 || s[0x24] == 0xe5)){
            unsigned most;
            mg_c0_hp_max(w, (uint16_t)(37 * i));
            most = rd16(w + 0x1e);
            hp = (rd16(s + 9) + (s[0x1c] >> 2)) & 0xffff;
            wr16(s + 9, hp < most ? hp : most);
        }
        if(s[0x14] & 4){
            unsigned hurt;
            w[0x11f0] = 15;                                                /* a tela pisca */
            wr16(w + 0x796, 0xf00);
            mg_c0_hp_max(w, (uint16_t)(37 * i));
            hurt = rd16(w + 0x1e) >> 5;
            hp = rd16(s + 9);
            wr16(s + 9, hp > hurt ? hp - hurt : 1);
        }
    }
    memcpy(w + 0x1e, keep, 8);
}
void mg_c0_step_flags(uint8_t *w){
    if(w[0x1a6d] == 1) w[0x1ed8] &= 0x0f;
    if(w[0x1a6d] == 2) w[0x1ed9] &= 0xf0;
    if(w[0x1a6d] == 3) w[0x1ed9] &= 0x0f;
}
/* $B4: por onde desenhar o grupo, por cima (F8) ou por baixo (1B8) da ponte. */
static void bridge_leave(uint8_t *w){ if(rd16(w + 0xb4) != 0xf8 && !(w[0xb8] & 4) && !(w[0xb6] & 4)) wr16(w + 0xb4, 0xf8); }
static uint8_t ahead(const uint8_t *w, const uint8_t *rom, unsigned table){ return w[KIND + w[0xa3 + rom[table + w[0xb3]]]]; }
void mg_c0_bridge_enter(uint8_t *w, const uint8_t *rom){
    uint8_t kind;
    if(rd16(w + 0xb4) == 0x1b8) return;
    kind = w[0x1a] = ahead(w, rom, 0x4f8d);
    if(kind & 4){ if(w[0xb2] == 2) wr16(w + 0xb4, 0x1b8); return; }
    kind = ahead(w, rom, 0x4f7b);
    if(kind != 0xf7 && kind & 4 && (w[0xb6] & 7) == 2) wr16(w + 0xb4, 0x1b8);
}
void mg_c0_lead_front(uint8_t *w){
    unsigned o = lead_of(w);
    if(priority_fixed(w, o)) return;
    if(w[0xb8] & 4){
        if(w[0xb2] != 1) return;
        upper(w, o, 0x30);
    }else if(!(w[0x880 + o] & 0x10) && w[0xb8] & 8) upper(w, o, 0x30);
    if(w[0xb8] & 0x10) lower(w, o, 0x30);
}
void mg_c0_lead_back(uint8_t *w, const uint8_t *rom){
    unsigned o = lead_of(w);
    uint8_t kind = ahead(w, rom, 0x4f8d);
    if(priority_fixed(w, o)) return;
    if(kind & 4){ if(w[0xb2] == 2) upper(w, o, 0x20); }
    else if(w[0x880 + o] & 0x10 && !(kind & 8)) upper(w, o, 0x20);
    if(!(kind & 0x10)) lower(w, o, 0x20);
}
/* Da para andar para esse lado? Se der, ocupa a casa e comeca o passo. */
unsigned mg_c0_step_try(uint8_t *w, const uint8_t *rom, uint8_t side){
    unsigned o = rd16(w + 0xda);
    uint8_t kind, level = w[0xb8] & 3;
    w[0xb3] = side;
    kind = ahead(w, rom, 0x4f8d);
    w[0x875 + o] = !(w[0x1eb8] & 2) && (w[0x11df] & 0x20 || mg_mod_run_always(rom)) ? 3 : 2;           /* sapatos de corrida */
    w[0x1a] = rom[0x4f0f + side];
    if(!(w[0xb9] & 15 & w[0x1a]) || (kind & 7) == 7) return 0;
    if(w[0xb8] & 4){ if(kind & (w[0xb2] & 1 ? 2 : 1)) return 0; }
    else if((kind & 3) != 3 && (level == 3 ? kind & 4 : (level ^ 3) & kind)) return 0;
    mg_c0_object_next(w, rom, (uint16_t)o, side);
    if(!(w[WHO + rd16(w + 0x1e)] & 0x80)){                                 /* ocupada: so passa por cima ou por baixo */
        if(!(kind & 4) || (w[0xb8] & 7) == 1 || ((w[0xb8] & 7) != 2 && w[0xb2] != 2)) return 0;
    }
    if(!(kind & 4 && w[0xb2] == 2)) w[WHO + rd16(w + 0x1e)] = who_code(lead_of(w));
    if((w[0xb8] & 7) < 3) w[0xb2] = w[0xb8] & 3;
    mg_c0_bridge_enter(w, rom);
    mg_c0_lead_back(w, rom);
    w[0x87e + o] = side;
    return 1;
}
static void door_patch(uint8_t *w, const uint8_t *rom, unsigned from){
    wr16(w + 0x8c, from);
    w[0x8e] = 0xc0;
    wr16(w + 0x2a, 0);
    mg_c0_map_patch(w, rom);
}
/* Porta fechada adiante: abre e lembra dela em $1129. */
unsigned mg_c0_door_open(uint8_t *w, const uint8_t *rom, uint16_t object){
    uint8_t side = w[0x87f + object], tile;
    unsigned count = rd16(w + 0x1127), from;
    if(on_bridge(w) || side & 1) return 0;
    w[0x90] = side ? w[0xb0] : (uint8_t)(w[0xb0] - 2);
    tile = side ? w[0xad] : w[0xa7];
    if(tile != 0x15 && tile != 0x17 && tile != 0x1c) return 0;
    if(w[KIND + tile] == 0xf7 || !(w[KIND + tile] & 0x20)) return 0;
    w[0x8f] = (uint8_t)(w[0xaf] - (tile == 0x1c));
    from = tile == 0x15 ? 0x4e06 : tile == 0x17 ? 0x4e0a : 0x4e0e;
    wr16(w + 0x8c, from);
    if(w[WHO + ((unsigned)(uint8_t)(w[0x90] + 1) << 8) + w[0xaf]] != 0xff) return 0;
    memcpy(w + 0x1129 + count, w + 0x8f, 2);
    if(count + 2 < 0x30) wr16(w + 0x1127, count + 2);
    w[0x55a] = 4;
    door_patch(w, rom, from);
    mg_c0_sound_effect(w, 0x2c);
    return 1;
}
/* As portas ja abertas, ao redesenhar o mapa. */
void mg_c0_doors_redraw(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i != rd16(w + 0x1127); i += 2){
        uint8_t tile;
        memcpy(w + 0x8f, w + 0x1129 + i, 2);
        tile = w[MAP + rd16(w + 0x8f)];
        door_patch(w, rom, tile == 5 ? 0x4e06 : tile == 7 ? 0x4e0a : 0x4e0e);
    }
}
/* Numero de $22 em oito algarismos, em $0754. */
void mg_c0_digits(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x25] = 0;
    for(i = 0; i < 8; i++){
        uint32_t unit = rd16(rom + 0x32e + 2 * i) | (uint32_t)rd16(rom + 0x33e + 2 * i) << 16, left = rd16(w + 0x22) | (uint32_t)rd16(w + 0x24) << 16;
        w[0x754 + i] = (uint8_t)(left / unit);
        left %= unit;
        wr16(w + 0x22, left);
        wr16(w + 0x24, left >> 16);
    }
}
/* A diante de um bau (ou de um lugar com algo escondido). */
void mg_c0_chest_open(uint8_t *w, const uint8_t *rom){
    unsigned lead = lead_of(w), map, x, end, bit, message;
    const uint8_t *chest;
    if(w[0xba] || w[0x59] || w[0x84] || in_scene(w) || on_bridge(w) || !(w[6] & 0x80)) return;
    w[0x2a] = (uint8_t)(w[0x87a + lead] + rom[0x4d0f + w[0x87f + lead]]) & w[0x86];
    w[0x2b] = (uint8_t)(w[0x87b + lead] + rom[0x4d13 + w[0x87f + lead]]) & w[0x87];
    if(!(w[WHO + rd16(w + 0x2a)] & 0x80)) return;
    map = (rd16(w + 0x82) * 2) & 0xffff;
    end = rd16(rom + 0x2d82f6 + map);
    wr16(w + 0x1e, end);
    for(x = rd16(rom + 0x2d82f4 + map);; x += 5){
        if(x == end) return;
        chest = rom + 0x2d8634 + x;
        if(chest[0] == w[0x2a] && chest[1] == w[0x2b]) break;
    }
    memcpy(w + 0x1a, chest + 4, 2);
    memcpy(w + 0x1e, chest + 2, 2);
    bit = rd16(chest + 2) & 0x1ff;
    if(mg_c0_bit(w, 0x1e40, (uint16_t)bit)) return;
    w[0x1e40 + (bit >> 3)] |= (uint8_t)(1u << (bit & 7));
    if(chest[3] & 0x80){                                                   /* dinheiro, em centenas */
        uint32_t gold = chest[4] * 100u;
        wr16(w + 0x22, gold);
        w[0x24] = 0;
        gold += w[0x1860] | (uint32_t)rd16(w + 0x1861) << 8;
        if((gold >> 16 & 0xff) >= 0x98 && (gold & 0xffff) >= 0x967f) gold = 9999999;
        w[0x1860] = (uint8_t)gold;
        wr16(w + 0x1861, gold >> 8);
        mg_c0_digits(w, rom);
        message = 0x10;
    }else if(chest[3] & 0x40){
        w[0x583] = chest[4];
        mg_c0_item_add(w);
        message = 8;
    }else if(chest[3] & 0x20){                                             /* monstro */
        w[0x789] = chest[4];
        message = 0x40;
    }else message = 0x14;                                                  /* vazio */
    scene_at(w, message, 0xca);
    w[0x87d + lead] = w[0x87c + lead];
    w[0x87c + lead] = 4;
    mg_c0_title_close(w);
    if(w[MAP + rd16(w + 0x2a)] != 0x13){ mg_c0_sound_effect(w, 0x1b); return; }
    memmove(w + 0x8f, w + 0x2a, 2);
    door_patch(w, rom, 0x4d0c);                                            /* a tampa aberta */
    w[0x55a] = 4;
    mg_c0_sound_effect(w, 0xa6);
}
static unsigned within_reach(const uint8_t *w, unsigned o){                /* no mesmo andar que o grupo */
    uint8_t level = w[0x888 + o];
    switch(w[0xb8] & 7){
    case 1: return (level & 7) != 2;
    case 2: return level & 2;
    case 3: return !(level & 4);
    default: return w[0xb2] == level || (w[0xb2] == 1 && level & 4);
    }
}
/* A diante de alguem: conversa (tambem por cima de um balcao). */
void mg_c0_talk(uint8_t *w, const uint8_t *rom){
    unsigned lead = lead_of(w), o = lead, found = 0;
    uint8_t who;
    if(w[0x4c] != 0xf0 || w[0x59] || w[0x84] || in_scene(w) || (w[0x87c + lead] & 15) != 2 || w[0xba] || !(w[6] & 0x80)) return;
    mg_c0_object_next(w, rom, (uint16_t)lead, w[0x87f + lead] + 1);
    who = w[WHO + rd16(w + 0x1e)];
    if(!(who & 0x80) && who >> 1 != (uint8_t)(lead / OBJECT)){
        o = rd16(w + 0x799 + (who & 0xfe));
        if(w[0x87c + o] & 0x40) return;
        found = within_reach(w, o);
    }
    if(!found){
        uint8_t kind = w[KIND + w[MAP + rd16(w + 0x1e)]], side = w[0x87f + o];
        if(kind == 0xf7 || (kind & 7) != 7) return;
        w[0x1e] = (uint8_t)(w[0x1e] + rom[0x4857 + side]) & w[0x86];
        w[0x1f] = (uint8_t)(w[0x1f] + rom[0x485b + side]) & w[0x87];
        who = w[WHO + rd16(w + 0x1e)];
        if(who & 0x80) return;
        o = rd16(w + 0x799 + who);
    }
    if((w[0x87c + o] & 15) == 4) return;
    w[0x87d + o] = w[0x87c + o] & 15;
    lead = rd16(w + 0xda);
    w[0x1a] = (w[0x87f + lead] + 2) & 3;
    w[0x1b] = (uint8_t)(w[0x87f + o] << 3);
    face_keep(w, o);
    if(!(w[0x87c + o] & 0x20)) face(w, rom, o, w[0x1a]);
    w[0x87c + o] = (w[0x87c + o] & 0xf0) | 4;
    scene_of(w, o);
    w[0x87d + lead] = w[0x87c + lead];
    w[0x87c + lead] = 4;
    mg_c0_title_close(w);
}
/* Escadaria: o passo sai na diagonal. */
static unsigned stairs(uint8_t *w, const uint8_t *rom, unsigned o){
    static const uint8_t tile[2][2] = {{0xa8, 0xae}, {0xac, 0xa6}};
    unsigned left, down;
    uint8_t kind;
    if(on_bridge(w) || !(w[0xb8] & 0xc0) || !(w[7] & 3)) return 0;
    left = !(w[7] & 1);
    down = w[0xb8] >> 7;
    w[0x87f + o] = left ? 3 : 1;
    kind = w[KIND + w[tile[left][down]]];
    if(kind == 0xf7 || !(kind & (down ? 0x80 : 0x40))) return 0;
    w[0x87e + o] = w[0xb3] = (uint8_t)(5 + 2 * left + down);
    if(!(w[0xb8] & 4) && (w[0xb8] & 3) != 3) w[0xb2] = w[0xb8] & 3;
    mg_c0_bridge_enter(w, rom);
    mg_c0_lead_back(w, rom);
    return 1;
}
static unsigned step_start(uint8_t *w, const uint8_t *rom, unsigned o){
    static const uint8_t button[4] = {1, 2, 8, 4}, pose[4] = {0x47, 7, 4, 1}, looks[4] = {1, 3, 0, 2};
    unsigned i;
    for(i = 0; i < 4 && !(w[7] & button[i]); i++){}
    if(i == 4) return 0;
    w[0x877 + o] = pose[i];
    w[0x87f + o] = looks[i];
    return !mg_c0_door_open(w, rom, (uint16_t)o) && mg_c0_step_try(w, rom, looks[i] + 1);
}
static unsigned redrawing(const uint8_t *w){
    unsigned i;
    for(i = 0; i < 3; i++) if(w[0x55a + i] && w[0x55a + i] != 5) return 1;
    return 0;
}
void mg_c0_player(uint8_t *w, const uint8_t *rom){
    unsigned o = rd16(w + 0xda), lead = lead_of(w), diagonal = 0, moved = 0;
    mg_c0_around(w);
    w[0xb1] = w[0xb8] & 3;
    bridge_leave(w);
    mg_c0_lead_front(w);
    stop(w, o);
    memset(w + 0x73, 0, 12);
    w[0x868 + o] |= 1;
    if(!(w[0x1eb9] & 0x80) && !w[0x84] && !w[0x59] && !w[0x55e] && !redrawing(w)){
        diagonal = stairs(w, rom, o);
        moved = diagonal || step_start(w, rom, o);
    }
    if(!moved){
        w[0x87e + lead] = 0;
        w[0x886] = 0;                                                      /* do objeto 0, como no original */
        mg_c0_overlay(w, rom);
        mg_c0_talk(w, rom);
        mg_c0_chest_open(w, rom);
        return;
    }
    if(!diagonal){
        mg_c0_steps_add(w);
        mg_c0_step_health(w);
    }
    mg_c0_object_velocity(w, rom, (uint16_t)lead);
    mg_c0_camera_follow(w, (uint16_t)lead);
    w[0x85] = 0;
    if(diagonal){
        w[0x886 + lead] = 1;
        mg_c0_overlay(w, rom);
        mg_c0_steps_add(w);
        mg_c0_step_flags(w);
    }else{
        w[0x886] = 1;
        mg_c0_step_flags(w);
        w[0x1eb6] &= 0xdf;
        w[0x1eb7] &= 0x7f;
        mg_c0_overlay(w, rom);
        mg_c0_talk(w, rom);
    }
    w[0x57] = 1;
    w[0x78e] = 0;
}

/* ---- blocos que cobrem o grupo ----
 * Mato alto, agua: pedacos do cenario desenhados por cima dos personagens. A
 * lista de quatro (x, y, desenho, atributo) vai para $0763. */
static void overlay_put(uint8_t *w, uint8_t x, uint8_t y, uint8_t tile, uint8_t bits){
    mg_hw_wram_put(w, x);
    mg_hw_wram_put(w, y);
    mg_hw_wram_put(w, tile);
    mg_hw_wram_put(w, bits);
}
/* `how`: 0 nada, 1 comum, 2 visto de baixo da ponte. */
static void overlay_pick(uint8_t *w, uint8_t tile, unsigned how){
    uint8_t cover = w[0x643 + tile];
    if(!how || cover == 0xff){ w[0x1a] = 1; w[0x1b] = 0; return; }
    w[0x1b] = (uint8_t)((cover & 0x3f) + 0xc0);
    w[0x1a] = (uint8_t)((cover & 0xc0) + (how == 2));
}
/* O bloco de cima de um de nivel `level` cobre quem passa? */
static unsigned overlay_above(uint8_t level, uint8_t kind){
    if((level & 3) == 2) return (kind & 7) != 1;
    if(kind == 0xf7) return 1;
    return (level & 3) == 3 ? (kind & 2) != 0 : (kind & 7) == 1;
}
void mg_c0_overlay(uint8_t *w, const uint8_t *rom){
    unsigned o = lead_of(w), i, bridge = w[0xb8] & 4, over = w[0xb2] == 1;
    uint8_t side = w[0x87e + o], tile, kind;
    const uint8_t *next;
    if((w[0x87c + o] & 15) != 2) return;
    wr16(w + 0x28, rd16(w + 0x86d + o) - rd16(w + 0x60) - 1);
    wr16(w + 0x26, rd16(w + 0x86a + o) - rd16(w + 0x5c) + 8);
    mg_hw_wram_seek(0x763);
    if(w[0xb8] & 0xc0 && !bridge && (!side || side >= 5)){                 /* na escadaria */
        w[0x1a] = (uint8_t)(side ? (side - 4) * 9 : 0);
        next = rom + 0xc9ed + w[0x1a];
        for(i = 0; i < 3; i++, next += 3){
            uint8_t cover;
            tile = w[0xa3 + next[2]];
            cover = w[0x643 + tile];
            overlay_put(w, (uint8_t)(w[0x26] + next[0]), (uint8_t)(w[0x28] + next[1]),
                        (w[KIND + tile] & 4 && over) || cover == 0xff ? 0 : (uint8_t)((cover & 0x3f) + 0xc0), cover & 0xc0);
        }
        for(i = 0; i < 4; i++) mg_hw_wram_put(w, 0xef);
        return;
    }
    overlay_pick(w, w[0xaa], !bridge ? 1 : over ? 0 : 2);
    if(w[0x74] & 0x80) w[0x26] += 16;
    if(w[0x76] & 0x80) w[0x28] += 16;
    overlay_put(w, w[0x26], w[0x28], w[0x1b], w[0x1a]);
    overlay_pick(w, w[0xa7], bridge ? (over ? 0 : 2) : overlay_above(w[0xb8], w[0xb6]));
    overlay_put(w, w[0x26], (uint8_t)(w[0x28] - 16), w[0x1b], w[0x1a]);
    wr16(w + 0x2a, rom[0xcc73 + side]);
    next = rom + 0xcc7d + w[0x2a];
    if(side){
        tile = w[0xa3 + next[2]];
        kind = w[0x1e] = w[KIND + tile];
        overlay_pick(w, tile, !(kind & 4) ? 1 : (bridge ? over : (w[0xb8] & 3) == 1) ? 0 : 2);
    }else overlay_pick(w, 0, 0);
    overlay_put(w, (uint8_t)(w[0x26] + next[0]), (uint8_t)(w[0x28] + next[1]), w[0x1b], w[0x1a]);
    if(side){
        uint8_t level = w[0xb8] & 7;
        tile = w[0xa3 + next[5]];
        overlay_pick(w, tile, !(w[0x1e] & 4) ? overlay_above(w[0x1e], w[KIND + tile]) : level == 1 || (level != 2 && over) ? 0 : 2);
    }else overlay_pick(w, 0, 0);
    overlay_put(w, (uint8_t)(w[0x26] + next[3]), (uint8_t)(w[0x28] + next[4]), w[0x1b], w[0x1a]);
}

/* ---- entrada em um mapa ---- */
/* Le a lista de pessoas do mapa. */
void mg_c0_map_objects(uint8_t *w, const uint8_t *rom){
    unsigned map = (rd16(w + 0x82) * 2) & 0xffff, x = rd16(rom + 0x41a10 + map), end = rd16(rom + 0x41a12 + map), o;
    memset(w + 0xaf7, 0, 0x3d8);
    w[0x78f] = 0;
    wr16(w + 0x1e, end);
    for(o = 0x290; x != end; x += 9, o += OBJECT){
        const uint8_t *p = rom + 0x41a10 + x;
        uint8_t *q = w + o;
        q[0x889] = p[0];
        q[0x88a] = p[1];
        q[0x88b] = p[2] & 3;
        q[0x880] = q[0x881] = (p[2] & 0x1c) >> 1;
        q[0x867] = mg_c0_bit(w, 0x1ee0, (uint16_t)(rd16(p + 2) >> 6)) ? 0xc0 : 0;
        q[0x868] = (p[4] & 0x80) | (p[7] & 0xc0) >> 1 | (p[8] & 0x18) >> 2 | 1;
        w[0x1a] = (p[8] & 0x18) >> 2;
        wr16(q + 0x86a, (p[4] & 0x7f) * 16u);
        wr16(q + 0x86d, (p[5] & 0x3f) * 16u);
        q[0x869] = q[0x86c] = q[0x86f] = q[0x870] = q[0x887] = 0;
        q[0x875] = p[5] >> 6;
        q[0x878] = q[0x879] = p[6];
        q[0x87c] = (uint8_t)((p[2] & 0x20) << 2 | (p[7] & 15) | (p[8] & 4) << 3);
        q[0x88c] = (uint8_t)((p[7] & 0x30) << 2);
        q[0x87f] = p[8] & 3;
        q[0x876] = q[0x877] = rom[0x582d + (p[8] & 3)];
        if(p[8] & 0xe0) q[0x88c] |= (uint8_t)(p[8] >> 5 | (p[8] & 3) << 3 | 0x20);
        memmove(q + 0x88d, w + 0x82, 2);
        q[0x87e] = q[0x886] = q[0x882] = 0;
        mg_c0_object_place(w, (uint16_t)o);
        mg_c0_object_level(w, (uint16_t)o);
        w[0x78f]++;
    }
    for(; o != CAMERA; o += OBJECT) w[0x867 + o] &= 0x3f;
    mg_c0_object_order(w);
}
void mg_c0_sprites_take(uint8_t *w){                                       /* um lugar de desenho para cada um */
    unsigned o, x = 0;
    for(o = 0; o < CAMERA && x < 0x30; o += OBJECT){
        if(!(w[0x867 + o] & 0x40)) continue;
        wr16(w + 0x10f7 + x, o);
        w[0x88f + o] = (uint8_t)x;
        x += 2;
    }
}
void mg_c0_lead_place(uint8_t *w){                                         /* na casa pedida pela porta */
    unsigned o = lead_of(w);
    wr16(w + 0x86a + o, w[0x1fc0] * 16u);
    wr16(w + 0x86d + o, w[0x1fc1] * 16u);
}
void mg_c0_lead_face(uint8_t *w, const uint8_t *rom){
    unsigned o = lead_of(w);
    if(!(w[0x743] & 0x80)){
        w[0x87f + o] = w[0x743];
        w[0x876 + o] = w[0x877 + o] = rom[0x582d + w[0x743]];
    }
    w[0x87e + o] = w[0x886 + o] = 0;
    stop(w, o);
    w[0x875 + o] = 2;
}
/* Em que andar o grupo entra no mapa. */
void mg_c0_lead_level(uint8_t *w){
    unsigned o = lead_of(w), front = 1;
    mg_c0_around(w);
    if(w[0xb8] & 4){
        w[0xb2] = w[0x744];
        front = w[0xb2] != 2;
    }else{
        w[0xb2] = w[0xb8] & 3;
        w[0x1a] = w[0xb8] & 8 ? 0x30 : 0x20;
        front = w[0xb8] & 8;
    }
    wr16(w + 0xb4, on_bridge(w) ? 0x1b8 : 0xf8);
    upper(w, o, front ? 0x30 : 0x20);
    lower(w, o, 0x20);
}

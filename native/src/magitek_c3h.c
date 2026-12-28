/* Oitavo grupo do banco C3: o fim do jogo (C3:0012). O voo da nave sobre nuvens, mar e campos, com os
 * nomes da equipe, e as cenas em que cada personagem aparece ao lado de um objeto seu.
 * A tela inteira e um estado em $26 e tarefas; o relogio do estado e $20 e o dos letreiros e $CF. */
#include <string.h>
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
static void ptr(uint8_t *p, unsigned at){ wr16(p, at); p[2] = (uint8_t)(at >> 16); }
/* Um byte pelo ponteiro de 24 bits que o jogo usa. */
static const uint8_t *far_at(const uint8_t *w, const uint8_t *rom, const uint8_t *p, unsigned y){
    unsigned at = (rd16(p) | (unsigned)p[2] << 16) + y;
    return (at >> 17) == 0x3f ? w + (at & 0x1ffff) : rom + ((at - 0xc00000u) & 0x3fffff);
}
#define STATE 0x26
#define TIMER 0x20
#define FRAMES 0x23
#define LIGHT 0x44
#define HDMA 0x43
#define PAN 0xc3                                                           /* a camera do chao: angulo, altura e inclinacao */
#define NEAR 0xc5
#define SLOPE 0xc7
#define BACK_X 0x35
#define BACK_Y 0x37
#define FLY_X 0xb7
#define FLY_Y 0xb9
#define CREDITS 0xcf
#define WHO 0x28
/* Campos das tarefas */
#define ANIM(x) (w + 0x32c9 + (x))
#define COUNT(x) (w + 0x3349 + (x))
#define POS_X(x) (w + 0x33c9 + (x))
#define POS_Y(x) (w + 0x3449 + (x))
#define SPEED_X(x) (w + 0x34c9 + (x))
#define SPEED_Y(x) (w + 0x3549 + (x))
#define OWN(x) w[0x35c9 + (x)]
#define BANK(x) w[0x35ca + (x)]
#define STEP(x) w[0x3649 + (x)]
#define FLIP(x) w[0x364a + (x)]
#define FRAME_LEFT(x) w[0x36ca + (x)]
#define NEXT(x) (w + 0x37c9 + (x))

/* ---- desenhos do chao ---- */
/* Copia que soma `$F1` (sempre zero) a cada palavra. */
static void words_copy(uint8_t *w, unsigned from, unsigned to, unsigned bytes){
    unsigned y;
    ptr(w + 0xe7, from);
    ptr(w + 0xeb, to);
    wr16(w + 0xef, bytes);
    wr16(w + 0xf1, 0);
    for(y = 0; y < bytes; y += 2) wr16(w + ((to + y) & 0x1ffff), rd16(w + ((from + y) & 0x1ffff)));
}
static void unpack(uint8_t *w, const uint8_t *rom, unsigned from){
    ptr(w + 0xf3, from);
    ptr(w + 0xf6, 0x7ec000);
    mg_c2_unpack(w, rom);
}
/* Palavras direto para o video, somando $ED. */
static void send_words(uint8_t *w, const uint8_t *rom, unsigned vram){
    unsigned y, bytes = rd16(w + 0xeb), more = rd16(w + 0xed);
    mg_hw_out16(0x2116, vram);
    for(y = 0; y < bytes; y += 2) mg_hw_out16(0x2118, rd16(far_at(w, rom, w + 0xe7, y)) + more);
}
static void send_from(uint8_t *w, const uint8_t *rom, unsigned from, unsigned bytes, unsigned vram){
    ptr(w + 0xe7, from);
    wr16(w + 0xeb, bytes);
    wr16(w + 0xed, 0);
    send_words(w, rom, vram);
}
/* Letras de duas cores: 16 bytes do desenho e 16 zeros. */
static void send_letters(uint8_t *w, const uint8_t *rom, unsigned vram){
    unsigned y = 0, i;
    mg_hw_out16(0x2116, vram);
    do {
        for(i = 0; i < 8; i++, y += 2) mg_hw_out16(0x2118, rd16(far_at(w, rom, w + 0xe7, y)));
        for(i = 0; i < 8; i++) mg_hw_out16(0x2118, 0);
    } while(y != rd16(w + 0xeb));
}
static void letters_from(uint8_t *w, const uint8_t *rom, unsigned from, unsigned bytes, unsigned vram){
    ptr(w + 0xe7, from);
    wr16(w + 0xeb, bytes);
    send_letters(w, rom, vram);
}
void mg_c3_ending_signs(uint8_t *w, const uint8_t *rom){
    letters_from(w, rom, 0xc48c10, 0x10, 0x7fa0);
    letters_from(w, rom, 0xc48fb0, 0x10, 0x7fb0);
}
/* As letras dos creditos, na ordem em que os letreiros as usam. */
void mg_c3_ending_font(uint8_t *w, const uint8_t *rom){
    unsigned x, y = 0xc400;
    for(x = 0; x < 0x40; x++, y += 0x20){
        memcpy(w + y, w + 0xc000 + 16 * rom[0x029854 + x], 16);
        memset(w + y + 16, 0, 16);
    }
    w[0xe0] = 0;
}
void mg_c3_ending_letters(uint8_t *w, const uint8_t *rom){
    unpack(w, rom, 0xc4ba00);
    mg_c3_ending_font(w, rom);
    letters_from(w, rom, 0x7ec000, 0xc00, 0x7000);
    letters_from(w, rom, 0xc487c0, 0x200, 0x7e00);
    mg_c3_ending_signs(w, rom);
}
/* 128 desenhos de 4 bits viram pontos de 8 bits do modo 7; cada um tem a sua metade alta de cor. */
void mg_c3_floor_tiles(uint8_t *w, const uint8_t *rom, uint8_t bank, uint16_t from){
    unsigned x = 0x1b801, row, i;
    wr16(w + 0xe7, from);
    w[0xe9] = bank;
    do {
        for(row = 0; row < 8; row++){
            memcpy(w + 0xf1, far_at(w, rom, w + 0xe7, 0), 2);
            memcpy(w + 0xef, far_at(w, rom, w + 0xe7, 0x10), 2);
            for(i = 0; i < 8; i++, x += 2){
                unsigned v = (unsigned)(w[0xf0] >> 7) << 3 | (unsigned)(w[0xef] >> 7) << 2 | (unsigned)(w[0xf2] >> 7) << 1 | w[0xf1] >> 7;
                w[0xf0] <<= 1; w[0xef] <<= 1; w[0xf2] <<= 1; w[0xf1] <<= 1;
                if(v){ w[0xe0] = (uint8_t)v; v |= (unsigned)*far_at(w, rom, w + 0x91, rd16(w + 0xe4)) << 4; }
                w[x] = (uint8_t)v;
            }
            add16(w + 0xe7, 2);
        }
        w[0xe6] = 0;
        add16(w + 0xe4, 1);
        add16(w + 0xe7, 0x10);
    } while(--w[0xed]);
}
static void floor_first(uint8_t *w, const uint8_t *rom){ wr16(w + 0xe4, 0); w[0xed] = 0x80; mg_c3_floor_tiles(w, rom, 0x7f, 0x9800); }
static void floor_second(uint8_t *w, const uint8_t *rom){ wr16(w + 0xe4, 0x80); w[0xed] = 0x80; mg_c3_floor_tiles(w, rom, 0x7f, 0xa800); }
/* Um quadrado de 32 por 32 blocos do mapa do chao; depois, os oito que a lista de [$F7] manda. */
void mg_c3_floor_square(uint8_t *w, const uint8_t *rom, uint16_t from){
    unsigned y = from;
    for(w[0xe0] = 0x20; w[0xe0]; w[0xe0]--){
        unsigned x = 0x1b800 + rd16(w + 0xe7);
        for(w[0xe1] = 0x20; w[0xe1]; w[0xe1]--, y = (y + 1) & 0xffff, x += 2) if(x < 0x20000) w[x] = *far_at(w, rom, w + 0xf1, y);
        add16(w + 0xe7, 0x100);
    }
}
void mg_c3_floor_map(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 0x20; i += 4){
        memcpy(w + 0xe7, far_at(w, rom, w + 0xf7, i + 2), 2);
        mg_c3_floor_square(w, rom, (uint16_t)rd16(far_at(w, rom, w + 0xf7, i)));
    }
}
#define COLORS_WORLD 0xcff9e1u
#define COLORS_LAND 0xcff969u
#define MAP_SKY 0xcffae9u
#define MAP_SEA 0xcffac9u
#define MAP_CLOUDS 0xcffaa9u
#define MAP_FIRST 0xcffb09u
static void floor_all(uint8_t *w, const uint8_t *rom, unsigned colors, unsigned list, unsigned map){
    unsigned half;
    for(half = 0; half < 2; half++){
        ptr(w + 0x91, colors);
        if(half) floor_second(w, rom); else floor_first(w, rom);
        ptr(w + 0xf7, list);
        ptr(w + 0xf1, map);
        mg_c3_floor_map(w, rom);
        send_from(w, rom, 0x7fb800, 0x4000, 0x2000 * half);
    }
}
static void land_unpack(uint8_t *w, const uint8_t *rom){ unpack(w, rom, 0xd9568f); }
void mg_c3_floor_world(uint8_t *w, const uint8_t *rom){ land_unpack(w, rom); words_copy(w, 0x7f141a, 0x7f9800, 0x18e0); }
void mg_c3_floor_land(uint8_t *w, const uint8_t *rom){ land_unpack(w, rom); words_copy(w, 0x7eed3a, 0x7f9800, 0xee0); }
static void clouds_send(uint8_t *w, const uint8_t *rom){ send_from(w, rom, 0x7ec000, 0x17ba, 0x6000); }
/* As seis paisagens */
void mg_c3_scenery_first(uint8_t *w, const uint8_t *rom){ mg_c3_ending_letters(w, rom); mg_c3_floor_land(w, rom); floor_all(w, rom, COLORS_LAND, MAP_FIRST, 0x7efc1a); }
void mg_c3_scenery_clouds(uint8_t *w, const uint8_t *rom){ mg_c3_ending_letters(w, rom); mg_c3_floor_land(w, rom); clouds_send(w, rom); floor_all(w, rom, COLORS_LAND, MAP_CLOUDS, 0x7efc1a); }
void mg_c3_scenery_sea(uint8_t *w, const uint8_t *rom){ mg_c3_ending_letters(w, rom); mg_c3_floor_world(w, rom); clouds_send(w, rom); floor_all(w, rom, COLORS_WORLD, MAP_SEA, 0x7f2cfa); }
void mg_c3_scenery_world(uint8_t *w, const uint8_t *rom){ mg_c3_ending_letters(w, rom); mg_c3_floor_world(w, rom); clouds_send(w, rom); floor_all(w, rom, COLORS_WORLD, MAP_CLOUDS, 0x7f2cfa); }
void mg_c3_scenery_above(uint8_t *w, const uint8_t *rom){ mg_c3_floor_land(w, rom); floor_all(w, rom, COLORS_LAND, MAP_SKY, 0x7f041a); }
void mg_c3_scenery_ruined(uint8_t *w, const uint8_t *rom){ mg_c3_ending_letters(w, rom); mg_c3_floor_world(w, rom); clouds_send(w, rom); floor_all(w, rom, COLORS_WORLD, MAP_SKY, 0x7edd3a); }
/* O mesmo chao, para a abertura contada pelo mapa-mundi (C3:0018). */
void mg_c3_scenery_opening(uint8_t *w, const uint8_t *rom){ mg_c3_floor_world(w, rom); floor_all(w, rom, COLORS_WORLD, MAP_SKY, 0x7edd3a); }
/* Nave e neblina, dos desenhos que o banco EE aponta. */
void mg_c3_airship_art(uint8_t *w, const uint8_t *rom){
    unpack(w, rom, rd16(rom + 0x2eb206) | (unsigned)rom[0x2eb208] << 16);
    send_from(w, rom, 0x7ec000, 0x1a20, 0x4000);
    unpack(w, rom, rd16(rom + 0x2eb209) | (unsigned)rom[0x2eb20b] << 16);
    ptr(w + 0xe7, 0x7ec000);
    wr16(w + 0xed, 0x2000);
    wr16(w + 0xeb, 0x400);
    send_words(w, rom, 0x5000);
}
static void clouds_map(uint8_t *w, const uint8_t *rom){ send_from(w, rom, 0x7ed7ba, 0x580, 0x6c00); }

/* ---- a camera ---- */
static unsigned wave(const uint8_t *rom, unsigned angle){ return rd16(rom + 0x02fc6d + 2 * (angle & 0xff)); }
static unsigned size_of(unsigned v){ return v & 0x8000 ? (0u - v) & 0xffff : v; }
static unsigned over(unsigned v, unsigned by, unsigned sign){
    v = by ? v / by : 0xffff;
    return sign & 0x8000 ? 0u - v : v;
}
/* Uma linha sim, outra nao: quanto o chao encolhe, conforme a distancia. */
void mg_c3_view_build(uint8_t *w, const uint8_t *rom){
    unsigned y, a = wave(rom, rd16(w + PAN) + 0x40), b = wave(rom, rd16(w + PAN)), far = rd16(w + NEAR);
    wr16(w + 0xeb, a);
    wr16(w + 0xcb, size_of(a) >> 1);
    wr16(w + 0xed, b);
    wr16(w + 0xe0, size_of(b));
    wr16(w + 0xc9, size_of(b) >> 1);
    for(y = 0x1be; !(y & 0x8000); y = (y - 4) & 0xffff){
        unsigned v = over(rd16(w + 0xcb), far >> 8, a);
        wr16(w + 0x602 + y, v);
        wr16(w + 0x604 + y, v);
        v = over(rd16(w + 0xc9), far >> 8, b);
        wr16(w + 0x7c4 + y, v);
        wr16(w + 0x7c6 + y, v);
        wr16(w + 0x986 + y, 0u - v);
        wr16(w + 0x988 + y, 0u - v);
        far = (far - rd16(w + SLOPE)) & 0xffff;
    }
    wr16(w + 0xe7, far);
}
static void camera_reset(uint8_t *w){
    wr16(w + FLY_X, 0x100);
    wr16(w + FLY_Y, 0x80);
    wr16(w + BACK_X, 0x80);
    wr16(w + BACK_Y, 0);
    w[0x58] = 0;
    w[0x59] = 0x40;
    wr16(w + SLOPE, 0);
    wr16(w + NEAR, 0x100);
    wr16(w + PAN, 0);
}
static void camera(uint8_t *w, const uint8_t *rom, unsigned slope, unsigned near){ wr16(w + SLOPE, slope); wr16(w + NEAR, near); mg_c3_view_build(w, rom); }
/* As tres listas que mudam a tela no meio do quadro. */
static void hdma_mode(uint8_t *w){
    mg_d4_floor(w);
    mg_hw_out(0x4310, 0); mg_hw_out(0x4311, 5); mg_hw_out16(0x4312, 0xd36a); mg_hw_out(0x4314, 0xc3); mg_hw_out(0x4317, 0xc3);
    w[HDMA] |= 2;
}
static void hdma_blend(uint8_t *w){
    mg_hw_out(0x4330, 1); mg_hw_out(0x4331, 0x30); mg_hw_out16(0x4332, 0xd3a7); mg_hw_out(0x4334, 0xc3); mg_hw_out(0x4337, 0xc3);
    w[HDMA] |= 8;
}
static void hdma_haze(uint8_t *w){
    mg_hw_out(0x4320, 0); mg_hw_out(0x4321, 0x32); mg_hw_out16(0x4322, 0xd3ae); mg_hw_out(0x4324, 0xc3); mg_hw_out(0x4327, 0xc3);
    w[HDMA] |= 4;
}

/* ---- cores ---- */
#define PAL(n) (uint16_t)(0x3049 + 0x20 * (n))                              /* 0 a 7 do fundo, 8 a 15 dos objetos */
#define BLACK 0xc310f4u
static void colors(uint8_t *w, const uint8_t *rom, unsigned to, unsigned from){ mg_c3_palette_copy(w, rom, (uint8_t)(from >> 16), (uint16_t)from, (uint16_t)to); }
static uint8_t fade(uint8_t *w, uint8_t wait, unsigned to, unsigned from){
    w[0xed] = (uint8_t)(from >> 16);
    return mg_c3_palette_fade_add(w, wait, (uint16_t)from, (uint16_t)to);
}
static void credits_dark(uint8_t *w, const uint8_t *rom){ colors(w, rom, PAL(12), BLACK); colors(w, rom, PAL(13), BLACK); }
static void colors_ship(uint8_t *w, const uint8_t *rom){
    static const uint8_t to[6] = {8, 9, 10, 11, 14, 15};
    static const uint16_t from[6] = {0x97f4, 0x9794, 0x97b4, 0x97d4, 0x9834, 0x9814};
    unsigned i;
    for(i = 0; i < 6; i++) colors(w, rom, PAL(to[i]), 0xc20000u | from[i]);
}
static void colors_floor(uint8_t *w, const uint8_t *rom){
    static const uint8_t to[6] = {1, 2, 3, 4, 6, 7};
    static const uint16_t from[6] = {0x95bc, 0x95dc, 0x95fc, 0x961c, 0x963c, 0x965c};
    unsigned i;
    for(i = 0; i < 6; i++) colors(w, rom, PAL(to[i]), 0xc20000u | from[i]);
}
static void colors_sky(uint8_t *w, const uint8_t *rom){ colors(w, rom, PAL(0), 0xc2959c); colors(w, rom, PAL(1), 0xc2959c); }

/* ---- objetos ---- */
/* As tarefas, pelo endereco com que o original as conhece. */
enum {
    T_FIRST_FLIGHT = 0xc681, T_DRIFT_STOP = 0xc9a2, T_HAZE_LEFT = 0xcaa2, T_HAZE_RIGHT = 0xcab0, T_SWAY = 0xcb68, T_SWOOP = 0xcbc6,
    T_CIRCLE = 0xcc79, T_BIRD = 0xcdea, T_SINK = 0xcf9a, T_SPLASH = 0xcff8, T_LAMP = 0xd0a8, T_FLICKER = 0xd0f2, T_CLIMB = 0xd122,
    T_TITLE_RISE = 0xd1b6, T_LIGHT_UP = 0xd1cc, T_LIGHT_DOWN = 0xd1fd, T_PILOT = 0xd23f, T_STEER = 0xd2a9, T_CREDIT = 0xdc44,
    T_PASSING = 0xde84, T_MOVING = 0xdeab, T_NAME = 0xdedd, T_PAN = 0xe002, T_THIRD_COLOR = 0xe49f, T_MOSAIC = 0xe852,
    T_CARD = 0xeafc, T_COINS = 0xec48, T_BONES = 0xecae, T_ONCE = 0xed14, T_ROLL = 0xed39, T_TILES = 0xee04
};
static uint8_t art(uint8_t *w, uint8_t x, unsigned anim){ wr16(ANIM(x), anim); BANK(x) = (uint8_t)(anim >> 16); return x; }
static uint8_t place(uint8_t *w, uint8_t x, unsigned px, unsigned py){ POS_X(x)[1] = (uint8_t)px; POS_Y(x)[1] = (uint8_t)py; return x; }
static uint8_t object(uint8_t *w, unsigned kind, unsigned anim, unsigned px, unsigned py){ return place(w, art(w, mg_c3_task_add(w, 3, (uint16_t)kind), anim), px, py); }
static uint8_t passing(uint8_t *w){ return mg_c3_task_add(w, 1, T_PASSING); }
/* Soma a velocidade a posicao e desenha. */
void mg_c3_object_move(uint8_t *w, const uint8_t *rom){
    unsigned x = w[0x2d];
    add16(POS_X(x), rd16(SPEED_X(x)));
    add16(POS_Y(x), rd16(SPEED_Y(x)));
    mg_c3_anim(w, rom);
}
static void open_task(uint8_t *w, const uint8_t *rom){ uint8_t x = w[0x2d]; STEP(x)++; mg_c3_anim_start(w, rom, x); }
static void tick(uint8_t *w){ add16(COUNT(w[0x2d]), 0xffff); }
/* Um dezesseis avos da onda; $E0 fica com o tamanho e $EB com o valor. */
static unsigned swing(uint8_t *w, const uint8_t *rom, unsigned angle, unsigned shift){
    unsigned v = wave(rom, angle), size = size_of(v);
    wr16(w + 0xeb, v);
    wr16(w + 0xe0, size);
    size = shift > 15 ? size << 1 : size >> shift;                         /* 16 = o dobro */
    return v & 0x8000 ? 0u - size : size;
}
/* O angulo e somado a 64 pelo caminho do cosseno. */
static void sway_x(uint8_t *w, const uint8_t *rom){ unsigned x = w[0x2d], v = swing(w, rom, rd16(COUNT(x)) + 0x40, 4); wr16(POS_X(x), v + rd16(SPEED_X(x))); }
static void sway_y(uint8_t *w, const uint8_t *rom){ unsigned x = w[0x2d], v = swing(w, rom, rd16(COUNT(x)), 4); wr16(POS_Y(x), v + rd16(SPEED_Y(x))); }
static void both_ways(uint8_t *w, unsigned pads, unsigned bit, unsigned at, unsigned more){ if(w[pads] & bit) add16(w + at, more); }

/* ---- as tarefas do voo ---- */
static void first_flight_step(uint8_t *w){
    add16(w + BACK_X, 0xffff);
    add16(w + FLY_X, 0xffff);
    memcpy(w + 0xb691, w + BACK_X, 4);
    memcpy(w + 0xb699, w + FLY_X, 4);
}
static unsigned task_first_flight(uint8_t *w, unsigned step){
    uint8_t x = w[0x2d];
    if(step == 4){ first_flight_step(w); return 1; }
    if(!step){ STEP(x)++; wr16(COUNT(x), 0x24e); }
    if(!(w[FRAMES] & 1)) add16(w + 0x8e, 1);
    memcpy(w + 0x600, w + 0x8e, 2);
    wr16(w + 0x7c2, 0);
    wr16(w + 0x984, 0);
    first_flight_step(w);
    return 1;
}
static unsigned task_drift_stop(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ wr16(COUNT(x), 0x40); open_task(w, rom); }
    if(rd16(COUNT(x))) tick(w); else mg_c3_object_move(w, rom);
    return 1;
}
static unsigned task_sway(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ COUNT(x)[1] = 0; COUNT(x)[0] = rom[0x03cb68 + x]; BANK(x) = 0xcf; open_task(w, rom); }
    sway_x(w, rom);
    COUNT(x)[0]++;
    mg_c3_object_move(w, rom);
    return 1;
}
/* A cada quatro quadros, um pouco de fumaca. */
static void smoke(uint8_t *w){
    uint8_t x;
    if(w[FRAMES] & 3) return;
    x = place(w, art(w, passing(w), 0xc28d0b), 0x7e, 0x7c);
    wr16(SPEED_X(x), 0x100);
    wr16(SPEED_Y(x), 0xff80);
    COUNT(x)[0] = 0x18;
}
static unsigned task_swoop(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ wr16(COUNT(x), 0); POS_X(x)[1] = 0x78; SPEED_Y(x)[1] = 0x20; open_task(w, rom); }
    sway_y(w, rom);
    if(++COUNT(x)[0] < 0x38) smoke(w);
    mg_c3_object_move(w, rom);
    return 1;
}
static unsigned task_circle(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ art(w, x, 0xcff772); wr16(COUNT(x), 0x10); SPEED_X(x)[1] = 0; SPEED_Y(x)[1] = 0; open_task(w, rom); }
    if(POS_X(x)[1] < 8) return 0;
    wr16(POS_X(x), swing(w, rom, rd16(COUNT(x)) + 0x40, 16) + rd16(SPEED_X(x)));
    wr16(POS_Y(x), swing(w, rom, rd16(COUNT(x)), 0) + rd16(SPEED_Y(x)));
    add16(COUNT(x), 1);
    mg_c3_anim(w, rom);
    return 1;
}
/* Um passaro: a lista diz para onde vai em cada trecho e por quanto tempo. */
static void bird_leg(uint8_t *w, const uint8_t *rom){
    uint8_t x = w[0x2d];
    const uint8_t *leg = rom + 0x03ce6e + (uint8_t)(OWN(x) << 3);
    OWN(x)++;
    STEP(x)++;
    memcpy(SPEED_X(x), leg, 2);
    memcpy(SPEED_Y(x), leg + 2, 2);
    memcpy(COUNT(x), leg + 4, 2);
}
static unsigned task_bird(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(step == 16){ mg_c3_object_move(w, rom); return POS_X(x)[1] != 0; }
    if(!step){
        STEP(x)++;
        art(w, x, 0xcff74f);
        OWN(x) = 0;
        bird_leg(w, rom);
        mg_c3_anim_start(w, rom, x);
    }
    if(!rd16(COUNT(x))) bird_leg(w, rom);
    tick(w);
    mg_c3_object_move(w, rom);
    return 1;
}
static unsigned task_sink(uint8_t *w){
    if(!(w[FRAMES] & 0x7f)) w[0x3b]++;
    if(!(w[FRAMES] & 1)){ add16(w + FLY_Y, 0xffff); add16(w + BACK_Y, 0xffff); }
    return 1;
}
static unsigned task_splash(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ COUNT(x)[0] = 0; open_task(w, rom); }
    sway_y(w, rom);
    COUNT(x)[0]++;
    mg_c3_anim(w, rom);
    return 1;
}
static void lamp(uint8_t *w, uint8_t a, uint8_t b){                       /* dois blocos do mapa que acendem e apagam */
    w[0x9849] = a;
    w[0x984a] = b;
    wr16(w + 0x14, 0x283);
    ptr(w + 0x16, 0x7e9849);
    wr16(w + 0x1b, 0x206);
    ptr(w + 0x1d, 0x7e984a);
    wr16(w + 0x12, 1);
    wr16(w + 0x19, 1);
}
static unsigned task_lamp(uint8_t *w){ if(w[FRAMES] & 1) lamp(w, 0x51, 0x4f); else lamp(w, 0x59, 0x5a); return 1; }
static unsigned task_flicker(uint8_t *w){
    w[0x9849] = w[FRAMES] & 1 ? 0x58 : 0x34;
    wr16(w + 0x14, 0x892);
    ptr(w + 0x16, 0x7e9849);
    wr16(w + 0x12, 1);
    return 1;
}
static unsigned task_climb(uint8_t *w){
    if(!(w[FRAMES] & 7)){ add16(w + FLY_Y, 0xffff); add16(w + FLY_X, 1); }
    add16(w + 0xbb, 2);
    add16(w + 0xc1, 2);
    return 1;
}
static unsigned task_title_rise(uint8_t *w){
    if(rd16(w + CREDITS) == rd16(w + 0x64)) return 0;
    if(!(w[FRAMES] & 3)) add16(w + 0x3f, 0xffff);
    return 1;
}
static unsigned task_light_up(uint8_t *w, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ STEP(x)++; POS_Y(x)[1] = 1; COUNT(x)[0] = 15; }
    if(!COUNT(x)[0]){ w[LIGHT] = 15; return 0; }
    w[LIGHT] = POS_Y(x)[1]++;
    COUNT(x)[0]--;
    return 1;
}
static unsigned task_light_down(uint8_t *w, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ STEP(x)++; POS_X(x)[1] = 15; }
    if(!rd16(w + TIMER)){ w[LIGHT] = 0x80; return 0; }
    w[LIGHT] = POS_X(x)[1]--;
    return 1;
}
/* Os botoes do voo vem de uma lista, como se alguem pilotasse. */
static unsigned task_pilot(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step) open_task(w, rom);
    mg_c3_anim_step(w, rom);
    memcpy(w + 4, far_at(w, rom, w + 0xeb, w[0x36c9 + x]), 2);
    return 1;
}
static unsigned task_steer(uint8_t *w, const uint8_t *rom){
    if(w[4] & 0x10){ add16(w + PAN, 1); w[0x59]++; }
    if(w[4] & 0x20){ add16(w + PAN, 0xffff); w[0x59]--; }
    both_ways(w, 4, 0x40, SLOPE, 1);
    both_ways(w, 5, 0x40, SLOPE, 0xffff);
    if(w[4] & 0x80) w[NEAR + 1]++;
    if(w[5] & 0x80) w[NEAR + 1]--;
    both_ways(w, 5, 8, FLY_Y, 0xffff); both_ways(w, 5, 8, BACK_Y, 0xffff);
    both_ways(w, 5, 4, FLY_Y, 1); both_ways(w, 5, 4, BACK_Y, 1);
    both_ways(w, 5, 2, FLY_X, 0xffff); both_ways(w, 5, 2, BACK_X, 0xffff);
    both_ways(w, 5, 1, FLY_X, 1); both_ways(w, 5, 1, BACK_X, 1);
    w[FLY_X + 1] &= 0x1f;
    w[FLY_Y + 1] &= 0x1f;
    if(rd16(w + 4) & 0xf0ff) mg_c3_view_build(w, rom);
    return 1;
}

/* ---- os creditos ---- */
/* Letreiros de cada cena: quando aparecem e a lista (banco C2) de textos e lugares. */
typedef struct { uint16_t when, at, bytes; } Sign;
static const Sign SIGNS_FIRST[] = {{0x3c, 0x9894, 0x0c}, {0, 0, 0}},
    SIGNS_CLOUDS[] = {{0x0a, 0x98a0, 0x14}, {0x1ae, 0x98b4, 0x18}, {0x352, 0x98cc, 0x18}, {0x4f6, 0x98e4, 0x18}, {0x69a, 0x98fc, 0x0c}, {0x83e, 0x9908, 0x10}, {0x9e2, 0x9918, 0x18}, {0, 0, 0}},
    SIGNS_SEA[] = {{0x0a, 0x9930, 0x20}, {0x1ae, 0x9950, 0x18}, {0x352, 0x9968, 0x18}, {0x4f6, 0x9980, 0x10}, {0, 0, 0}},
    SIGNS_SWOOP[] = {{0x0a, 0x9990, 0x10}, {0x1ae, 0x99a0, 0x14}, {0x352, 0x99b4, 0x24}, {0x4f6, 0x99d8, 0x24}, {0x69a, 0x99fc, 0x24}, {0x83e, 0x9a20, 0x14}, {0x9e2, 0x9a34, 0x14}, {0, 0, 0}},
    SIGNS_BIRDS[] = {{0x0a, 0x9a48, 0x10}, {0x1ae, 0x9a58, 0x18}, {0x352, 0x9a70, 0x18}, {0x4f6, 0x9a88, 0x24}, {0x69a, 0x9aac, 0x18}, {0x83e, 0x9ac4, 0x18}, {0x9e2, 0x9adc, 0x18}, {0, 0, 0}},
    SIGNS_LONG[] = {{0xf0, 0x9af4, 0x28}, {0x2d0, 0x9b1c, 0x28}, {0x4b0, 0x9b44, 0x24}, {0x690, 0x9b68, 0x20}, {0x870, 0x9b88, 0x18}, {0xa50, 0x9ba0, 0x14}, {0xc30, 0x9bb4, 0x24}, {0, 0, 0}},
    SIGNS_LAST[] = {{0x3c, 0x9bd8, 0x18}, {0x1e0, 0x9bf0, 0x18}, {0x384, 0x9c08, 0x14}, {0x528, 0x9c1c, 0x14}, {0x6cc, 0x9c30, 0x14}, {0, 0, 0}};
static const struct { uint16_t task; const Sign *signs; } CREDIT_TASKS[] = {
    {0xd7b9, SIGNS_FIRST}, {0xd7cb, SIGNS_CLOUDS}, {0xd819, SIGNS_SEA}, {0xd849, SIGNS_SWOOP}, {0xd897, SIGNS_BIRDS}, {0xd8e5, SIGNS_LONG}, {0xd933, SIGNS_LAST}, {0, 0}
};
void mg_c3_credit_add(uint8_t *w, uint16_t sprites){
    uint8_t x;
    wr16(w + 0xf1, sprites);
    w[0xaf] = 0;
    x = mg_c3_task_add(w, 0, T_CREDIT);
    wr16(ANIM(x), sprites);
    BANK(x) = 0x7e;
    wr16(COUNT(x), 0x1a4);
    place(w, x, w[0x60], w[0x61]);
}
static void credits_show(uint8_t *w, const uint8_t *rom, const Sign *sign){
    unsigned y;
    wr16(w + 0xfa, sign->bytes);
    ptr(w + 0xf7, 0xc20000u | sign->at);
    for(y = 0; y < sign->bytes; y += 4){
        memcpy(w + 0x60, rom + 0x020000 + sign->at + y + 2, 2);
        mg_c3_credit_add(w, (uint16_t)rd16(rom + 0x020000 + sign->at + y));
    }
}
static unsigned task_credits(uint8_t *w, const uint8_t *rom, const Sign *sign){
    for(; sign->when; sign++) if(rd16(w + CREDITS) == sign->when){ credits_show(w, rom, sign); break; }
    return 1;
}
static void credits_fade(uint8_t *w, unsigned a, unsigned b){ fade(w, 4, PAL(12), a); fade(w, 4, PAL(13), b); }
/* Um letreiro: sobe, para, e some; $AF guarda se as cores ja estao mudando. */
static unsigned task_credit(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    unsigned left;
    if(!step){
        STEP(x)++;
        POS_Y(x)[1] = (uint8_t)(POS_Y(x)[1] + 0x20);
        wr16(SPEED_Y(x), 0xff80);
        wr16(SPEED_X(x), 0);
        mg_c3_anim_start(w, rom, x);
        if(!w[0xaf]){
            if(w[0xb4]) credits_fade(w, 0xc29744, 0xc2973c); else credits_fade(w, 0xc29754, 0xc2974c);
            w[0xaf] = 1;
        }
    }
    left = rd16(COUNT(x));
    if(!left) return 0;
    if(left == 0x164) wr16(SPEED_Y(x), 0);
    if(left == 0x80 && w[0xaf]){ w[0xaf] = 0; credits_fade(w, BLACK, BLACK); }
    mg_c3_object_move(w, rom);
    tick(w);
    return 1;
}
/* Um texto do banco C2 vira lista de pecas em 7E: quantas, um quadro parado e, por letra, lugar e desenho. */
void mg_c3_text_sprites(uint8_t *w, const uint8_t *rom, uint16_t text, uint16_t to, uint8_t big){
    unsigned n = 0, at = (to + 2u) >> 8 << 8 | (uint8_t)(to + 3), y = at + 1;   /* o ultimo passo so soma na parte baixa */
    uint8_t c;
    wr16(w + 0xe7, text);
    w[0xe9] = 0xc2;
    wr16(w + to, to + 3u);
    w[to + 2] = 0xfe;
    wr16(w + 0xeb, at);
    w[0xed] = 0x7e;
    while(*far_at(w, rom, w + 0xe7, n)) n++;
    w[at] = (uint8_t)n;
    w[0xe0] = w[0xef] = w[0xf0] = 0;
    for(; (c = *far_at(w, rom, w + 0xe7, 0)) != 0; y += 4, w[0xe0] = (uint8_t)(w[0xe0] + 8)){
        w[0xe3] = c;
        w[y] = w[0xe0] | big;
        w[y + 1] = 0;
        wr16(w + y + 2, c + rd16(w + 0xf1));
        add16(w + 0xe7, 1);
    }
}
static void texts_build(uint8_t *w, const uint8_t *rom, unsigned at, unsigned bytes, unsigned big){
    unsigned y;
    ptr(w + 0x4a, 0xc20000u | at);
    wr16(w + 0x4d, bytes);
    for(y = 0; y < bytes; y += 4){
        wr16(w + 0xf1, big ? 0x900 : 0xb00);
        mg_c3_text_sprites(w, rom, (uint16_t)rd16(rom + 0x020000 + at + y), (uint16_t)rd16(rom + 0x020000 + at + y + 2), big ? 0x80 : 0);
    }
}
static void texts(uint8_t *w, const uint8_t *rom, unsigned small, unsigned small_bytes, unsigned big, unsigned big_bytes){
    texts_build(w, rom, small, small_bytes, 0);
    if(big) texts_build(w, rom, big, big_bytes, 1);
}

/* ---- as tarefas das cenas ---- */
static unsigned task_passing(uint8_t *w, const uint8_t *rom, unsigned step){
    if(!step) open_task(w, rom);
    if(!rd16(COUNT(w[0x2d]))) return 0;
    mg_c3_object_move(w, rom);
    tick(w);
    return 1;
}
static unsigned task_moving(uint8_t *w, const uint8_t *rom, unsigned step){ if(!step) open_task(w, rom); mg_c3_object_move(w, rom); return 1; }
/* O nome sobe de baixo da tela, para, sobe mais e sai; $47 apaga todos de uma vez. */
static unsigned task_name(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    w[0xe0] = (uint8_t)step;
    if(w[0x47] || step == 16) return 0;
    if(!step){
        STEP(x)++;
        wr16(SPEED_Y(x), 0);
        memcpy(COUNT(x), w + 0x85, 2);
        mg_c3_anim_start(w, rom, x);
    } else if(step == 4 || step == 8 || step == 12){
        unsigned speed = step == 8 ? 0 : 0xffc0, frames = step == 4 ? 0x96 : step == 8 ? 0xf0 : 0x12c;
        wr16(w + 0xe7, speed);
        wr16(w + 0xe9, frames);
        wr16(SPEED_Y(x), speed);
        wr16(COUNT(x), frames);
        STEP(x)++;
    }
    if(rd16(COUNT(x))) tick(w); else add16(&STEP(x), 1);
    mg_c3_object_move(w, rom);
    return 1;
}
static unsigned task_pan(uint8_t *w){
    if(!rd16(COUNT(w[0x2d]))) return 0;
    tick(w);
    if(!(w[FRAMES] & 3)) add16(w + BACK_X, 1);
    return 1;
}
static unsigned task_third_color(uint8_t *w, unsigned step){
    uint8_t x = w[0x2d];
    if(step == 2){ fade(w, 1, PAL(12), 0xc2957c); COUNT(x)[0] = 0x3c; STEP(x)++; return 1; }
    if(step == 6){ fade(w, 1, PAL(12), BLACK); return 0; }
    if(!COUNT(x)[0]) STEP(x)++;
    COUNT(x)[0]--;
    return 1;
}
static unsigned task_mosaic(uint8_t *w, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ STEP(x)++; POS_X(x)[1] = 0; COUNT(x)[0] = 0; }
    if(COUNT(x)[0]){ COUNT(x)[0]--; return 1; }
    w[0xb5] = POS_X(x)[1] | 15;
    POS_X(x)[1] = (uint8_t)(POS_X(x)[1] + 0x10);
    COUNT(x)[0] = 0x10;
    return 1;
}
/* As cartas de Setzer: voltam de lado, balancam e abrem uma a uma. */
static void card_edge(uint8_t *w, const uint8_t *rom){
    uint8_t x = w[0x2d];
    STEP(x)++;
    wr16(SPEED_X(x), 0x40);
    mg_c3_anim_start(w, rom, art(w, x, 0xcff473));
}
static void card_shake(uint8_t *w, const uint8_t *rom){
    uint8_t x = w[0x2d], v = rom[0x0ff55e + (OWN(x) & 15)];
    POS_Y(x)[1] = (uint8_t)(POS_Y(x)[1] + v);
    w[0xe0] = v & 0x80 ? (uint8_t)(0u - v) : v;
}
static unsigned task_card(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    switch(step){
    case 0:
        STEP(x)++;
        wr16(COUNT(x), 0x168);
        POS_Y(x)[1] = 0x64;
        FLIP(x) = 1;
        mg_c3_anim_start(w, rom, art(w, x, 0xcff458));
        /* fall through */
    case 2:
        if(!rd16(COUNT(x))){ STEP(x)++; COUNT(x)[0] = 0x10; mg_c3_anim_start(w, rom, art(w, x, 0xcff47c)); }
        break;
    case 4:
        if(!rd16(COUNT(x))){ STEP(x)++; COUNT(x)[0] = 0x3c; }
        tick(w);
        card_shake(w, rom);
        mg_c3_object_move(w, rom);
        OWN(x)++;
        return 1;
    case 6: if(!rd16(COUNT(x))){ card_edge(w, rom); wr16(COUNT(x), 0x12c); } break;
    case 10:
        card_edge(w, rom);
        POS_Y(x)[1] = 0x70;
        FLIP(x) = 1;
        /* fall through */
    case 12:
        if(!rd16(COUNT(x))){
            STEP(x)++;
            wr16(SPEED_X(x), 0);
            mg_c3_anim_start(w, rom, art(w, x, 0xcf0000u | rd16(NEXT(x))));
        }
        break;
    default: mg_c3_object_move(w, rom); return 1;                          /* 8 e 14: ficam na mesa */
    }
    tick(w);
    mg_c3_object_move(w, rom);
    return 1;
}
/* Tres moedas, ou quatro ossos, um a cada oito quadros, da direita para a esquerda. */
static unsigned task_row(uint8_t *w, unsigned step, unsigned first, unsigned many, unsigned anim, unsigned py){
    uint8_t x = w[0x2d];
    if(!step){ STEP(x)++; wr16(COUNT(x), 0x168); w[SLOPE] = (uint8_t)first; w[0xc9] = (uint8_t)many; }
    if(!w[0xc9]) return 0;
    if(!rd16(COUNT(x))){
        COUNT(x)[0] = 8;
        place(w, art(w, mg_c3_task_add(w, 2, T_ONCE), anim), w[SLOPE], py);
        w[SLOPE] = (uint8_t)(w[SLOPE] - 4);
        w[0xc9]--;
    }
    tick(w);
    return 1;
}
static unsigned task_once(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ STEP(x)++; FLIP(x) = 1; mg_c3_anim_start(w, rom, x); }
    if(FRAME_LEFT(x) == 0xfe) return 0;
    mg_c3_object_move(w, rom);
    return 1;
}
static unsigned task_roll(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    if(!step){ wr16(SPEED_X(x), 0x80); COUNT(x)[0] = 0xc8; place(w, art(w, x, 0xd8ec93), 0x10, 0x64); open_task(w, rom); }
    if(!COUNT(x)[0]) SPEED_X(x)[0] = 0;
    COUNT(x)[0]--;
    mg_c3_object_move(w, rom);
    return 1;
}
/* Um retangulo de blocos copiado para o mapa da tela, somando $60. */
void mg_c3_tiles_copy(uint8_t *w, uint16_t from, uint16_t to){
    unsigned x, y, wide = rd16(w + 0xe0), high = rd16(w + 0xe2), more = rd16(w + 0x60);
    ptr(w + 0xe7, 0x7f0000u | from);
    ptr(w + 0xeb, 0x7e0000u | to);
    for(x = 0; x < high; x++){
        for(y = 0; y < wide; y += 2) wr16(w + ((rd16(w + 0xeb) + y) & 0x1ffff), rd16(w + 0x10000 + ((rd16(w + 0xe7) + y) & 0xffff)) + more);
        add16(w + 0xe7, 0x40);
        add16(w + 0xeb, 0x40);
    }
}
static unsigned task_tiles(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d];
    const uint8_t *list;
    if(!step){ open_task(w, rom); return 1; }
    if(step == 2 && w[0x99]){ w[0x99] = 0; STEP(x)++; mg_c3_anim_start(w, rom, art(w, x, 0xc28b54)); }
    mg_c3_anim_step(w, rom);
    memcpy(w + 0xe7, far_at(w, rom, w + 0xeb, w[0x36c9 + x]), 2);
    w[0xe9] = BANK(x);
    list = far_at(w, rom, w + 0xe7, 0);
    memcpy(w + 0xe0, list, 4);
    mg_c3_tiles_copy(w, (uint16_t)rd16(list + 4), (uint16_t)rd16(list + 6));
    return 1;
}
unsigned mg_c3_task_ending(uint8_t *w, const uint8_t *rom, uint16_t handler, uint8_t step){
    unsigned i;
    for(i = 0; CREDIT_TASKS[i].task; i++) if(CREDIT_TASKS[i].task == handler) return task_credits(w, rom, CREDIT_TASKS[i].signs);
    switch(handler){
    case T_FIRST_FLIGHT: return task_first_flight(w, step);
    case T_DRIFT_STOP: return task_drift_stop(w, rom, step);
    case T_HAZE_LEFT: if(!(w[FRAMES] & 1)) add16(w + 0x39, 0xffff); return 1;
    case T_HAZE_RIGHT: if(!(w[FRAMES] & 1)) add16(w + 0x39, 1); return 1;
    case T_SWAY: return task_sway(w, rom, step);
    case T_SWOOP: return task_swoop(w, rom, step);
    case T_CIRCLE: return task_circle(w, rom, step);
    case T_BIRD: return task_bird(w, rom, step);
    case T_SINK: return task_sink(w);
    case T_SPLASH: return task_splash(w, rom, step);
    case T_LAMP: return task_lamp(w);
    case T_FLICKER: return task_flicker(w);
    case T_CLIMB: return task_climb(w);
    case T_TITLE_RISE: return task_title_rise(w);
    case T_LIGHT_UP: return task_light_up(w, step);
    case T_LIGHT_DOWN: return task_light_down(w, step);
    case T_PILOT: return task_pilot(w, rom, step);
    case T_STEER: return task_steer(w, rom);
    case T_CREDIT: return task_credit(w, rom, step);
    case T_PASSING: return task_passing(w, rom, step);
    case T_MOVING: return task_moving(w, rom, step);
    case T_NAME: return task_name(w, rom, step);
    case T_PAN: return task_pan(w);
    case T_THIRD_COLOR: return task_third_color(w, step);
    case T_MOSAIC: return task_mosaic(w, step);
    case T_CARD: return task_card(w, rom, step);
    case T_COINS: return task_row(w, step, 0xe4, 3, 0xcff5b4, 0x68);
    case T_BONES: return task_row(w, step, 0xc8, 4, 0xcff5fa, 0x60);
    case T_ONCE: return task_once(w, rom, step);
    case T_ROLL: return task_roll(w, rom, step);
    case T_TILES: return task_tiles(w, rom, step);
    default: return 0;
    }
}

/* ---- os estados do voo ---- */
static int waiting(const uint8_t *w){ return rd16(w + TIMER) != 0; }
static void go(uint8_t *w, unsigned state, unsigned frames){ w[STATE] = (uint8_t)state; wr16(w + TIMER, frames); }
static void next(uint8_t *w, unsigned frames){ go(w, w[STATE] + 1u, frames); }
static void light_up(uint8_t *w){ mg_c3_task_add(w, 0, T_LIGHT_UP); }
static void shown(uint8_t *w, unsigned state, unsigned frames){ go(w, state, frames); light_up(w); }
static void credits_start(uint8_t *w, unsigned kind){ wr16(w + CREDITS, 0); mg_c3_task_add(w, 2, (uint16_t)kind); }
static void pilot(uint8_t *w, unsigned list){ art(w, mg_c3_task_add(w, 1, T_PILOT), 0xc20000u | list); }
static void steer(uint8_t *w){ mg_c3_task_add(w, 0, T_STEER); }
static void blend_add(void){ mg_hw_out(0x2131, 1); }
static uint8_t drifting(uint8_t *w, uint8_t x, unsigned anim){           /* um pedaco de nuvem que passa */
    wr16(ANIM(x), anim);
    wr16(SPEED_X(x), 0xffc0);
    wr16(SPEED_Y(x), 0xffe0);
    wr16(COUNT(x), 0x400);
    return x;
}
static void cliff_view(uint8_t *w, const uint8_t *rom){                    /* chao so na metade de baixo, com neblina */
    camera_reset(w);
    mg_c3_airship_art(w, rom);
    hdma_mode(w);
    credits_dark(w, rom);
    colors(w, rom, PAL(0), 0xc2953c);
    hdma_haze(w);
    hdma_blend(w);
}
static void flock(uint8_t *w, const uint8_t *rom, unsigned list){          /* seis enfeites que balancam */
    unsigned i;
    for(i = 0; i < 6; i++, list += 4){
        uint8_t x = mg_c3_task_add(w, 2, T_SWAY);
        memcpy(ANIM(x), rom + list, 2);
        SPEED_X(x)[1] = rom[list + 2];
        POS_Y(x)[1] = rom[list + 3];
    }
}
static uint8_t splash(uint8_t *w, unsigned anim, unsigned px, unsigned py){
    uint8_t x = art(w, mg_c3_task_add(w, 2, T_SPLASH), anim);
    POS_X(x)[1] = (uint8_t)px;
    SPEED_Y(x)[1] = (uint8_t)py;
    return x;
}
static void state_dark(uint8_t *w){ if(!waiting(w)){ go(w, 1, 15); mg_c3_task_add(w, 0, T_LIGHT_DOWN); } }
static void state_over(uint8_t *w){ if(!waiting(w)) w[STATE] = 0xff; }
static void state_first(uint8_t *w, const uint8_t *rom){
    w[0xb4] = 1;
    mg_d4_video_mode7();
    mg_c3_scenery_first(w, rom);
    camera_reset(w);
    mg_d4_ending_floor(w);
    wr16(w + 0x8e, 0x10);
    wr16(w + 0xb68d, 0xfff1);
    wr16(w + 0xb68f, 0x2e);
    wr16(w + 0xb695, 0x71);
    wr16(w + 0xb697, 0x8d);
    wr16(w + FLY_X, 0x100);
    wr16(w + FLY_Y, 0x311);
    wr16(w + BACK_X, 0x80);
    wr16(w + BACK_Y, 0x291);
    camera(w, rom, 0x5e, 0x2f00);
    wr16(w + CREDITS, 0);
    texts(w, rom, 0x9dc0, 4, 0x9c44, 8);
    mg_c3_task_add(w, 2, 0xd7b9);
    mg_c3_task_add(w, 2, T_FIRST_FLIGHT);
    mg_c3_task_add(w, 0, T_FLICKER);
    credits_dark(w, rom);
    colors_floor(w, rom);
    colors_sky(w, rom);
    shown(w, 3, 0x21c);
}
static void state_clouds(uint8_t *w, const uint8_t *rom){
    w[0xb4] = 1;
    mg_d4_video_mode7();
    mg_c3_scenery_clouds(w, rom);
    camera_reset(w);
    mg_d4_floor(w);
    colors_ship(w, rom);
    credits_dark(w, rom);
    colors_floor(w, rom);
    pilot(w, 0x8a70);
    texts(w, rom, 0x9dc4, 0x28, 0x9c4c, 0x60);
    credits_start(w, 0xd7cb);
    steer(w);
    shown(w, w[STATE] + 1u, 0x3c0);
}
static void state_clouds_pass(uint8_t *w){
    uint8_t x;
    if(waiting(w)) return;
    next(w, 0x870);
    x = passing(w);
    place(w, art(w, drifting(w, x, 0x8cdc), 0xc28cdc), 0xf8, 0xa0);
    x = mg_c3_task_add(w, 3, T_PASSING);
    place(w, art(w, drifting(w, x, 0x8cf0), 0xc28cf0), 0xf8, 0xb0);
}
static void state_clouds_end(uint8_t *w){ if(!waiting(w)){ go(w, 3, 0x78); fade(w, 2, PAL(3), 0xc310d4); } }
static void turning_view(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    mg_c3_scenery_clouds(w, rom);
    camera_reset(w);
    mg_d4_floor(w);
    colors_ship(w, rom);
    credits_dark(w, rom);
    camera(w, rom, 0x200, 0xf000);
    colors_floor(w, rom);
    steer(w);
}
static void state_turn(uint8_t *w, const uint8_t *rom){ turning_view(w, rom); pilot(w, 0x8b3c); shown(w, w[STATE] + 1u, 0xf0); }
static void state_turn_far(uint8_t *w, const uint8_t *rom){ turning_view(w, rom); camera(w, rom, 0x8000, 0x8000); pilot(w, 0x8b42); shown(w, 3, 0x78); }
static void state_sea(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    blend_add();
    mg_c3_scenery_sea(w, rom);
    camera_reset(w);
    mg_d4_floor(w);
    wr16(w + NEAR, 0x1000);
    credits_dark(w, rom);
    colors_floor(w, rom);
    colors_ship(w, rom);
    pilot(w, 0x8ad9);
    {
        unsigned i, list = 0x0ff7b5;
        for(i = 0; i < 6; i++, list += 4){
            uint8_t x = mg_c3_task_add(w, 2, T_SWAY);
            memcpy(ANIM(x), rom + list, 2);
            SPEED_X(x)[1] = rom[list + 2];
            POS_Y(x)[1] = rom[list + 3];
            FLIP(x) = 1;
        }
    }
    texts(w, rom, 0x9dec, 0x18, 0x9cac, 0x40);
    credits_start(w, 0xd819);
    steer(w);
    shown(w, w[STATE] + 1u, 0x438);
}
static void state_sea_ship(uint8_t *w){
    uint8_t x;
    if(waiting(w)) return;
    x = object(w, T_MOVING, 0xcff809, 0xf8, 0x50);
    wr16(SPEED_X(x), 0xffc0);
    x = mg_c3_task_add(w, 1, T_DRIFT_STOP);
    place(w, art(w, x, 0xcff7fd), 0xf8, 0x50);
    wr16(SPEED_X(x), 0xffc0);
    go(w, 0, 0x2d0);
}
static void state_swoop(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    blend_add();
    mg_c3_scenery_world(w, rom);
    cliff_view(w, rom);
    colors_ship(w, rom);
    wr16(w + 0x3b, 0x28);
    wr16(w + PAN, 0xff6d);
    camera(w, rom, 0x34c, 0xfd00);
    flock(w, rom, 0x0ff7cd);
    place(w, art(w, mg_c3_task_add(w, 2, T_SWOOP), 0xc28bb1), 0x78, 0x58);
    object(w, T_MOVING, 0xc28bec, 0x80, 0x80);
    colors_floor(w, rom);
    texts(w, rom, 0x9e04, 0x20, 0x9cec, 0x64);
    credits_start(w, 0xd849);
    pilot(w, 0x8b36);
    mg_c3_task_add(w, 3, T_HAZE_LEFT);
    steer(w);
    shown(w, w[STATE] + 1u, 0x4b0);
}
static void state_swoop_circle(uint8_t *w){ if(!waiting(w)){ go(w, 3, 0x708); mg_c3_task_add(w, 1, T_CIRCLE); } }
static void state_birds(uint8_t *w, const uint8_t *rom){
    uint8_t x;
    mg_d4_video_mode7();
    blend_add();
    mg_c3_scenery_ruined(w, rom);
    cliff_view(w, rom);
    colors_ship(w, rom);
    wr16(w + 0x3b, 0x28);
    wr16(w + PAN, 0xffcd);
    camera(w, rom, 0x30b, 0xf000);
    colors_floor(w, rom);
    flock(w, rom, 0x0ff7e5);
    x = splash(w, 0xc28c25, 0x78, 0x58);
    (void)x;
    pilot(w, 0x8b39);
    texts(w, rom, 0x9e24, 0x24, 0x9d50, 0x70);
    credits_start(w, 0xd897);
    mg_c3_task_add(w, 3, T_HAZE_RIGHT);
    steer(w);
    shown(w, w[STATE] + 1u, 0x4b0);
}
static void state_birds_fly(uint8_t *w){
    static const uint8_t from[4][2] = {{0, 0x50}, {0x18, 0x40}, {0x40, 0x68}, {0x10, 0x48}};
    unsigned i;
    if(waiting(w)) return;
    go(w, 3, 0x708);
    for(i = 0; i < 4; i++) place(w, mg_c3_task_add(w, 2, T_BIRD), from[i][0], from[i][1]);
}
static void state_long(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    blend_add();
    mg_c3_scenery_ruined(w, rom);
    camera_reset(w);
    mg_d4_floor(w);
    wr16(w + NEAR, 0x1800);
    mg_c3_view_build(w, rom);
    credits_dark(w, rom);
    colors_floor(w, rom);
    pilot(w, 0x8afa);
    texts(w, rom, 0x9e48, 0xe4, 0, 0);
    credits_start(w, 0xd8e5);
    steer(w);
    shown(w, 3, 0xe10);
}
static void state_landing(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    mg_c3_scenery_ruined(w, rom);
    clouds_map(w, rom);
    cliff_view(w, rom);
    camera(w, rom, 0x2dc, 0x100);
    wr16(w + 0x3b, 0x10);
    credits_dark(w, rom);
    colors_ship(w, rom);
    colors_floor(w, rom);
    texts(w, rom, 0x9f2c, 0x6c, 0, 0);
    credits_start(w, 0xd933);
    mg_c3_task_add(w, 0, T_SINK);
    splash(w, 0xc28d3e, 0x44, 0x14);
    splash(w, 0xc28d91, 0xac, 0x14);
    splash(w, 0xc28d3e, 0x60, 0xe8);
    splash(w, 0xc28d91, 0x90, 0xe8);
    splash(w, 0xc28c60, 0x48, 0xf8);
    shown(w, 3, 0x8ac);
}
static void state_above(uint8_t *w, const uint8_t *rom){
    mg_d4_video_mode7();
    blend_add();
    mg_hw_out(0x211a, 0x80);
    mg_c3_scenery_above(w, rom);
    camera_reset(w);
    mg_d4_name_brightness(w);
    colors(w, rom, PAL(12), 0xc29754);
    colors(w, rom, PAL(13), 0xc2974c);
    colors_floor(w, rom);
    colors_sky(w, rom);
    wr16(w + 0xbb, 1);
    wr16(w + 0xc1, 1);
    wr16(w + FLY_X, 8);
    wr16(w + FLY_Y, 0x18);
    wr16(w + BACK_X, 0xffd8);
    wr16(w + BACK_Y, 0xffd0);
    mg_c3_task_add(w, 0, T_CLIMB);
    next(w, 0x96);
    mg_c3_task_add(w, 0, T_LAMP);
    light_up(w);
}

/* ---- os estados de cada personagem ---- */
static void dark_words(uint8_t *w){ fade(w, 4, PAL(1), BLACK); fade(w, 4, PAL(2), BLACK); }
static void dark_name(uint8_t *w){ fade(w, 4, PAL(0), BLACK); }
static void dark_line(uint8_t *w){ fade(w, 4, PAL(8), BLACK); }
static void dark_all(uint8_t *w){ fade(w, 4, PAL(5), BLACK); fade(w, 4, PAL(6), BLACK); dark_words(w); }
static void dark_object(uint8_t *w){ fade(w, 4, PAL(12), BLACK); }
static void lit_scene(uint8_t *w){ fade(w, 2, PAL(1), 0xc2967c); fade(w, 2, PAL(2), 0xc2969c); fade(w, 2, PAL(5), 0xc296dc); fade(w, 2, PAL(6), 0xc296fc); }
static void lit_name(uint8_t *w){ fade(w, 4, PAL(0), 0xc29754); fade(w, 4, PAL(9), 0xc29754); }
static void lit_actor(uint8_t *w){ fade(w, 4, PAL(8), 0xc29754); }
static void lit_object(uint8_t *w){ fade(w, 2, PAL(12), 0xc29774); }
static void lit_object_slow(uint8_t *w){ fade(w, 1, PAL(12), 0xc2955c); }
static void actor_time(uint8_t *w){                                        /* o nome de batismo sai e entra quem o interpreta */
    wr16(w + CREDITS, 0);
    wr16(w + 0x64, 0xf0);
    mg_c3_task_add(w, 0, T_TITLE_RISE);
    dark_name(w);
    fade(w, 4, PAL(9), BLACK);
    lit_actor(w);
}
static uint8_t pan_for(uint8_t *w, unsigned frames){
    uint8_t x;
    wr16(w + 0xf3, frames);
    x = mg_c3_task_add(w, 0, T_PAN);
    memcpy(COUNT(x), w + 0xf3, 2);
    return x;
}
/* O nome que o jogador deu, no meio da linha. */
static void name_center(uint8_t *w, const uint8_t *rom){
    unsigned x, wide = 0;
    for(x = 0; x < 6 && w[0x9e89 + x] != 0xff; x++) wide = (wide + rom[0x048fc0 + (uint8_t)(w[0x9e89 + x] - 0x60)]) & 0xff;
    wr16(w + 0xe0, wide >> 1);
    wr16(w + 0x3d, (wide >> 1) - 0x80);
}
void mg_c3_ending_name(uint8_t *w, const uint8_t *rom){
    unsigned y, at;
    for(y = 0; y < 0x10; y++){
        wr16(w + 0xeb, y);
        at = rd16(rom + 0x036969 + 2 * y);
        if(w[at] == w[WHO]) break;
        add16(w + 0xe7, 0x25);
    }
    if(y < 0x10) memcpy(w + 0x9e89, w + at + 2, 6); else memset(w + 0x9e89, 0xbf, 6);
    name_center(w, rom);
    mg_c3_word_tiles(w);
    mg_c3_glyph_word(w, rom);
}
static uint8_t name_part(uint8_t *w, unsigned anim, unsigned px){ return place(w, art(w, mg_c3_task_add(w, 1, T_NAME), anim), px, 0xd0); }
/* Os dois letreiros do personagem, um de cada lado. */
static void names_add(uint8_t *w, const uint8_t *rom){
    const uint8_t *list;
    w[0xe0] = (uint8_t)(4 * w[WHO]);
    list = rom + 0x028de4 + (uint8_t)(6 * w[WHO]);
    memcpy(w + 0x4d, list, 2);
    memcpy(w + 0x4f, list + 3, 2);
    w[0x53] = list[2];
    w[0x54] = list[5];
    name_part(w, 0xc20000u | rd16(list), list[2]);
    name_part(w, 0xc20000u | rd16(list + 3), list[5]);
}
static void star_add(uint8_t *w){                                          /* a linha que pisca entre os nomes */
    uint8_t x = object(w, T_PASSING, 0xc28e38, 0x79, 0xc0);
    wr16(COUNT(x), 0x258);
}
/* Os desenhos comuns: letras, cenario em camadas e os dois mapas. */
static void stage_art(uint8_t *w, const uint8_t *rom){
    unpack(w, rom, 0xc4ba00);
    letters_from(w, rom, 0x7ec000, 0x900, 0x7000);
    unpack(w, rom, 0xc4c008);
    words_copy(w, 0x7ef8a0, 0x7e3849, 0x780);
    words_copy(w, 0x7ef8a0, 0x7e4049, 0x780);
    send_from(w, rom, 0x7ec000, 0x1f60, 0x3000);
    send_from(w, rom, 0x7edf60, 0xb40, 0x4000);
    send_from(w, rom, 0x7eeaa0, 0xe00, 0x5000);
    send_from(w, rom, 0x7f0448, 0x780, 0x1000);
}
static void stage(uint8_t *w, const uint8_t *rom, unsigned who){
    static const uint8_t black[8] = {0, 1, 2, 5, 6, 8, 9, 12};
    unsigned i;
    w[WHO] = (uint8_t)who;
    mg_d4_video_title();
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x2000);
    for(i = 0; i < 8; i++) colors(w, rom, PAL(black[i]), BLACK);
    stage_art(w, rom);
}
static void stage_open(uint8_t *w){
    mg_c3_queue_second(w, 0x1800, 0x7849, 0x800);
    mg_c3_queue_main(w, 0, 0x3849, 0x1000);
    w[STATE]++;
    w[LIGHT] = 1;
    mg_c3_frame_wait(w);
    w[LIGHT] = 15;
}
static void stage_start(uint8_t *w, const uint8_t *rom, unsigned frames){
    wr16(w + TIMER, frames);
    w[0x47] = 0;
    star_add(w);
    w[0x29] = 0x2c;
    mg_c3_ending_name(w, rom);
    w[0x45] &= 0xfe;
    mg_c3_send_second(w);
    w[0x45] |= 1;
    names_add(w, rom);
    stage_open(w);
}
/* O objeto de cada um: pecas soltas ou um pedaco do mapa de blocos. */
static void piece_art(uint8_t *w, const uint8_t *rom){ unpack(w, rom, 0xc4f6fb); send_from(w, rom, 0x7ec000, 0xdf0, 0x6000); }
static void sword_unpack(uint8_t *w, const uint8_t *rom){ unpack(w, rom, 0xd99d4b); ptr(w + 0xe7, 0x7ec000); wr16(w + 0xeb, 0x800); wr16(w + 0xed, 0); }
static void piece_tiles(uint8_t *w, unsigned wide, unsigned high, unsigned from, unsigned to){ wr16(w + 0xe0, wide); wr16(w + 0xe2, high); mg_c3_tiles_copy(w, (uint16_t)from, (uint16_t)to); }
static uint8_t still(uint8_t *w, unsigned anim, unsigned px, unsigned py){ uint8_t x = object(w, T_MOVING, anim, px, py); FLIP(x) = 1; return x; }
static uint8_t card(uint8_t *w){ return mg_c3_task_add(w, 2, T_CARD); }
static void cards_back(uint8_t *w){                                       /* as quatro que ja estao na mesa e as que viram */
    static const uint8_t px[4] = {0xba, 0xc6, 0xd1, 0xdc};
    unsigned i;
    still(w, 0xcff515, 0xe0, 0x6f);
    for(i = 0; i < 4; i++) POS_X(card(w))[1] = px[i];
}
static void cards_open(uint8_t *w){
    static const uint8_t px[4] = {0x3a, 0x2e, 0x21, 0x14};
    unsigned i;
    for(i = 0; i < 4; i++){
        uint8_t x = card(w);
        STEP(x) = 5;
        POS_X(x)[1] = px[i];
        wr16(COUNT(x), 0x1a4 + 0x14 * i);
        wr16(NEXT(x), 0xf47f + 6 * i);
    }
}
static void snow(uint8_t *w){
    static const struct { uint8_t px, py, wait; uint16_t down, side; } FLAKES[4] = {{0x50, 0, 0, 0x80, 0x20}, {0x48, 0xc0, 4, 0x60, 0x40}, {0x98, 0x10, 12, 0x80, 0xffe0}, {0xd0, 0x80, 0x12, 0x80, 0xa0}};
    unsigned i;
    for(i = 0; i < 4; i++){
        uint8_t x = art(w, mg_c3_task_add(w, 0, T_MOVING), 0xc292fa);
        POS_X(x)[1] = FLAKES[i].px;
        if(i){ POS_Y(x)[1] = FLAKES[i].py; FRAME_LEFT(x) = FLAKES[i].wait; }   /* o original esquece a altura do primeiro */
        wr16(SPEED_Y(x), FLAKES[i].down);
        wr16(SPEED_X(x), FLAKES[i].side);
    }
}
static void moving_tiles(uint8_t *w, unsigned list){
    wr16(w + 0x60, 0);
    w[0x99] = 0;
    art(w, mg_c3_task_add(w, 1, T_TILES), 0xc20000u | list);
}
static void room_tiles(uint8_t *w){ piece_tiles(w, 0x1c, 6, 0xbc8, 0x3ad9); }

/* Passos que as cenas repetem: aparece o nome, aparece quem o interpreta, e tudo escurece. */
static void state_name(uint8_t *w){ if(!waiting(w)){ w[STATE]++; lit_name(w); wr16(w + TIMER, 0xf0); } }
static void state_actor(uint8_t *w, unsigned frames){ if(!waiting(w)){ w[STATE]++; actor_time(w); wr16(w + TIMER, frames); } }
static void state_leave(uint8_t *w, int pan){
    if(waiting(w)) return;
    go(w, 0x38, 0x78);
    dark_all(w);
    dark_object(w);
    if(pan) pan_for(w, 0xb4);
}
/* Dois personagens dividem uma cena: entra o segundo. */
static void state_second(uint8_t *w, const uint8_t *rom, unsigned who){
    if(waiting(w)) return;
    wr16(w + 0x3f, 0);
    w[WHO] = (uint8_t)who;
    star_add(w);
    dark_line(w);
    mg_c3_ending_name(w, rom);
    lit_name(w);
    next(w, 0x78);
}
static void state_names_off(uint8_t *w){ if(!waiting(w)){ w[0x47] = 1; next(w, 0xb4); } }
static void state_names_again(uint8_t *w, const uint8_t *rom, unsigned state){
    if(waiting(w)) return;
    go(w, state, 0xb4);
    w[0x47] = 0;
    wr16(w + 0x85, 0x14);
    names_add(w, rom);
    actor_time(w);
}
static void state_wait(uint8_t *w, unsigned frames){ if(!waiting(w)) next(w, frames); }
static void state_line_off(uint8_t *w){ if(!waiting(w)){ go(w, 1, 0x78); dark_line(w); } }

/* Os desenhos e os objetos de cada cena, pelo numero de quem aparece. */
static void scene_open(uint8_t *w, const uint8_t *rom, unsigned who){
    stage(w, rom, who);
    switch(who){
    case 3: unpack(w, rom, 0xc4f477); send_from(w, rom, 0x7ec000, 0x380, 0x6000); break;
    case 4: sword_unpack(w, rom); send_words(w, rom, 0x6000); break;
    case 11: unpack(w, rom, 0xd9a4e5); letters_from(w, rom, 0x7ec000, 0xc0, 0x6000); break;
    case 1: case 7: break;
    default: piece_art(w, rom);
    }
    if(who == 13){ sword_unpack(w, rom); send_words(w, rom, 0x6800); }
    switch(who){
    case 0: piece_tiles(w, 14, 5, 0x220, 0x3b35); break;
    case 1: piece_tiles(w, 0x18, 6, 0x274, 0x3b69); break;
    case 2: piece_tiles(w, 0x26, 2, 0x3e0, 0x3ba1); break;
    case 7: room_tiles(w); break;
    case 8: piece_tiles(w, 0x14, 2, 0x360, 0x3bf3); break;
    case 10: piece_tiles(w, 14, 8, 0x20, 0x3a77); break;
    case 11: piece_tiles(w, 12, 7, 0x4a, 0x3ab7); break;
    case 12: piece_tiles(w, 0x1c, 9, 0x2e, 0x3a2d); break;
    case 13: piece_tiles(w, 10, 5, 0x56, 0x3b37); break;
    default: break;
    }
    lit_scene(w);
    switch(who){
    case 0: case 2: case 8: lit_object_slow(w); break;
    case 3: case 4: case 10: case 11: case 13: lit_object(w); break;
    case 9: colors(w, rom, PAL(10), BLACK); fade(w, 2, PAL(10), 0xc29774); break;
    default: break;
    }
    if(who == 2) wr16(w + BACK_X, 0xffb8);
    if(who == 2 || who == 9 || who == 12) pan_for(w, 0x4b0); else if(who != 4 && who != 7) pan_for(w, 0x138);
    switch(who){
    case 1: wr16(w + BACK_X, 0xffe0); break;
    case 2: mg_c3_task_add(w, 0, T_BONES); break;
    case 3: still(w, 0xc29497, 0xc0, 0x57); break;
    case 4: mg_c3_task_add(w, 2, T_ROLL); break;
    case 7: moving_tiles(w, 0x8b72); break;
    case 8: mg_c3_task_add(w, 0, T_COINS); break;
    case 9: snow(w); break;
    case 10: cards_back(w); break;
    case 12: still(w, 0xcff450, 0xc8, 0x61); mg_c3_task_add(w, 2, T_THIRD_COLOR); break;
    case 13: still(w, 0xcff56e, 0xc4, 0x4f); cards_open(w); break;
    default: break;
    }
    stage_start(w, rom, 0x78);
}
/* Os dois quadros sem personagem: aqui `$28` recebe o dobro do estado, sem uso. */
static void state_room(uint8_t *w, const uint8_t *rom){
    stage(w, rom, 2u * w[STATE]);
    room_tiles(w);
    lit_scene(w);
    wr16(w + TIMER, 0x2d0);
    stage_open(w);
}
static void state_room_words(uint8_t *w, const uint8_t *rom){
    stage(w, rom, 2u * w[STATE]);
    room_tiles(w);
    lit_scene(w);
    moving_tiles(w, 0x8b45);
    wr16(w + TIMER, 0xb4);
    w[0x47] = 0;
    name_part(w, 0xcff8ab, 0x68);
    stage_open(w);
}
static void state_room_out(uint8_t *w, int pan){
    if(waiting(w)) return;
    go(w, 0x38, 0x78);
    mg_c3_task_add(w, 0, T_MOSAIC);
    dark_all(w);
    if(pan) pan_for(w, 0xb4);
}
static void scenes(uint8_t *w, const uint8_t *rom){
    switch(w[STATE]){
    case 0x28: scene_open(w, rom, 3); break;
    case 0x32: scene_open(w, rom, 2); break;
    case 0x3c: scene_open(w, rom, 10); break;
    case 0x40: scene_open(w, rom, 4); break;
    case 0x46: scene_open(w, rom, 12); break;
    case 0x50: scene_open(w, rom, 11); break;
    case 0x5a: scene_open(w, rom, 0); break;
    case 0x64: scene_open(w, rom, 1); break;
    case 0x6e: scene_open(w, rom, 8); break;
    case 0x78: scene_open(w, rom, 7); break;
    case 0x82: scene_open(w, rom, 9); break;
    case 0x87: scene_open(w, rom, 13); break;
    case 0x29: case 0x33: case 0x3d: case 0x41: case 0x47: case 0x51: case 0x5b: case 0x65: case 0x6f: case 0x79: case 0x83: case 0x88: state_name(w); break;
    case 0x52: if(!waiting(w)) still(w, 0xcff647, 0xcb, 0x5f); state_actor(w, 0x168); break;
    case 0x5c: if(!waiting(w)) object(w, T_MOVING, 0xcff5b4, 0x80, 0x60); state_actor(w, 0x168); break;
    case 0x2a: case 0x34: case 0x3e: case 0x48: case 0x70: case 0x7a: case 0x84: case 0x89: state_actor(w, 0x168); break;
    case 0x42: case 0x66: state_actor(w, 0xf0); break;
    case 0x43: state_second(w, rom, 5); break;
    case 0x67: state_second(w, rom, 6); break;
    case 0x44: case 0x68: state_names_off(w); break;
    case 0x45: state_names_again(w, rom, 0x4f); break;
    case 0x69: state_names_again(w, rom, 0x6a); break;
    case 0x2b: case 0x3f: case 0x53: case 0x5d: case 0x6a: case 0x71: case 0x8a: state_leave(w, 1); break;
    case 0x35: case 0x49: case 0x4f: case 0x7b: state_leave(w, 0); break;
    case 0x38: state_line_off(w); break;
    case 0x2d: state_room(w, rom); break;
    case 0x2e: if(!waiting(w)){ next(w, 0x1e0); moving_tiles(w, 0x8b63); } break;
    case 0x2f: state_wait(w, 0x168); break;
    case 0x30: state_room_out(w, 1); break;
    case 0x4a: state_room_words(w, rom); break;
    case 0x4b: state_wait(w, 0xec); break;
    case 0x4c: if(!waiting(w)){ w[0x99] = 1; next(w, 0x16c); lit_actor(w); } break;
    case 0x4d: state_room_out(w, 0); break;
    case 0x85: if(!waiting(w)){ next(w, 0x78); dark_all(w); } break;
    case 0x86: if(!waiting(w)){ state_line_off(w); fade(w, 4, PAL(10), BLACK); } break;
    default: state_clouds(w, rom);                                         /* os numeros sem cena caem nas nuvens */
    }
}
void mg_c3_ending_state(uint8_t *w, const uint8_t *rom){
    switch(w[STATE]){
    case 0x00: state_dark(w); break;
    case 0x01: state_over(w); break;
    case 0x02: state_turn(w, rom); break;
    case 0x03: if(!waiting(w)) w[STATE] = 0; break;
    case 0x04: state_turn_far(w, rom); break;
    case 0x05: state_first(w, rom); break;
    case 0x0a: state_clouds_pass(w); break;
    case 0x0b: state_clouds_end(w); break;
    case 0x0c: state_sea(w, rom); break;
    case 0x0d: state_sea_ship(w); break;
    case 0x0e: case 0x0f: case 0x10: state_swoop(w, rom); break;
    case 0x11: state_swoop_circle(w); break;
    case 0x12: case 0x13: state_over(w); break;
    case 0x14: state_birds(w, rom); break;
    case 0x15: state_birds_fly(w); break;
    case 0x18: state_long(w, rom); break;
    case 0x19: case 0x1a: case 0x1b: case 0x1c: state_landing(w, rom); break;
    case 0x20: state_above(w, rom); break;
    case 0x21: if(!waiting(w)){ go(w, 0, 0x78); dark_words(w); dark_name(w); } break;
    /* 06 a 08, 16 e 17, 1D a 1F e 22 a 24 apontam para o meio de outras rotinas: nenhuma cena os usa. */
    case 0x06: case 0x07: case 0x08: case 0x16: case 0x17: case 0x1d: case 0x1e: case 0x1f: case 0x22: case 0x23: case 0x24: break;
    default: scenes(w, rom);
    }
}
static void video_off(void){ mg_hw_out(0x2100, 0x8f); mg_hw_out(0x4200, 0); mg_hw_out(0x420b, 0); mg_hw_out(0x420c, 0); }
/* Uma cena do fim (C3:0012): o numero dela esta em `$0201`. */
void mg_c3_ending(uint8_t *w, const uint8_t *rom){
    unsigned i;
    wr16(w, 0);
    mg_c3_vectors(w);
    mg_c3_variables(w);
    wr16(w + 0x85, 0x12c);
    w[0xb4] = 0;
    memset(w + 0x16, 0, 3);
    memset(w + 0x1b, 0, 5);
    wr16(w + 0x19, 1);
    wr16(w + 0x12, 1);
    wr16(w + 0x14, 0x7fff);
    video_off();
    /* O console leva este tempo carregando a cena, no escuro; sem ele a musica do fim se atrasa das cenas. */
    for(i = w[0x201] < 0x28 ? 84 : 37; i; i--) mg_hw_wait();
    mg_d4_video_menu();
    mg_c3_pad_reset(w);
    mg_c3_tasks_reset(w);
    mg_hw_out16(0x2116, 0);
    for(i = 0; i < 0x8000; i++) mg_hw_out16(0x2118, 0);
    mg_d4_buffer_keep(w);
    for(w[STATE] = w[0x201]; w[STATE] != 0xff;){
        mg_c3_ending_state(w, rom);
        mg_c3_tasks_run(w, rom);
        mg_c3_frame_wait(w);
    }
    mg_d4_buffer_restore(w);
    video_off();
}

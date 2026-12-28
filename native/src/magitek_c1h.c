/* Batalha na tela (banco C1), oitava parte: o que se prepara antes de a luta
 * aparecer. Cenario, inimigos, aliados, tabelas das janelas que abrem e fecham,
 * e o que os cursores lembram da luta anterior. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define E7(a) (0x270000u + (a))
#define NONE 0xff
#define ART 0x1c400u                                                       /* 7F:C400, onde os desenhos se abrem */
#define CANVAS 0xae3f

/* ---- cenario ---- */
/* Aponta $F3 para o desenho `n` da tabela de enderecos de tres bytes. */
static void art_find(uint8_t *w, const uint8_t *rom, unsigned at, unsigned n){ memcpy(w + at, rom + E7(0x1650) + (3 * n & 0xff), 3); }
static void map_find(uint8_t *w, const uint8_t *rom, unsigned n){
    memcpy(w + 0xf3, rom + E7(0x1848) + (2 * n & 0xff), 2);
    w[0xf5] = 0xe7;
}
/* Desenhos do cenario: compactados, menos os que moram antes do banco E7. */
void mg_c1_ground_art(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){
    unsigned v = rom[E7(from)], size;
    if(v == NONE) return;
    art_find(w, rom, 0xf3, v & 0x7f);
    if(w[0xf5] < 0xe7) memcpy(w + ART, rom + ((rd16(w + 0xf3) | (unsigned)w[0xf5] << 16) & 0x3fffff), 0x2000);
    w[0xe9f4] = 0x7f;
    wr16(w + 0xe9f2, 0xc400);
    if(w[0xf5] >= 0xe7){
        mg_c1_unpack_target(w);
        mg_c2_unpack(w, rom);
    }
    size = v & 0x80 ? 0x2000 : 0x1000;
    if(w[0xe9dd]) size -= 0x20;                                            /* a ultima peca fica como estava */
    if(!w[0xe9dc]){
        wr16(w + 0x36, size);
        mg_c1_video_send(w, 0x7f, 0xc400, to);
        return;
    }
    wr16(w + 0x10, size);
    mg_c1_video_copy(w, rom, 0x7f, 0xc400, w[0xe9de] ? to + 0x2000 : to);
}
void mg_c1_ground_map(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){
    unsigned v = rom[E7(from)], i;
    if(v == NONE) return;
    map_find(w, rom, v);
    mg_c1_unpack_target(w);
    mg_c2_unpack(w, rom);
    if(w[0xe9de]){
        for(i = 1; i < 0x800; i += 2) w[ART + i] = (uint8_t)(w[ART + i] - 6);
        wr16(w + 0x10, 0x4c0);
        mg_c1_video_copy(w, rom, 0x7f, 0xc400, 0x65a0);
    }else if(!w[0xe9dc]){
        wr16(w + 0x36, 0x800);
        mg_c1_video_send(w, 0x7f, 0xc400, to);
    }else{
        wr16(w + 0x10, 0x800);
        mg_c1_video_copy(w, rom, 0x7f, 0xc400, to);
    }
}
/* O cenario $ECB8: tres grupos de desenhos, dois mapas e as cores. */
void mg_c1_ground_load(uint8_t *w, const uint8_t *rom){
    unsigned x, n, i;
    memset(w + 0xe9dc, 0, 3);
    w[0x22] = w[0xecb8];
    w[0x24] = 6;
    mg_c1_multiply(w);
    x = rd16(w + 0x26);
    mg_c1_ground_art(w, rom, x, 0x1000);
    mg_c1_ground_art(w, rom, x + 1, 0x1800);
    mg_c1_ground_art(w, rom, x + 2, 0x4800);
    mg_c1_ground_map(w, rom, x + 3, 0x6000);
    mg_c1_ground_map(w, rom, x + 4, 0x6400);
    n = rom[E7(x + 5)];
    w[0x6283] = n & 0x80;
    n = (n & 0x7f) << 5;
    wr16(w + 0x22, n);
    memcpy(w + 0x7ea0, rom + E7(0x0150) + 3 * n, 0x60);
    mg_hw_out16(0x2116, 0x57f0);
    for(i = 0; i < 0x10; i++) mg_hw_out16(0x2118, 0);
}

/* ---- inimigos ---- */
/* O inimigo 262 ocupa a tela com as pecas de dois cenarios. */
void mg_c1_foe_from_ground(uint8_t *w, const uint8_t *rom, unsigned at){
    unsigned x, v, from, i;
    if(rd16(w + 0x2001 + at) != 0x106) return;
    wr16(w + 0x26, 0x12c);
    map_find(w, rom, rom[E7(0x12f)]);
    mg_c1_unpack_target(w);
    mg_c2_unpack(w, rom);
    art_find(w, rom, 0xf3, rom[E7(0x12c)] & 0x7f);
    w[0x22] = rom[E7(0x12e)] & 0x7f;
    art_find(w, rom, 0xf6, w[0x22]);
    for(x = i = 0; x < 0x200; x += 2, i += 32){
        v = rd16(w + ART + x) & 0x1ff;
        from = v < 0x100 ? 0xf3 : 0xf6;
        if(v >= 0x100) v -= 0x180;
        memcpy(w + CANVAS + i, rom + (((rd16(w + from) | (unsigned)w[from + 2] << 16) + (32 * v & 0xffff)) & 0x3fffff), 32);
    }
    wr16(w + 0x10, i);
    wr16(w + 0x12, 0);
}
void mg_c1_foes_load(uint8_t *w, const uint8_t *rom){
    mg_c1_canvas_clear(w);
    memset(w + 0x8117, NONE, 0x18);
    for(w[0x8258] = 0; w[0x8258] != 6; w[0x8258]++){
        unsigned x = 2u * w[0x8258];
        if(w[0x2002 + x] == NONE) continue;
        mg_c1_foe_prepare(w, rom, w[0x8258]);
        mg_c1_foe_size(w, rom);
        mg_c1_foe_unpack(w, rom);
        mg_c1_foe_from_ground(w, rom, x);
    }
}

/* ---- aliados ---- */
/* Para cada uma das 128 pecas da tela: em que byte da tabela alta ela mora e com que bits. */
void mg_c1_sprite_bits(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 0x80; i++){
        memset(w + 0xa17f + 4 * i, (int)(i >> 2), 4);
        memset(w + 0xa37f + 4 * i, rom[C2(0xaf97) + (i & 3)], 4);
        memset(w + 0xa57f + 4 * i, rom[C2(0xaf9b) + (i & 3)], 4);
        memset(w + 0xa77f + 4 * i, rom[C2(0xaf9f) + (i & 3)], 4);
    }
    w[0x10] = 0x80;
}
/* Desenhos, cores, lugar e lado de cada aliado, pela formacao $201F. */
void mg_c1_allies_load(uint8_t *w, const uint8_t *rom){
    unsigned i, a, x, form = w[0xecb8] == 0x2c ? 0x10 : 4 * w[0x201f] & 0xff;
    for(i = 0; i < 4; i++) wr16(w + 0x61b9 + 32 * i, rom[C2(0xcf03) + form + i]);
    for(i = 0; i < 4; i++) w[0x61be + 32 * i] = rom[C2(0xe43e) + form + i];
    mg_c1_sprite_bits(w, rom);
    for(i = 0; i < 4; i++){
        w[0x10] = (uint8_t)i;
        w[0x7b6c + i] = w[0x2eae + 32 * i];
        mg_c1_ally_art_load(w, rom, w[0x2eae + 32 * i], 0x2000 * i);
    }
    w[0x1e] = 0xd0;
    memcpy(w + 0x7b10, rom + C2(0xe44e) + (4 * w[0x201f] & 0xff), 4);
    x = 8 * w[0x201f] & 0xff;
    for(i = 0; i < 4; i++, x += 2){
        a = rd16(rom + C2(0xcf17) + x);
        wr16(w + 0x61cb + 32 * i, a + 1);
        if(w[0x2ec5 + 32 * i]){                                            /* fileira de tras */
            w[0x2ec5 + 32 * i] = 1;
            a += rd16(rom + C2(0xcee3) + x);
        }
        wr16(w + 0x61c9 + 32 * i, a);
    }
    for(i = 0; i < 4; i++) wr16(w + 0x61d3 + 32 * i, 0);
    a = rd16(w + 0x11e0);
    if(a == 0x23e || a == 0x23f) wr16(w + 0x61b9, 0x68);
    for(i = 0; i < 4; i++){                                                /* lugar marcado pela luta */
        a = rd16(w + 0x6246 + 4 * i);
        if(a == 0xffff) continue;
        wr16(w + 0x61c9 + 32 * i, a + 0x80);
        wr16(w + 0x61b9 + 32 * i, rd16(w + 0x6248 + 4 * i));
    }
    for(i = 0; i < 4; i++){
        uint8_t *p = w + 0x61bc + 32 * i;
        p[0] = (uint8_t)(8 + 2 * i);
        p[1] = 0x30;
        p[3] = 6;
        memmove(p + 4, w, 2);
        p[6] = (uint8_t)(2 * i);
    }
    w[0x98] = 0;
    for(i = 0; i < 4 && w[0x2eae + 32 * i] != NONE; i++){}
    i &= 3;                                                                /* o primeiro lugar vago, ou o primeiro de todos */
    w[0x64d4] = rom[C2(0xe45e) + i];
    i *= 32;
    if(w[0x64ba]){                                                         /* todos com as cores do disfarce */
        memcpy(w + 0x81ad + i, rom + C2(0xcfd4), 0x18);
        memcpy(w + 0x7f80 + i, rom + C2(0xcfd4), 0x18);
    }
    a = w[0x2f47];
    for(i = 0; i < 4; i++, a >>= 1) if(a & 1){                             /* virados para o outro lado */
        w[0x7b10 + i] ^= 1;
        w[0x61be + 32 * i] ^= 0x40;
    }
    w[0x10] = (uint8_t)(w[0x2f47] >> 4);
}
void mg_c1_allies_setup(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c1_allies_load(w, rom);
    mg_c1_allies_slant(w);
    w[0x98]--;
    for(i = 0; i < 4; i++){
        mg_c1_ally_colors(w, rom);
        mg_c1_ally_check(w, rom);
        w[0x98]++;
        w[0x0e]++;
    }
}
/* Quem a luta poe no lugar marcado, ou vira, ou tira do comando de quem joga. */
static void guest_mark(uint8_t *w, const uint8_t *rom, unsigned x, unsigned bit, unsigned slot){
    unsigned flags = rom[0x10fd04 + x];
    if(flags & 0x40) w[0x2f47] = (uint8_t)bit;
    if(flags & 0x80) w[0x6192] |= (uint8_t)bit;
    if(rom[0x10fd07 + x] == NONE) return;
    wr16(w + 0x6246 + 4 * slot, 2u * rom[0x10fd07 + x]);
    wr16(w + 0x6248 + 4 * slot, 2u * rom[0x10fd08 + x]);
}
void mg_c1_guests_place(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned i, slot;
    if(rom[0x10fd00 + x] & 0x80){                                          /* pela ordem do grupo */
        for(i = 0; i < 4; i++, x += 5) {
            if(rom[0x10fd04 + x] == NONE){
                if(rom[0x10fd07 + x] == NONE) continue;
                wr16(w + 0x6246 + 4 * i, 2u * rom[0x10fd07 + x]);
                wr16(w + 0x6248 + 4 * i, 2u * rom[0x10fd08 + x]);
            }else guest_mark(w, rom, x, 1u << i, i);
        }
        w[0x10] = 0x10;
        return;
    }
    for(w[0x10] = 4; w[0x10]; w[0x10]--, x += 5){                          /* por personagem */
        if(rom[0x10fd04 + x] == NONE) return;
        w[0x12] = rom[0x10fd04 + x] & 0x3f;
        w[0x14] = 0;
        w[0x18] = 1;
        for(slot = 0; slot < 4; slot++){
            if(w[0x2ec6 + 32 * slot] == w[0x12]){ guest_mark(w, rom, x, w[0x18], slot); break; }
            w[0x18] = (uint8_t)(w[0x18] << 1);
            w[0x14]++;
        }
    }
}
static void music(uint8_t *w, uint8_t command, uint8_t song){
    w[0x1300] = command;
    w[0x1301] = song;
    w[0x1302] = 0xff;
}
/* Convidados, musica da luta, quem esta no comando e os dois controles. */
void mg_c1_battle_rules(uint8_t *w, const uint8_t *rom){
    unsigned i, x, song;
    w[0x629d] = NONE;
    w[0x2f47] = w[0x6192] = 0;
    memset(w + 0x6246, 0xff, 0x10);
    if(w[0x2f49] & 0x80){
        w[0x22] = w[0x2f4a];
        w[0x24] = 0x18;
        mg_c1_multiply(w);
        x = rd16(w + 0x26);
        if(rom[0x10fd01 + x] != NONE) wr16(w + 0xecb8, rom[0x10fd01 + x]);
        w[0x2f46] = rom[0x10fd02 + x];
        w[0x629d] = rom[0x10fd03 + x];
        mg_c1_guests_place(w, rom, x);
    }
    if(!(w[0x2f4b] & 0x80)){
        w[0xe9ed]++;
        song = w[0x629d];
        w[0x1300] = 0x10;
        w[0x1302] = 0xff;
        if(song == NONE) song = rom[C2(0xbf3b) + (w[0x2f4b] >> 3 & 7)];
        if(song != NONE){
            w[0x1301] = (uint8_t)song;
            if(!(w[0x11e4] & 8)) mg_hw_out(MG_HW_SOUND, w[0x1300]);
        }
        w[0xe9ed] = 0;
    }
    for(i = 0; i < 4; i++){
        wr16(w + 0x2ec7 + 32 * i, rd16(w + 0x6246 + 4 * i) != 0xffff);
    }
    for(i = 0; i < 4; i++) if(w[0x2ec6 + 32 * i] == 0x2f) w[0x6192] |= (uint8_t)(1u << i);
    w[0x10] = 0x10;
    w[0x6192] ^= 0xff;
    w[0xe9ed]++;
    music(w, 0x82, 0);
    if(!(w[0x11e4] & 8)) mg_hw_out(MG_HW_SOUND, w[0x1300]);
    w[0xe9ed] = 0;
    w[0x629c] = w[0x1d4f] & 0x40;
    memset(w + 0x6198, 0, 4);
    if(w[0x1d54] & 0x80){
        for(i = 0; i < 4; i++) w[0x6198 + i] = w[0x1d4f] >> i & 1;
        w[0x10] = w[0x1d4f] >> 4;
    }
}
/* Estados da tela que comecam zerados e a formacao dos inimigos. */
void mg_c1_battle_clear(uint8_t *w, const uint8_t *rom){
    memset(w + 0x61b6, 0, 0x80);
    w[0xe9ec] = w[0xe9ed] = 0;
    w[0xecef] = w[0x1dd1];
    w[0x2f34] = w[0x1d4e] & 7;
    w[0xe9f1] = 0;
    w[0x2f46] = w[0x6191] = w[0xec0f] = 0xff;
    mg_c1_battle_rules(w, rom);
    mg_c1_formation_load(w, rom);
    w[0x201e] = w[0x2f2f] = w[0x61ab] = w[0x61aa];
    memset(w + 0x61b2, 0xff, 4);
}

/* ---- cursores lembrados ---- */
/* Cada um guarda 23 bytes, um a cada quatro; valem se a soma conferir e a pessoa for a mesma. */
static uint8_t memory_sum(const uint8_t *w, unsigned at){
    unsigned y, sum = 0;
    for(y = 0; y < 0x60; y += 4) sum += w[at + y];
    return (uint8_t)(0u - sum);
}
static void memory_clear(uint8_t *w, unsigned at){
    unsigned y;
    for(y = 0; y < 0x5c; y += 4) w[at + y] = 0;
    w[at + 0x5c] = w[at + 0x60] = 0xff;
}
static void memory_take(uint8_t *w, unsigned who, unsigned x){
    unsigned y, i;
    w[0x18] = (uint8_t)who;
    for(y = 0; y < 4; y++) if(w[0x2dc + y] == who) break;
    if(y == 4) return;
    for(i = 0; i < 23; i++) w[0x890f + x + 4 * i] = w[0x280 + y + 4 * i];
    w[0x1a] = 0;
}
void mg_c1_memory_load(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) w[0x896b + i] = w[0x2ec6 + 32 * i];
    for(i = 0; i < 4; i++) if(memory_sum(w, 0x280 + i) != w[0x2e0 + i]) memory_clear(w, 0x280 + i);
    wr16(w + 0x10, 0x284);
    wr16(w + 0x14, 0x8913);
    for(i = 0; i < 4; i++) memory_take(w, w[0x896b + i], i);
}
/* E no fim da luta: copia e poe a soma. */
void mg_c1_memory_save(uint8_t *w){
    unsigned i, y;
    for(i = 0; i < 4; i++){
        w[0x2e0 + i] = memory_sum(w, 0x890f + i);
        for(y = 0; y < 0x60; y += 4) w[0x280 + i + y] = w[0x890f + i + y];
    }
    wr16(w + 0x10, 0x284);
    wr16(w + 0x14, 0x8913);
}

/* ---- janelas ---- */
/* Pares (linhas que faltam, rolagem) para cada linha da tela enquanto as janelas abrem, fecham e rolam. */
static void ramp(uint8_t *w, unsigned at, unsigned from, unsigned to, unsigned group, unsigned value, unsigned step){
    unsigned x, n = group;
    for(x = from; x < to; x += 4){
        wr16(w + at + x, value);
        if(!--n){ n = group; value += step; }
    }
    wr16(w + 0x10, value);
    wr16(w + 0x12, n);
}
void mg_c1_scroll_build(uint8_t *w){
    unsigned x, v;
    for(x = 0; x < 0x80; x += 2) wr16(w + 0x5fad + x, 0x2000);
    for(x = 0; x < 0x380; x += 2){ wr16(w + 0x43f5 + x, 0); wr16(w + 0x4775 + x, 0); wr16(w + 0x4af5 + x, 0); }
    for(x = 0x25c, v = 0; x < 0x380; x += 4, v++){ wr16(w + 0x4777 + x, 0xffa9 - v); wr16(w + 0x4af7 + x, 0xff66 - v); }
    wr16(w + 0x14, 0xff66 - v);
    ramp(w, 0x4af7, 0x27c, 0x33c, 12, 0x64, 4);
    for(x = 0x25c; x < 0x35c; x += 4) wr16(w + 0x4777 + x, 0x68);
    for(x = 0; x < 0x140; x += 2){
        v = rd16(w + 0x4d51 + x);
        if(x < 0x100) wr16(w + 0x4e75 + x, v);
        if(x < 0x120) wr16(w + 0x4f75 + x, v);
        wr16(w + 0x5095 + x, v);
    }
    for(x = 0; x < 0xc0; x += 4){
        v = rd16(w + 0x4d73 + x);
        wr16(w + 0x4e97 + x, v + 0x40);
        wr16(w + 0x4f97 + x, v + 0x80);
        wr16(w + 0x50b7 + x, v + 0x78);
    }
    for(x = 0; x < 0x20; x += 4){ wr16(w + 0x5097 + x, rd16(w + 0x4d53 + x) - 8); wr16(w + 0x5177 + x, rd16(w + 0x4e33 + x) - 8); }
    for(x = 0; x < 0xa0; x += 4){ wr16(w + 0x53d5 + x, 0); wr16(w + 0x53d7 + x, 0x13c); }
    for(x = 0; x < 0xc0; x += 4) wr16(w + 0x5475 + x, 0x100);
    ramp(w, 0x5477, 0, 0xc0, 0x18, 0xdc, 4);
    for(x = 0; x < 0xe0; x += 4) wr16(w + 0x51d5 + x, 0x100);
    ramp(w, 0x51d7, 0, 0x50, 0x14, 0x60, 4);
    ramp(w, 0x51d7, 0x50, 0xe0, 12, 0x64, 4);
    memset(w + 0x52b5, 0, 0x22);
    for(x = 0; x < 0xf0; x += 4) wr16(w + 0x4305 + x, 0x100);
    ramp(w, 0x4307, 0, 0xf0, 12, 0x60, 4);
}
void mg_c1_scroll_setup(uint8_t *w){
    mg_c1_scroll_build(w);
    mg_c1_scroll_copy(w);
}
/* Uma roda do caca-niqueis: 16 figuras de 4 por 2 pecas. */
unsigned mg_c1_reel_send(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to){
    unsigned n, line, i, tile = 0;
    for(n = 0; n < 16; n++, from += 2){
        tile = rd16(rom + C1(0x495b) + (2 * rd16(rom + C2(0xa800) + from) & 0xffff));
        for(line = 0; line < 2; line++, to += 0x20, tile += 0x10){
            mg_hw_out16(0x2116, to);
            for(i = 0; i < 4; i++) mg_hw_out16(0x2118, tile + i);
        }
    }
    wr16(w + 0x10, to);
    wr16(w + 0x14, 0);
    wr16(w + 0x16, tile);
    wr16(w + 0x18, 0);
    return from;
}
void mg_c1_menu_maps_setup(uint8_t *w, const uint8_t *rom){
    unsigned i, line;
    mg_c1_reel_send(w, rom, 0, 0x6c09);
    mg_c1_reel_send(w, rom, 0x20, 0x6c0e);
    mg_c1_reel_send(w, rom, 0x40, 0x6c13);
    mg_c1_menu_map_fill(w, 0xee);
    for(line = 0; line < 3; line++) for(i = 0; i < 7; i++){
        w[0x5883 + 0x80 * line + 2 * i] = rom[C1(0x4a37) + 7 * line + i];
        w[0x5884 + 0x80 * line + 2 * i] = rom[C1(0x4a4c) + 7 * line + i];
    }
    wr16(w + 0x36, 0x180);
    mg_c1_video_send(w, 0x7e, 0x5855, 0x6aa0);
    memcpy(w + 0x5d15, w + 0x5883, 0x0e);
    memcpy(w + 0x5d23, w + 0x5903, 0x0e);
    mg_c1_list_blank(w);
    mg_c1_text_load(w, rom, 6);
    mg_c1_text(w, rom);
    wr16(w + 0x36, 0x80);
    mg_c1_video_send(w, 0x7e, 0x5e4d, 0x7e00);
}
void mg_c1_texts_setup(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c1_text_show(w, rom, 0);
    mg_c1_text_show(w, rom, 1);
    mg_c1_text_show(w, rom, 2);
    mg_c1_text_show(w, rom, 7);
    mg_c1_status_rows_show(w, rom);
    mg_c1_text_load(w, rom, 0x1e);
    for(i = 0; i < 8; i++) w[0x56d8 + 3 * i] = rom[C2(0xa860) + (uint8_t)(7 - w[0x2020]) + i];
    mg_c1_text(w, rom);
    mg_c1_text_show(w, rom, 3);
}

/* ---- objetos e magias ---- */
/* Uma tabela de 32 listas de 32 somas, usada pelos efeitos. */
void mg_c1_sums_build(uint8_t *w, const uint8_t *rom){
    unsigned row, i, sum = 0, at = 0xf800;
    wr16(w + 0xf3, 0xcd45);
    w[0xf5] = 0xc2;
    wr16(w + 0xf6, 0xa400);
    w[0xf8] = 0x7f;
    mg_c2_unpack(w, rom);
    for(row = 0; row < 32; row++, at += 0x40) for(i = sum = 0; i < 32; i++){
        sum += w[0x1a400 + 32 * row + i];
        wr16(w + at + 2 * i, sum);
    }
    wr16(w + 0x10, at);
    wr16(w + 0x12, sum);
}
/* Quatro grupos de 16 voltas (angulo e tamanho, nos dois eixos). */
void mg_c1_turns_clear(uint8_t *w){
    unsigned y;
    for(y = rd16(w); y < 0x10; y++){
        w[0x5f6d + y] = w[0x5f8d + y] = w[0x5f9d + y] = 0;
        w[0x5f7d + y] = 0x40;
    }
}
void mg_c1_turn_angle(uint8_t *w, unsigned y, uint8_t by){ w[0x5f6d + y] = (uint8_t)(w[0x5f6d + y] + by); w[0x5f7d + y] = (uint8_t)(w[0x5f7d + y] + by); }
void mg_c1_turn_size(uint8_t *w, unsigned y, uint8_t by){ w[0x5f8d + y] = (uint8_t)(w[0x5f8d + y] + by); w[0x5f9d + y] = (uint8_t)(w[0x5f9d + y] + by); }
/* O seno do angulo vezes $24, sobre 256. */
uint8_t mg_c1_turn_sine(uint8_t *w, const uint8_t *rom, uint8_t angle){
    unsigned v = rom[C2(0xfe6d) + angle];
    if(v & 0x80){
        w[0x67] = 0xff;
        return (uint8_t)(0u - ((v ^ 0xff) * w[0x24] >> 8));
    }
    w[0x67] = 0;
    return (uint8_t)(v * w[0x24] >> 8);
}
uint8_t mg_c1_turn_x(uint8_t *w, const uint8_t *rom, unsigned y){
    w[0x24] = (uint8_t)(2 * w[0x5f8d + y]);
    return mg_c1_turn_sine(w, rom, w[0x5f6d + y]);
}
uint8_t mg_c1_turn_y(uint8_t *w, const uint8_t *rom, unsigned y){
    w[0x24] = (uint8_t)(2 * w[0x5f9d + y]);
    return mg_c1_turn_sine(w, rom, w[0x5f7d + y]);
}
/* Quem se desenha primeiro: os dez lugares pela altura, de baixo para cima. */
void mg_c1_order_sort(uint8_t *w){
    unsigned i, swaps, t;
    if(w[0x7b0c]) return;
    for(i = 0; i < 12; i += 2) w[0x80e8 + i] = 0xff;
    for(i = 0; i < 10; i++){ memmove(w + 0x7a1f + 4 * i, w + 0x8043 + 2 * i, 2); wr16(w + 0x7a21 + 4 * i, i); }
    do for(i = swaps = 0; i < 0x24; i += 4){
        uint8_t *p = w + 0x7a1f + i, keep[4];
        t = rd16(p);
        if(t >= rd16(p + 4)) continue;
        swaps++;
        memcpy(keep, p, 4);
        memcpy(p, p + 4, 4);
        memcpy(p + 4, keep, 4);
    } while(swaps);
    wr16(w + 0x10, 0);
    w[0x7b0c]++;
}
/* ---- troca de cenario no meio da luta ---- */
static void ground_change(uint8_t *w, const uint8_t *rom, uint8_t ground){
    unsigned x, n;
    w[0xe9dc] = 1;
    w[0xe9dd] = 0;
    if(ground != NONE){
        w[0x22] = ground;
        w[0x24] = 6;
        mg_c1_multiply(w);
        x = rd16(w + 0x26);
        mg_c1_ground_art(w, rom, x, 0x1000);
        mg_c1_ground_art(w, rom, x + 1, 0x1800);
        w[0xe9dd]++;
        mg_c1_ground_art(w, rom, x + 2, 0x4800);
        mg_c1_ground_map(w, rom, x + 3, 0x6000);
        if(!w[0xe9df] && !w[0xe9de]) mg_c1_ground_map(w, rom, x + 4, 0x6400);
        n = rom[E7(x + 5)];
        w[0x6283] = n & 0x80;
        n = (n & 0x7f) << 5;
        wr16(w + 0x22, n);
        n = E7(0x0150) + 3 * n;
        if(w[0xe9de]){ memcpy(w + 0x7e60, rom + n, 0x40); memcpy(w + 0x7c60, rom + n, 0x40); }
        else{ memcpy(w + 0x7ea0, rom + n, 0x60); memcpy(w + 0x7ca0, rom + n, 0x60); }
    }
    mg_c1_lines_terrain(w);
}
/* O cenario novo nas pecas livres, por baixo do que se ve. */
void mg_c1_ground_change_under(uint8_t *w, const uint8_t *rom, uint8_t ground){ w[0xe9df] = 0; w[0xe9de] = 1; ground_change(w, rom, ground); }
void mg_c1_ground_change(uint8_t *w, const uint8_t *rom, uint8_t ground){ w[0xe9df] = 0; w[0xe9de] = 0; ground_change(w, rom, ground); }
/* O mesmo, sem o segundo mapa quando $E9DF pede. */
void mg_c1_ground_change_half(uint8_t *w, const uint8_t *rom, uint8_t ground){ w[0xe9de] = 0; ground_change(w, rom, ground); }

/* Listas linha a linha do campo (banco C0): o video le estas tabelas sozinho
 * enquanto a tela e desenhada, e e delas que saem a rolagem de cada camada, as
 * janelas de conversa, a luz ambiente, as ondas e o mosaico.
 *
 * Nove listas de 27 trechos (de 8 linhas cada) em 7E:7B40, uma a cada 0x5B
 * bytes; cada trecho aponta para os valores, que ficam de 7E:8143 a 7E:9003. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define STRIPS 27u
#define LIST(n) (0x7b40u + 0x5b * (n))
enum { SCREENS, MOSAIC_COLOR, SCROLL_1, SCROLL_2, SCROLL_3, FIXED_COLOR, WINDOW_2, LAYERS_ON, MIXING };    /* na ordem da memoria */

/* `count` trechos a partir de `first`, todos com os mesmos valores. */
static void point(uint8_t *w, unsigned list, unsigned first, unsigned count, unsigned values){
    while(count--) wr16(w + LIST(list) + 1 + 3 * first++, values);
}
/* Quatro bytes por linha: preenche um deles em `count` linhas. */
static void column(uint8_t *w, unsigned at, unsigned count, uint8_t v){ while(count--){ w[at] = v; at += 4; } }
static void words(uint8_t *w, unsigned at, unsigned count, unsigned step, unsigned v){ while(count--){ wr16(w + at, v); at += step; } }
static void put_pairs(uint8_t *w, unsigned at, uint8_t a, uint8_t b){
    unsigned i;
    mg_hw_wram_seek(at);
    for(i = 0; i < 8; i++){ mg_hw_wram_put(w, a); mg_hw_wram_put(w, b); }
}

/* ---- janela de conversa ---- */
static void window_rows(const uint8_t *rom){
    unsigned row, i;
    for(row = 0; row < 0x100; row += 0x40)
        for(i = 0; i < 0x40; i++){
            uint8_t t = rom[0x36c1 + i];
            mg_hw_out(0x2118, t & 0x80 ? t : (uint8_t)(row + t));
            mg_hw_out(0x2119, 0x21);
        }
}
static void window_blank(unsigned count){ while(count--){ mg_hw_out(0x2118, 0xff); mg_hw_out(0x2119, 0x21); } }
/* Moldura, cores e a tela da janela, ja prontas no video. */
void mg_c0_window_load(uint8_t *w, const uint8_t *rom){
    unsigned copy, i;
    mg_c0_window_tiles(w, rom);
    memmove(w + 0x72f2, w + 0x1d57 + 14 * w[0x565], 14);
    memcpy(w + 0x74f2, w + 0x72f2, 14);
    mg_hw_out(0x2115, 0x80);
    for(copy = 0; copy < 2; copy++){
        mg_hw_out16(0x2116, copy ? 0x4240 : 0x4020);
        for(i = 0; i < 0x120; i++){ mg_hw_out(0x2118, rom[0x3701 + i]); mg_hw_out(0x2119, 0x3e); }
    }
    mg_hw_out16(0x2116, 0x4400);
    window_blank(0x20);
    window_rows(rom);
    window_blank(0x120);
    window_rows(rom);
    window_blank(0x20);
}

/* ---- cada lista ---- */
void mg_c0_lists_screens(uint8_t *w, const uint8_t *rom){                  /* que camadas aparecem */
    point(w, SCREENS, 0, STRIPS, 0x8143);
    memcpy(w + 0x8143, rom + 0x3998, 0x20);
}
void mg_c0_lists_layers(uint8_t *w){
    point(w, LAYERS_ON, 0, STRIPS, 0x8163);
    point(w, LAYERS_ON, 0, 1, 0x8173);
}
void mg_c0_lists_layers_fill(uint8_t *w){
    put_pairs(w, 0x8173, 0, 0);
    put_pairs(w, 0x8183, 5, 0);
    put_pairs(w, 0x8193, 0x1f, 0);
    put_pairs(w, 0x8163, w[0x51], w[0x52]);
    put_pairs(w, 0x81a3, 4, 0);
}
/* Efeito especial de um lugar (marca $1ED8, bit 0): bordas da tela diferentes. */
void mg_c0_lists_special(uint8_t *w){
    if(!(w[0x1ed8] & 1)) return;
    point(w, FIXED_COLOR, 1, 1, 0x8903);
    point(w, FIXED_COLOR, 2, 1, 0x8913);
    point(w, FIXED_COLOR, 17, 1, 0x8923);
    point(w, FIXED_COLOR, 18, 1, 0x8933);
    point(w, MIXING, 1, 2, 0x8c93);
    point(w, MIXING, 17, 2, 0x8c93);
    point(w, LAYERS_ON, 19, 8, 0x81a3);
    point(w, SCROLL_3, 19, 8, 0x8733);
    point(w, MOSAIC_COLOR, 19, 8, 0x8253);
    point(w, MIXING, 19, 8, 0x8c73);
}
/* A luz das cenas: usa a lista que acabou de ser calculada. */
void mg_c0_lists_light(uint8_t *w){
    unsigned i, from = w[0x566] & 1 ? 0x8e53 : 0x8cb3;
    for(i = 1; i < STRIPS; i++, from += 0x10) if(rd16(w + LIST(WINDOW_2) + 1 + 3 * i) != 0x8ca3) point(w, WINDOW_2, i, 1, from);
    point(w, WINDOW_2, 0, 1, 0x8ff3);
}
void mg_c0_lists_light_fill(uint8_t *w){
    words(w, 0x8ff3, 8, 2, 0x00ff);
    words(w, 0x8ca3, 8, 2, 0xff00);
    words(w, 0x8cb3, 0xd0, 2, 0xff00);
    words(w, 0x8e53, 0xd0, 2, 0xff00);
}
void mg_c0_lists_color(uint8_t *w){ point(w, FIXED_COLOR, 0, STRIPS, 0x8753); }
void mg_c0_lists_color_fill(uint8_t *w, const uint8_t *rom){
    static const struct { uint16_t to, from; uint8_t count; int8_t step; } t[3] = {{0x8943, 0x3cd7, 200, 1}, {0x8903, 0x3cc7, 16, 1}, {0x8923, 0x3cd6, 16, -1}};
    unsigned i, j;
    put_pairs(w, 0x8753, 0xe0, 0);
    for(j = 0; j < 3; j++){
        mg_hw_wram_seek(t[j].to);
        for(i = 0; i < t[j].count; i++){
            uint8_t v = rom[t[j].from + (int)i * t[j].step];
            mg_hw_wram_put(w, v);
            mg_hw_wram_put(w, v);
        }
    }
}
void mg_c0_lists_mixing(uint8_t *w){ point(w, MIXING, 0, STRIPS, 0x8c63); }
void mg_c0_lists_mixing_fill(uint8_t *w){                                  /* como as camadas se somam */
    static const uint8_t strong[][2] = {{9, 17}, {25, 31}, {37, 41}, {45, 47}, {49, 49}};
    unsigned i, j;
    for(i = 0; i < 8; i++){
        w[0x8c63 + 2 * i] = w[0x8c73 + 2 * i] = w[0x50];
        w[0x8c64 + 2 * i] = w[0x4e];
        w[0x8c74 + 2 * i] = 0;
    }
    words(w, 0x8ad3, 50 * 4, 2, 0x0120);
    for(i = 0; i < 5; i++) for(j = strong[i][0]; j <= strong[i][1]; j++) words(w, 0x8ad3 + 8 * j, 4, 2, 0x8120);
    words(w, 0x8c83, 8, 2, 0x1f20);
    words(w, 0x8c93, 8, 2, 0x9f20);
}
void mg_c0_lists_mosaic(uint8_t *w){                                       /* mosaico e endereco de cada tela */
    static const struct { uint16_t at; uint8_t v[4]; } t[6] = {
        {0x81b3, {0, 0x40, 0, 0x44}}, {0x81d3, {0, 0x48, 0x50, 0x44}}, {0x81f3, {0x0f, 0x40, 0, 0x44}}, {0x8213, {0, 0x48, 0x50, 0x58}}, {0x8233, {0x0f, 0x48, 0x50, 0x58}}, {0x8253, {0, 0x48, 0x50, 0x44}}};
    unsigned i, j;
    point(w, MOSAIC_COLOR, 0, STRIPS, 0x8233);
    for(i = 0; i < 6; i++) for(j = 0; j < 4; j++) if(j != 2 || t[i].v[2]) column(w, t[i].at + j, 8, t[i].v[j]);
}
/* Chuvisco: mosaico sorteado em cada linha da janela. */
void mg_c0_lists_noise(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 8; i++){
        uint8_t v = rom[0xfd00 + (uint8_t)(w[0x46] * 4) + i];
        w[0x81d3 + 4 * i] = v >= 0xc0 ? (v & 0x30) | 4 : 0;
    }
}
/* Rolagem: trechos de 8 linhas alternam entre duas metades de 16. */
void mg_c0_lists_scroll(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 26; i += 2){
        point(w, SCROLL_1, 1 + i, 1, 0x8273);
        point(w, SCROLL_1, 2 + i, 1, 0x8293);
        point(w, SCROLL_2, 1 + i, 1, 0x82b3);
        point(w, SCROLL_2, 2 + i, 1, 0x82d3);
        point(w, SCROLL_3, 1 + i, 2, 0x82f3);
    }
    memset(w + 0x8313, 0, 0x220);
    for(i = 0; i < 128; i++) wr16(w + 0x8335 + 4 * i, rom[0x4236 + i]);
    for(i = 0; i < 72; i++){ wr16(w + 0x85f3 + 4 * i, 0); wr16(w + 0x85f5 + 4 * i, rom[0x4116 + 2 * i]); }
    for(i = 0; i < 32; i++){ wr16(w + 0x8573 + 4 * i, 0); wr16(w + 0x8575 + 4 * i, rom[0x41f2 + 2 * i]); }
    memset(w + 0x8533, 0, 0x20);
    for(i = 0; i < 8; i++){
        wr16(w + 0x8553 + 4 * i, 0);
        wr16(w + 0x8555 + 4 * i, 0x28);
        wr16(w + 0x8713 + 4 * i, 0);
        wr16(w + 0x8715 + 4 * i, 0xb0);
        wr16(w + 0x8733 + 4 * i, 0);
        wr16(w + 0x8735 + 4 * i, 0xb8);
    }
}
/* Prepara os oito canais e todas as listas. */
void mg_c0_lists_setup(uint8_t *w, const uint8_t *rom){
    static const struct { uint8_t channel, mode, to, list; } c[8] = {
        {0, 0x43, 0x0f, SCROLL_2}, {7, 0x44, 0x06, MOSAIC_COLOR}, {4, 0x43, 0x0d, SCROLL_1}, {3, 0x43, 0x11, SCROLL_3},
        {2, 0x42, 0x32, FIXED_COLOR}, {5, 0x41, 0x28, WINDOW_2}, {6, 0x41, 0x2c, LAYERS_ON}, {1, 0x41, 0x30, MIXING}};
    unsigned i, j;
    for(i = 0; i < 8; i++){
        uint16_t r = (uint16_t)(0x4300 + 16 * c[i].channel);
        mg_hw_out(r, c[i].mode);
        mg_hw_out((uint16_t)(r + 1), c[i].to);
        mg_hw_out16((uint16_t)(r + 2), LIST(c[i].list));
        mg_hw_out((uint16_t)(r + 4), 0x7e);
        mg_hw_out((uint16_t)(r + 7), 0x7e);
    }
    for(i = 0; i < 9; i++){
        for(j = 0; j < STRIPS; j++) w[LIST(i) + 3 * j] = j ? 0x88 : 0x87;  /* a primeira faixa tem 7 linhas */
        w[LIST(i) + 3 * STRIPS] = 0x80;
    }
    mg_c0_lists_screens(w, rom);
    mg_c0_lists_scroll(w, rom);
    mg_c0_lists_mosaic(w);
    mg_c0_lists_mixing(w);
    mg_c0_lists_mixing_fill(w);
    mg_c0_lists_light(w);
    mg_c0_lists_light_fill(w);
    mg_c0_lists_layers(w);
    mg_c0_lists_layers_fill(w);
    mg_c0_lists_color(w);
    mg_c0_lists_color_fill(w, rom);
}

/* ---- a cada quadro ---- */
static void wave(uint8_t *w, const uint8_t *rom, unsigned at, unsigned count, unsigned table, unsigned base){
    while(count--){ wr16(w + at, base + rd16(rom + table)); at += 4; table += 2; }
}
/* Onde cada camada comeca em cada linha, com o tremor e as ondas de agua e calor. */
void mg_c0_scroll_lists(uint8_t *w, const uint8_t *rom){
    unsigned x2 = rd16(w + 0x64) - 8, half = w[0x46] >> 1;
    mg_hw_out_twice(0x210f, x2);
    mg_hw_out_twice(0x2110, rd16(w + 0x68) + rd16(w + 0x74e));
    words(w, 0x8273, 16, 4, rd16(w + 0x5c) - 8);
    words(w, 0x82b3, 16, 4, x2);
    words(w, 0x82f3, 8, 4, rd16(w + 0x6c) - 8);
    words(w, 0x8275, 16, 4, rd16(w + 0x60) + rd16(w + 0x74c));
    if(w[0x521] & 0x10) wave(w, rom, 0x8275, 16, 0x4567 + 2 * ((half + w[0x60]) & 15), rd16(w + 0x60));
    if(w[0x521] & 8) wave(w, rom, 0x82b5, 16, 0x4567 + 2 * ((half + w[0x68] + 8) & 15), rd16(w + 0x68));
    wave(w, rom, 0x82f5, 8, 0x45e7 + (w[0x521] & 4 ? 2 * (((w[0x46] >> 3) + w[0x70]) & 7) : 0x20), rd16(w + 0x70) + rd16(w + 0x750));
}

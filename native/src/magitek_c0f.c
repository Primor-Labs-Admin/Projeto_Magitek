/* Efeitos de tela do campo (banco C0): janelas de luz linha a linha, tremor,
 * escurecer e clarear, clarao do veneno, e o envio das cores e dos sprites.
 *
 * As janelas saem em duas listas (7E:8CB3 e 7E:8E53), usadas uma sim outra nao:
 * um par (esquerda, direita) para cada uma das 208 linhas da tela. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define LINES 0xd0u
#define SINE 0x2fe6du
#define SHAKE 0x0f45u
#define RADIUS 0x7b00u                                                     /* meia largura do circulo em cada linha */

static void dma(uint8_t mode, uint8_t to, unsigned from, uint8_t bank, unsigned size, int fill){
    mg_hw_out(0x4300, mode);
    mg_hw_out(0x4301, to);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, bank);
    if(fill) mg_hw_out(0x4307, bank);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x420b, 1);
}

/* ---- preparo da tela ---- */
void mg_c0_screen_setup(void){
    static const uint8_t reg[][2] = {
        {0x00, 0x80}, {0xff, 0}, {0xfe, 0}, {0xfd, 0}, {0x01, 0x63}, {0x02, 0}, {0x03, 0}, {0x05, 9}, {0x06, 0}, {0x07, 0x48}, {0x08, 0x50}, {0x09, 0x58},
        {0x0b, 0}, {0x0c, 3}, {0x15, 0x80}, {0x21, 0x80}, {0x23, 0x33}, {0x24, 3}, {0x25, 0xf3}, {0x26, 8}, {0x27, 0xf7}, {0x28, 0}, {0x29, 0xff}, {0x2a, 0},
        {0x2b, 0}, {0x2e, 0x17}, {0x2f, 0}, {0x30, 0x22}, {0x32, 0xe0}, {0x33, 0}};
    static const uint16_t cpu[3] = {0x4200, 0x420b, 0x420c};
    unsigned i;
    for(i = 0; i < sizeof reg / sizeof *reg; i++) mg_hw_out(reg[i][0] >= 0xfd ? cpu[0xff - reg[i][0]] : (uint16_t)(0x2100 + reg[i][0]), reg[i][1]);
    mg_hw_out(0x4201, 0xff);
    mg_hw_out(0x4207, 0);
    mg_hw_out(0x4208, 0);
    mg_hw_out16(0x4209, 0xd7);
}
void mg_c0_page_clear(uint8_t *w){ memset(w, 0, 0x100); }
void mg_c0_sprites_hide(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x80; i++) w[0x301 + 4 * i] = 0xf0;
    memset(w + 0x500, 0, 0x20);
}
void mg_c0_sprite_list_send(void){
    mg_hw_out(0x2102, 0);
    mg_hw_out(0x420b, 0);
    dma(0x40, 4, 0x300, 0, 0x220, 1);
}
void mg_c0_colors_send(void){
    mg_hw_out(0x2121, 0);
    mg_hw_out(0x420b, 0);
    dma(0x42, 0x22, 0x7400, 0x7e, 0x200, 1);
}
/* Copia pedida em $2A (origem), $39 (tamanho) e $3B (destino). */
void mg_c0_vram_send(const uint8_t *w){
    mg_hw_out(0x2115, 0);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out(0x4304, w[0x2c]);
    mg_hw_out16(0x2116, rd16(w + 0x3b));
    mg_hw_out16(0x4302, rd16(w + 0x2a));
    mg_hw_out16(0x4305, rd16(w + 0x39));
    mg_hw_out(0x420b, 1);
}
/* Onde as janelas de luz valem: nas camadas que a cena escolheu ou no padrao. */
void mg_c0_window_masks(const uint8_t *w, const uint8_t *rom){
    static const uint8_t plain[3] = {0x33, 3, 0xf3};
    const uint8_t *m = w[0x77b] || w[0x781] || w[0x521] & 0x20 ? rom + 0x067d + 4 * (w[0x526] & 3) : plain;
    unsigned i;
    for(i = 0; i < 3; i++) mg_hw_out((uint16_t)(0x2123 + i), m[i]);
}
/* A musica do mapa, ou a que ficou tocando. */
void mg_c0_map_music(uint8_t *w){
    if(!(w[0x1eb9] & 0x10)){
        if(!w[0x53c]) return;
        w[0x1f80] = w[0x53c];
    }
    w[0x1301] = w[0x1f80];
    w[0x1300] = 0x10;
    w[0x1302] = 0xff;
    mg_hw_out(MG_HW_SOUND, w[0x1300]);
}

/* ---- escurecer e clarear ---- */
void mg_c0_fade_in(uint8_t *w){ w[0x4a] = w[0x4c] = 0x10; }
void mg_c0_fade_step(uint8_t *w){
    uint8_t step = w[0x4a] & 0x1f;
    if(w[0x4a] & 0x80){
        if(!w[0x4c]) w[0x4a] = 0;
        else{ w[0x10] = step; w[0x4c] = (uint8_t)(w[0x4c] - step); }
    }else if((w[0x4c] & 0xf0) == 0xf0) w[0x4a] = 0;
    else w[0x4c] = (uint8_t)(w[0x4c] + step);
    mg_hw_out(0x2100, w[0x4c] >> 4);
}
/* O piscar da tela quando o veneno fere. */
void mg_c0_poison_flash(uint8_t *w, const uint8_t *rom){
    unsigned i;
    uint8_t color = 0;
    if(w[0x11f0]){
        unsigned left;
        wr16(w + 0x10, (uint8_t)(w[0x11f0] + 1) * 16u);
        left = (rd16(w + 0x796) - rd16(w + 0x10)) & 0xffff;
        if(left & 0x8000){ left = 0; wr16(w + 0x11f0, 0); }
        wr16(w + 0x796, left);
        color = rom[0x0e82 + w[0x797]];
    }
    for(i = 0; i < 8; i++) w[0x8233 + 4 * i] = color;
}
/* Tremor ($74A): os dois bits de baixo dao a forca, os dois seguintes a chance de
 * continuar, e os quatro de cima dizem quais camadas e se os sprites tremem. */
void mg_c0_shake_step(uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(w[0x46] & 1){
        w[0x74b] = (uint8_t)(w[0x74b] * 0xc0 >> 8);
        memset(w + 0x74c, 0, 6);
        wr16(w + 0x7f, 0);
        return;
    }
    w[0x22] = w[0x74a] & 3;
    if(w[0x22]){
        unsigned chance = w[0x74a] >> 2 & 3;
        if(!chance){
            w[0x74a] &= 0xfc;                                              /* um tranco so */
            w[0x74b] = rom[SHAKE + w[0x22]];
        }else if(!(mg_c0_rand(w, rom) & rom[SHAKE + chance])) w[0x74b] = mg_c0_rand(w, rom) & rom[SHAKE + w[0x22]];
    }
    w[0x74d] = w[0x74f] = w[0x751] = w[0x80] = 0;
    for(i = 0; i < 3; i++) if(w[0x74a] & 0x10 << i) w[0x74c + 2 * i] = w[0x74b];
    if(w[0x74a] & 0x80) w[0x7f] = w[0x74b];
}

/* ---- janelas de luz ---- */
static void other_list(uint8_t *w){ mg_hw_wram_seek(++w[0x566] & 1 ? 0x8e53 : 0x8cb3); }
static void dark(uint8_t *w, uint8_t lines){                               /* linhas sem janela */
    while(lines--){ mg_hw_wram_put(w, 0xff); mg_hw_wram_put(w, 0); }
}
static void light_row(uint8_t *w, uint8_t middle, uint8_t half){
    mg_hw_wram_put(w, middle < half ? 0 : (uint8_t)(middle - half));
    mg_hw_wram_put(w, middle + half > 0xff ? 0xff : (uint8_t)(middle + half));
}
/* Holofote redondo em volta do grupo; o raio ($77C) cresce ou encolhe de dois em dois. */
void mg_c0_spotlight(uint8_t *w){
    unsigned lead = rd16(w + 0x803), a, b;
    uint8_t want = (uint8_t)((w[0x77b] & 0x1f) * 2), step, radius, x, y;
    if(!(w[0x77b] & 0x80)) return;
    if(want < w[0x77c]) w[0x77c] -= 2;
    else if(want > w[0x77c]) w[0x77c] += 2;
    w[0x77d] = (uint8_t)(w[0x86a + lead] - w[0x5c] + 16);
    w[0x77e] = (uint8_t)(w[0x86d + lead] - w[0x60] - 8);
    other_list(w);
    radius = w[0x1a] = w[0x77c];
    if(!radius){ dark(w, LINES); w[0x77b] = 0; return; }
    step = (uint8_t)(0x100 / radius);
    a = radius << 8 | 0x80;
    b = 0;
    for(;;){                                                               /* o circulo, por somas sucessivas */
        a = (a - step * (b >> 8)) & 0xffff;
        if(a & 0x8000) break;
        w[RADIUS + (b >> 8)] = (uint8_t)(a >> 8);
        w[RADIUS + 1 + (b >> 8)] = (uint8_t)a;
        b = (b + step * (a >> 8)) & 0xffff;
    }
    wr16(w + 0x26, a);
    wr16(w + 0x28, b);
    x = w[0x77d];
    if(w[0x77e] >= radius) dark(w, (uint8_t)(w[0x77e] - radius));
    y = (uint8_t)((radius < w[0x77e] ? radius : w[0x77e]) - 1);
    do light_row(w, x, w[RADIUS + y]); while(--y);
    if(w[0x77e] >= LINES) return;
    y = (uint8_t)(w[0x77e] + radius);
    w[0x2a] = y < LINES ? radius : (uint8_t)(LINES - w[0x77e]);
    y = 0;
    do light_row(w, x, w[RADIUS + y]); while(++y != w[0x2a]);
    dark(w, (uint8_t)(LINES + 1 - radius - w[0x77e]));
}
/* Seno e cosseno: angulo em $1B, tamanho em $1A. */
static uint8_t turn(uint8_t *w, const uint8_t *rom, uint8_t angle){
    unsigned size = w[0x1a];
    w[0x1a] = (uint8_t)(size >> 1);
    return (uint8_t)((size * (uint8_t)(rom[SINE + angle] + 0x80) >> 8) - w[0x1a]);
}
uint8_t mg_c0_sine(uint8_t *w, const uint8_t *rom){ return turn(w, rom, w[0x1b]); }
uint8_t mg_c0_cosine(uint8_t *w, const uint8_t *rom){ return turn(w, rom, (uint8_t)(w[0x1b] + 0x40)); }

/* Quanto a borda anda por linha, de `from` ate `to` em `rows` linhas (8 bits de fracao). */
static unsigned slope(uint8_t *w, uint8_t to, uint8_t from, uint8_t rows, unsigned *left){
    unsigned far = (unsigned)(to < from ? from - to : to - from) << 8;
    w[0x26] = to;
    w[0x27] = from;
    w[0x28] = rows;
    far = rows ? far / rows : 0xffff;
    *left = to < from;
    return *left ? (0u - far) & 0xffff : far;
}
static void swap(uint8_t *a, uint8_t *b){
    uint8_t t[2];
    memcpy(t, a, 2);
    memcpy(a, b, 2);
    memcpy(b, t, 2);
}
static void edges(uint8_t *w, uint8_t rows, uint16_t *x, uint16_t *y, unsigned left, unsigned right){
    if(!rows) return;
    wr16(w + 0x22, 0);
    while(rows--){
        *x = (uint16_t)(*x + left);
        *y = (uint16_t)(*y + right);
        mg_hw_wram_put(w, (uint8_t)(*x >> 8));
        mg_hw_wram_put(w, (uint8_t)(*y >> 8));
    }
}
/* Piramide de luz: um triangulo que gira em volta do objeto $77F. */
void mg_c0_pyramid(uint8_t *w, const uint8_t *rom){
    unsigned o = rd16(w + 0x77f), i, flat = 0, back, side = 0;
    uint8_t *p = w + 0x75c, angle;                                         /* tres pontos: x, y */
    uint16_t x, y;
    if(!w[0x781]) return;
    w[0x77d] = (uint8_t)(w[0x86a + o] - w[0x5c] + 16);
    w[0x77e] = (uint8_t)(w[0x86d + o] - w[0x60]);
    wr16(w + 0x790, rd16(w + 0x790) + 0x40);
    angle = (uint8_t)((w[0x790] & 0xc0) + w[0x791] * 2);
    for(i = 0; i < 3; i++){
        w[0x1b] = (uint8_t)(angle + (i == 1 ? 0xe0 : i == 2 ? 0x20 : 0));
        w[0x1a] = i ? 0x20 : 0;
        p[2 * i + 1] = (uint8_t)(mg_c0_sine(w, rom) + w[0x77e] - (i ? 0 : 0x30));
        w[0x1a] = i ? 0x40 : 0;
        p[2 * i] = (uint8_t)(mg_c0_cosine(w, rom) + w[0x77d]);
    }
    other_list(w);
    if(p[1] >= p[3]) swap(p, p + 2);
    if(p[3] >= p[5]) swap(p + 2, p + 4);
    if(p[1] >= p[3]) swap(p, p + 2);
    if(p[1] == p[3]){ if(p[0] >= p[2]) swap(p, p + 2); flat = 1; }         /* base em cima */
    else{
        if(p[2] >= p[4]) swap(p + 2, p + 4);
        if(p[3] == p[5]) flat = 2;                                         /* base embaixo */
    }
    x = y = (uint16_t)(p[0] << 8);
    if(flat){
        const uint8_t *q = flat == 1 ? p + 4 : p + 2;
        wr16(w + 0x2a, slope(w, q[0], p[0], (uint8_t)(q[1] - p[1]), &back));
        q = flat == 1 ? p + 2 : p;
        wr16(w + 0x2d, slope(w, p[4], q[0], (uint8_t)(p[5] - q[1]), &back));
        w[0x2c] = p[1];
        w[0x2f] = w[0x32] = p[5];
        y = (uint16_t)(q[0] << 8);
    }else{
        unsigned first;
        w[0x2c] = p[1];
        wr16(w + 0x2a, slope(w, p[2], p[0], (uint8_t)(p[3] - p[1]), &first));
        w[0x1a] = (uint8_t)first;
        wr16(w + 0x2d, slope(w, p[4], p[0], (uint8_t)(p[5] - p[1]), &back));
        if(back == first && rd16(w + 0x2a) >= rd16(w + 0x2d)){             /* o da esquerda vem primeiro */
            swap(p + 2, p + 4);
            swap(w + 0x2a, w + 0x2d);
        }
        side = p[5] < p[3];
        i = side ? 2 : 4;                                                  /* o ponto mais baixo */
        wr16(w + 0x30, slope(w, p[i], p[6 - i], (uint8_t)(p[i + 1] - p[7 - i]), &back));
        w[0x32] = p[7 - i];
        w[0x2f] = p[i + 1];
    }
    dark(w, w[0x2c]);
    edges(w, (uint8_t)(w[0x32] - w[0x2c]), &x, &y, rd16(w + 0x2a), rd16(w + 0x2d));
    edges(w, (uint8_t)(w[0x2f] - w[0x32]), &x, &y, side ? rd16(w + 0x2a) : rd16(w + 0x30), side ? rd16(w + 0x30) : rd16(w + 0x2d));
    dark(w, (uint8_t)(LINES - w[0x2f]));
}
/* Fachos de luz que balancam, um em cada quadro. */
void mg_c0_searchlight(uint8_t *w, const uint8_t *rom){
    unsigned other = w[0x790] & 1, i, k, angle;
    unsigned by[2], x[2], minus[2];
    int swing;
    if(!(w[0x521] & 0x20)) return;
    other_list(w);
    wr16(w + 0x783 + 2 * other, rd16(w + 0x783 + 2 * other) + (other ? 0x1e : 0x32));
    x[0] = (uint8_t)(rom[SINE + (uint8_t)(w[0x784 + 2 * other] + 0x40 * other)] + 0x80) >> 1;
    wr16(w + 0x26, (x[0] + 0x70 * other) << 8);
    wr16(w + 0x790, rd16(w + 0x790) + 1);
    angle = ((rd16(w + 0x790) >> 1) + 0x40 * other) & 0xff;
    swing = 2 * (int8_t)rom[SINE + angle] - 0x18;
    x[0] = rd16(w + 0x26);
    x[1] = (x[0] + 0xc00) & 0xffff;
    for(k = 0; k < 2; k++){
        int v = swing + 0x30 * (int)k;
        minus[k] = v < 0;
        by[k] = (unsigned)(v < 0 ? -v : v);
    }
    wr16(w + 0x20, by[0]);
    wr16(w + 0x24, by[1]);
    for(i = 0; i < LINES / 2; i++){
        for(k = 0; k < 2; k++){
            unsigned at = 0x20 + 4 * k, v = rd16(w + at);
            if(minus[k] ? x[k] < v : x[k] + v > 0xffff){                   /* chegou ao canto */
                x[k] = minus[k] ? 0 : 0xffff;
                wr16(w + at, 0);
                if(k && !minus[k]) wr16(w + 0x25, 0);
            }else x[k] = minus[k] ? x[k] - v : x[k] + v;
        }
        for(k = 0; k < 4; k++) mg_hw_wram_put(w, (uint8_t)(x[k & 1] >> 8));
    }
    wr16(w + 0x22, 0);
}
/* Ondas de cor, linha a linha (nao usado pelo jogo). */
void mg_c0_color_waves(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x752] = 0x20;
    w[0x753] = 0x40;
    mg_hw_wram_seek(0x8763);
    wr16(w + 0x1e, w[0x46] & 31);
    wr16(w + 0x20, w[0x46] * 2 & 31);
    for(i = 0; i < 32; i++){
        mg_hw_wram_put(w, (uint8_t)(rom[0x0df7 + w[0x1e]] >> 1) | w[0x752]);
        w[0x1e] = (w[0x1e] + 1) & 31;
        mg_hw_wram_put(w, (uint8_t)(rom[0x0e17 + w[0x20]] >> 1) | w[0x753]);
        w[0x20] = (w[0x20] + 1) & 31;
    }
}

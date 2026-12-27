/* Mapa do campo (banco C0): carrega o cenario, desenha as tres camadas e
 * acompanha a camera.
 *
 * Cada camada e uma grade de casas de 16 x 16 em 7F:0000, 7F:4000 e 7F:8000
 * (256 casas por linha). A tela mostra 16 x 16 casas; quando a camera cruza uma
 * casa, so a linha ou a coluna que entrou e montada e mandada ao video. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t rd24(const uint8_t *p){ return rd16(p) | (uint32_t)p[2] << 16; }
#define HIGH 0x10000u                                                      /* banco 7F */
#define WORK 0xd040u                                                       /* onde os dados sao desempacotados, em 7F */
#define ACROSS 0xd9c0u                                                     /* linhas prontas para o video: $800 por camada */
#define DOWN 0xd840u                                                       /* colunas prontas: $80 por camada */
#define CELL 0x541u                                                        /* casa da camera: x, y de cada camada */
#define SIZE 0x86u                                                         /* mascara do tamanho: x, y de cada camada */
#define SCREEN 0x58bu                                                      /* endereco da tela de cada camada no video */

static void dma(uint8_t step, unsigned vram, unsigned from, unsigned size){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, step);
    mg_hw_out16(0x2116, vram);
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, 0x7f);
    mg_hw_out(0x4307, 0x7f);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x420b, 1);
}

/* ---- montagem de uma linha ou coluna ---- */
/* Os quatro ladrilhos de uma casa. Camadas 0 e 1: tabela pronta em 7F:C000 e
 * 7F:C800. Camada 2: conta feita na hora, com espelhamento nos bits 6 e 7. */
static void cell_tiles(uint8_t *w, unsigned layer, unsigned at, uint16_t *t){
    uint8_t v = w[HIGH + at];
    unsigned i;
    if(layer < 2){
        for(i = 0; i < 4; i++) t[i] = (uint16_t)rd16(w + HIGH + 0xc000 + 0x800 * layer + 0x200 * i + 2 * v);
        return;
    }
    i = rd16(w + HIGH + 0xd000 + (v & 0x3f)) & 0x1c;
    wr16(w + 0x20, (v & 0xc0) | rd16(w + 0x36));
    wr16(w + 0x22, (i | w[0x20]) << 8 | w[0x21]);
    for(i = 0; i < 4; i++) t[i ^ v >> 6] = (uint16_t)(((v & 0x3f) * 4 | rd16(w + 0x22)) + i);
}
static uint8_t cell_x(const uint8_t *w, unsigned layer, int by){ return (uint8_t)(w[CELL + 2 * layer] + by) & w[SIZE + 2 * layer]; }
static uint8_t cell_y(const uint8_t *w, unsigned layer, int by){ return ((uint8_t)(w[CELL + 1 + 2 * layer] + by) & w[SIZE + 1 + 2 * layer]) | (layer == 1 ? 0x40 : 0); }
static uint8_t below(const uint8_t *w, unsigned layer){ return ((uint8_t)(w[0x2b] + 1) & w[SIZE + 1 + 2 * layer]) | (layer == 1 ? 0x40 : 0); }
static void layer_flags(uint8_t *w){ wr16(w + 0x36, (w[0x522] & 0x80) >> 2); }     /* a camada 2 passa na frente? */
static void row_build(uint8_t *w, unsigned layer, unsigned y){
    unsigned buffer = HIGH + ACROSS + 0x800 * layer;
    uint16_t t[4];
    if(layer == 2){ layer_flags(w); memmove(w + 0x2d, w + 0x2a, 2); }
    for(w[0x1b] = 16; w[0x1b]; w[0x1b]--){
        cell_tiles(w, layer, rd16(w + 0x2a) + (layer == 2 ? 0x8000 : 0), t);
        wr16(w + buffer + y, t[0]);
        wr16(w + buffer + y + 2, t[1]);
        wr16(w + buffer + y + 0x40, t[2]);
        wr16(w + buffer + y + 0x42, t[3]);
        y = (y + 4) & 0xffbf;
        w[0x2a] = (uint8_t)(w[0x2a] + 1) & w[SIZE + 2 * layer];
    }
}
static void column_build(uint8_t *w, unsigned layer){
    unsigned buffer = HIGH + DOWN + 0x80 * layer, y = (w[0x2b] & 15) * 4;
    uint16_t t[4];
    uint8_t *to = w + (layer == 0 ? 0x93 : layer == 1 ? 0x99 : 0x9f);
    if(layer == 2) layer_flags(w);
    memmove(w + 0x2d, w + 0x2a, 2);
    for(w[0x1b] = 16; w[0x1b]; w[0x1b]--){
        cell_tiles(w, layer, rd16(w + 0x2a) + (layer == 2 ? 0x8000 : 0), t);
        wr16(w + buffer + y, t[0]);
        wr16(w + buffer + y + 2, t[2]);
        wr16(w + buffer + y + 0x40, t[1]);
        wr16(w + buffer + y + 0x42, t[3]);
        y = (y + 4) & 0x3f;
        w[0x2b] = below(w, layer);
    }
    to[0] = (uint8_t)((w[0x2d] & 15) * 2);
    to[2] = to[0] + 1;
    to[1] = to[3] = w[SCREEN + 1 + 2 * layer];
}
/* A linha que acaba de entrar por baixo (`down`) ou por cima. */
static void row_enter(uint8_t *w, unsigned layer, unsigned down){
    w[0x2b] = cell_y(w, layer, down ? 8 : -7);
    wr16(w + 0x91 + 6 * layer, ((w[0x2b] & 15) << 6) + rd16(w + SCREEN + 2 * layer));
    w[0x2a] = cell_x(w, layer, -7);
    row_build(w, layer, (w[0x2a] & 15) * 4);
}
static unsigned forward(const uint8_t *w, unsigned axis){ return !((rd16(w + 0x73 + 2 * axis) + rd16(w + 0x547 + 2 * axis)) & 0x8000); }
void mg_c0_map_row(uint8_t *w, uint8_t layer){ row_enter(w, layer, forward(w, 2u * layer + 1)); }
void mg_c0_map_row_down(uint8_t *w, uint8_t layer){ row_enter(w, layer, 1); }
void mg_c0_map_column(uint8_t *w, uint8_t layer){
    w[0x2a] = cell_x(w, layer, forward(w, 2u * layer) ? 8 : -7);
    w[0x2b] = cell_y(w, layer, -7);
    column_build(w, layer);
}
void mg_c0_map_row_send(const uint8_t *w, uint8_t layer){ dma(0x80, rd16(w + 0x91 + 6 * layer), ACROSS + 0x800 * layer, 0x80); }
void mg_c0_map_column_send(const uint8_t *w, uint8_t layer){
    const uint8_t *to = w + 0x93 + 6 * layer;
    unsigned i;
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x81);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out(0x4300, 0x41);
    for(i = 0; i < 2; i++){
        if(i) mg_hw_out(0x420b, 0);
        mg_hw_out16(0x2116, rd16(to + 2 * i));
        mg_hw_out16(0x4302, DOWN + 0x80 * layer + 0x40 * i);
        mg_hw_out(0x4304, 0x7f);
        mg_hw_out(0x4307, 0x7f);
        mg_hw_out16(0x4305, 0x40);
        mg_hw_out(0x420b, 1);
    }
}
/* Pedidos de $585 a $58A: 1 = montar, 2 = pronto para mandar no apagar da tela. */
static void build_asked(uint8_t *w, unsigned flag, unsigned layer){
    if(flag & 1) mg_c0_map_row(w, (uint8_t)layer); else mg_c0_map_column(w, (uint8_t)layer);
    w[0x584 + flag]++;
}
void mg_c0_map_edges(uint8_t *w){
    if(w[0x589] == 1) build_asked(w, 5, 2);
    else if(w[0x58a] == 1) build_asked(w, 6, 2);
    if(w[0x586] == 1) build_asked(w, 2, 0);
    if(w[0x588] == 1){ build_asked(w, 4, 1); return; }
    if(w[0x585] == 1) build_asked(w, 1, 0);
    if(w[0x587] == 1) build_asked(w, 3, 1);
}

/* ---- redesenho da camada inteira, em duas metades ---- */
void mg_c0_map_redraw(uint8_t *w, uint8_t layer){
    uint8_t *state = w + 0x55a + layer;
    unsigned at, start = layer == 2 ? 0x24 : 0x20;
    if(*state < 3 || *state == 5) return;
    w[0x2b] = cell_y(w, layer, *state == 4 ? -7 : 1);
    w[0x2a] = w[start] = cell_x(w, layer, -7);
    w[0x91 + 6 * layer] = 0;
    w[0x92 + 6 * layer] = w[SCREEN + 1 + 2 * layer] ^ 4;
    at = (w[0x2b] & 15) << 7 | (w[0x2a] & 15) << 2;
    for(w[0x28] = 8; w[0x28]; w[0x28]--){
        w[0x2a] = w[start];
        row_build(w, layer, at);
        w[0x2b] = below(w, layer);
        at = (at + 0x80) & 0x7ff;
    }
    wr16(w + 0x1e, at);
    --*state;
}
/* Troca a tela mostrada pela que acabou de ser desenhada: listas de $2107 a $2109. */
void mg_c0_map_flip(uint8_t *w, uint8_t layer){
    uint8_t bank = w[SCREEN + 1 + 2 * layer] ^= 4;
    unsigned i;
    for(i = 0; i < 0x20; i += 4){
        w[0x8214 + layer + i] = w[0x8234 + layer + i] = bank;
        if(layer < 2) w[0x81d4 + layer + i] = bank;
    }
}
void mg_c0_map_flip_all(uint8_t *w){
    unsigned i;
    for(i = 0; i < 3; i++) mg_c0_map_flip(w, (uint8_t)i);
}
void mg_c0_map_half_send(const uint8_t *w, uint8_t layer, uint8_t second){
    dma(0x80, rd16(w + 0x91 + 6 * layer) + (second ? 0x200 : 0), ACROSS + 0x800 * layer + (second ? 0x400 : 0), 0x400);
}
/* No apagar da tela: manda metade de uma camada; quando nada mais falta, mostra. */
void mg_c0_map_redraw_send(uint8_t *w){
    unsigned i;
    for(i = 0; i < 3; i++){
        uint8_t *state = w + 0x55a + i;
        if(*state != 1 && *state != 2) continue;
        mg_c0_map_half_send(w, (uint8_t)i, *state == 1);
        if(--*state == 0) w[0x5a] |= (uint8_t)(1 << i);
        break;
    }
    if(w[0x55a] | w[0x55b] | w[0x55c]) return;
    for(i = 0; i < 3; i++) if(w[0x5a] & 1 << i) mg_c0_map_flip(w, (uint8_t)i);
    w[0x5a] = 0;
}
/* Primeiro desenho: 16 linhas de cada camada, com a tela apagada. */
void mg_c0_map_draw(uint8_t *w){
    unsigned i, n;
    for(i = 0; i < 3; i++) w[CELL + 1 + 2 * i] -= 15;
    for(n = 0; n < 16; n++){
        for(i = 0; i < 3; i++){
            mg_c0_map_row_down(w, (uint8_t)i);
            mg_c0_map_row_send(w, (uint8_t)i);
        }
        for(i = 0; i < 3; i++) w[CELL + 1 + 2 * i]++;
    }
    for(i = 0; i < 3; i++) w[CELL + 1 + 2 * i]--;
}

/* ---- camera ---- */
/* Soma a velocidade da camera e a do proprio fundo; ao cruzar uma casa, pede a borda. */
void mg_c0_map_move(uint8_t *w){
    unsigned i;
    for(i = 0; i < 6; i++){                                                /* x e y das tres camadas */
        uint8_t *at = w + 0x5b + 4 * i, *ask = w + 0x585 + (i ^ 1);
        unsigned by = (rd16(w + 0x73 + 2 * i) + rd16(w + 0x547 + 2 * i)) & 0xffff, back = by & 0x8000;
        uint32_t place = rd16(at) | (uint32_t)rd16(at + 2) << 16;
        if(back) by = 0x10000 - by;
        wr16(w + 0x1e, by);
        if(back ? (place & 0xfff) < by : (place & 0xfff) + by > 0xfff){
            *ask = 1;
            w[CELL + i] = (uint8_t)(w[CELL + i] + (back ? -1 : 1));
        }
        place = back ? place - by : place + by;
        wr16(at, place & 0xffff);
        wr16(at + 2, place >> 16);
    }
}

/* ---- carga ---- */
void mg_c0_map_header(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x520, rom + 0x2d8f00 + 33 * rd16(w + 0x82), 33); }
static void unpack_to(uint8_t *w, const uint8_t *rom, uint32_t from, unsigned to, uint8_t bank){
    wr16(w + 0xf3, from & 0xffff);
    w[0xf5] = (uint8_t)(from >> 16);
    wr16(w + 0xf6, to);
    w[0xf8] = bank;
    mg_c0_unpack(w, rom);
}
/* Que tipo de piso e cada ladrilho (7E:7600 e 7E:7700). */
void mg_c0_map_floor(uint8_t *w, const uint8_t *rom){
    unsigned from = rd16(rom + 0x19cd10 + (uint8_t)(w[0x524] * 2)) + 0xa800;
    unpack_to(w, rom, 0xd90000 | (from & 0xffff), 0x7600, 0x7e);
}
void mg_c0_map_colors(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x7200, rom + 0x2dc480 + (w[0x539] << 8), 0x100);
    memcpy(w + 0x7400, w + 0x7200, 0x100);
    wr16(w + 0x7200, 0);
    wr16(w + 0x7400, 0);
}
/* Um pacote de desenhos de 8 KiB, da ROM para o video; pode cruzar o banco. */
static void tiles_send(uint8_t *w, const uint8_t *rom, unsigned vram, uint8_t set){
    const uint8_t *e = rom + 0x1fda00 + (uint8_t)(set * 3);
    unsigned low = rd16(e) + 0xdb00, left;
    mg_hw_out16(0x2116, vram);
    w[0x1a] = set;
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x4301, 0x18);
    wr16(w + 0x2a, low);
    w[0x2c] = (uint8_t)(e[2] + 0xdf + (low >> 16));
    low &= 0xffff;
    mg_hw_out16(0x4302, low);
    mg_hw_out(0x4304, w[0x2c]);
    mg_hw_out(0x4307, w[0x2c]);
    left = 0x10000 - low;
    if(!low || left >= 0x2000) mg_hw_out16(0x4305, 0x2000);
    else{
        mg_hw_out16(0x4305, left);
        wr16(w + 0x1e, 0x2000 - left);
        mg_hw_out(0x420b, 1);
        mg_hw_out(0x4304, (uint8_t)(w[0x2c] + 1));
        mg_hw_out(0x4307, (uint8_t)(w[0x2c] + 1));
        mg_hw_out16(0x4302, 0);
        mg_hw_out16(0x4305, 0x2000 - left);
    }
    mg_hw_out(0x420b, 1);
}
void mg_c0_map_tiles_send(uint8_t *w, const uint8_t *rom, uint16_t vram, uint8_t set){ tiles_send(w, rom, vram, set); }
/* Os quatro pacotes do mapa, sete bits cada um, a partir de $527. */
void mg_c0_map_tiles(uint8_t *w, const uint8_t *rom){
    uint8_t last;
    tiles_send(w, rom, 0x0000, w[0x527] & 0x7f);
    tiles_send(w, rom, 0x1000, rd16(w + 0x527) >> 7 & 0x7f);
    w[0x1b] = rd16(w + 0x528) >> 6 & 0x7f;
    tiles_send(w, rom, 0x1800, w[0x1b]);
    last = rd16(w + 0x529) >> 5 & 0x7f;
    if(last != w[0x1b]) tiles_send(w, rom, 0x2000, last);
}
/* Desenhos da terceira camada, e a cor de cada um dos 64 em 7F:D000. */
void mg_c0_map_tiles_top(uint8_t *w, const uint8_t *rom){
    unsigned set = rd16(w + 0x52a) >> 4 & 0x3f;
    w[0x1a] = (uint8_t)set;
    unpack_to(w, rom, 0xe60000 | ((rd16(rom + 0x26cd60 + 3 * set) + 0x8780) & 0xffff), WORK, 0x7f);
    memcpy(w + HIGH + 0xd000, w + HIGH + WORK, 0x40);
    dma(0x80, 0x3000, WORK + 0x40, 0x1000);
}
/* As casas de 16 x 16 das duas primeiras camadas: baixo e alto vem separados. */
void mg_c0_map_cells(uint8_t *w, const uint8_t *rom){
    unsigned layer, i;
    for(layer = 0; layer < 2; layer++){
        unsigned set = layer ? w[0x52c] >> 1 : rd16(w + 0x52b) >> 2 & 0x7f;
        const uint8_t *e = rom + 0x1fba00 + (uint8_t)(3 * set);
        w[0x1a] = (uint8_t)set;
        unpack_to(w, rom, (uint32_t)(uint8_t)(e[2] + 0xde) << 16 | rd16(e), WORK, 0x7f);
        mg_hw_wram_seek(HIGH + 0xc000 + 0x800 * layer);
        for(i = 0; i < 0x400; i++){
            mg_hw_wram_put(w, w[HIGH + WORK + i]);
            mg_hw_wram_put(w, w[HIGH + WORK + 0x400 + i]);
        }
    }
}
/* Abre a grade desempacotada para 256 casas por linha. */
static void grid_spread(uint8_t *w, unsigned to, uint8_t mask){
    unsigned width = mask == 15 ? 16 : mask == 31 ? 32 : mask == 63 ? 64 : 128, row;
    for(row = 0; row < 64; row++) memmove(w + HIGH + to + 256 * row, w + HIGH + WORK + width * row, width);
    mg_hw_wram_seek(HIGH + WORK + width * 64);
}
void mg_c0_map_grids(uint8_t *w, const uint8_t *rom){
    unsigned layer, i;
    for(layer = 0; layer < 3; layer++){
        unsigned grid = rd16(w + 0x52d + layer) >> (2 * layer) & 0x3ff;
        uint32_t from = (rd24(rom + 0x19cd90 + 3 * grid) + 0xd9d1b0) & 0xffffff;
        wr16(w + 0x1e, layer ? 2 * grid : grid);
        if(grid){
            unpack_to(w, rom, from, WORK, 0x7f);
            grid_spread(w, 0x4000 * layer, w[SIZE + 2 * layer]);
        }else{
            wr16(w + 0xf3, from & 0xffff);
            w[0xf5] = (uint8_t)(from >> 16);
            mg_hw_wram_seek(HIGH + 0x4000 * layer);
            for(i = 0; i < 0x4000; i++) mg_hw_wram_put(w, 0);
        }
    }
}
/* A moldura das janelas escolhida no menu. */
void mg_c0_window_tiles(const uint8_t *w, const uint8_t *rom){
    unsigned from = rd16(rom + 0x2e98 + (uint8_t)(w[0x565] * 2)), i;
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x2e00);
    for(i = 0; i < 28 * 16; i++) mg_hw_out16(0x2118, rd16(rom + 0x2d0000 + ((from + 2 * i) & 0xffff)) | (i & 8 ? 0xff00 : 0));
}

/* Desenho dos personagens do campo (banco C0): monta a lista de sprites em
 * $0300 e manda os desenhos para o video.
 *
 * Cada pessoa usa dois sprites de 16 x 16 (cabeca e corpo); chocobo, armadura
 * e jangada usam seis. $D4, $D6 e $D8 sao as proximas vagas nas tres partes da
 * lista (comum, na frente de tudo e atras). */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define OBJECT 41u
#define CAMERA 0x7b0u
#define HIDDEN 0xef                                                        /* linha fora da tela */
#define SETS 0xd0f2u                                                       /* onde comeca o desenho de cada personagem */
#define SET_BANKS 0xd23cu
#define POSES 0xce3au                                                      /* seis pedacos por pose */

/* ---- preparo ---- */
void mg_c0_sprites_none(uint8_t *w){
    unsigned x;
    memset(w + 0x48, 0, 3);
    for(x = 0; x < 0x30; x += 2) wr16(w + 0x10f7 + x, CAMERA);
}
void mg_c0_who_clear(uint8_t *w){
    unsigned i;
    mg_hw_wram_seek(0x2000);
    for(i = 0; i < 0x4000; i++) mg_hw_wram_put(w, 0xff);
}
static void dma_vram(uint8_t mode, unsigned vram, unsigned from, uint8_t bank, unsigned size){
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, vram);
    mg_hw_out(0x4300, mode);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out16(0x4302, from);
    mg_hw_out(0x4304, bank);
    mg_hw_out(0x4307, bank);
    mg_hw_out16(0x4305, size);
    mg_hw_out(0x420b, 1);
}
void mg_c0_sprite_vram_clear(uint8_t *w){ w[0x81] = 0; dma_vram(9, 0x6000, 0x81, 0, 0x2000); }
void mg_c0_sprite_vram_common(void){ mg_hw_out(0x420b, 0); dma_vram(0x41, 0x7200, 0x3000, 0xd8, 0x1c00); }
void mg_c0_sprites_start(uint8_t *w){
    mg_c0_who_clear(w);
    mg_c0_sprite_vram_clear(w);
    mg_c0_sprite_vram_common();
    mg_c0_sprites_none(w);
}
/* Para cada vaga da lista: byte dos bits extras (7E:7800), mascara e bit. */
void mg_c0_sprite_bits(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 0x100; i++){
        w[0x7800 + i] = (uint8_t)(i >> 4);
        w[0x7900 + i] = rom[0x571c + (i & 15)];
        w[0x7a00 + i] = rom[0x572c + (i & 15)];
    }
}
void mg_c0_sprite_palettes(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x7300, rom + 0x268000, 0x100);
    memcpy(w + 0x7500, rom + 0x268000, 0x100);
}
/* O retrato pedido por uma cena ($0795), em pedacos de 8 x 8. */
void mg_c0_portrait(uint8_t *w, const uint8_t *rom){
    unsigned who = w[0x795], i;
    if(!(w[0x1eb8] & 0x40)) return;
    memcpy(w + 0x75e0, rom + 0x2d5860 + 32 * who, 32);
    mg_hw_out(0x420b, 0);
    mg_hw_out16(0x2116, 0x7000);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x4300, 9);
    mg_hw_out(0x4301, 0x18);
    mg_hw_out16(0x4302, 0);
    mg_hw_out(0x4304, 0);
    mg_hw_out(0x4307, 0);
    mg_hw_out16(0x4305, 0x1000);
    mg_hw_out(0x420b, 1);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x4300, 0x41);
    memcpy(w + 0x2a, rom + 0x51ba + (uint8_t)(who * 2), 2);
    for(i = 0; i < 25; i++){
        mg_hw_out16(0x4302, rom[0x51da + i] * 32u + rd16(w + 0x2a));
        mg_hw_out(0x4304, 0xed);
        mg_hw_out16(0x4305, 0x20);
        mg_hw_out16(0x2116, rom[0x51f3 + i] * 16u + 0x7000);
        mg_hw_out(0x420b, 1);
    }
}
/* Coisas do mapa que nao trocam de pose vao para o video uma vez so. */
void mg_c0_sprite_upload(uint8_t *w, const uint8_t *rom, uint16_t object){
    unsigned set = w[0x879 + object], big, rows;
    w[0x87c + object] |= 0x10;
    memcpy(w + 0x2a, rom + SETS + 2 * set, 2);
    w[0x2c] = rom[SET_BANKS + 2 * set];
    w[0x868 + object] = (uint8_t)((w[0x868 + object] & 0xfe) | w[0x889 + object] >> 7);
    wr16(w + 0x3b, (w[0x889 + object] & 0x7f) * 32u + 0x7000);
    big = w[0x87c + object] & 0x20 ? 2 : 1;                                /* 32 x 32 ou 16 x 16 */
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x4301, 0x18);
    for(w[0x1b] = (uint8_t)((w[0x88c + object] >> 3 & 3) + 1); w[0x1b]; w[0x1b]--){
        memcpy(w + 0x2d, w + 0x3b, 2);
        for(rows = 2 * big; rows; rows--){
            uint32_t from = rd16(w + 0x2a) | (uint32_t)w[0x2c] << 16;
            mg_hw_out(0x420b, 0);
            mg_hw_out16(0x2116, rd16(w + 0x2d));
            mg_hw_out16(0x4302, from);
            mg_hw_out(0x4304, w[0x2c]);
            mg_hw_out16(0x4305, 0x40 * big);
            mg_hw_out(0x420b, 1);
            wr16(w + 0x2d, rd16(w + 0x2d) + 0x100);
            from += 0x40 * big;
            wr16(w + 0x2a, from);
            w[0x2c] = (uint8_t)(from >> 16);
        }
        wr16(w + 0x3b, rd16(w + 0x3b) + 0x20 * big);
    }
}
void mg_c0_sprites_upload(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < w[0x78f]; i++) if((w[0x868 + 0x290 + OBJECT * i] & 0xe0) == 0x80) mg_c0_sprite_upload(w, rom, (uint16_t)(0x290 + OBJECT * i));
}

/* ---- pose de quem anda ---- */
static void set_of(uint8_t *w, const uint8_t *rom, unsigned set){
    memcpy(w + 0x0e, rom + SETS + 2 * set, 2);
    memcpy(w + 0x10, rom + SET_BANKS + 2 * set, 2);
}
static void piece_send(const uint8_t *w, const uint8_t *rom, unsigned at){
    unsigned from = rd16(rom + POSES + at) + rd16(w + 0x0e);
    mg_hw_out16(0x4302, from);
    mg_hw_out16(0x4304, rd16(w + 0x10) + (from >> 16));                    /* banco, e o tamanho no byte alto */
    mg_hw_out16(0x420b, 1);
}
/* Seis objetos por quadro, no intervalo da tela. */
void mg_c0_sprites_send(uint8_t *w, const uint8_t *rom){
    unsigned turn = w[0x47] & 3;
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x4301, 0x18);
    wr16(w + 0x48, rom[0x6777 + turn]);
    memcpy(w + 0x14, rom + 0x693c + 2 * turn, 2);
    for(wr16(w + 0x18, 6); w[0x18]; w[0x18]--){
        unsigned o = rd16(w + 0x10f7 + rd16(w + 0x48));
        mg_hw_out16(0x420b, 0);
        if(o != CAMERA){
            unsigned pose = w[0x876 + o] & 0x3f, vram = rd16(rom + 0x6944 + rd16(w + 0x14));
            set_of(w, rom, w[0x879 + o]);
            mg_hw_out16(0x2116, vram);
            wr16(w + 0x16, vram + 0x100);
            wr16(w + 0x12, pose * 4);
            piece_send(w, rom, 12 * pose);
            piece_send(w, rom, 12 * pose + 2);
            piece_send(w, rom, 12 * pose + 8);
            piece_send(w, rom, 12 * pose + 10);
            mg_hw_out16(0x2116, vram + 0x100);
            piece_send(w, rom, 12 * pose + 4);
            piece_send(w, rom, 12 * pose + 6);
        }
        wr16(w + 0x14, rd16(w + 0x14) + 2);
        wr16(w + 0x48, rd16(w + 0x48) + 2);
    }
}
/* Uma pose do personagem da frente ($11FB), para o mapa-mundi. */
void mg_c0_sprite_send_one(uint8_t *w, const uint8_t *rom, uint8_t pose, uint16_t vram){
    unsigned i;
    mg_hw_out(0x420c, 0);
    mg_hw_out16(0x2116, vram);
    wr16(w + 0x12, (pose & 0x3f) * 12u);
    set_of(w, rom, w[0x11fb]);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x4300, 0x41);
    mg_hw_out(0x2115, 0x80);
    mg_hw_out(0x4301, 0x18);
    for(i = 0; i < 12; i += 2) piece_send(w, rom, rd16(w + 0x12) + i);
}
/* Silhueta do primeiro personagem: so os pontos da cor 1, para os brilhos. */
void mg_c0_sprite_outline(uint8_t *w, const uint8_t *rom){
    unsigned i, j, to = 0;
    memset(w + 0x6000, 0, 0x6c00);
    wr16(w + 0x1e, 0);
    wr16(w + 0x36, 0x6000);
    w[0x38] = 0x7e;
    for(i = 0; i < 4; i++){                                                /* os quatro planos de bits */
        static const uint8_t plane[4] = {0, 1, 0x10, 0x11};
        w[0x2a + 3 * i] = (uint8_t)(rom[SETS] + plane[i]);
        w[0x2b + 3 * i] = rom[SETS + 1];
        w[0x2c + 3 * i] = rom[SET_BANKS];
    }
    for(i = 0; i < 0x6c; i += 2){
        unsigned from = rd16(rom + 0xce46 + i);
        for(j = 0; j < 8; j++, from += 2, to += 2){
            uint8_t bits[4];
            unsigned n;
            for(n = 0; n < 4; n++) bits[n] = mg_c0_peek(w, rom, (rd16(w + 0x2a + 3 * n) | (uint32_t)w[0x2c + 3 * n] << 16) + from);
            w[0x6000 + to] = (uint8_t)(bits[0] & ~(bits[1] | bits[2] | bits[3]));
        }
        wr16(w + 0x24, from);
        to += 16;
    }
    w[0x1a] = 0;
    wr16(w + 0x20, 0x6c);
    wr16(w + 0x22, to);
}

/* ---- lista de sprites ---- */
static const uint16_t part[3][4] = {{0x340, 0x400, 0x504, 0x510}, {0x300, 0x320, 0x500, 0x502}, {0x4c0, 0x4e0, 0x51c, 0x51e}};
static void high_bit(uint8_t *w, unsigned at, unsigned slot, unsigned beyond, uint8_t extra){
    uint8_t *b = w + at + w[0x7800 + slot];
    *b = (uint8_t)((*b & w[0x7900 + slot]) | (beyond & 1 ? w[0x7a00 + slot] : 0) | extra);
}
static unsigned minus(unsigned a, unsigned b, unsigned *carry){            /* sbc de 16 bits */
    unsigned r = a - b - !*carry;
    *carry = r < 0x10000;
    return r & 0xffff;
}
static unsigned take(uint8_t *w, unsigned place, unsigned size){           /* proxima vaga de $D4, $D6 ou $D8 */
    wr16(w + 0xd4 + 2 * place, rd16(w + 0xd4 + 2 * place) - size);
    return rd16(w + 0xd4 + 2 * place);
}
/* Posicao na tela menos a camera, o tremor ($7F) e o pulo. */
static unsigned screen_x(const uint8_t *w, unsigned o, unsigned layer){ return (rd16(w + 0x86a + o) - rd16(w + 0x5c + 8 * layer)) & 0xffff; }
static unsigned screen_y(const uint8_t *w, unsigned o, unsigned layer){ return (rd16(w + 0x86d + o) - rd16(w + 0x60 + 8 * layer) - 1 - rd16(w + 0x7f)) & 0xffff; }
static unsigned layer_of(const uint8_t *w, unsigned o){ return w[0x87c + o] >> 7; }     /* preso ao segundo plano? */
static unsigned place_of(const uint8_t *w, unsigned o){ unsigned p = w[0x88c + o] >> 6; return p > 2 ? 2 : p; }

static void draw_person(uint8_t *w, const uint8_t *rom, unsigned o){
    unsigned layer = layer_of(w, o), x, y = (screen_y(w, o, layer) - rd16(w + 0x86f + o)) & 0xffff, slot, i;
    const uint16_t *at = part[place_of(w, o)];
    uint8_t pose = w[0x876 + o];
    wr16(w + 0x24, y);
    wr16(w + 0x22, y - 16);
    wr16(w + 0x26, y + 16);
    x = (screen_x(w, o, layer) + 8) & 0xffff;
    wr16(w + 0x1e, x);
    if((x + 8) & 0xff00 || w[0x27]) return;
    w[0x1b] = rom[0xcd3a + pose] | w[0x880 + o];
    w[0x1d] = rom[0xcdba + pose] | w[0x881 + o];
    w[0x1a] = rom[0x5b5b + w[0x88f + o]];
    w[0x1c] = (uint8_t)(w[0x1a] + 2);
    slot = take(w, place_of(w, o), 4);
    for(i = 0; i < 2; i++){
        uint8_t *s = w + at[i] + slot;
        s[0] = w[0x1e];
        s[1] = w[0x22 + 2 * i];
        memmove(s + 2, w + 0x1a + 2 * i, 2);
        high_bit(w, at[2 + i], slot, w[0x1f], 0);
    }
}
/* Coisas de um desenho so; podem ir coladas em outro objeto. */
static void draw_thing(uint8_t *w, const uint8_t *rom, unsigned o){
    unsigned layer = layer_of(w, o), on = o, x, slot, place = place_of(w, o), wide = w[0x87c + o] & 0x20, away;
    uint8_t link = w[0x88a + o], *s;
    wr16(w + 0x24, 0);
    wr16(w + 0x20, 0);
    w[0x1a] = w[0x87c + o];
    away = w[0x88b + o] & 1 ? 0x24 : 0x20;
    if(w[0x88b + o] & 2){
        w[away] = (link & 0xe0) >> 1;
        on = rd16(w + 0x799 + 2 * ((link & 0x1f) + 0x10u));
    }else w[away] = (link & 0xe0) >> 4;
    wr16(w + 0x22, screen_y(w, on, layer) + rd16(w + 0x24) - rd16(w + 0x86f + on) - 8);
    wr16(w + 0x26, rd16(w + 0x22) + 0x20);
    x = (screen_x(w, on, layer) + rd16(w + 0x20) + 8) & 0xffff;
    wr16(w + 0x1e, x);
    if((x < 0xffe0 && x >= 0x100) || w[0x27]) return;
    w[0x1b] = (uint8_t)((w[0x868 + o] & 1 ? 0x41 : 1) | w[0x880 + o]);
    w[0x1a] = (uint8_t)(((w[0x45] >> 2 >> (w[0x868 + o] >> 5 & 3)) & rom[0x671d + (w[0x88c + o] >> 3 & 3)]) << (wide ? 2 : 1));
    w[0x1a] = (uint8_t)(w[0x1a] + w[0x889 + o] * 2);
    slot = take(w, place, 4);
    s = w + part[place][0] + slot;
    s[0] = w[0x1e];
    s[1] = w[0x22];
    memmove(s + 2, w + 0x1a, 2);
    w[0x1c] = wide ? (uint8_t)(w[0x7a00 + slot] * 2) : 0;
    high_bit(w, part[place][2], slot, w[0x1f], w[0x1c]);
}

/* Montarias: seis sprites, tres em $0340 e tres em $0400. */
static void put_x(uint8_t *w, unsigned row, unsigned slot, unsigned x){
    wr16(w + 0x2a, x);
    w[(row ? 0x400 : 0x340) + slot] = (uint8_t)x;
    high_bit(w, row ? 0x510 : 0x504, slot, x >> 8, 0);
}
static void put_tile(uint8_t *w, unsigned at, const uint8_t *rom, unsigned table, unsigned x){ memcpy(w + at, rom + table + x, 2); }
static unsigned near_x(unsigned x){ return x < 0x120 || x >= 0xffe0; }
static uint8_t mirror(const uint8_t *w, unsigned o, uint8_t how){ return (w[0x881 + o] & 0x0e) | how; }
static unsigned stride(const uint8_t *w, unsigned o){                      /* quanto ja andou da casa */
    return (rd16(w + 0x871 + o) ? w[0x86a + o] : w[0x86d + o]) >> 2;
}
/* Linhas $26 (pes), $24 (meio) e $22 (cabeca, `rise` acima); 0 se fora da tela. */
static unsigned mount_rows(uint8_t *w, unsigned o, unsigned rise, unsigned span){
    unsigned c = 1, y = minus(screen_y(w, o, 0), 8, &c);
    wr16(w + 0x26, y);
    y = minus(y, 16, &c);
    wr16(w + 0x24, y);
    y = minus(y, rise, &c);
    wr16(w + 0x22, y);
    return !((y + span) & 0xff00);
}
static void draw_armor(uint8_t *w, const uint8_t *rom, unsigned o){
    unsigned x = screen_x(w, o, 0), q, pose, step;
    w[0x1a] = rom[0x5b5b + w[0x88f + o]];
    wr16(w + 0x1e, x);
    wr16(w + 0x20, x + 16);
    if(!mount_rows(w, o, 6, 0x1e) || !near_x(x)) return;
    q = take(w, 0, 12);
    put_x(w, 0, q, (x + 8) & 0xffff);
    put_x(w, 0, q + 4, x);
    put_x(w, 0, q + 8, (x + 16) & 0xffff);
    put_x(w, 1, q, x);
    put_x(w, 1, q + 4, (x + 16) & 0xffff);
    w[0x345 + q] = w[0x349 + q] = w[0x24];
    w[0x401 + q] = w[0x405 + q] = w[0x26];
    w[0x343 + q] = mirror(w, o, w[0x87f + o] == 1 ? 0x60 : 0x20);
    w[0x342 + q] = w[0x1a];
    w[0x1a] = (uint8_t)(w[0x87f + o] << 3);
    step = w[0x1b] = (uint8_t)stride(w, o);
    pose = (uint8_t)((step & 6) + w[0x1a]);
    w[0x341 + q] = (uint8_t)(w[0x22] + (step >> 1 & 1));
    put_tile(w, 0x346 + q, rom, 0x5eb6, pose);
    put_tile(w, 0x34a + q, rom, 0x5ed6, pose);
    put_tile(w, 0x402 + q, rom, 0x5ef6, pose);
    put_tile(w, 0x406 + q, rom, 0x5f16, pose);
    w[0x409 + q] = HIDDEN;
    if(!(w[0x868 + o] & 0x80)) w[0x341 + q] = HIDDEN;                      /* sem ninguem dentro */
}
static void draw_raft(uint8_t *w, const uint8_t *rom, unsigned o){
    unsigned x = screen_x(w, o, 0), q, pose;
    w[0x1a] = rom[0x5b5b + w[0x88f + o]];
    wr16(w + 0x1e, x);
    wr16(w + 0x20, x + 16);
    if(!mount_rows(w, o, 8, 0x1e) || !near_x(x)) return;
    q = take(w, 0, 12);
    put_x(w, 0, q, (x + 8) & 0xffff);
    put_x(w, 0, q + 4, (x + 8) & 0xffff);
    put_x(w, 0, q + 8, x);
    put_x(w, 1, q, (x + 16) & 0xffff);
    put_x(w, 1, q + 4, x);
    put_x(w, 1, q + 8, (x + 16) & 0xffff);
    w[0x349 + q] = w[0x401 + q] = w[0x24];
    w[0x405 + q] = w[0x409 + q] = w[0x26];
    w[0x343 + q] = w[0x347 + q] = mirror(w, o, w[0x87f + o] == 1 ? 0x60 : 0x20);
    w[0x342 + q] = w[0x1a];
    w[0x346 + q] = (uint8_t)(w[0x1a] + 2);
    pose = (uint8_t)(w[0x87f + o] * 2);
    w[0x341 + q] = w[0x22];
    w[0x345 + q] = (uint8_t)(w[0x22] + 16);
    put_tile(w, 0x34a + q, rom, 0x609a, pose);
    put_tile(w, 0x402 + q, rom, 0x60a2, pose);
    put_tile(w, 0x406 + q, rom, 0x60aa, pose);
    put_tile(w, 0x40a + q, rom, 0x60b2, pose);
    if(!(w[0x868 + o] & 0x80)) w[0x341 + q] = w[0x345 + q] = HIDDEN;
}
/* Chocobo de frente ou de costas; `t` = onde comecam as tabelas da direcao. */
static void chocobo_along(uint8_t *w, const uint8_t *rom, unsigned o, unsigned q, unsigned pose, unsigned t){
    unsigned x = rd16(w + 0x1e);
    high_bit(w, 0x510, q, x >> 8, 0);
    high_bit(w, 0x504, q + 4, x >> 8, 0);
    high_bit(w, 0x504, q + 8, x >> 8, 0);
    put_x(w, 0, q, (x + rd16(rom + t + pose)) & 0xffff);
    w[0x341 + q] = (uint8_t)(w[0x24] + rom[t + 8 + pose]);
    put_tile(w, 0x342 + q, rom, t + 0x18, pose);
    put_tile(w, 0x34a + q, rom, t + 0x28, pose);
    put_tile(w, 0x402 + q, rom, t + 0x30, pose);
    w[0x347 + q] = mirror(w, o, rom[t + 0x21 + pose]);
    w[0x346 + q] = w[0x1a];
    w[0x344 + q] = w[0x348 + q] = w[0x400 + q] = w[0x1e];
    w[0x345 + q] = (uint8_t)(w[0x22] + rom[t + 0x10 + pose]);
    w[0x349 + q] = w[0x24];
    w[0x401 + q] = w[0x26];
    w[0x405 + q] = w[0x409 + q] = HIDDEN;
    if(!(w[0x868 + o] & 0x80)) w[0x345 + q] = HIDDEN;
}
/* Chocobo de lado. */
static void chocobo_across(uint8_t *w, const uint8_t *rom, unsigned o, unsigned q, unsigned pose, unsigned right){
    static const uint16_t table[2][4] = {{0x64d5, 0x64cd, 0x64e5, 0x64dd}, {0x63cd, 0x63d5, 0x63dd, 0x63e5}};
    unsigned x = rd16(w + 0x20), rider = (rd16(w + 0x1e) + (right ? 0xfffdu : 3)) & 0xffff;
    put_x(w, 0, q, rider);
    put_x(w, 0, q + 4, rider);
    put_x(w, 0, q + 8, (x + 16) & 0xffff);
    put_x(w, 1, q, (x + 16) & 0xffff);
    put_x(w, 1, q + 4, x);
    put_x(w, 1, q + 8, x);
    w[0x341 + q] = (uint8_t)(w[0x22] + rom[0x63c5 + pose]);
    w[0x345 + q] = (uint8_t)(w[0x341 + q] + 16);
    w[0x343 + q] = w[0x347 + q] = mirror(w, o, right ? 0x60 : 0x20);
    w[0x342 + q] = w[0x1a];
    w[0x346 + q] = w[0x1c];
    w[0x349 + q] = w[0x409 + q] = w[0x24];
    w[0x401 + q] = w[0x405 + q] = (uint8_t)(w[0x24] + 16);
    put_tile(w, 0x34a + q, rom, table[right][0], pose);
    put_tile(w, 0x40a + q, rom, table[right][1], pose);
    put_tile(w, 0x402 + q, rom, table[right][2], pose);
    put_tile(w, 0x406 + q, rom, table[right][3], pose);
    if(!(w[0x868 + o] & 0x80)) w[0x341 + q] = w[0x345 + q] = HIDDEN;
}
static void draw_chocobo(uint8_t *w, const uint8_t *rom, unsigned o){
    unsigned x = screen_x(w, o, 0), pose = stride(w, o) & 6, q;
    uint8_t side = w[0x87f + o];
    w[0x1a] = rom[0x5b5b + w[0x88f + o]];
    w[0x1c] = (uint8_t)(w[0x1a] + 2);
    wr16(w + 0x20, x);
    wr16(w + 0x1e, x + 8);
    if(!mount_rows(w, o, 4, 0x1c) || !near_x(rd16(w + 0x1e))) return;
    q = take(w, 0, 12);
    if(!(side & 1)){
        wr16(w + 0x2a, rd16(w + 0x1e));
        chocobo_along(w, rom, o, q, pose, side ? 0x62b9 : 0x61e0);
    }else chocobo_across(w, rom, o, q, pose, side == 1);
}
/* O personagem da frente sai na frente ou atras do que esta na ponte ($B4). */
void mg_c0_sprites_lead(uint8_t *w){
    unsigned lead = rd16(w + 0x803);
    if(w[0x868 + lead] & 0x60 || !(w[0x867 + lead] & 0x80)){
        w[0x4b9] = w[0x4bd] = w[0x3f9] = w[0x3fd] = HIDDEN;
        return;
    }
    memmove(w + 0x4bc, w + 0x49c, 4);
    if(rd16(w + 0xb4) == 0xf8){
        memmove(w + 0x3f8, w + 0x3dc, 4);
        wr16(w + 0x4b8, 0xefef);
    }else{
        memmove(w + 0x4b8, w + 0x3dc, 4);
        wr16(w + 0x3f8, 0xefef);
    }
    wr16(w + 0x3fc, 0xefef);
    wr16(w + 0x3dc, 0xefef);
    wr16(w + 0x49c, 0xefef);
}
void mg_c0_sprites_draw(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_hw_wram_seek(0x300);
    for(i = 0; i < 0x200; i++) mg_hw_wram_put(w, HIDDEN);
    mg_hw_wram_seek(0x500);
    for(i = 0; i < 0x20; i++) mg_hw_wram_put(w, 0);
    for(i = 0; i < 12; i += 2){                                            /* a pose ja mandada ao video */
        unsigned o = rd16(w + 0x10f7 + rom[0x6777 + (w[0x47] & 3)] + i);
        if(o != CAMERA) w[0x876 + o] = w[0x877 + o];
    }
    wr16(w + 0xd4, 0xa0);
    wr16(w + 0xd6, 0x20);
    wr16(w + 0xd8, 0x20);
    w[0xdc] = 0;
    for(w[0xde] = 24; w[0xde]; w[0xde]--, w[0xdc] += 2){
        unsigned o;
        if(w[0xdc] >= w[0xdd]) continue;
        memmove(w + 0xda, w + 0x803 + w[0xdc], 2);
        o = rd16(w + 0xda);
        if(!(w[0x867 + o] & 0x80)) continue;
        if((w[0x868 + o] & 0xe0) == 0x80) draw_thing(w, rom, o);
        else switch(w[0x88c + o] & 0x20 ? 0 : w[0x868 + o] & 0x60){
        case 0: draw_person(w, rom, o); break;
        case 0x20: draw_chocobo(w, rom, o); break;
        case 0x40: draw_armor(w, rom, o); break;
        default: draw_raft(w, rom, o);
        }
    }
    mg_c0_sprites_lead(w);
}
/* Os quatro pedacos de cenario que cobrem o grupo (ver mg_c0_overlay). */
void mg_c0_overlay_draw(uint8_t *w){
    unsigned x;
    for(x = 0; x < 16; x += 4){
        const uint8_t *from = w + 0x763 + x;
        uint8_t *front = w + 0x3e0 + x, *back = w + 0x4a0 + x, *s;
        unsigned ahead = w[0x74] && !(w[0x74] & 0x80), below = w[0x76] && !(w[0x76] & 0x80);
        w[0x1a] = (uint8_t)(from[0] - (ahead ? ((w[0x5c] - 1) & 15) + 1 : w[0x5c] & 15));
        w[0x1b] = (uint8_t)(from[1] - (below ? ((w[0x60] - 1) & 15) + 1 : w[0x60] & 15) - w[0x7f]);
        if(!from[2]) continue;
        s = from[3] & 1 ? back : front;
        s[0] = w[0x1a];
        s[1] = w[0x1b];
        s[2] = from[2];
        s[3] = from[3] & 0xce;
        (from[3] & 1 ? front : back)[1] = HIDDEN;
    }
}
/* Relogio das cenas com tempo contado: minutos e segundos no canto. */
void mg_c0_timer_draw(uint8_t *w, const uint8_t *rom){
    static const uint8_t x[5] = {0xc8, 0xd0, 0xe0, 0xe8, 0xd8};
    unsigned seconds = rd16(w + 0x1189) / 60, i;
    if(!(w[0x1188] & 0x40)) return;
    w[0x1d] = (uint8_t)(seconds % 10);
    w[0x1c] = (uint8_t)(seconds / 10 % 6);
    w[0x1b] = (uint8_t)(seconds / 60 % 10);
    w[0x1a] = (uint8_t)(seconds / 600);
    for(i = 0; i < 5; i++){
        uint8_t *s = w + 0x30c + 4 * i;
        s[0] = x[i];
        s[1] = 0xcc;
        s[2] = i < 4 ? rom[0x6ad1 + w[0x1a + i]] : 0x84;
        s[3] = 0x31;
    }
}
/* Os algarismos do relogio, com sombra, na memoria de video. */
static void digit_send(const uint8_t *rom, unsigned at, unsigned blank){
    unsigned i;
    for(i = 0; i < 16; i += 2){
        mg_hw_out(0x2118, rom[0x48b00 + at + i] ^ rom[0x48b01 + at + i]);
        mg_hw_out(0x2119, rom[0x48b01 + at + i]);
    }
    while(blank--) mg_hw_out16(0x2118, 0);
}
void mg_c0_timer_font(const uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(!(w[0x521] & 0x80)) return;
    mg_hw_out(0x2115, 0x80);
    mg_hw_out16(0x2116, 0x7600);
    for(i = 0; i < 0x80; i += 16) digit_send(rom, i, i == 0x70 ? 0x118 : 0x18);
    for(; i < 0xa0; i += 16) digit_send(rom, i, 0x18);
    digit_send(rom, 0xd0, 0x1a0);
}

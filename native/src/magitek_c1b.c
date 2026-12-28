/* Batalha na tela (banco C1), segunda parte: desenho dos inimigos, bonecos por
 * listas de pecas e os numeros de dano. Tabelas lidas da ROM. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C2(a) (0x20000u + (a))
#define FOES 0x127000u                                                     /* D2:7000: desenho, cores e forma de cada inimigo */
#define CANVAS 0xae3f                                                      /* onde os desenhos sao montados */
#define FOE_MAP 0xa97f                                                     /* mapa da camada dos inimigos */

/* ---- mapa da camada dos inimigos ---- */
void mg_c1_unpack_target(uint8_t *w){ w[0xf6] = 0; w[0xf7] = 0xc4; w[0xf8] = 0x7f; }
static unsigned hidden_bits(uint8_t *w, unsigned at){
    unsigned x, bit;
    w[at] = 0;
    for(x = 0; x < 12; x += 2){
        bit = w[0x80f4 + x] & 1;
        w[at] = (uint8_t)(((w[0x80f4 + x] >> 1) | w[at]) >> 1 | bit << 7);
    }
    w[at] >>= 2;
    return w[at];
}
void mg_c1_foes_hidden(uint8_t *w){ hidden_bits(w, 0x24); }
void mg_c1_foes_hidden_keep(uint8_t *w){ hidden_bits(w, 0x88d1); }
static void map_fill(uint8_t *w, unsigned value){
    unsigned i;
    for(i = 0; i < 0x4c0; i += 2) wr16(w + FOE_MAP + i, value);
}
void mg_c1_foe_map_blank(uint8_t *w){ map_fill(w, 0x01ee); }
void mg_c1_foe_map_clear(uint8_t *w){ map_fill(w, 0x02ee); }
/* Recorta o desenho na borda da tela e acha onde ele comeca no mapa. */
void mg_c1_foe_clip(uint8_t *w){
    w[0x1e] = w[0x10];
    if(((w[0x14] + w[0x10]) & 0xff) >= 0x20) w[0x1e] = (uint8_t)(0x20 - w[0x14]);
    if(((w[0x16] + w[0x12]) & 0xff) >= 0x13) w[0x12] = (uint8_t)(0x13 - w[0x16]);
    w[0x11] = w[0x13] = w[0x15] = w[0x17] = w[0x1f] = w[0x21] = 0;
    wr16(w + 0x14, 2 * w[0x14]);
    wr16(w + 0x1a, 64 * w[0x16] + rd16(w + 0x14) + FOE_MAP);
    wr16(w + 0x10, 2 * w[0x10]);
    wr16(w + 0x1e, 2 * w[0x1e]);
}
/* Um inimigo no mapa, virado se for o caso. */
void mg_c1_foe_map_draw(uint8_t *w, unsigned x){
    unsigned y, tile, flip = (w[0x80f3 + x] ^ w[0x617e + x]) & 1;
    mg_c1_foe_clip(w);
    if(flip) wr16(w + 0x18, (rd16(w + 0x18) + (rd16(w + 0x10) >> 1) - 1) | 0x4000);
    do{
        tile = rd16(w + 0x18);
        for(y = 0; y != rd16(w + 0x1e); y += 2, tile += flip ? 0xffff : 1) wr16(w + rd16(w + 0x1a) + y, tile);
        wr16(w + 0x18, rd16(w + 0x18) + 0x10);
        wr16(w + 0x1a, rd16(w + 0x1a) + 0x40);
        wr16(w + 0x12, rd16(w + 0x12) - 1);
    }while(rd16(w + 0x12));
}
/* Os inimigos marcados em $24, com as cores de cada um. */
void mg_c1_foes_draw(uint8_t *w, const uint8_t *rom){
    unsigned x;
    w[0x22] = w[0x24];
    w[0x10] = 0;
    for(x = 0; x < 12; x += 2, w[0x22] >>= 1){
        if(!(w[0x22] & 1)) continue;
        w[0x80ff + x] = w[0x10];
        memcpy(w + 0x7e60 + (w[0x10] << 5 & 0xff), w + 0x7f00 + ((w[0x80db + x] >> 1) << 5 & 0xff), 32);
        w[0x12] = 0;
        w[0x10]++;
    }
    for(x = 0; x < 12; x += 2){
        unsigned mine = w[0x24] & 1;
        w[0x24] >>= 1;
        if(!mine) continue;
        w[0x14] = w[0x80c3 + x] >> 3;
        w[0x16] = w[0x80cf + x] >> 3;
        w[0x10] = w[0x812f + x];
        w[0x12] = w[0x8130 + x];
        w[0x22] = (uint8_t)((w[0x80ff + x] + 3) << 2);
        w[0x19] = w[0x8100 + x] | w[0x22] | 3;
        memcpy(w + 0x26, rom + C2(0xc474) + x, 2);
        w[0x18] = w[rd16(w + 0x26) + 2];
        mg_c1_foe_map_draw(w, x);
    }
}
void mg_c1_foes_draw_some(uint8_t *w, const uint8_t *rom, uint8_t which){
    w[0x24] = which & w[0x201e] & w[0x61ab] & w[0xe9e6];
    mg_c1_foes_draw(w, rom);
}
void mg_c1_foes_draw_only(uint8_t *w, const uint8_t *rom, uint8_t which){
    mg_c1_lines_clear(w);
    mg_c1_foe_map_clear(w);
    mg_c1_foes_draw_some(w, rom, which);
}
void mg_c1_foes_draw_all(uint8_t *w, const uint8_t *rom){
    mg_c1_lines_clear(w);
    mg_c1_foe_map_clear(w);
    mg_c1_foes_hidden(w);
    w[0x24] &= w[0x201e] & w[0x61ab] & w[0xe9e6] & w[0x6191];
    mg_c1_foes_draw(w, rom);
}

/* ---- desenho dos inimigos ---- */
void mg_c1_canvas_clear(uint8_t *w){ memset(w + CANVAS, 0, 0x2000); }
/* Centraliza a imagem de quem virou sapo ou imp dentro do tamanho original. */
void mg_c1_foe_center(uint8_t *w, const uint8_t *rom){
    memmove(w + 0x22, w + 0x812f + (2 * w[0x81a7] & 0xff), 2);
    wr16(w + 0x26, rd16(rom + C2(0xbb70) + 2 * w[0x22]) + rd16(rom + C2(0xbb92) + 2 * w[0x23]));
}
/* $64 (24 bits) passa a apontar para o banco dos desenhos. */
void mg_c1_foe_art_base(uint8_t *w){
    unsigned long at = rd16(w + 0x64) + ((unsigned long)w[0x66] << 16) + 0xe97000ul;
    wr16(w + 0x64, (unsigned)(at & 0xffff));
    w[0x66] = (uint8_t)(at >> 16);
}
static void foe_header(uint8_t *w, const uint8_t *foe){
    wr16(w + 0x81a8, rd16(foe) & 0x7fff);
    w[0x81ac] = (foe[1] & 0x80) | foe[2] >> 1;
    w[0x81ab] = w[0x81ac] >> 5 & 1;
    w[0x81aa] = foe[4];
}
static void foe_place(uint8_t *w, const uint8_t *rom, unsigned table, unsigned offset, unsigned center){
    const uint8_t *at;
    unsigned first;
    w[0x14] = 0xc2;
    wr16(w + 0x12, rd16(rom + C2(0xd01a) + 2 * table) + offset);
    at = rom + C2(rd16(w + 0x12));
    first = rd16(at) + CANVAS;
    wr16(w + 0x61, (first & 0xffff) + center + (center ? first >> 16 : 0));
    wr16(w + 0x12, rd16(w + 0x12) + 2);
    memcpy(w + 0x8256, at + 2, 2);
    wr16(w + 0x64, rd16(w + 0x81a8) << 3);
    wr16(w + 0x8254, 0);
    w[0x66] = w[0x81a9] >> 5;
    mg_c1_foe_art_base(w);
}
/* Prepara o desenho do inimigo da formacao. */
void mg_c1_foe_prepare(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x = 2 * who & 0xff, at;
    w[0x81a7] = who;
    wr16(w + 0x26, 0);
    at = 5 * rd16(w + 0x2001 + x) & 0xffff;
    wr16(w + 0x16, (rom[FOES + at + 2] << 8 | rom[FOES + at + 3]) & 0x3ff);
    if(w[0x62c2 + who]){ mg_c1_foe_center(w, rom); at = 0x816; }
    foe_header(w, rom + FOES + at);
    wr16(w + 0x10, 4 * who & 0xff);
    foe_place(w, rom, w[0x2000] & 0x7f, rd16(w + 0x10), rd16(w + 0x26));
    memmove(w + 0x8117 + x, w + 0x16, 2);
}
/* Prepara o desenho de numero $10, sozinho (invocacoes e chefes). */
void mg_c1_foe_prepare_alone(uint8_t *w, const uint8_t *rom){
    unsigned at = 5 * rd16(w + 0x10) & 0xffff;
    wr16(w + 0x6169, ((rom[FOES + at + 2] << 8 | rom[FOES + at + 3]) & 0x3ff) << 4);
    foe_header(w, rom + FOES + at);
    foe_place(w, rom, 6, 0, 0);
}
/* A forma: um bit por casa de 8 x 8; dela sai o tamanho. */
void mg_c1_foe_shape(uint8_t *w, const uint8_t *rom){
    const uint8_t *from;
    unsigned x, y, bits = 0, shape = rd16(w + 0x81aa);
    memset(w + 0x822d, 0, 0x20);
    if(w[0x81ac] & 0x40){
        from = rom + 0x120000 + (((shape << 5) + rd16(rom + 0x12a822)) & 0xffff);
        memcpy(w + 0x822d, from, 0x20);
    }else{
        from = rom + 0x120000 + (((shape << 3) + rd16(rom + 0x12a820)) & 0xffff);
        for(y = 0; y < 8; y++) w[0x822d + 2 * y] = from[y];
    }
    for(x = 0; x < 0x20 && rd16(w + 0x822d + x); x += 2) bits |= rd16(w + 0x822d + x);
    bits = (bits << 8 | bits >> 8) & 0xffff;
    for(y = 0; y < 16; y++) if(bits >> (15 - y) & 1) wr16(w + 0x12, y);
    wr16(w + 0x10, 0);
    x >>= 1;
    w[0x8253] = x < w[0x8257] ? (uint8_t)x : w[0x8257];
    y = (w[0x12] + 1) & 0xff;
    w[0x8251] = w[0x8252] = y < w[0x8256] ? (uint8_t)y : w[0x8256];
    w[0x824d] = w[0x824e] = 0;
}
void mg_c1_foe_shape_alone(uint8_t *w, const uint8_t *rom){
    mg_c1_foe_shape(w, rom);
    w[0x616b] = w[0x8251];
    w[0x616c] = w[0x8253];
}
void mg_c1_foe_size(uint8_t *w, const uint8_t *rom){
    unsigned x, kind;
    mg_c1_foe_shape(w, rom);
    if(w[0x62c2 + w[0x8258]]) return;
    x = 2 * w[0x8258] & 0xff;
    w[0x812f + x] = w[0x8251];
    w[0x8130 + x] = w[0x8253];
    kind = rd16(w + 0x2001 + x);
    if(kind == 0x106) wr16(w + 0x812f + x, 0x0e10);
    wr16(w + 0x8057 + x, rom[0xf3600 + kind]);
}
/* A proxima casa da forma tem desenho? */
unsigned mg_c1_shape_next(uint8_t *w){
    unsigned v;
    if(!w[0x824d]){
        w[0x824d] = 0x10;
        w[0x8250] = w[0x822d + w[0x824e]];
        w[0x824f] = w[0x822e + w[0x824e]];
        w[0x824e] = (uint8_t)(w[0x824e] + 2);
    }
    w[0x824d]--;
    v = rd16(w + 0x824f);
    wr16(w + 0x824f, v << 1);
    return v >> 15;
}
/* Uma casa do desenho, de 8 ou 16 cores; devolve a posicao da proxima. */
unsigned mg_c1_foe_tile(uint8_t *w, const uint8_t *rom, unsigned y){
    const uint8_t *from = rom + ((((unsigned long)w[0x66] << 16 | rd16(w + 0x64)) - 0xc00000ul + rd16(w + 0x8254)) & 0x3ffffful);
    unsigned to = (y + rd16(w + 0x61)) & 0xffff, i;
    if(w[0x81ac] & 0x80){
        wr16(w + 0x8254, rd16(w + 0x8254) + 0x18);
        memcpy(w + to, from, 16);
        for(i = 0; i < 8; i++) wr16(w + to + 16 + 2 * i, from[16 + i]);
    }else{
        wr16(w + 0x8254, rd16(w + 0x8254) + 0x20);
        memcpy(w + to, from, 32);
    }
    wr16(w + 0x10, to + 32);
    wr16(w + 0x12, 0);
    return (y + 0x20) & 0xffff;
}
void mg_c1_foe_unpack(uint8_t *w, const uint8_t *rom){
    unsigned y;
    do{
        y = 0;
        do y = mg_c1_shape_next(w) ? mg_c1_foe_tile(w, rom, y) : (y + 0x20) & 0xffff; while(--w[0x8252]);
        w[0x824d] = 0;
        w[0x8252] = w[0x8251];
        wr16(w + 0x61, rd16(w + 0x61) + 0x200);
    }while(--w[0x8253]);
}
/* O mesmo, guardando so as casas com desenho e o mapa delas em 7F:`map`. */
void mg_c1_foe_unpack_map(uint8_t *w, const uint8_t *rom, unsigned map){
    unsigned y, tile;
    wr16(w + 0x14, map);
    w[0x16] = 0x7f;
    w[0x18] = 0;
    wr16(w + 0x1a, 0);
    do{
        y = 0;
        w[0x1c] = 0;
        do{
            tile = 0x3f;
            if(mg_c1_shape_next(w)){
                y = mg_c1_foe_tile(w, rom, y);
                tile = w[0x18]++;
                w[0x1c]++;
            }
            w[0x10000 + rd16(w + 0x14) + rd16(w + 0x1a)] = (uint8_t)tile;
            wr16(w + 0x1a, rd16(w + 0x1a) + 2);
        }while(--w[0x8252]);
        w[0x824d] = 0;
        w[0x8252] = w[0x8251];
        wr16(w + 0x1c, w[0x1c] << 5);
        wr16(w + 0x14, rd16(w + 0x14) + 0x100);
        wr16(w + 0x61, rd16(w + 0x61) + rd16(w + 0x1c));
        wr16(w + 0x1a, 0);
    }while(--w[0x8253]);
}
/* Ate tres jogos de cores diferentes para a formacao. */
void mg_c1_foes_colors(uint8_t *w, const uint8_t *rom){
    unsigned x, y, i, many = 0, set;
    for(x = 0; x < 12; x += 2){
        set = rd16(w + 0x8117 + x);
        if(set == 0xffff) continue;
        for(y = 0; y < 12 && rd16(w + 0x8123 + y) != set; y += 2){}
        if(y < 12) continue;
        wr16(w + 0x8123 + many, set);
        many += 2;
    }
    for(x = 0; x < 12; x += 2){
        for(y = 0; y < 6 && rd16(w + 0x8123 + y) != rd16(w + 0x8117 + x); y += 2){}
        wr16(w + 0x80db + x, y < 6 ? y : 0);
        wr16(w + 0x80dc + x, 0x31);
        wr16(w + 0x8100 + x, 0x20);
    }
    for(y = 0; y < 6; y += 2){
        set = rd16(w + 0x8123 + y) << 4;
        for(i = 0; i < 32; i++) w[0x7f00 + 16 * y + i] = rom[0x127820 + ((set + i) & 0xffff)];
    }
    wr16(w + 0x10, 0x7f60);
}
void mg_c1_canvas_send(uint8_t *w){
    wr16(w + 0x36, 0x2000);
    mg_c1_video_send(w, 0x7e, CANVAS, 0x3000);
}

/* ---- bonecos ---- */
/* O nono bit da posicao horizontal fica na tabela alta. */
static void far_side(uint8_t *w, unsigned y){ w[0x500 + w[0xa17f + y]] |= w[0xa77f + y]; }
/* Um objeto da lista: varias pecas. O deslocamento 7F tambem conta como negativo, por causa da comparacao com FF. */
void mg_c1_object_draw(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned y = 4 * w[0x71], at, v, down;
    wr16(w + 0x7afa, x);
    w[0x3c] = w[0x64e4 + x];
    memmove(w + 0x36, w + 0x64df + x, 4);
    memmove(w + 0x3a, w + 0x64e5 + x, 2);
    at = rd16(rom + C2(w[0x3a] & 0x40 ? 0xc424 : 0xc3e4) + 2 * w[0x64e3 + x]);
    for(; w[at] != 0xff; at = (at + 4) & 0xffff, y += 4, w[0x71]++){
        v = w[at] + w[0x36];
        w[0x300 + y] = (uint8_t)v;
        if(((v >> 8) + w[0x37] + (w[at] >= 0x7f)) & 1){ wr16(w + 0x3e, at); far_side(w, y); }
        v = w[at + 1] + w[0x38];
        w[0x3e] = down = v & 0xff;
        if(((v >> 8) + w[0x39] + (w[at + 1] >> 7)) & 1){ if(down < 0xe0) down = 0xe0; }
        else if(down >= 0x97) down = 0xe0;
        w[0x301 + y] = (uint8_t)down;
        w[0x302 + y] = (uint8_t)(w[at + 2] + w[0x3c]);
        w[0x303 + y] = w[at + 3] | w[0x3b];
    }
}
static void objects_draw(uint8_t *w, const uint8_t *rom, unsigned x, unsigned behind){
    if(w[0x60aa] && (w[0x0e] & 1)) w[0x7afc] = 2;
    else{
        if(w[0x7b0d] & 0x80) return;
        w[0x7afc] = w[0x7b0d] & 0x0f;
    }
    do{
        if(w[0x64de + x] && (behind ? w[0x64e7 + x] != 0 : !(w[0x6f86 + x] & 3) && !w[0x64e7 + x])) mg_c1_object_draw(w, rom, x);
        x += 0x10;
    }while(--w[0x7afc]);
}
void mg_c1_objects_back(uint8_t *w, const uint8_t *rom, unsigned x){ objects_draw(w, rom, x, 1); }
void mg_c1_objects_front(uint8_t *w, const uint8_t *rom, unsigned x){ objects_draw(w, rom, x, 0); }
/* Os objetos presos a quem esta em $7B, ou so os do proprio. */
static void objects_owned(uint8_t *w, const uint8_t *rom, unsigned x, unsigned behind){
    unsigned y;
    if(!w[0x62d1]){ objects_draw(w, rom, x, behind); return; }
    for(y = 0; y < 10; y++) if(w[0x6142 + y] == w[0x7b]) objects_draw(w, rom, rd16(rom + C2(0xce8b) + 2 * y), behind);
}
void mg_c1_objects_owned_back(uint8_t *w, const uint8_t *rom, unsigned x){ objects_owned(w, rom, x, 1); }
void mg_c1_objects_owned_front(uint8_t *w, const uint8_t *rom, unsigned x){ objects_owned(w, rom, x, 0); }
/* Um dos dois desenhos do passo de cada aliado. */
void mg_c1_ally_step(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x = 2 * (who & 3);
    w[0x36] = w[0xe9da] >> 1 & 8;
    memcpy(w + 0xe9d2 + x, rom + C2(0xbf43) + x + w[0x36], 2);
}
/* O rastro de quem se move rapido: guarda os ultimos lugares e repete dois. */
void mg_c1_ally_trail(uint8_t *w, uint8_t who){
    unsigned x, i, y;
    if((who & 3) != w[0x62d3] || !w[0x62d4]) return;
    if(!(w[0x0e] & w[0x62d5])){
        memmove(w + 0x62de, w + 0x62d6, 0x38);
        x = 4 * (w[0x71] - 2u) & 0xffff;
        memmove(w + 0x62d6, w + 0x300 + x, 8);
    }
    x = 4 * w[0x71];
    y = w[0x0e] & 1 ? 8 : 0;
    for(i = 0; i < 4; i++) memmove(w + 0x300 + x + 8 * i, w + 0x62d6 + 16 * i + y, 8);
    w[0x71] = (uint8_t)(w[0x71] + 8);
}

/* ---- numeros e avisos sobre as cabecas ---- */
/* Onde fica quem esta em $3A (80 a 83 aliados, 0 a 5 inimigos); 1 se nao esta na tela. */
unsigned mg_c1_target_place(uint8_t *w, const uint8_t *rom){
    unsigned who;
    if(w[0x3a] & 0x80){
        who = w[0x3a] &= 3;
        if(!(mg_c1_bit(rom, who) & w[0x201d] & w[0x61ac])) return 1;
        w[0x2c] = w[0x7b10 + who];
        w[0x38] = w[0x8043 + 2 * who];
        memmove(w + 0x36, w + 0x8033 + 2 * who, 2);
        return 0;
    }
    who = w[0x3a];
    w[0x3a] = (uint8_t)(who + 4);
    if(!(mg_c1_bit(rom, who) & w[0x201e] & w[0x61ab])) return 1;
    w[0x38] = w[0x8027 + 2 * who];
    memmove(w + 0x36, w + 0x800f + 2 * who, 2);
    w[0x2c] = ((w[0x80f3 + 2 * who] ^ w[0x617e + 2 * who]) & 1) ^ 1;
    return 0;
}
/* Sobe $36/$38 pelo arco do numero: `step` no arco, `lean` para o lado. */
static void bounce(uint8_t *w, const uint8_t *rom, uint8_t step, uint8_t lean){
    w[0x3c] = rom[C2(0xcf93) + step];
    w[0x40] = lean;
    w[0x41] = lean & 0x80 ? 0xff : 0;
    wr16(w + 0x36, rd16(w + 0x36) - rd16(w + 0x40));
    w[0x38] = (uint8_t)(w[0x38] - w[0x3c]);
}
/* Duas pecas lado a lado em $36, $38. */
static void number_draw(uint8_t *w, uint8_t look, uint8_t down, uint8_t tile){
    unsigned y = 4 * w[0x71];
    w[0x303 + y] = w[0x307 + y] = look;
    w[0x300 + y] = w[0x36];
    if(w[0x37] & 1) far_side(w, y);
    wr16(w + 0x36, rd16(w + 0x36) + 0x10);
    w[0x304 + y] = w[0x36];
    if(w[0x37] & 1) far_side(w, y + 4);
    w[0x301 + y] = w[0x305 + y] = down;
    w[0x302 + y] = tile;
    w[0x306 + y] = (uint8_t)(tile + 2);
    w[0x71] = (uint8_t)(w[0x71] + 2);
}
/* Os numeros de um golpe em varios alvos (ate quatro ao mesmo tempo). */
void mg_c1_hit_number(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned down;
    if(w[0x6322 + x] == 0x40){ w[0x631a + x] = w[0x6322 + x] = 0; return; }
    bounce(w, rom, w[0x6322 + x], w[0x6326 + x]);
    w[0x6322 + x]++;
    w[0x3a] = w[0x3a] < 4 ? 0xff : w[0x80e8 + 2 * (w[0x3a] - 4)];
    down = w[0x38];
    number_draw(w, (w[0x631a + x] & 0x80 ? 0x3a : 0x38) & w[0x3a], (uint8_t)(down >= 0x97 ? 0xe0 : down), rom[C2(0xe394) + x]);
}
void mg_c1_hit_numbers(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x;
    uint8_t place;
    w[0x6141] = w[0x3a] = who;
    if(mg_c1_target_place(w, rom)){
        for(x = 0; x < 4; x++) if((w[0x631a + x] & 0x7f) && w[0x631e + x] == w[0x3a]) w[0x631a + x] = w[0x6322 + x] = 0;
        return;
    }
    for(x = 0; x < 4; x++){
        if(!(w[0x631a + x] & 0x7f) || w[0x631e + x] != w[0x3a]) continue;
        place = w[0x3a];
        wr16(w + 0x3c, x);
        w[0x3a] = w[0x6141];
        mg_c1_target_place(w, rom);
        mg_c1_hit_number(w, rom, x);
        w[0x3a] = place;
    }
}
/* Tudo o que salta sobre a cabeca de um lutador. */
void mg_c1_target_numbers(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned x, hidden;
    mg_c1_hit_numbers(w, rom, who);
    w[0x3a] = who;
    if(!w[0x7b3e]) return;
    hidden = mg_c1_target_place(w, rom);
    x = w[0x3a];
    if(hidden || !(w[0x7b3f + x] & 0x7f) || w[0x7b49 + x] == 0x40){ w[0x7b3f + x] = w[0x7b49 + x] = 0; return; }
    bounce(w, rom, w[0x7b49 + x], w[0x7b53 + x]);
    w[0x7b49 + x]++;
    number_draw(w, w[0x7b3f + x] & 0x80 ? 0x3a : 0x38, w[0x38], rom[C2(0xe398) + x]);
}

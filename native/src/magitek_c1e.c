/* Batalha na tela (banco C1), quinta parte: os textos do menu e as janelas.
 * As linhas do menu sao roteiros na ROM: letras, codigos que trazem nomes e
 * numeros, e a cor. Nomes e tabelas sempre lidos da ROM. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define SPACE 0xff
#define DIGIT 0xb4                                                         /* o algarismo zero */
#define NONE 0xff
#define ITEM_NAMES 0x12b300u
#define ITEM_KINDS 0x126f00u
#define MAGIC_NAMES 0x26f567u                                              /* 7 letras; depois 8 e 10 */
#define ESPER_NAMES 0x26f6e1u
#define ATTACK_NAMES 0x26f7b9u
#define FOE_NAMES 0x0fc050u
#define BLUE 0x36                                                          /* a partir daqui os nomes tem 8 letras */
#define SKILL 0x51                                                         /* e daqui em diante, 10 */

/* ---- letras das listas (a tela em $5E4D) ---- */
/* Uma casa: a letra embaixo e $55 em cima, com a cor. */
static unsigned list_put(uint8_t *w, unsigned y, unsigned tile, unsigned *attr){
    wr16(w + ((rd16(w + 0x53) + y) & 0xffff), (tile & 0xff) | *attr << 8);
    memmove(w + ((rd16(w + 0x51) + y) & 0xffff), w + 0x55, 2);
    *attr = w[0x56];
    return y + 2;
}
static unsigned list_name(uint8_t *w, const uint8_t *rom, unsigned y, uint32_t names, unsigned size, unsigned which, unsigned carry, unsigned *attr){
    unsigned i, x;
    w[0x2c] = (uint8_t)which;
    w[0x2e] = (uint8_t)size;
    mg_c1_multiply_turn(w, carry);
    x = rd16(w + 0x30);
    for(i = 0; i < size; i++) y = list_put(w, y, rom[names + x + i], attr);
    w[0x40] = 0;
    return y;
}
static unsigned list_blank(uint8_t *w, unsigned y, unsigned count, unsigned *attr){
    w[0x40] = (uint8_t)count;
    do y = list_put(w, y, SPACE, attr); while(--w[0x40]);
    return y;
}
static unsigned list_arg(uint8_t *w){
    wr16(w + 0x4f, rd16(w + 0x4f) + 1);
    return w[rd16(w + 0x4f)];
}
static unsigned list_magic(uint8_t *w, const uint8_t *rom, unsigned y, unsigned *attr){
    unsigned v = list_arg(w);
    w[0x2c] = (uint8_t)v;
    if(v == NONE) return list_blank(w, y, 7, attr);
    if(v >= SKILL){                                                        /* daqui em diante a cor da primeira letra vira o numero, como no original */
        *attr = v - SKILL;
        return list_name(w, rom, y, ATTACK_NAMES, 10, v, 1, attr);
    }
    if(v >= BLUE){
        *attr = v - BLUE;
        return list_name(w, rom, y, ESPER_NAMES, 8, v, 1, attr);
    }
    return list_name(w, rom, y, MAGIC_NAMES, 7, v, 0, attr);
}
static unsigned list_code(uint8_t *w, const uint8_t *rom, unsigned y, unsigned code, unsigned *attr){
    unsigned v, x;
    switch(code){
    case 0x01:
        v = w[0x88db] | *attr << 8;
        wr16(w + 0x4a, rd16(w + 0x4a) + 2 * v);
        wr16(w + 0x4c, rd16(w + 0x4a) + v);
        *attr = 0;
        return 0;
    case 0x02:                                                             /* numero de dois algarismos */
        v = list_arg(w);
        w[0x40] = (uint8_t)(v / 10);
        w[0x41] = (uint8_t)(v % 10);
        y = list_put(w, y, w[0x40] ? w[0x40] + DIGIT : SPACE, attr);
        return list_put(w, y, v ? w[0x41] + DIGIT : SPACE, attr);
    case 0x03: return list_put(w, y, list_arg(w), attr);
    case 0x04:
        *attr = list_arg(w);
        w[0x56] = w[0x58] = w[0x5a] = (uint8_t)*attr;
        return y;
    case 0x05: return list_blank(w, y, list_arg(w), attr);
    case 0x06:
        if((v = list_arg(w)) == NONE) return list_blank(w, y, 10, attr);
        return list_name(w, rom, y, 0x26f9adu, 10, v, 0, attr);
    case 0x0e:
        if((v = list_arg(w)) == NONE) return list_blank(w, y, 13, attr);
        *attr = w[0x56];
        return list_name(w, rom, y, ITEM_NAMES, 13, v, 0, attr);
    case 0x0f: return list_magic(w, rom, y, attr);
    case 0x11:                                                             /* completa os nomes curtos ate 10 */
        y = list_magic(w, rom, y, attr);
        v = w[rd16(w + 0x4f)];
        return v == NONE || v < BLUE ? list_blank(w, y, 3, attr) : y;
    case 0x12:                                                             /* tipo do item, pelo desenho no nome */
        if((v = list_arg(w)) == NONE) return list_blank(w, y, 7, attr);
        w[0x2c] = (uint8_t)v;
        w[0x2e] = 13;
        mg_c1_multiply_turn(w, 0);
        x = rom[ITEM_NAMES + rd16(w + 0x30)];
        if(x == NONE) return list_blank(w, y, 7, attr);
        *attr = w[0x56];
        return list_name(w, rom, y, ITEM_KINDS, 7, x - 0xd8, x >= 0xd8, attr);
    case 0x16:                                                             /* numero de tres algarismos */
        v = list_arg(w);
        w[0x40] = (uint8_t)(v / 100);
        w[0x41] = (uint8_t)(v / 10 % 10);
        y = list_put(w, y, w[0x40] ? w[0x40] + DIGIT : SPACE, attr);
        y = list_put(w, y, w[0x40] | w[0x41] ? w[0x41] + DIGIT : SPACE, attr);
        return list_put(w, y, v % 10 + DIGIT, attr);
    case 0x17:
        v = w[0x2c] = (uint8_t)list_arg(w);
        return v == NONE ? list_blank(w, y, 12, attr) : list_name(w, rom, y, 0x26ff9du, 12, v, 0, attr);
    case 0x18:
        v = w[0x2c] = (uint8_t)list_arg(w);
        if(v == NONE) return list_blank(w, y, 11, attr);
        return list_put(w, list_name(w, rom, y, FOE_NAMES, 10, v, 0, attr), SPACE, attr);
    case 0x19:
        v = w[0x2c] = (uint8_t)list_arg(w);
        return v == NONE ? list_blank(w, y, 10, attr) : list_name(w, rom, y, 0x26f9fdu, 10, v, 0, attr);
    case 0x1a:
        v = w[0x2c] = (uint8_t)list_arg(w);
        return v == NONE ? list_blank(w, y, 8, attr) : list_name(w, rom, y, ESPER_NAMES, 8, v, 0, attr);
    default: return y;
    }
}
/* Escreve o roteiro de $88DD em $88DF, uma linha de $88E1 casas. */
void mg_c1_list_text(uint8_t *w, const uint8_t *rom){
    unsigned c, y = 0, attr = w[0x88e2];
    w[0x56] = w[0x58] = w[0x5a] = (uint8_t)attr;
    w[0x88e1] = (uint8_t)(w[0x88e1] << 1);
    w[0x2d] = 0;
    memmove(w + 0x4f, w + 0x88dd, 2);
    memmove(w + 0x51, w + 0x88df, 2);
    wr16(w + 0x53, rd16(w + 0x51) + w[0x88e1]);
    while((c = w[rd16(w + 0x4f)])){
        if(c >= 0x20) y = list_put(w, y, c, &attr);
        else{
            w[0x2c] = (uint8_t)(2 * c);
            y = list_code(w, rom, y, c, &attr);
        }
        wr16(w + 0x4f, rd16(w + 0x4f) + 1);
    }
}
void mg_c1_list_setup(uint8_t *w){
    wr16(w + 0x88dd, 0x5755);
    wr16(w + 0x88df, 0x5e4d);
    w[0x88e1] = 0x20;
    w[0x88e2] = 0x21;
}
static void list_go(uint8_t *w, const uint8_t *rom){
    mg_c1_list_setup(w);
    mg_c1_list_text(w, rom);
}

/* ---- letras das janelas ---- */
static unsigned text_put(uint8_t *w, unsigned y, unsigned tile){
    unsigned low = rd16(w + 0x4c), high = rd16(w + 0x4a);
    w[(low + y) & 0xffff] = (uint8_t)tile;
    w[(high + y) & 0xffff] = SPACE;
    w[(low + y + 1) & 0xffff] = w[0x4e];
    w[(high + y + 1) & 0xffff] = w[0x4e];
    return y + 2;
}
static unsigned text_arg(uint8_t *w){
    wr16(w + 0x48, rd16(w + 0x48) + 1);
    return w[rd16(w + 0x48)];
}
static unsigned text_blank(uint8_t *w, unsigned y, unsigned count, unsigned counter){
    w[counter] = (uint8_t)count;
    do y = text_put(w, y, SPACE); while(--w[counter]);
    return y;
}
static unsigned text_name(uint8_t *w, const uint8_t *rom, unsigned y, uint32_t names, unsigned size, unsigned which){
    unsigned i;
    for(i = 0; i < size; i++) y = text_put(w, y, rom[names + which * size + i]);
    w[0x10] = 0;
    return y;
}
/* A barra de tempo: quatro casas, de zero a oito pontos cada. */
static unsigned text_gauge(uint8_t *w, const uint8_t *rom, unsigned y, unsigned value){
    unsigned i;
    y = text_put(w, y, 0xf9);
    for(i = 0; i < 4; i++) y = text_put(w, y, rom[C1(0x68ac) + (value >> 1 & 0xfc) + i]);
    w[0x1a] = 0;
    return text_put(w, y, 0xfa);
}
static unsigned text_number(uint8_t *w, unsigned y, unsigned field, unsigned digits){
    unsigned i;
    w[0x68] = DIGIT;
    mg_c1_digits_4(w, rd16(w + ((rd16(w + 0x10) + field) & 0xffff)));
    if(digits == 4) mg_c1_digits_trim(w);
    else for(i = 0; i < 3 && w[0x69 + i] == DIGIT; i++) w[0x69 + i] = 0xc8;
    for(i = 4 - digits; i < 4; i++) y = text_put(w, y, w[0x69 + i]);
    return y;
}
static unsigned text_magic(uint8_t *w, const uint8_t *rom, unsigned y){
    unsigned v = text_arg(w);
    if(v == NONE) return text_blank(w, y, 7, 0x1a);
    if(v >= SKILL) return text_name(w, rom, y, ATTACK_NAMES, 10, v - SKILL);
    if(v >= BLUE) return text_name(w, rom, y, 0x26f675u, 8, v - BLUE);
    return text_name(w, rom, y, MAGIC_NAMES, 7, v);
}
/* Um dado do aliado da linha `row`: nome, vida, barra. */
static unsigned text_ally(uint8_t *w, const uint8_t *rom, unsigned y, unsigned row){
    unsigned who = w[0x64d6 + row], what, i;
    if(who == NONE){                                                       /* lugar vazio: tantas casas quanto o dado teria */
        for(i = rom[C1(0x67dc) + text_arg(w)]; i; i--) y = text_put(w, y, SPACE);
        return y;
    }
    w[0x18] = (uint8_t)who;
    wr16(w + 0x10, 0x2eae + 32 * who);
    w[0x12] = 0x7e;
    what = text_arg(w);
    switch(what){
    case 0:
        for(i = 1; i < 7; i++) y = text_put(w, y, w[rd16(w + 0x10) + i]);
        w[0x14] = 0;
        return y;
    case 1: return text_number(w, y, 7, 4);
    case 2:                                                                /* no modo de espera, a barra; no ativo, a vida maxima */
        if(w[0x2021] & 1){
            uint8_t kept = w[0x4e];
            w[0x4e] = w[0x619e + who] == NONE ? 0x29 : 0x35;
            y = text_gauge(w, rom, y, w[0x619e + who]);
            w[0x4e] = kept;
            return y;
        }
        y = text_number(w, text_put(w, y, 0xce), 9, 4);
        return text_put(w, y, SPACE);
    case 3: return text_number(w, y, 0x0b, 3);
    case 4: return text_number(w, y, 0x0d, 3);
    case 5: return text_gauge(w, rom, y, w[0x61a2 + who]);
    default: return text_gauge(w, rom, y, w[0x61a6 + who]);
    }
}
static unsigned text_code(uint8_t *w, const uint8_t *rom, unsigned y, unsigned code){
    unsigned v;
    switch(code){
    case 0x01:
        v = w[0x88db];
        wr16(w + 0x4a, rd16(w + 0x4a) + 2 * v);
        wr16(w + 0x4c, rd16(w + 0x4a) + v);
        return 0;
    case 0x02:
        v = text_arg(w);
        w[0x10] = (uint8_t)(v / 10);
        w[0x11] = (uint8_t)(v % 10);
        y = text_put(w, y, w[0x10] ? w[0x10] + DIGIT : SPACE);
        return text_put(w, y, v ? w[0x11] + DIGIT : SPACE);
    case 0x03: return text_put(w, y, text_arg(w));
    case 0x04: w[0x4e] = (uint8_t)text_arg(w); return y;
    case 0x05: return text_blank(w, y, text_arg(w), 0x10);
    case 0x07: case 0x08: case 0x09: case 0x0a: return text_ally(w, rom, y, code - 7);
    case 0x0b:                                                             /* nome do inimigo */
        v = rd16(w + 0x200d + (2 * text_arg(w) & 0xff));
        if(v == 0xffff) return text_blank(w, y, 11, 0x10);
        wr16(w + 0x24, v);
        wr16(w + 0x22, 10);
        mg_c1_multiply_wide(w);
        return text_put(w, text_name(w, rom, y, FOE_NAMES + rd16(w + 0x26), 10, 0), SPACE);
    case 0x0c: text_arg(w); return y;
    case 0x0d: return (v = text_arg(w)) == NONE ? text_blank(w, y, 7, 0x1a) : text_name(w, rom, y, 0x18cea0u, 7, v);
    case 0x0e: return (v = text_arg(w)) == NONE ? text_blank(w, y, 13, 0x1a) : text_name(w, rom, y, ITEM_NAMES, 13, v);
    case 0x0f: return text_magic(w, rom, y);
    case 0x10: return (v = text_arg(w)) == NONE ? text_blank(w, y, 10, 0x1a) : text_name(w, rom, y, C2(0xade1), 10, v);
    case 0x11:
        y = text_magic(w, rom, y);
        v = w[rd16(w + 0x48)];
        return v == NONE || v < BLUE ? text_blank(w, y, 3, 0x1a) : y;
    case 0x12:
        v = text_arg(w);
        if(v != NONE){
            w[0x10] = 13;
            v = rom[ITEM_NAMES + 13 * v];
        }
        return v == NONE ? text_blank(w, y, 7, 0x1a) : text_name(w, rom, y, ITEM_KINDS, 7, (v - 0xd8) & 0xff);
    default: return y;
    }
}
/* Escreve o roteiro de $88D7 no mapa em $88D9. */
void mg_c1_text(uint8_t *w, const uint8_t *rom){
    unsigned c, y = 0;
    w[0x4e] = w[0x88dc];
    w[0x88db] = (uint8_t)(w[0x88db] << 1);
    memmove(w + 0x48, w + 0x88d7, 2);
    memmove(w + 0x4a, w + 0x88d9, 2);
    wr16(w + 0x4c, rd16(w + 0x4a) + w[0x88db]);
    while((c = w[rd16(w + 0x48)])){
        y = c >= 0x20 ? text_put(w, y, c) : text_code(w, rom, y, c);
        wr16(w + 0x48, rd16(w + 0x48) + 1);
    }
}
/* Traz para $56D5 o roteiro numero `which` e diz onde ele sera escrito. */
void mg_c1_text_load(uint8_t *w, const uint8_t *rom, uint8_t which){
    unsigned from = rd16(rom + C2(0xe09a) + (2 * which & 0xff));
    w[0x12] = 0xc2;
    wr16(w + 0x10, from);
    memcpy(w + 0x56d5, rom + C2(from), 0x40);
    memcpy(w + 0x88d9, rom + C2(0xdf12) + (4 * which & 0xff), 3);
    w[0x88dc] = 0x21;
    wr16(w + 0x88d7, 0x56d5);
}
void mg_c1_text_show(uint8_t *w, const uint8_t *rom, uint8_t which){
    mg_c1_text_load(w, rom, which);
    mg_c1_text(w, rom);
}

/* ---- as linhas da janela de baixo ---- */
/* Onde esta, na ordem da tela, quem da a ordem. */
unsigned mg_c1_ally_row(const uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) if(w[0x64d6 + i] == w[0x62ca]) return i;
    return 0;
}
void mg_c1_ally_row_show(uint8_t *w, const uint8_t *rom){ mg_c1_text_show(w, rom, (uint8_t)(mg_c1_ally_row(w) + 0x0a)); }
/* Copia as barras do aliado da linha e diz (4) se a segunda existe. */
unsigned mg_c1_gauges_keep(uint8_t *w, unsigned row){
    unsigned who = w[0x64d6 + row];
    if(who & 0x80) return 0;
    who &= 3;
    w[0x619e + who] = w[0x2022 + who];
    w[0x61a2 + who] = w[0x2026 + who];
    w[0x61a6 + who] = w[0x202a + who];
    return w[0x2026 + who] ? 4 : 0;
}
void mg_c1_gauges_show(uint8_t *w, const uint8_t *rom, unsigned row){
    mg_c1_text_show(w, rom, (uint8_t)(mg_c1_gauges_keep(w, row) + 0x12 + row));
    w[0x7b9b] = (uint8_t)row;
}
void mg_c1_status_row_show(uint8_t *w, const uint8_t *rom, unsigned row){
    w[0x7b9d] = (uint8_t)row;
    mg_c1_text_show(w, rom, (uint8_t)(row + 0x0e));
}
void mg_c1_status_rows_show(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 0x8c; i += 2) wr16(w + 0x5d31 + i, 0x1ff);
    mg_c1_text_show(w, rom, 8);
    mg_c1_text_show(w, rom, 9);
}
/* O primeiro estado do aliado (0 a 31), do mais grave ao menos. */
unsigned mg_c1_status_first(const uint8_t *w, unsigned x){
    unsigned i, at = 0x2ebd + x;
    for(i = 0; i < 0x1f; i++) if(w[at + i / 8] & (0x80 >> (i & 7))) return i;
    return 0x1f;
}
void mg_c1_status_names_show(uint8_t *w, const uint8_t *rom){
    unsigned i, who;
    mg_c1_text_load(w, rom, 0x21);
    for(i = 0; i < 4 && !((who = w[0x64d6 + i]) & 0x80); i++) w[0x56d6 + 3 * i] = (uint8_t)mg_c1_status_first(w, 32 * who & 0xff);
    mg_c1_text(w, rom);
}

/* ---- as linhas das listas ---- */
/* Copia o modelo da linha; os campos sao preenchidos depois. */
static void row_start(uint8_t *w, const uint8_t *rom, uint32_t model, unsigned size){ memcpy(w + 0x5755, rom + model, size); }
/* Comando que nao pode ser usado fica apagado: vale 4, um bit da cor. */
unsigned mg_c1_dim(unsigned flags){ return (flags & 0x80) >> 5; }
/* O mesmo para um item: depende de quem usa e do que ele tem nas maos. */
unsigned mg_c1_item_dim(uint8_t *w, unsigned who_can){
    if(who_can & w[0x40]) return 4;
    if(w[0x890d] == NONE || w[0x2c] == NONE) return 8;
    if(w[0x2e6e + w[0x62ca]]) return (w[0x890e] & 8) && (w[0x2d] & 8) ? 4 : 8;
    return ((w[0x2d] | w[0x890e]) & 0x18) != 0x18 ? 4 : 8;
}
void mg_c1_row_hands(uint8_t *w, const uint8_t *rom){
    unsigned who = w[0x62ca], y = rom[C1(0x4b67) + who];
    row_start(w, rom, C1(0x4bac), 0x13);
    w[0x40] = (uint8_t)mg_c1_bit(rom, who);
    w[0x575a] = w[0x2b86 + y];
    w[0x5760] = w[0x2b9a + y];
    list_go(w, rom);
}
void mg_c1_row_throw(uint8_t *w, const uint8_t *rom, uint8_t line){
    row_start(w, rom, C1(0x4be9), 0x13);
    wr16(w + 0x40, 2 * line);
    w[0x575a] = w[0x4005 + 6 * line];
    w[0x5760] = w[0x4008 + 6 * line];
    list_go(w, rom);
}
static void row_item(uint8_t *w, unsigned item, unsigned count){
    w[0x575d] = (uint8_t)(item == NONE ? 0 : count);
    if(!w[0x575d]) w[0x575b] = SPACE;
    w[0x575a] = w[0x5761] = (uint8_t)item;
}
void mg_c1_row_tool(uint8_t *w, const uint8_t *rom, uint8_t line){
    row_start(w, rom, C2(0xe074), 0x13);
    wr16(w + 0x40, line);
    row_item(w, w[0x4005 + 3 * line], w[0x4006 + 3 * line]);
    list_go(w, rom);
}
void mg_c1_row_item(uint8_t *w, const uint8_t *rom, uint8_t line){
    unsigned at = 0x2686 + 5 * line;
    row_start(w, rom, C2(0xe074), 0x13);
    wr16(w + 0x40, line);
    w[0x40] = (uint8_t)mg_c1_bit(rom, w[0x62ca]);
    row_item(w, w[at], w[at + 3]);
    if(w[0x890c]){
        memmove(w + 0x2c, w + at, 2);
        w[0x5758] |= mg_c1_item_dim(w, w[at + 4]);
    }else w[0x5758] |= mg_c1_dim(w[at + 1]);
    list_go(w, rom);
}
static void row_pair(uint8_t *w, const uint8_t *rom, uint32_t model, const uint8_t *pair){
    row_start(w, rom, model, 0x0d);
    w[0x575a] = pair[0];
    w[0x5760] = pair[1];
    list_go(w, rom);
}
void mg_c1_row_rage(uint8_t *w, const uint8_t *rom, uint8_t line){ row_pair(w, rom, C2(0xe067), w + 0x257e + (2 * line & 0xff)); }
void mg_c1_row_lore(uint8_t *w, const uint8_t *rom, uint8_t line){ row_pair(w, rom, C2(0xe05a), w + 0x267e + (2 * line & 0xff)); }
/* As armas da armadura Magitek: Terra (personagem 0) tem mais. */
void mg_c1_row_armor(uint8_t *w, const uint8_t *rom, uint8_t line){
    unsigned terra = !w[0x2eae + (32 * w[0x62ca] & 0xff)];
    row_pair(w, rom, C2(0xe04d), rom + C1(terra ? 0x910c : 0x9114) + (2 * line & 0xff));
}
static unsigned spells(const uint8_t *w, const uint8_t *rom){ return rd16(rom + C1(0x4b5f) + (2 * w[0x62ca] & 0xff)); }
void mg_c1_row_dance(uint8_t *w, const uint8_t *rom, uint8_t line){
    unsigned y = spells(w, rom) + 4 * (line | (unsigned)w[0x41] << 8);
    w[0x40] = line;
    y &= 0xffff;
    row_start(w, rom, C2(0xe045), 0x0e);
    w[0x575b] = w[0x216a + y];
    w[0x5759] |= mg_c1_dim(w[0x216b + y]);
    list_go(w, rom);
}
/* Duas magias por linha: 4 bytes cada (numero, se pode, alvo, custo). */
void mg_c1_row_magic(uint8_t *w, const uint8_t *rom, uint8_t line){
    unsigned y;
    w[0x40] = (uint8_t)(2 * line);
    y = (spells(w, rom) + 4 * rd16(w + 0x40)) & 0xffff;
    row_start(w, rom, C2(0xe036), 0x10);
    w[0x575a] = w[0x2092 + y];
    w[0x5760] = w[0x2096 + y];
    w[0x5758] |= mg_c1_dim(w[0x2093 + y]);
    w[0x575e] |= mg_c1_dim(w[0x2097 + y]);
    list_go(w, rom);
}
void mg_c1_row_esper(uint8_t *w, const uint8_t *rom){
    unsigned x = spells(w, rom);
    row_start(w, rom, C2(0xe083), 0x17);
    w[0x5761] = w[0x208e + x];
    w[0x576a] = w[0x2091 + x];
    w[0x575f] |= mg_c1_dim(w[0x208f + x]);
    list_go(w, rom);
}

/* ---- molduras ---- */
void mg_c1_menu_map_fill(uint8_t *w, unsigned value){
    unsigned i;
    for(i = 0; i < 0x280; i += 2) wr16(w + 0x5855 + i, value);
}
void mg_c1_menu_map_blank(uint8_t *w){ mg_c1_menu_map_fill(w, 0x1ee); }
void mg_c1_menu_map_double(uint8_t *w){ memcpy(w + 0x8d53, w + 0x5855, 0x200); }
void mg_c1_frames_clear(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x300; i += 2) wr16(w + 0x8d13 + i, 0xff);
}
/* Um retangulo de `$14` bytes por 2x$16 linhas do mapa montado para a janela. */
void mg_c1_window_copy(uint8_t *w){
    unsigned rows, i;
    for(rows = w[0x16]; ; ){
        for(i = 0; i != w[0x14]; i = (i + 2) & 0xff) memmove(w + ((rd16(w + 0x12) + i) & 0xffff), w + ((rd16(w + 0x10) + i) & 0xffff), 2);
        wr16(w + 0x10, rd16(w + 0x10) + rd16(w + 0x14));
        wr16(w + 0x12, rd16(w + 0x12) + 0x40);
        if(!(rows = (rows - 1) & 0xff)) break;
    }
}
void mg_c1_window_part(uint8_t *w, const uint8_t *rom, uint8_t which){
    memcpy(w + 0x10, rom + C2(0xdf9e) + (8 * which & 0xff), 8);
    mg_c1_window_copy(w);
}
/* Casas de borda: a letra e a cor de $7BAE. */
static unsigned frame_put(uint8_t *w, unsigned y, unsigned tile){
    unsigned at = rd16(w + 0x10) + y;
    w[at & 0xffff] = (uint8_t)(tile + w[0x7c]);
    w[(at + 1) & 0xffff] = w[0x7bae];
    return y + 2;
}
static void frame_row(uint8_t *w){                                         /* repete quatro casas ate a largura */
    unsigned x = 0, y = 0;
    do{
        y = frame_put(w, y, w[0x22 + x]) & 0xff;
        x = (x + 1) & 3;
    }while(--w[0x12]);
}
static void frame_side(uint8_t *w, unsigned y){
    unsigned x = 0;
    do{
        y = frame_put(w, y, w[0x22 + x]) + 0x3e;
        x ^= 1;
    }while(--w[0x12]);
}
/* Uma moldura: `which` da o tamanho e o lugar; as pecas estao em C1:5500. */
static void frame_build(uint8_t *w, const uint8_t *rom, uint8_t which, unsigned color, unsigned kind){
    const uint8_t *tiles = rom + C1(0x5500);
    unsigned last;
    w[0x7c] = (uint8_t)kind;
    w[0x7bae] = (uint8_t)color;
    memcpy(w + 0x88d3, rom + C2(0xdd9e) + (4 * which & 0xff), 4);
    last = (2 * (w[0x88d3] - 1)) & 0xff;
    memmove(w + 0x10, w + 0x88d5, 2);
    w[0x14] = 0;
    w[0x13] = (uint8_t)(w[0x88d4] - 2);
    memcpy(w + 0x22, tiles + 0x10, 4);
    w[0x12] = w[0x88d3];
    frame_row(w);
    wr16(w + 0x10, rd16(w + 0x10) + 0x40);
    do{
        memcpy(w + 0x22, tiles + (w[0x14] & 15), 4);
        w[0x12] = w[0x88d3];
        frame_row(w);
        w[0x14] += 4;
        wr16(w + 0x10, rd16(w + 0x10) + 0x40);
    }while(--w[0x13]);
    memcpy(w + 0x22, tiles + 0x14, 4);
    w[0x12] = w[0x88d3];
    frame_row(w);
    memmove(w + 0x10, w + 0x88d5, 2);
    w[0x12] = w[0x88d4];
    memcpy(w + 0x22, tiles + 0x1c, 2);
    frame_side(w, 0);
    memmove(w + 0x10, w + 0x88d5, 2);
    w[0x12] = w[0x88d4];
    memcpy(w + 0x22, tiles + 0x20, 2);
    frame_side(w, last);
    memmove(w + 0x10, w + 0x88d5, 2);                                      /* os quatro cantos */
    frame_put(w, 0, tiles[0x18]);
    frame_put(w, last, tiles[0x19]);
    wr16(w + 0x10, 64 * (w[0x88d4] - 1) + rd16(w + 0x88d5));
    frame_put(w, 0, tiles[0x1a]);
    frame_put(w, last, tiles[0x1b]);
}
void mg_c1_frame_menu(uint8_t *w, const uint8_t *rom, uint8_t which){ frame_build(w, rom, which, 0x2a, 0); }
void mg_c1_frame_dim(uint8_t *w, const uint8_t *rom, uint8_t which){ frame_build(w, rom, which, 0x0a, 0); }
void mg_c1_frame_other(uint8_t *w, const uint8_t *rom, uint8_t which){ frame_build(w, rom, which, 0x28, 0x80); }
void mg_c1_frames_send(uint8_t *w, const uint8_t *rom, uint8_t which){
    wr16(w + 0x36, 0x200);
    mg_c1_video_send(w, 0x7e, 0x8d13, rd16(rom + C2(0xdd8c) + (2 * which & 0xff)));
}
/* Os tres mapas das janelas sobrepostas, guardados em $9013, $9213 e $9413. */
void mg_c1_frames_keep(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x9213, w + 0x8d13, 0x200);
    mg_c1_frame_menu(w, rom, 0);
    mg_c1_frame_menu(w, rom, 1);
    mg_c1_frame_menu(w, rom, 14);
    memcpy(w + 0x9413, w + 0x8d13, 0x200);
    mg_c1_frame_menu(w, rom, 0);
    mg_c1_frame_menu(w, rom, 1);
    mg_c1_frame_menu(w, rom, 13);
    memcpy(w + 0x9013, w + 0x8d13, 0x200);
}
/* O desenho das cartas do cacaniquel: tres colunas de 4 casas. */
void mg_c1_slots_map(uint8_t *w){
    static const uint16_t tile[6] = {0x2a68, 0x2a78, 0x2a6c, 0x2a7c, 0xaa78, 0xaa68};
    unsigned line, column, i;
    for(line = 0; line < 6; line++) for(column = 0; column < 3; column++) for(i = 0; i < 4; i++)
        wr16(w + 0x8d65 + 0x40 * line + 10 * column + 2 * i, tile[line] + i);
}
/* Todas as molduras do menu, no comeco da luta. */
void mg_c1_frames_setup(uint8_t *w, const uint8_t *rom){
    mg_c1_frames_clear(w);
    mg_c1_frame_menu(w, rom, 0);
    mg_c1_frame_menu(w, rom, 1);
    mg_c1_frames_send(w, rom, 0);
    mg_c1_frame_menu(w, rom, 2);
    mg_c1_frames_keep(w, rom);
    mg_c1_frames_send(w, rom, 1);
    mg_c1_frame_menu(w, rom, 3);
    mg_c1_slots_map(w);
    mg_c1_frames_send(w, rom, 2);
    mg_c1_frame_menu(w, rom, 4);
    mg_c1_frames_send(w, rom, 3);
    mg_c1_frame_menu(w, rom, 7);
    mg_c1_frame_dim(w, rom, 5);
    mg_c1_frames_send(w, rom, 4);
    mg_c1_frame_menu(w, rom, 6);
    mg_c1_frames_send(w, rom, 5);
    mg_c1_frame_menu(w, rom, 8);
    mg_c1_frames_send(w, rom, 6);
    mg_c1_frames_clear(w);
    mg_c1_frame_menu(w, rom, 9);
    mg_c1_frames_send(w, rom, 7);
    mg_c1_frames_clear(w);
    mg_c1_frame_menu(w, rom, 10);
    mg_c1_frames_send(w, rom, 8);
}

/* ---- abrir e fechar ---- */
/* De onde a janela comeca a abrir ($10 = 0) ou a fechar. */
void mg_c1_window_start(uint8_t *w, const uint8_t *rom, uint8_t which){
    const uint8_t *place = rom + C2(0xde32) + (4 * which & 0xff);
    unsigned at = rd16(place), rows = rd16(place + 2);
    memcpy(w + 0x7bd2, rom + C2(0xdea2) + (4 * which & 0xff), 4);
    w[0x7bd6] = (uint8_t)rows;
    if(w[0x10]){
        wr16(w + 0x7bd7, (rows << 5) + at - 0x10);
        wr16(w + 0x7bd9, at);
    }else{
        wr16(w + 0x7bd7, ((rows - 1) << 4) + at);
        wr16(w + 0x7bd9, rd16(w + 0x7bd7) + 0x10);
    }
    wr16(w + 0x7bdb, 0);
}
/* O mesmo para o que esta escrito na janela. */
void mg_c1_window_text_start(uint8_t *w, const uint8_t *rom, uint8_t which){
    const uint8_t *place = rom + C2(0xddda) + (8 * which & 0xff);
    unsigned from = rd16(place), to = rd16(place + 2), rows = rd16(place + 4), at;
    w[0x7beb] = 0;
    if(w[0x10]){
        at = (rows << 5) - 0x20;
        wr16(w + 0x7be2, from + 0x10);
        wr16(w + 0x7be4, to + 0x10);
        wr16(w + 0x7bde, at + from);
        wr16(w + 0x7be0, at + to);
    }else{
        at = (rows - 1) << 4;
        wr16(w + 0x7bde, at + from);
        wr16(w + 0x7be2, at + from + 0x10);
        wr16(w + 0x7be0, at + to);
        wr16(w + 0x7be4, at + to + 0x10);
    }
    wr16(w + 0x7be7, from + 0x10);
    wr16(w + 0x7be9, to + 0x10);
    wr16(w + 0x7bec, ((rows - 1) << 5) - 1);
    w[0x7be6] = (uint8_t)(rows - 1);
    w[0x7bee] = 0;
}
/* Prepara a janela do comando de quem joga. */
void mg_c1_window_command(uint8_t *w, const uint8_t *rom){
    unsigned which = w[0x890f + w[0x62ca]];
    mg_c1_window_start(w, rom, (uint8_t)(w[0x2f2e] ? 0x17 : which + 0x0a));
    mg_c1_window_text_start(w, rom, (uint8_t)(w[0x2f2e] ? 5 : which + 5));
}
static void window_go(uint8_t *w, unsigned state){
    w[0x7bf0] = (uint8_t)state;
    w[0x7b85] = 0;
    w[0x7bdd]++;
    w[0x7bd1]++;
}
void mg_c1_window_opening(uint8_t *w){ window_go(w, 1); }
void mg_c1_window_closing(uint8_t *w){ window_go(w, 2); }
void mg_c1_window_opening_wait(uint8_t *w){ w[0x7bbb]++; window_go(w, 1); }
void mg_c1_window_closing_wait(uint8_t *w){ w[0x7bbb]++; window_go(w, 2); }
/* A fila do que a janela ainda tem a fazer anda uma casa. */
void mg_c1_window_next(uint8_t *w){
    w[0x7bff] = 0;
    memmove(w + 0x7bf0, w + 0x7bf1, 15);
}
void mg_c1_window_opened(uint8_t *w){
    if(w[0x7bd1] | w[0x7bdd]) return;
    w[0x7b98] = 0;
    mg_c1_window_next(w);
}
void mg_c1_window_closed(uint8_t *w){ if(!(w[0x7bd1] | w[0x7bdd])) mg_c1_window_next(w); }
void mg_c1_window_slots(uint8_t *w){ w[0x64b8] = 3; mg_c1_window_next(w); }
/* O texto que rola por baixo: do quadro $4307 para as duas copias por linha. */
void mg_c1_scroll_copy(uint8_t *w){
    unsigned i;
    w[0x7afd] = 4;
    for(i = 0; i < 0xf0; i += 4){
        memmove(w + 0x102 + i, w + 0x4307 + i, 2);
        if(i < 0xc0) memmove(w + 0x51f7 + i, w + 0x4307 + i, 2);
    }
}
void mg_c1_scroll_reset(uint8_t *w){
    unsigned i;
    w[0x7afd] = 4;
    for(i = 0; i < 0x100; i += 4){
        wr16(w + 0x102 + i, 0x60);
        if(i < 0xc0) wr16(w + 0x51f7 + i, 0x60);
    }
}
void mg_c1_list_blank(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x80; i += 2) wr16(w + 0x5e4d + i, 0x1ff);
}
void mg_c1_lines_slide(uint8_t *w, unsigned left, unsigned right){
    unsigned x;
    wr16(w + 0x22, left);
    wr16(w + 0x24, right);
    for(x = 0x28c; x < 0x34c; x += 4){
        wr16(w + 0x43f5 + x, left);
        wr16(w + 0x43f7 + x, right);
    }
}
void mg_c1_lines_shade(uint8_t *w, uint8_t value){
    unsigned x;
    for(x = 0; x < 0x120; x += 4) w[0x8bf1 + x] = value;
}
/* Abre ou fecha a janela `box` com o texto `text`. */
static void window_open(uint8_t *w, const uint8_t *rom, unsigned box, unsigned text){
    mg_c1_window_start(w, rom, (uint8_t)box);
    mg_c1_window_text_start(w, rom, (uint8_t)text);
    window_go(w, 1);
}
static void window_shut(uint8_t *w, const uint8_t *rom, unsigned box, unsigned text){
    w[0x10]++;
    mg_c1_window_start(w, rom, (uint8_t)box);
    mg_c1_window_text_start(w, rom, (uint8_t)text);
    window_go(w, 2);
}
void mg_c1_window_step(uint8_t *w, const uint8_t *rom, uint8_t state){
    switch(state){
    case 0x04:
        mg_c1_scroll_copy(w);
        mg_c1_lines_slide(w, 0x100, 0x4c);
        window_open(w, rom, 2, 2);
        break;
    case 0x06:
        mg_c1_lines_slide(w, 0, 0);
        w[0x8992] = 0;
        /* fallthrough */
    case 0x08:
        w[0x10]++;
        mg_c1_window_start(w, rom, 6);
        mg_c1_window_text_start(w, rom, 2);
        w[0x7bee]++;
        window_go(w, 2);
        break;
    case 0x07: mg_c1_scroll_copy(w); window_open(w, rom, 3, 2); break;
    case 0x09: window_open(w, rom, 5, 4); break;
    case 0x0a: window_shut(w, rom, 7, 4); break;
    case 0x0b: mg_c1_lines_shade(w, 0x82); mg_c1_scroll_copy(w); window_open(w, rom, 4, 2); break;
    case 0x0d: window_open(w, rom, 8, 3); break;
    case 0x0e: window_shut(w, rom, 9, 3); break;
    default: break;
    }
}

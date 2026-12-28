/* Batalha na tela (banco C1), sexta parte: os estados do menu da batalha.
 * $7BC2 diz o que o menu faz neste quadro e $7BC3 em diante o que vem depois;
 * $7BF0 e a fila igual das janelas. As respostas do controle vem de $04 a
 * $0B e os pedidos de som sao $94 (mover), $95 (nao pode) e $96 (escolher). */
#include <string.h>
#include "magitek_c1.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define EMPTY 0xff
#define STATE 0x7bc2
#define QUEUE 0x7bc3
#define WINDOW 0x7bf0
#define ITEMS 0x2686
#define HAND_LEFT 0x2b86
#define HAND_RIGHT 0x2b9a
#define ENTRY 5                                                            /* item, tipo, alvo, quantidade, quem usa */
#define PRESSED_A(w) ((w)[0x04] & 0x80)
#define PRESSED_B(w) ((w)[0x09] & 0x80)
#define PAD(w) ((w)[0x05])                                                 /* direcional com repeticao: 8 cima, 4 baixo, 2 esquerda, 1 direita */
#define ALIVE(w) ((w)[0x201d] & (w)[0x61ac] & (w)[0x61ad] & (w)[0x6193])   /* aliados que podem ser alvo */
#define FOES(w) ((w)[0x92])                                                /* inimigos que podem ser alvo */
typedef void row_draw(uint8_t *w, const uint8_t *rom, uint8_t line);

static unsigned who(const uint8_t *w){ return rd16(w + 0x62ca); }
static unsigned target_bit(const uint8_t *rom, unsigned n){ return rom[C1(0x7761) + n]; }

/* ---- a fila do menu ---- */
void mg_c1_menu_next(uint8_t *w){
    w[0x7bc9] = 0;
    memmove(w + STATE, w + QUEUE, 7);
}
/* A lista de quatro estados numero `list`. */
void mg_c1_menu_queue(uint8_t *w, const uint8_t *rom, uint8_t list){
    memcpy(w + STATE, rom + C2(0xe348) + (4 * list & 0xff), 4);
}
static void go(uint8_t *w, const uint8_t *rom, unsigned window, unsigned list){
    w[WINDOW] = (uint8_t)window;
    mg_c1_menu_queue(w, rom, (uint8_t)list);
}

/* ---- listas ---- */
static void row_send(uint8_t *w, unsigned to){ wr16(w + 0x7baa, to); w[0x7ba9]++; }
static void row_send_line(uint8_t *w, const uint8_t *rom, unsigned line){ row_send(w, rd16(rom + C1(0x8291) + (2 * line & 0xff))); }
void mg_c1_row_send_scroll(uint8_t *w, const uint8_t *rom){ row_send_line(w, rom, w[0x7afd]); }
/* Uma linha por quadro ao abrir a lista; 1 quando a quarta foi mandada. */
unsigned mg_c1_rows_next(uint8_t *w, const uint8_t *rom){
    row_send_line(w, rom, w[0x7ba5] & 3);
    w[0x7ba6]++;
    if(++w[0x7ba5] != 0x84) return 0;
    w[0x7ba5] = 0;
    return 1;
}
static void hands_show(uint8_t *w, const uint8_t *rom){ mg_c1_row_hands(w, rom); row_send(w, 0x7e40); }

/* Onde esta, na memoria, o que o cursor de cada lista aponta. */
static unsigned book(const uint8_t *w, const uint8_t *rom){ return rd16(rom + C1(0x4b5f) + 2 * w[0x62ca]); }
unsigned mg_c1_dance_at(const uint8_t *w, const uint8_t *rom){
    unsigned n = w[0x62ca];
    return (4 * (unsigned)(uint8_t)(w[0x891f + n] + w[0x8927 + n]) + book(w, rom)) & 0xffff;
}
unsigned mg_c1_magic_at(uint8_t *w, const uint8_t *rom){
    unsigned n = w[0x62ca], line = (uint8_t)(w[0x8913 + n] + w[0x891b + n]);
    w[0x40] = (uint8_t)line;
    return (4 * (unsigned)(uint8_t)(2 * line + w[0x8917 + n]) + book(w, rom)) & 0xffff;
}
unsigned mg_c1_rage_at(uint8_t *w){
    unsigned n = who(w);
    wr16(w + 0x40, w[0x892f + n]);
    return 2 * (unsigned)(uint8_t)(w[0x892b + n] + w[0x8933 + n]) + w[0x40];
}
unsigned mg_c1_tool_at(uint8_t *w){
    unsigned n = w[0x62ca], line = (uint8_t)(w[0x8953 + n] + w[0x895b + n]);
    wr16(w + 0x40, line);
    return 3 * line;
}
unsigned mg_c1_throw_at(uint8_t *w){
    unsigned n = w[0x62ca], line = (uint8_t)(2 * (w[0x895f + n] + w[0x8967 + n]) + w[0x8963 + n]);
    wr16(w + 0x40, line);
    return 3 * line;
}
unsigned mg_c1_armor_at(const uint8_t *w){ return (uint8_t)(2 * w[0x8943 + who(w)] + w[0x893f + who(w)]); }
unsigned mg_c1_lore_at(const uint8_t *w){ return (uint8_t)(2 * w[0x893b + who(w)] + w[0x8937 + who(w)]); }
unsigned mg_c1_item_at(uint8_t *w, unsigned n){
    unsigned line = (uint8_t)(w[0x8947 + n] + w[0x894f + n]);
    wr16(w + 0x40, line);
    return ENTRY * line;
}
/* O comando sob o cursor; o vai-um `carry` so sobra em $2E. */
static unsigned command_offset(uint8_t *w, unsigned n, unsigned carry){
    w[0x2c] = w[0x890f + n];
    w[0x2e] = 3;
    mg_c1_multiply_turn(w, carry);
    return w[0x30];
}
unsigned mg_c1_command_at(uint8_t *w, const uint8_t *rom, unsigned carry){
    unsigned n = who(w), at = command_offset(w, n, carry);
    return (uint8_t)(rom[C1(0x4b5b) + n] + at);
}
/* 1 se quem joga nao tem esper. */
unsigned mg_c1_esper_none(const uint8_t *w, const uint8_t *rom){ return w[(0x208f + book(w, rom)) & 0xffff] >> 7; }

/* A barra que mostra em que altura da lista se esta. */
static void bar_draw(uint8_t *w, unsigned last, unsigned size, uint8_t line){
    w[0x36] = (uint8_t)last;
    wr16(w + 0x2e, size);
    mg_c1_list_bar(w, line);
}
void mg_c1_list_bar(uint8_t *w, uint8_t line){
    w[0x2c] = line;
    w[0x88f2] = line == 0 ? 1 : line == w[0x36] ? 2 : 0;
    w[0x2d] = 0;
    mg_c1_multiply_8x16(w);
    w[0x88f1] = (uint8_t)(w[0x31] + 0xa1);
    w[0x88f0] = 0xf0;
    w[0x88ef]++;
}
static void hand_place(uint8_t *w, unsigned x, unsigned y){
    w[0x88e4] = (uint8_t)x;
    w[0x88e5] = (uint8_t)y;
    w[0x88e3]++;
}
static unsigned line_y(const uint8_t *rom, unsigned line){ return rom[C1(0x828d) + line]; }

/* O cursor de coluna $36 (ate $39) e linha $37 (0 a 3). Em $3C: 0 se andou,
 * negativo para a lista subir, positivo para descer. */
void mg_c1_grid_move(uint8_t *w){
    memmove(w + 0x3a, w + 0x36, 2);
    w[0x3c] = 0;
    switch(PAD(w) & 0x0f){
    case 8:
        if(!w[0x37]){ w[0x3c]--; return; }
        w[0x37]--;
        break;
    case 4:
        if(w[0x37] == 3){ w[0x3c]++; return; }
        w[0x37]++;
        break;
    case 2:
        if(w[0x36]){ w[0x36]--; break; }
        w[0x36] = w[0x39];
        if(!w[0x37]){ w[0x3c] = 0xbf; return; }
        w[0x37]--;
        break;
    case 1:
        if(w[0x36] != w[0x39]){ w[0x36]++; break; }
        w[0x36] = 0;
        if(w[0x37] == 3){ w[0x3c]++; return; }
        w[0x37]++;
        break;
    default: return;
    }
    w[0x94]++;
}
/* A lista `state` rola uma linha: escreve a que entra e segue por tres quadros. */
void mg_c1_scroll_down(uint8_t *w, const uint8_t *rom, uint8_t line, uint8_t list){
    static const struct { row_draw *draw; uint8_t state; } LISTS[] = {
        {mg_c1_row_magic, 0x0e}, {mg_c1_row_dance, 0x1b}, {mg_c1_row_rage, 0x1e}, {mg_c1_row_tool, 0x2d}, {mg_c1_row_throw, 0x30}, {mg_c1_row_item, 0x0a}
    };
    LISTS[list].draw(w, rom, (uint8_t)(line + 3));
    if(list == 5) wr16(w + 0x7bb1, rd16(w + 0x7bb1) - 4);
    w[STATE] = 0x17;
    mg_c1_row_send_scroll(w, rom);
    w[0x7afd] = w[0x7afd] == 4 ? 0 : (uint8_t)(w[0x7afd] + 1);
    w[0x7ba8] = 3;
    w[QUEUE] = LISTS[list].state;
}
void mg_c1_scroll_up(uint8_t *w, const uint8_t *rom, uint8_t line, uint8_t list){
    static const struct { row_draw *draw; uint8_t state; } LISTS[] = {
        {mg_c1_row_magic, 0x0e}, {mg_c1_row_dance, 0x1b}, {mg_c1_row_rage, 0x1e}, {mg_c1_row_tool, 0x2d}, {mg_c1_row_throw, 0x30}, {mg_c1_row_item, 0x0a}
    };
    LISTS[list].draw(w, rom, line);
    if(list == 5) wr16(w + 0x7bb1, rd16(w + 0x7bb1) + 4);
    w[STATE] = 0x18;
    mg_c1_row_send_scroll(w, rom);
    w[0x7afd] = w[0x7afd] ? (uint8_t)(w[0x7afd] - 1) : 4;
    w[0x7ba8] = 3;
    w[QUEUE] = LISTS[list].state;
}
enum { MAGIC, DANCE, RAGE, TOOL, THROW, ITEM };

/* Escreve de novo as quatro linhas dos itens, uma por quadro. */
void mg_c1_items_redraw(uint8_t *w){
    w[0x7ba6] = w[0x7afd] == 4 ? 0 : (uint8_t)(w[0x7afd] + 1);
    w[0x7ba7] = w[0x8947 + who(w)];
    w[0x7ba5] = 4;
    w[STATE] = 0x31;
}
static void hands_redraw(uint8_t *w){ w[QUEUE] = 0x0c; mg_c1_items_redraw(w); }

/* ---- trocar itens de lugar e de mao ---- */
/* O que as duas maos teriam: $7B39 e $7B3B. 1 se nao pode ser. */
unsigned mg_c1_hands_refuse(uint8_t *w){
    unsigned one = w[0x7b3a], two = w[0x7b3c];
    if(w[0x7b39] != EMPTY && w[0x7b3b] != EMPTY){
        if(w[0x2e6e + who(w)] ? (one & two & 8) != 0 : ((one | two) & 0x18) != 0x18) return 1;
    }
    w[0x2f30 + who(w)] = 1;
    return 0;
}
/* Quem joga, como um bit, em $2C. */
static void who_bit(uint8_t *w, const uint8_t *rom){ w[0x2c] = rom[C1(0x1a01) + who(w)]; }
static unsigned item_find(const uint8_t *w, unsigned item, unsigned *x){
    for(*x = 0; *x < 0x500; *x += ENTRY) if(w[ITEMS + *x] == item) return 1;
    return 0;
}
static void entry_clear(uint8_t *w, unsigned at){
    w[at] = EMPTY;
    w[at + 1] = 0x80;
    w[at + 2] = w[at + 3] = w[at + 4] = 0;
}
static void entry_use(uint8_t *w, unsigned at){
    if(w[at + 3] >= 2) w[at + 3]--;
    else entry_clear(w, at);
}
/* Uma unidade do item em `x` vai para a mao. */
static void hand_take(uint8_t *w, unsigned hand, unsigned x){
    memcpy(w + hand, w + ITEMS + x, 3);
    w[hand + 4] = w[ITEMS + x + 4];
    w[hand + 3] = 1;
    entry_use(w, ITEMS + x);
}
static void item_more(uint8_t *w, unsigned x){ if(w[ITEMS + x + 3] < 99) w[ITEMS + x + 3]++; }
static void swap_end(uint8_t *w){ w[0x7baf] = w[0x7bb5] = w[0x7b02] = 0; }
/* O item em $7B05 troca com a mao em $7B03 (`hand` = qual das duas). */
static void hand_swap(uint8_t *w, unsigned hand){
    unsigned x = rd16(w + 0x7b05);
    hand += rd16(w + 0x7b03);
    memcpy(w + 0x7b07, w + hand, ENTRY);
    if(w[hand] == w[ITEMS + x]){
        entry_clear(w, hand);
        item_more(w, x);
    }else{
        hand_take(w, hand, x);
        w[0x40] = w[0x7b07];
        if(w[0x40] != EMPTY && item_find(w, w[0x40], &x)) item_more(w, x);
        else if(item_find(w, EMPTY, &x)) memcpy(w + ITEMS + x, w + 0x7b07, ENTRY);
    }
    w[0x890c] = 0;
    w[QUEUE] = 0x0a;
    mg_c1_items_redraw(w);
    swap_end(w);
}
static unsigned fits(uint8_t *w, const uint8_t *rom, unsigned x){
    if(w[ITEMS + x] == EMPTY) return 1;
    who_bit(w, rom);
    return w[ITEMS + x + 1] & 0x18 && !(w[ITEMS + x + 4] & w[0x2c]);
}
/* Escolher na lista de itens: a primeira vez marca, a segunda troca. 1 se e
 * para usar o item (o mesmo duas vezes). */
unsigned mg_c1_item_choose(uint8_t *w, const uint8_t *rom, unsigned n){
    unsigned x, other, from, i;
    w[0x96]++;
    x = mg_c1_item_at(w, n);
    if(!w[0x7b02]){
        w[0x7b00] = 0;
        wr16(w + 0x7b03, x);
        w[0x7b02]++;
        w[0x7bb0] = (uint8_t)(rom[C1(0x8287) + w[0x894b + n]] + 3);
        wr16(w + 0x7bb1, line_y(rom, w[0x894f + n]));
        w[0x7baf] = 1;
        return 0;
    }
    wr16(w + 0x7b05, x);
    if(w[0x7b00]){                                                         /* o primeiro foi uma das maos */
        unsigned left = w[0x7b00] == 1;
        if(fits(w, rom, x)){
            other = (left ? HAND_RIGHT : HAND_LEFT) + rd16(w + 0x7b03);
            memcpy(w + 0x7b3b, w + other, 2);
            memcpy(w + 0x7b39, w + ITEMS + x, 2);
            if(!mg_c1_hands_refuse(w)){
                hand_swap(w, left ? HAND_LEFT : HAND_RIGHT);
                return 0;
            }
        }
        w[0x95]++;
        w[0x96] = 0;
    }else if(x == rd16(w + 0x7b03)){
        unsigned bad = w[ITEMS + x] == EMPTY || w[ITEMS + x + 1] & 0x80;
        w[0x7baf] = w[0x7bb5] = w[0x890c] = 0;
        if(!bad) return 1;
        w[0x95]++;
        w[0x96] = w[0x7b02] = 0;
        return 0;
    }else{
        from = rd16(w + 0x7b03);
        memcpy(w + 0x7b07, w + ITEMS + x, ENTRY);
        for(i = 0; i < ENTRY; i++) w[ITEMS + x + i] = w[ITEMS + from + i];
        w[0x40] = 0;
        memcpy(w + ITEMS + from, w + 0x7b07, ENTRY);
    }
    w[0x890c] = 0;
    w[QUEUE] = 0x0a;
    mg_c1_items_redraw(w);
    w[0x7b00] = 0;
    swap_end(w);
    return 0;
}
/* O item marcado em $7B03 vai para a mao em $7B05. */
void mg_c1_item_to_hand(uint8_t *w, const uint8_t *rom, uint8_t right){
    unsigned x = rd16(w + 0x7b03), at = rd16(w + 0x7b05);
    unsigned hand = (right ? HAND_RIGHT : HAND_LEFT) + at, other = (right ? HAND_LEFT : HAND_RIGHT) + at;
    if(w[hand] == w[ITEMS + x] || !fits(w, rom, x)) return;
    memcpy(w + 0x7b3b, w + other, 2);
    memcpy(w + 0x7b39, w + ITEMS + x, 2);
    if(mg_c1_hands_refuse(w)) return;
    memcpy(w + 0x7b07, w + hand, ENTRY);
    hand_take(w, hand, x);
    w[0x40] = w[0x7b07];
    if(w[0x40] != EMPTY && item_find(w, w[0x40], &x)){ item_more(w, x); return; }
    item_find(w, EMPTY, &x);                                               /* sem lugar livre, grava depois da lista, como no original */
    memcpy(w + ITEMS + x, w + 0x7b07, ENTRY);
}
/* Escolher uma das maos; 1 se e para usar o que ela segura. */
unsigned mg_c1_hand_choose(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), x = rom[C1(0x4b67) + n], right = w[0x894b + n], i;
    if(!w[0x7b02]){
        w[0x890c] = 1;
        memcpy(w + 0x890d, w + (right ? HAND_LEFT : HAND_RIGHT) + x, 2);
        w[0x7b00] = (uint8_t)(right + 1);
        w[0x7b02]++;
        wr16(w + 0x7b03, x);
        w[0x7bb6] = (uint8_t)(rom[C1(0x8283) + right] + 3);
        w[0x7bb7] = 0xb4;
        w[0x7bb5] = 1;
        hands_redraw(w);
        return 0;
    }
    wr16(w + 0x7b05, x);
    if(w[0x7b00] && (uint8_t)(right + 1) == w[0x7b00]){
        unsigned hand = (right ? HAND_RIGHT : HAND_LEFT) + x, usable = w[hand] != EMPTY && !(w[hand + 1] & 0x80);
        swap_end(w);
        w[0x890c] = 0;
        hands_redraw(w);
        return usable;
    }
    if(w[0x7b00]){                                                         /* uma mao pela outra */
        memcpy(w + 0x7b07, w + HAND_LEFT + x, ENTRY);
        for(i = 0; i < ENTRY; i++) w[HAND_LEFT + x + i] = w[HAND_RIGHT + x + i];
        wr16(w + 0x40, 0);
        memcpy(w + HAND_RIGHT + x, w + 0x7b07, ENTRY);
        w[0x2f30 + n] = 1;
    }else mg_c1_item_to_hand(w, rom, right != 0);
    w[0x890c] = 0;
    hands_show(w, rom);
    swap_end(w);
    hands_redraw(w);
    return 0;
}

/* ---- escolher o alvo ---- */
/* O proximo pedido da fila de quem joga (8 bytes em $2BAE). */
unsigned mg_c1_order_at(const uint8_t *w){ return 8 * (w[0x7b80] & 3); }
unsigned mg_c1_order_clear(uint8_t *w){
    unsigned y = mg_c1_order_at(w);
    w[0x7a85] = EMPTY;
    w[0x2baf + y] = w[0x2bb0 + y] = w[0x2bb3 + y] = EMPTY;
    w[0x2bb1 + y] = w[0x2bb2 + y] = w[0x2bb4 + y] = w[0x2bb5 + y] = 0;
    return y;
}
static void order_done(uint8_t *w){ w[0x7b80]++; w[0x7bcb]++; }
/* Escreve o que foi escolhido e em quem; gasta o item. */
void mg_c1_order_write(uint8_t *w, const uint8_t *rom){
    unsigned y = mg_c1_order_at(w), second = w[0x7ae9] != 0, at = 0x2bb0 + y + (second ? 3 : 0), x;
    w[at] = w[0x7a85];
    if(w[0x2f47]){
        w[at + 1] = (uint8_t)((w[0x7b7e] & 0x20 ? w[0x2f47] : 0) | w[0x7b7d]);
        w[at + 2] = w[0x7b7e] & 0x1f;
    }else memcpy(w + at + 1, w + 0x7b7d, 2);
    if(second || !w[0x7ae8]) w[0x2bae + y] = w[0x62ca];
    if(second || (w[0x2baf + y] != 8 && w[0x2baf + y] != 1)) return;
    if(w[0x7a1e]) entry_use(w, (w[0x894b + who(w)] & 1 ? HAND_RIGHT : HAND_LEFT) + rom[C1(0x4b67) + who(w)]);
    else if(item_find(w, w[0x2bb0 + y], &x)) entry_use(w, ITEMS + x);
}
/* Quem esta no lugar $7ACF do lado $7ACE; negativo se ninguem. */
static unsigned target_now(const uint8_t *w, const uint8_t *rom){ return w[0x7a86 + (uint8_t)(rom[C1(0x7767) + w[0x7ace]] + w[0x7acf])]; }
static void nearest_start(uint8_t *w, const uint8_t *rom){
    unsigned x;
    w[0x73] = w[0x74] = w[0x75] = EMPTY;
    x = 2 * target_now(w, rom) & 0xff;
    wr16(w + 0x36, rd16(w + 0x800f + x) >> 3);
    wr16(w + 0x38, rd16(w + 0x801b + x) >> 3);
}
static unsigned nearest_look(uint8_t *w, const uint8_t *rom, unsigned y){
    unsigned side = w[0x7ace], foe = w[0x7a86 + (uint8_t)(y + rom[C1(0x7767) + side])];
    if(!(w[0x7b79 + side] & FOES(w) & target_bit(rom, foe)) || foe & 0x80) return 0;
    wr16(w + 0x3a, rd16(w + 0x800f + 2 * foe) >> 3);
    wr16(w + 0x3c, rd16(w + 0x801b + 2 * foe) >> 3);
    wr16(w + 0x3e, rd16(w + 0x3a) - rd16(w + 0x36));
    wr16(w + 0x40, rd16(w + 0x3c) - rd16(w + 0x38));
    return 1;
}
static unsigned square(uint8_t *w, unsigned side){
    w[0x2c] = w[0x2e] = (uint8_t)side;
    mg_c1_multiply_turn(w, 0);
    return rd16(w + 0x30);
}
static void nearest_keep(uint8_t *w, unsigned y){
    unsigned far;
    if(w[0x3f] & 0x80) wr16(w + 0x3e, 0u - rd16(w + 0x3e));
    if(w[0x41] & 0x80) wr16(w + 0x40, 0u - rd16(w + 0x40));
    far = square(w, w[0x3e]);
    far = (far + square(w, w[0x40])) & 0xffff;
    if(far >= rd16(w + 0x73)) return;
    wr16(w + 0x73, far);
    w[0x75] = (uint8_t)y;
}
/* O inimigo mais perto na direcao pedida (0 cima, 1 baixo, 2 esquerda,
 * 3 direita): dentro do quarto de tela que se abre para ela. */
void mg_c1_target_nearest(uint8_t *w, const uint8_t *rom, uint8_t way){
    unsigned y;
    nearest_start(w, rom);
    for(y = 0; y < 6; y++){
        unsigned dx, dy, sum, take;
        if(!nearest_look(w, rom, y)) continue;
        dx = rd16(w + 0x3e);
        dy = rd16(w + 0x40);
        sum = (dx + dy) & 0xffff;
        switch(way){
        case 0: take = dy & 0x8000 && (dx & 0x8000 ? dy <= dx : !sum || sum & 0x8000); break;
        case 1: take = dy && !(dy & 0x8000) && (dx & 0x8000 ? !(sum & 0x8000) : dx <= dy); break;
        case 2: take = dx & 0x8000 && (dy & 0x8000 ? dx <= dy : !sum || sum & 0x8000); break;
        default: take = dx && !(dx & 0x8000) && (dy & 0x8000 ? !(sum & 0x8000) : dy <= dx); break;
        }
        if(take) nearest_keep(w, y);
    }
}
static void target_foe(uint8_t *w, unsigned bits){ w[0x7b7e] = (uint8_t)bits; w[0x7b7d] = w[0x7b7f] = 0; }
static void target_ally(uint8_t *w, unsigned bits){ w[0x7b7d] = (uint8_t)bits; w[0x7b7e] = w[0x7b7f] = 0; }
/* Cima ou baixo: entre os aliados, o vizinho; entre os inimigos, o mais perto. */
void mg_c1_target_vertical(uint8_t *w, const uint8_t *rom, uint8_t down){
    unsigned v;
    if(!(w[0x7ace] & 1)){
        mg_c1_target_nearest(w, rom, down);
        if(w[0x75] == EMPTY) return;
        w[0x7acf] = w[0x75];
        v = target_now(w, rom);
        target_foe(w, w[0x7b79 + w[0x7ace]] & FOES(w) & target_bit(rom, v));
        return;
    }
    for(;;){
        unsigned side = w[0x7ace];
        w[0x7acf] = (w[0x7acf] + (down ? 1 : 3)) & 3;
        if(w[0x7acf] == (down ? 0 : 3)) w[0x7ace] = (side + 2) & 3;
        side = w[0x7ace];
        v = target_now(w, rom);
        if(v & 0x80) continue;
        v = w[0x7b79 + side] & target_bit(rom, v) & ALIVE(w);
        if(v) break;
    }
    target_ally(w, v);
}
/* O primeiro da ordem `which` que ainda pode ser alvo, procurado no seu lado.
 * Quatro ordens em cada um dos quatro lados. Devolve o bit dele, o lugar
 * (<< 8) e FOUND; sem ninguem, o que sobrou da busca, que
 * mg_c1_target_start usa assim mesmo. */
#define FOUND 0x10000u
unsigned mg_c1_target_first(uint8_t *w, const uint8_t *rom, uint8_t which){
    static const uint16_t ORDERS[16] = {
        0x7aaa, 0x7ab0, 0x7a9e, 0x7aa4, 0x7aaa, 0x7ab0, 0x7a9e, 0x7aa4, 0x7ac2, 0x7ac8, 0x7ab6, 0x7ab6, 0x7ac2, 0x7ac8, 0x7ab6, 0x7ab6
    };
    static const uint16_t SIDES[4] = {0x7a86, 0x7a92, 0x7a8c, 0x7a98};
    unsigned y, x = 0, at, a = 0, kind = which >> 2;
    wr16(w + 0x3a, ORDERS[which]);
    for(y = 0; y < 6; y++){
        a = w[ORDERS[which] + y];
        x = 0;
        if(a & 0x80) continue;
        for(; x != 6; x = (x + 1) & 0xffff){
            if(a != w[SIDES[kind] + x]){
                if(kind == 2) w[0x38] <<= 1;
                continue;
            }
            at = x;
            wr16(w + 0x36, at);
            x = a;                                                         /* a busca segue do numero, nao do lugar, como no original */
            a = (kind < 2 ? FOES(w) : ALIVE(w)) & target_bit(rom, x);
            if(a) return a | at << 8 | FOUND;
            if(kind == 2) w[0x38] <<= 1;
        }
    }
return a | x << 8;
}
enum { FOES_BACK = 3, FOES_AHEAD = 6, FOES_LAST = 7, ALLIES_NEAR = 8, ALLIES_FAR = 12 };
static unsigned first_foe(uint8_t *w, const uint8_t *rom, unsigned which){
    unsigned v = mg_c1_target_first(w, rom, (uint8_t)which);
    if(!(v & FOUND)) return 0;
    target_foe(w, v);
    w[0x7acf] = (uint8_t)(v >> 8);
    return 1;
}
static unsigned first_ally(uint8_t *w, const uint8_t *rom, unsigned which, unsigned side){
    unsigned v = mg_c1_target_first(w, rom, (uint8_t)which);
    if(!(v & FOUND)) return 0;
    target_ally(w, v);
    w[0x7ace] = (uint8_t)side;
    w[0x7acf] = (uint8_t)(v >> 8);
    return 1;
}
static unsigned side_nearest(uint8_t *w, const uint8_t *rom, unsigned way){
    mg_c1_target_nearest(w, rom, (uint8_t)way);
    if(w[0x75] == EMPTY) return 0;
    w[0x7acf] = w[0x75];
    target_foe(w, w[0x7b79 + w[0x7ace]] & target_bit(rom, target_now(w, rom)) & FOES(w));
    return 1;
}
/* Esquerda (0) e direita (1) mudam de lado; os lados dependem de como a luta
 * comecou ($201F): normal, pelas costas, cercados, cercando. */
void mg_c1_target_sideways(uint8_t *w, const uint8_t *rom, uint8_t right){
    unsigned one = w[0x7a84] & 2;                                          /* so vale para um lado */
    unsigned kind = w[0x201f], allies = !one && w[0x7b7a] & ALIVE(w);
    if(w[0x7ace] & 1){
        if(!right){
            if(kind == 1) return;
            if(kind != 3){
                if(!one && w[0x7b79] & FOES(w)){
                    w[0x7ace]--;
                    if(first_foe(w, rom, FOES_BACK)) return;
                }
                w[0x7ace] = 1;
                return;
            }
            if(w[0x7ace] == 1) return;
            if(!one && w[0x7b7b] & FOES(w)){
                w[0x7ace]--;
                if(first_foe(w, rom, FOES_LAST)) return;
            }else if(w[0x7b7a] & ALIVE(w)){
                w[0x7ace] = 1;
                if(first_ally(w, rom, ALLIES_NEAR, 1)) return;
            }
            w[0x7ace] = 3;
            return;
        }
        if(kind == 0) return;
        if(kind != 3){
            if(!one && w[0x7b7b] & FOES(w)){
                w[0x7ace]++;
                if(first_foe(w, rom, FOES_AHEAD)) return;
            }
            w[0x7ace] = 1;
            return;
        }
        if(w[0x7ace] == 3) return;
        if(!one && w[0x7b7b] & FOES(w)){
            w[0x7ace] = 2;
            if(first_foe(w, rom, FOES_AHEAD)) return;
        }else if(w[0x7b7c] & ALIVE(w)){
            w[0x7ace] = 3;
            if(first_ally(w, rom, ALLIES_FAR, 3)) return;
        }
        w[0x7ace] = 1;
        return;
    }
    if(side_nearest(w, rom, right ? 3 : 2)){
        if(!right && kind == 1) w[0x7ace] = 2;
        return;
    }
    if(!right){
        if(kind == 1){
            if(allies){
                w[0x7ace]--;
                if(first_ally(w, rom, ALLIES_NEAR, 1)) return;
            }
            w[0x7ace] = 2;
        }else if(kind == 2){
            if(!w[0x7ace]) return;
            if(allies && first_ally(w, rom, ALLIES_NEAR, 1)) return;
            if(w[0x7b79] & FOES(w) && first_foe(w, rom, FOES_BACK)) w[0x7ace] = 0;
        }else if(kind == 3 && allies) first_ally(w, rom, ALLIES_NEAR, 1);
        return;
    }
    if(kind == 0){
        if(allies) first_ally(w, rom, ALLIES_NEAR, 1);
    }else if(kind == 2){
        if(w[0x7ace]) return;
        if(allies && first_ally(w, rom, ALLIES_NEAR, 1)) return;
        if(w[0x7b7b] & FOES(w) && first_foe(w, rom, FOES_AHEAD)) w[0x7ace] = 2;
    }else if(kind == 3 && !one && w[0x7b7c] & ALIVE(w)) first_ally(w, rom, ALLIES_FAR, 3);
}
static unsigned in_first_group(const uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) if(w[0x7a8c + i] == w[0x62ca]) return 1;
    return 0;
}
/* Comeca a escolher: o alvo inicial depende do que foi escolhido ($7A84).
 * 1 = um so, 4 = os dois grupos, 8 = um grupo, $40 = inimigos primeiro. */
void mg_c1_target_start(uint8_t *w, const uint8_t *rom, uint8_t state){
    unsigned kind = w[0x7a84], group, found;
    w[0x7b6b]++;
    w[0x7a83] = w[STATE];
    w[0x7b7d] = w[0x7b7e] = w[0x7b7f] = w[0x7ace] = w[0x7acf] = w[0x62b1] = w[0x62b2] = w[0x62b4] = 0;
    if(!(kind & 0x80)) w[0x36] = (uint8_t)kind;
    group = kind & 0x0c;
    if(kind & 0x80 || kind == 2) w[0x7b7d] = (uint8_t)target_bit(rom, who(w));
    else if(group == 0x0c){
        if(kind & 0x40) w[0x7b7e] = FOES(w);
        else w[0x7b7d] = ALIVE(w);
        w[0x7b7f]++;
    }else if(group == 4){
        w[0x7b7d] = ALIVE(w);
        w[0x7b7e] = FOES(w);
        w[0x7b7f]++;
    }else if(group == 8){
        if(!(kind & 0x40)){
            w[0x7ace] = in_first_group(w) ? 1 : 3;
            w[0x7b7d] = ALIVE(w) & w[0x7b79 + w[0x7ace]];
        }else{
            w[0x7ace] = FOES(w) & w[0x7b79] ? 0 : 2;
            w[0x7b7e] = FOES(w) & w[0x7b79 + w[0x7ace]];
        }
        w[0x7b7f]++;
    }else if(kind & 0x40){
        w[0x7ace] = 0;
        found = mg_c1_target_first(w, rom, FOES_BACK);
        if(!(found & FOUND)){
            found = mg_c1_target_first(w, rom, FOES_AHEAD);
            w[0x7ace] = 2;
        }
        w[0x7b7e] = (uint8_t)found;
        w[0x7acf] = (uint8_t)(found >> 8);
    }else{
        w[0x7ace] = in_first_group(w) ? 1 : 3;
        w[0x7b7d] = (uint8_t)target_bit(rom, who(w));
        w[0x7acf] = w[0x62ca];
    }
    if(w[0x7a84] & 0x10) w[0x7b7f] = 0;
    w[STATE] = state;
}
static void target_ask(uint8_t *w, const uint8_t *rom){ mg_c1_target_start(w, rom, 0x38); }
static void target_leave(uint8_t *w){
    w[0x7b7d] = w[0x7b7e] = w[0x7b7f] = 0;
    w[STATE] = w[0x7a83];
}
static void target_cancel(uint8_t *w){ target_leave(w); w[0x7ae9] = 0; }
static void target_confirm(uint8_t *w, const uint8_t *rom){
    mg_c1_order_write(w, rom);
    target_leave(w);
    if(w[0x7ae8] && !w[0x7ae9]) w[0x7ae9]++;                               /* a segunda de duas magias */
    else order_done(w);
}
/* O alvo sorteado: a mao corre os que podem ate parar. */
static void target_spin(uint8_t *w, const uint8_t *rom){
    unsigned v, foes;
    do{
        w[0x94]++;
        w[0x62b3]++;
        foes = !(w[0x62b3] & 8);
        v = (foes ? FOES(w) : ALIVE(w)) & rom[C1(0x1a01) + (w[0x62b3] & 7)];
    }while(!v);
    w[0x7b7e] = (uint8_t)(foes ? v : 0);
    w[0x7b7d] = (uint8_t)(foes ? 0 : v);
}
static unsigned side_open(const uint8_t *w, unsigned side){ return side & 1 ? ALIVE(w) : FOES(w); }
static void state_target(uint8_t *w, const uint8_t *rom){
    unsigned kind = w[0x7a84], all = 0;
    if(w[0x7bcb]){ target_cancel(w); return; }
    if(kind & 0x10){ target_confirm(w, rom); return; }
    if(!(ALIVE(w) & w[0x7b7d]) && !(FOES(w) & w[0x7b7e])){ target_cancel(w); return; }
    w[0x36] = (uint8_t)kind;
    if(kind & 0x80){
        if(w[0x62b4]){
            if(!--w[0x62b2]){ target_confirm(w, rom); return; }
        }else if(w[0x62b1]){
            if(!(w[0x0e] & 7)){
                if(!--w[0x62b2]){
                    w[0x62b4] = 1;
                    w[0x62b2] = 0x20;
                    w[0x7b7f] = 1;
                    return;
                }
                target_spin(w, rom);
            }
        }else if(!(w[0x0e] & 3)) target_spin(w, rom);
    }else{
        if((kind & 0x0d) == 8 && PAD(w) & 3){
            unsigned back = PAD(w) & 2, side = back ? w[0x7ace] - 2u : w[0x7ace] + 2u;
            w[0x94]++;
            if((w[0x7ace] & 2) == back && side_open(w, side)){ w[0x7ace] = side & 3; all = 1; }
        }
        if(!all && kind & 1 && w[0x04] & 0x30 && (w[0x04] & 0x30) != 0x30){ /* L ou R: todos de uma vez */
            w[0x94]++;
            all = kind & 0x20;
        }
        if(all){
            unsigned side = w[0x7ace];
            if(side & 1) w[0x7b7d] = ALIVE(w) & w[0x7b79 + side];
            else w[0x7b7e] = FOES(w) & w[0x7b79 + side];
            w[0x7b7f] = 1;
        }else if(kind & 1){
            if(PAD(w) & 0x0f) w[0x94]++;
            if(PAD(w) == 8 || PAD(w) == 4) mg_c1_target_vertical(w, rom, PAD(w) == 4);
            else if(PAD(w) == 2 || PAD(w) == 1) mg_c1_target_sideways(w, rom, PAD(w) == 1);
        }
    }
    if(PRESSED_A(w)){
        w[0x96]++;
        if(!(w[0x7a84] & 0x80)){ target_confirm(w, rom); return; }
        if(!w[0x62b1]){
            w[0x62b1]++;
            w[0x62b2] = (uint8_t)((mg_c1_random(w, rom) & 7) + 8);
        }
    }
    if(PRESSED_B(w) && !w[0x62b1]){ w[0x96]++; target_cancel(w); }
}

/* ---- os golpes por botoes ---- */
/* Qual dos oito golpes terminam os ultimos botoes ($E9FE); $FF se nenhum. */
unsigned mg_c1_buttons_match(uint8_t *w, const uint8_t *rom){
    unsigned n, y;
    for(n = 0; n < 8; n++){
        const uint8_t *blow;
        w[0x36] = (uint8_t)n;
        blow = rom + 0x47a40 + rom[C1(0x6f88) + n];
        wr16(w + 0x38, (uint8_t)(blow[11] - 2));
        for(y = 0; y < 20; y += 2) wr16(w + 0xea1e + y, rd16(rom + C1(0x6f6a) + 2 * blow[y / 2]));
        y = 0;
        for(;;){
            unsigned want = rd16(w + 0xea1e + y);
            wr16(w + 0x2c, want);
            if(!(rd16(w + 0xe9fe + y) & want)) break;
            y += 2;
            if(y != rd16(w + 0x38)) continue;
            if((w[0xe9fc + y] | w[0xe9fe + y]) & 0x80) return n;
            break;
        }
    }
    w[0x36] = 8;
    return EMPTY;
}
static void state_buttons(uint8_t *w, const uint8_t *rom){
    unsigned held = rd16(w + 0x0a), x, y;
    if(w[0x7bcb]){ target_cancel(w); return; }
    if(!held){
        wr16(w + 0xe9e2, 0);
        w[0xe9e5] = 1;
    }else if(held != rd16(w + 0xe9e2)){
        w[0xe9e4] = 0x40;
        x = 2 * (w[0xe9e1] & 0x0f);
        w[0xe9e1]++;
        wr16(w + 0xe9e2, held);
        wr16(w + 0xe9fe + x, rd16(w + 0xe9fe + x) | held);
    }
    if(!--w[0xe9e4]) wr16(w + 0xe9fe, 0);
    if(w[0x6268] & 0x80){
        w[0x96]++;
        w[0x6168] = (uint8_t)mg_c1_buttons_match(w, rom);
        y = mg_c1_order_at(w);
        w[0x2bb0 + y] = w[0x6168];
        memcpy(w + 0x2bb1 + y, w + 0x7b7d, 2);
        w[0x2bae + y] = w[0x62ca];
        target_leave(w);
        order_done(w);
    }else if(w[0x6269] & 0x80){ w[0x96]++; target_cancel(w); }
}
static void buttons_start(uint8_t *w, const uint8_t *rom){
    memmove(w + 0xe9e2, w + 0x0a, 2);
    w[0xe9e4] = EMPTY;
    w[0xe9e5] = 0;
    memset(w + 0xe9fe, 0, 0x20);
    w[0xe9e1] = w[0x6168] = 0;
    w[0x7a84] = 2;
    mg_c1_target_start(w, rom, 0x3d);
}

/* ---- o texto que rola por baixo ---- */
/* Cada linha da lista ocupa quatro entradas de quatro bytes em $0100. */
static void slide_fill(uint8_t *w, unsigned x, unsigned count, unsigned v){
    unsigned i;
    for(i = 0; i < count; i++) wr16(w + 0x102 + x + 4 * i, v);
}
static void slide_copy(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0xc0; x += 4) memmove(w + 0x4d83 + x, w + 0x102 + x, 2);
}
static void marks_move(uint8_t *w, unsigned by){ wr16(w + 0x7bb1, rd16(w + 0x7bb1) + by); }
static void slide_end(uint8_t *w, const uint8_t *rom){ mg_c1_menu_next(w); mg_c1_menu_step(w, rom); }
/* Tres passos de uma vez, com o botao que apressa apertado. */
static void slide_fast(uint8_t *w, const uint8_t *rom, unsigned up){
    unsigned x, keep, at;
    w[0x36] = w[0x0b] & 0x0f;
    w[0x05] = (uint8_t)((w[0x05] & 0xf0) | w[0x36]);
    w[0x7ba8] -= 3;
    if(w[0x7baf]) marks_move(w, up ? 8 : 0u - 8);
    keep = rd16(w + 0x102 + (up ? 0xc0 : 0));
    wr16(w + 0x7afe, keep);
    if(up){
        for(x = 0xc0; x; x -= 0x30) slide_fill(w, x, 12, rd16(w + 0x102 + x - 0x30) - 12);
        at = 0;
        keep += 0x30;
    }else{
        for(x = 0; x < 0xc0; x += 0x30) slide_fill(w, x, 12, rd16(w + 0x102 + x + 0x30) + 12);
        at = 0xc0;
        keep -= 0x30;
    }
    slide_fill(w, at, 12, keep);
    slide_copy(w);
    slide_end(w, rom);
}
static void slide_step(uint8_t *w, const uint8_t *rom, unsigned up, unsigned last){
    unsigned x, keep, at;
    if(w[0x7baf] && w[0x7ba8] != 1) marks_move(w, up ? 4 : 0u - 4);
    keep = rd16(w + 0x102 + (up ? last : 0));
    wr16(w + 0x7afe, keep);
    if(up){
        for(x = last; x; x -= 0x10) slide_fill(w, x, 4, rd16(w + 0x102 + x - 4) - 4);
        at = 0;
        keep += 0x38;
    }else{
        for(x = 0; x < last; x += 0x10) slide_fill(w, x, 4, rd16(w + 0x102 + x + 0x10) + 4);
        at = last;
        keep -= last == 0xf0 ? 0x3c : 0x38;
    }
    slide_fill(w, at, 4, keep);
    slide_copy(w);
    if(!--w[0x7ba8]) slide_end(w, rom);
}
static void state_slide(uint8_t *w, const uint8_t *rom, unsigned up){
    if(w[0x06] & 0x10 && w[0x7ba8] == 3) slide_fast(w, rom, up);
    else slide_step(w, rom, up, 0xe0);
}

/* ---- listas que se abrem linha a linha ---- */
static void rows_open(uint8_t *w, const uint8_t *rom, unsigned state, unsigned line, row_draw *draw, unsigned window, unsigned list){
    if(state) w[STATE] = (uint8_t)state;
    if(!(w[0x7ba5] & 0x80)){
        mg_c1_list_blank(w);
        w[0x7ba6] = (uint8_t)line;
        w[0x7ba5] = 0x80;
    }
    if(draw) draw(w, rom, w[0x7ba6]);
    if(!mg_c1_rows_next(w, rom)) return;
    if(!state) w[0x7b9e] = 0;
    go(w, rom, window, list);
}
static void open_items(uint8_t *w, const uint8_t *rom){
    w[0x7b02] = w[0x890c] = 0;
    rows_open(w, rom, 0x09, w[0x8947 + who(w)], mg_c1_row_item, 7, 2);
}
static void open_magic(uint8_t *w, const uint8_t *rom){
    if(!(w[0x7ba5] & 0x80)) w[0x6178] = w[0x2095 + mg_c1_magic_at(w, rom)];
    rows_open(w, rom, 0x0d, w[0x8913 + who(w)], mg_c1_row_magic, 0x0b, 4);
}
static void open_dance(uint8_t *w, const uint8_t *rom){
    if(!(w[0x7ba5] & 0x80)) w[0x6178] = w[0x216d + mg_c1_dance_at(w, rom)];
    rows_open(w, rom, 0x19, w[0x891f + who(w)], mg_c1_row_dance, 0x11, 7);
}
static void open_commands(uint8_t *w, const uint8_t *rom){
    mg_c1_text_colors_clear(w);
    rows_open(w, rom, 0x06, 0, 0, 4, 1);
}
/* Separa dos itens os que servem (`$7BA4` = o bit que cada um precisa ter). */
void mg_c1_list_pick(uint8_t *w, unsigned end){
    unsigned x = rd16(w + 0x7b9f), y = rd16(w + 0x7ba1);
    wr16(w + 0x36, end);
    w[0x38] = w[0x7ba4];
    w[0x39] = w[0x7ba3];
    do{
        if(w[ITEMS + 1 + y] & w[0x38]){
            w[0x4005 + x] = w[ITEMS + y];
            w[0x4006 + x] = w[ITEMS + 3 + y];
            w[0x4007 + x] = w[ITEMS + 2 + y];
            x += 3;
        }
        w[0x39]++;
        y += ENTRY;
    }while(y != end);
    wr16(w + 0x7b9f, x);
    wr16(w + 0x7ba1, y);
    w[0x7b9e]++;
    w[0x7ba3] = w[0x39];
}
static void open_picked(uint8_t *w, const uint8_t *rom, unsigned state, unsigned bit){
    unsigned x;
    w[STATE] = (uint8_t)state;
    switch(w[0x7b9e]){
    case 0:
        w[0x7ba4] = (uint8_t)bit;
        w[0x7ba3] = 0;
        wr16(w + 0x7b9f, 0);
        wr16(w + 0x7ba1, 0);
        mg_c1_list_pick(w, 0x140);
        break;
    case 1: mg_c1_list_pick(w, 0x280); break;
    case 2: mg_c1_list_pick(w, 0x3c0); break;
    case 3:
        mg_c1_list_pick(w, 0x500);
        for(x = rd16(w + 0x7b9f); x != 0x300; x += 3){ w[0x4005 + x] = EMPTY; w[0x4006 + x] = 0; }
        break;
    case 4:
        if(state == 0x2b) rows_open(w, rom, 0, w[0x8953 + who(w)], mg_c1_row_tool, 0x1d, 0x0e);
        else rows_open(w, rom, 0, w[0x895f + who(w)], mg_c1_row_throw, 0x20, 0x0f);
        break;
    default: break;
    }
}

/* ---- andar nas listas ---- */
/* Le o cursor de uma lista (coluna, linha na tela e primeira linha), anda e
 * rola. 1 se o cursor na tela deve ser guardado. */
static unsigned list_walk(uint8_t *w, const uint8_t *rom, unsigned column, unsigned line, unsigned top, unsigned columns, unsigned last, unsigned list){
    unsigned n = who(w);
    w[0x36] = column ? w[column + n] : 0;
    w[0x37] = w[line + n];
    w[0x38] = top ? w[top + n] : 0;
    w[0x39] = (uint8_t)columns;
    mg_c1_grid_move(w);
    if(!w[0x3c]) return 1;
    if(!top) return 0;
    if(w[0x3c] & 0x80){
        if(!w[top + n]) return 0;
        w[top + n]--;
        w[0x94]++;
        mg_c1_scroll_up(w, rom, w[top + n], (uint8_t)list);
    }else{
        if(w[top + n] == last) return 0;
        w[top + n]++;
        w[0x94]++;
        mg_c1_scroll_down(w, rom, w[top + n], (uint8_t)list);
    }
    return 1;
}
static void cursor_keep(uint8_t *w, unsigned column, unsigned line){
    w[column + who(w)] = w[0x36];
    w[line + who(w)] = w[0x37];
}
/* 1 se o menu acabou de entregar um pedido e a janela se fecha. */
static unsigned closing(uint8_t *w, unsigned state){
    if(!w[0x7bcb]) return 0;
    w[STATE] = (uint8_t)state;
    return 1;
}
static unsigned back(uint8_t *w, const uint8_t *rom, unsigned window){
    if(!PRESSED_B(w)) return 0;
    w[0x96]++;
    go(w, rom, window, 0);
    return 1;
}
static void chosen(uint8_t *w, unsigned what, unsigned target){ w[0x7a85] = (uint8_t)what; w[0x7a84] = (uint8_t)target; }
/* Com $40 no tipo de alvo os inimigos vem primeiro e a lista fica aberta. */
static void ask_or_close(uint8_t *w, const uint8_t *rom){
    if(w[0x7a84] & 0x40) target_ask(w, rom);
    else go(w, rom, 0x2b, 0x12);
}
static void state_magic(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), x, y;
    w[0x88ef] = w[0x88e3] = 0;
    if(closing(w, 0x14)) return;
    {
        unsigned top = w[0x8913 + n], keep = list_walk(w, rom, 0x8917, 0x891b, 0x8913, 1, 0x17, MAGIC);
        if(w[0x3c] & 0x80 && !top){                                        /* acima da primeira linha estao os espers */
            w[0x94]++;
            if(!w[0x7ae8] && !mg_c1_esper_none(w, rom)){
                mg_c1_row_esper(w, rom);
                row_send(w, 0x7b80);
                go(w, rom, 0x0d, 6);
                return;
            }
            keep = 1;
        }
        if(keep) cursor_keep(w, 0x8917, 0x891b);
    }
    if(PRESSED_A(w)){
        x = mg_c1_magic_at(w, rom);
        if(!(w[0x2093 + x] & 0x80)){
            w[0x96]++;
            y = mg_c1_order_at(w);
            w[0x2baf + y] = w[0x7ae8] ? 0x17 : 2;
            w[0xecba] = 1;
            chosen(w, w[0x2092 + x], w[0x2094 + x]);
            ask_or_close(w, rom);
            return;
        }
        w[0x95]++;
    }
    if(back(w, rom, 0x0c)) return;
    w[0x6178] = w[0x2095 + mg_c1_magic_at(w, rom)];
    bar_draw(w, 0x17, 0x190, w[0x8913 + n]);
    hand_place(w, rom[C1(0x8280) + w[0x8917 + n]], line_y(rom, w[0x891b + n]));
}
static void state_esper(uint8_t *w, const uint8_t *rom){
    unsigned x;
    w[0x88e3] = 0;
    if(closing(w, 0x15)) return;
    if(PAD(w) & 5){
        w[0x94]++;
        if(PAD(w) & 1) w[0x8917 + who(w)] = 0;
        go(w, rom, 0x0e, 4);
        return;
    }
    if(PRESSED_A(w)){
        if(!mg_c1_esper_none(w, rom)){
            x = book(w, rom);
            w[0x96]++;
            w[0x2baf + mg_c1_order_at(w)] = 0x19;
            chosen(w, w[0x208e + x], w[0x2090 + x]);
            target_ask(w, rom);
            return;
        }
        w[0x95]++;
    }
    hand_place(w, 0x38, 0xa8);
}
static void state_dance(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), x;
    w[0x88e3] = w[0x88ef] = 0;
    if(closing(w, 0x1a)) return;
    if(list_walk(w, rom, 0, 0x8927, 0x891f, 0, 0x14, DANCE)) cursor_keep(w, 0x8923, 0x8927);
    if(PRESSED_A(w)){
        x = mg_c1_dance_at(w, rom);
        if(!(w[0x216b + x] & 0x80)){
            w[0x94]++;
            chosen(w, w[0x216a + x], w[0x216c + x]);
            target_ask(w, rom);
            return;
        }
        w[0x95]++;
    }
    if(back(w, rom, 0x12)) return;
    w[0x6178] = w[0x216d + mg_c1_dance_at(w, rom)];
    bar_draw(w, 8, 0x1cd, w[0x891f + n]);
    hand_place(w, rom[C1(0x828b)], line_y(rom, w[0x8927 + n]));
}
static void state_rage(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), v;
    w[0x88e3] = w[0x88ef] = 0;
    if(closing(w, 0x1d)) return;
    if(list_walk(w, rom, 0x892f, 0x8933, 0x892b, 1, 0x7c, RAGE)) cursor_keep(w, 0x892f, 0x8933);
    if(back(w, rom, 0x14)) return;
    if(PRESSED_A(w)){
        v = w[0x257e + mg_c1_rage_at(w)];
        if(v != EMPTY){
            w[0x96]++;
            chosen(w, v, 2);
            target_ask(w, rom);
            return;
        }
        w[0x95]++;
    }
    bar_draw(w, 0x7c, 0x4b, w[0x892b + n]);
    hand_place(w, rom[C1(0x8289) + w[0x892f + n]], line_y(rom, w[0x8933 + n]));
}
static void state_lore(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), v;
    w[0x88e3] = 0;
    if(closing(w, 0x20)) return;
    if(list_walk(w, rom, 0x8937, 0x893b, 0, 1, 0, 0)) cursor_keep(w, 0x8937, 0x893b);
    if(back(w, rom, 0x16)) return;
    if(PRESSED_A(w)){
        v = w[0x267e + mg_c1_lore_at(w)];
        if(!(v & 0x80)){
            w[0x96]++;
            chosen(w, v, 2);
            target_ask(w, rom);
            return;
        }
        w[0x95]++;
    }
    hand_place(w, rom[C1(0x8287) + w[0x8937 + n]], line_y(rom, w[0x893b + n]));
}
static void state_armor(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), x, v;
    w[0x88e3] = 0;
    if(closing(w, 0x29)) return;
    if(list_walk(w, rom, 0x893f, 0x8943, 0, 1, 0, 0)) cursor_keep(w, 0x893f, 0x8943);
    if(back(w, rom, 0x1c)) return;
    wr16(w + 0x36, n);
    if(PRESSED_A(w)){
        x = mg_c1_armor_at(w);
        v = rom[C1(w[0x2eae + (uint8_t)(32 * n)] ? 0x9114 : 0x910c) + x];  /* a primeira personagem tem mais armas */
        if(!(v & 0x80)){
            w[0x96]++;
            chosen(w, v, rom[C1(0x9104) + x]);
            target_ask(w, rom);
            return;
        }
        w[0x95]++;
    }
    hand_place(w, rom[C1(0x8289) + w[0x893f + n]], line_y(rom, w[0x8943 + n]));
}
static unsigned picked_choose(uint8_t *w, const uint8_t *rom, unsigned x){
    if(w[0x4005 + x] == EMPTY){ w[0x95]++; return 0; }
    chosen(w, w[0x4005 + x], w[0x4007 + x]);
    target_ask(w, rom);
    return 1;
}
static void state_tool(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w);
    w[0x88e3] = w[0x88ef] = 0;
    if(closing(w, 0x2c)) return;
    if(list_walk(w, rom, 0, 0x895b, 0x8953, 0, 0xfb, TOOL)) cursor_keep(w, 0x8957, 0x895b);
    if(PRESSED_A(w)){ w[0x96]++; if(picked_choose(w, rom, mg_c1_tool_at(w))) return; }
    if(back(w, rom, 0x1e)) return;
    bar_draw(w, 0xfb, 0x25, w[0x8953 + n]);
    hand_place(w, rom[C1(0x8287)], line_y(rom, w[0x895b + n]));
}
static void state_throw(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w);
    w[0x88e3] = w[0x88ef] = 0;
    if(closing(w, 0x2f)) return;
    if(list_walk(w, rom, 0x8963, 0x8967, 0x895f, 1, 0, THROW)) cursor_keep(w, 0x8963, 0x8967);
    if(PRESSED_A(w)){ w[0x96]++; if(picked_choose(w, rom, mg_c1_throw_at(w))) return; }
    if(back(w, rom, 0x21)) return;
    hand_place(w, rom[C1(0x8285) + w[0x8963 + n]], line_y(rom, w[0x8967 + n]));
}
static void state_items(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), top = w[0x8947 + n], keep, x;
    w[0x88e3] = w[0x88ef] = 0;
    if(w[0x7bcb]){ swap_end(w); w[STATE] = 0x12; return; }
    wr16(w + 0x7bb3, 0xa4);
    w[0x894b + n] = 0;
    keep = list_walk(w, rom, 0, 0x894f, 0x8947, 0, 0xfb, ITEM);
    if(w[0x3c] & 0x80 && !top){                                            /* acima da primeira linha estao as maos */
        if(!(w[0x3c] & 0x40)) w[0x894b + n] = 0;
        if(!w[0x7b02] || w[0x7b00]){
            wr16(w + 0x7bb3, 0xc8);
            w[0x94]++;
            hands_show(w, rom);
            go(w, rom, 9, 3);
            return;
        }
    }
    if(keep) cursor_keep(w, 0x894b, 0x894f);
    if(!w[0x7ba8]){
        if(PRESSED_A(w)){
            if(mg_c1_item_choose(w, rom, n)){
                swap_end(w);
                x = mg_c1_item_at(w, n);
                chosen(w, w[ITEMS + x], w[ITEMS + 2 + x]);
                w[0x7a1e] = w[0xecba] = 0;
                ask_or_close(w, rom);
                return;
            }
        }else if(PRESSED_B(w)){
            w[0x96]++;
            w[0x7baf] = w[0x7bb5] = 0;
            if(!w[0x7b02]){ go(w, rom, 8, 0); return; }
            w[0x7b02] = w[0x890c] = 0;
            w[QUEUE] = 0x0a;
            mg_c1_items_redraw(w);
        }
    }
    bar_draw(w, 0xfb, 0x25, w[0x8947 + n]);
    hand_place(w, rom[C1(0x8287) + w[0x894b + n]], line_y(rom, w[0x894f + n]));
}
static void state_items_redraw(uint8_t *w, const uint8_t *rom){
    mg_c1_row_item(w, rom, w[0x7ba7]);
    row_send_line(w, rom, w[0x7ba6]);
    w[0x7ba7]++;
    w[0x7ba6] = w[0x7ba6] == 4 ? 0 : (uint8_t)(w[0x7ba6] + 1);
    if(!--w[0x7ba5]) w[STATE] = 2;
}
static void state_hands(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), down = 0;
    if(w[0x7b02]) w[0x7bb5] = w[0x7b00];
    w[0x88e3] = 0;
    if(closing(w, 0x13)) return;
    if(PAD(w) == 1){
        w[0x94]++;
        if(w[0x894b + n] == 1) down = 1;
        else w[0x894b + n]++;
    }else if(PAD(w) == 2){
        if(w[0x894b + n]){ w[0x94]++; w[0x894b + n]--; }
    }else if(PAD(w) == 4) down = 1;
    if(down){
        w[0x894b + n] = w[0x7bb5] = 0;
        w[0x94]++;
        go(w, rom, 0x0a, 8);
        return;
    }
    if(PRESSED_A(w)){
        if(w[0x6286 + n]) w[0x95]++;
        else{
            w[0x2f30 + n] = 1;
            w[0x96]++;
            mg_c1_hand_choose(w, rom);
        }
    }
    if(PRESSED_B(w)){
        w[0x96]++;
        w[0x890c] = 0;
        hands_show(w, rom);
        hands_redraw(w);
        swap_end(w);
    }
    hand_place(w, rom[C1(0x8283) + w[0x894b + n]], 0xb4);
}

/* ---- comandos ---- */
/* A janela dos comandos tem quatro casas; as vazias sao puladas. */
static unsigned command_empty(uint8_t *w, const uint8_t *rom, unsigned list, unsigned *carry){
    unsigned n = who(w);
    w[0x890f + n] &= 3;
    *carry = w[(uint8_t)(rom[C1(0x4b5b) + n] + command_offset(w, n, *carry)) + list] >> 7;
    return *carry;
}
static void command_skip(uint8_t *w, const uint8_t *rom, unsigned list, unsigned by, unsigned *carry){
    do w[0x890f + who(w)] += (uint8_t)by; while(command_empty(w, rom, list, carry));
}
static void open_row(uint8_t *w, const uint8_t *rom){ go(w, rom, 0x17, 0x0b); }
static void open_guard(uint8_t *w, const uint8_t *rom){ go(w, rom, 0x19, 0x0c); }
static void command_choose(uint8_t *w, const uint8_t *rom, unsigned carry){
    unsigned x = mg_c1_command_at(w, rom, carry), y = mg_c1_order_clear(w), v = w[0x202e + x];
    w[0x7a84] = w[0x2030 + x];
    w[0x2baf + y] = (uint8_t)v;
    switch(v & 0x7f){
    case 0x00: w[0x2f41] = 0; target_ask(w, rom); break;
    case 0x01: open_items(w, rom); break;
    case 0x02: open_magic(w, rom); break;
    case 0x07: w[0x7b82] = 0; go(w, rom, 0x25, 0x10); break;
    case 0x08: open_picked(w, rom, 0x2b, 0x20); break;
    case 0x09: open_picked(w, rom, 0x2e, 0x40); break;
    case 0x0a: buttons_start(w, rom); break;
    case 0x0c: open_dance(w, rom); break;
    case 0x0f: open_commands(w, rom); break;
    case 0x10: rows_open(w, rom, 0x1c, w[0x892b + who(w)], mg_c1_row_rage, 0x13, 9); break;
    case 0x13: rows_open(w, rom, 0x1f, 0, mg_c1_row_lore, 0x15, 0x0a); break;
    case 0x14: open_row(w, rom); break;
    case 0x15: open_guard(w, rom); break;
    case 0x17: w[0x7ae8] = 1; open_magic(w, rom); break;
    case 0x1d: rows_open(w, rom, 0x28, 0, mg_c1_row_armor, 0x1b, 0x0d); break;
    default: target_ask(w, rom); break;
    }
}
static void command_hand(uint8_t *w, const uint8_t *rom, unsigned table){
    const uint8_t *at = rom + C1(table) + 2 * w[0x890f + who(w)];
    w[0x88e3] = 0;
    hand_place(w, at[0], at[1]);
}
/* A janela curta: cada direcao tem a sua casa. */
static void command_short(uint8_t *w, const uint8_t *rom, unsigned carry){
    static const uint8_t KEYS[4] = {8, 4, 2, 1}, CELLS[4] = {0, 3, 1, 2};
    unsigned n = who(w), i, v;
    if(command_empty(w, rom, 0x202f, &carry)) command_skip(w, rom, 0x202f, 1, &carry);
    for(i = 0; i < 4; i++){
        if(!(PAD(w) & KEYS[i])) continue;
        w[0x36] = w[0x890f + n];
        w[0x890f + n] = CELLS[i];
        if(command_empty(w, rom, 0x202f, &carry)){ w[0x890f + n] = w[0x36]; continue; }
        carry = w[0x890f + n] >= w[0x36];
        if(w[0x890f + n] != w[0x36]) w[0x94]++;
    }
    v = w[0x04] & 0x30;
    if(v == 0x20 || v == 0x10){
        w[0x94]++;
        mg_c1_order_clear(w);
        if(v == 0x20) open_row(w, rom);
        else open_guard(w, rom);
        return;
    }
    if(PRESSED_A(w)){ w[0x96]++; w[0x2f41]++; command_choose(w, rom, v >= 0x10); return; }
    command_hand(w, rom, 0x7a46);
}
static void state_command(uint8_t *w, const uint8_t *rom){
    unsigned n = who(w), carry, list, x, y;
    w[0x2f41] = w[0x88e3] = 0;
    if(closing(w, 0x0f)) return;
    w[0x7ae8] = w[0x7ae9] = 0;
    if(w[0x04] == 0x40 || PAD(w) == 0x40){                                 /* passa a vez a outro */
        w[0x94]++;
        w[0x7bcb]++;
        w[0x7bcc] = w[0x04] == 0x40 ? 1 : 2;
        return;
    }
    carry = PAD(w) > 0x40;
    if(!w[0x62cc + n] && w[0x2f2e]){ command_short(w, rom, carry); return; }
    list = w[0x62cc + n] ? 0x205f : 0x202f;
    if(command_empty(w, rom, list, &carry)) command_skip(w, rom, list, 1, &carry);
    else if(PAD(w) & 0x0c){
        w[0x94]++;
        if(PAD(w) & 8) command_skip(w, rom, list, 0xff, &carry);
        else command_skip(w, rom, list, 1, &carry);
    }
    if(w[0x62cc + n]){                                                     /* na armadura Magitek ou no torneio */
        if(PRESSED_A(w)){
            w[0x96]++;
            x = mg_c1_command_at(w, rom, carry);
            y = mg_c1_order_clear(w);
            w[0x2baf + y] = 0x0e;
            chosen(w, w[0x205e + x], w[0x2060 + x]);
            target_ask(w, rom);
        }else command_hand(w, rom, 0x7a36);
        return;
    }
    if(PRESSED_A(w)){ w[0x96]++; w[0x2f41]++; command_choose(w, rom, carry); return; }
    if((PAD(w) & 0x0f) == 2){ w[0x94]++; mg_c1_order_clear(w); open_row(w, rom); return; }
    if((PAD(w) & 0x0f) == 1){ w[0x94]++; mg_c1_order_clear(w); open_guard(w, rom); return; }
    command_hand(w, rom, 0x7a3e);
}
/* Mudar de fileira (esquerda) e defender (direita). */
static void state_side(uint8_t *w, const uint8_t *rom, unsigned guard){
    unsigned y, leave;
    w[0x88e3] = 0;
    if(closing(w, guard ? 0x26 : 0x23)) return;
    if(PRESSED_A(w)){
        w[0x94]++;
        y = mg_c1_order_at(w);
        w[0x2baf + y] = guard ? 0x15 : 0x14;
        w[0x2bae + y] = w[0x62ca];
        order_done(w);
        return;
    }
    if(w[0x2f2e]) leave = (w[0x06] & 0x30) != (guard ? 0x10 : 0x20);
    else leave = PRESSED_B(w) || w[0x09] == (guard ? 2 : 1);
    if(leave){ w[0x94]++; go(w, rom, guard ? 0x1a : 0x18, 0); return; }
    if(w[0x2f2e]) hand_place(w, guard ? 0x70 : 0x10, 0xa0);
    else hand_place(w, guard ? 0x38 : 8, rom[C1(0x7a3f) + 2 * w[0x890f + who(w)]]);
}

/* ---- a barra que enche (golpes de espada) ---- */
static unsigned gauge_part(uint8_t *w, const uint8_t *rom, unsigned y, unsigned count){
    unsigned i, x = count & 0x7c;
    for(i = 0; i < 4; i++, y += 2){ w[0x7a73 + y] = rom[C1(0x68ac) + x + i]; w[0x7a74 + y] = 0x35; }
    w[0x36] = 0;
    return y;
}
static unsigned gauge_plain(uint8_t *w, unsigned y, unsigned tile){
    unsigned i;
    w[0x36] = (uint8_t)tile;
    for(i = 0; i < 4; i++, y += 2){ w[0x7a73 + y] = (uint8_t)tile; w[0x7a74 + y] = 0x35; }
    w[0x38] = 0;
    return y;
}
static void state_gauge(uint8_t *w, const uint8_t *rom){
    unsigned i, y, level;
    w[0x2f41] = w[0x88e3] = 0;
    if(w[0x7bcb]) w[STATE] = 0x36;
    if(PRESSED_A(w)){
        w[0x96]++;
        y = mg_c1_order_at(w);
        w[0x2bb0 + y] = w[0x7b82] >> 5;
        w[0x2bae + y] = w[0x62ca];
        order_done(w);
        return;
    }
    if(back(w, rom, 0x26)) return;
    level = (uint8_t)(7 - w[0x2020]);
    for(i = 0; i < 8; i++) w[0x5dda + 2 * i] = rom[C2(0xa860) + level + i];
    w[0x36] = (uint8_t)(w[0x2020] + 1);
    if(!(w[0x0e] & 3)) w[0x7b82]++;
    level = w[0x7b82] >> 5;
    if(level == w[0x36]) level = w[0x7b82] = 0;
    for(i = 0; i <= level; i++) w[0x5dda + 2 * i] = 0x29;
    if(w[0x7b82] & 0x80) gauge_part(w, rom, gauge_plain(w, 0, 0xf8), w[0x7b82]);
    else gauge_plain(w, gauge_part(w, rom, 0, w[0x7b82]), 0xf0);
    w[0x7b81]++;
}

/* ---- os tres rolos ---- */
static unsigned reel(const uint8_t *w, const uint8_t *rom, unsigned n){ return rom[C2(0xa800) + 0x20 * n + 2 * (w[0x7b8c + n] >> 4)]; }
/* Tres iguais: a figura mais um; duas de sete e a barra: zero; senao, sete. */
unsigned mg_c1_reels_result(const uint8_t *w){
    if(w[0x36] == w[0x37] && w[0x36] == w[0x38]) return (uint8_t)(w[0x36] + 1);
    return !(w[0x36] | w[0x37]) && w[0x38] == 2 ? 0 : 7;
}
static void reels_draw(uint8_t *w){
    unsigned n, i;
    for(n = 0; n < 3; n++) for(i = 0; i < 8; i += 2) w[0x5ffd + 10 * n + i] = (uint8_t)(w[0x7b8c + n] + 0x4c);
}
/* Cada rolo anda um passo; pedido que pare, so para numa figura inteira, e o
 * jogo decide se deixa parar ali. */
static void reels_step(uint8_t *w, const uint8_t *rom){
    unsigned want;
    reels_draw(w);
    if(!w[0x7b8f]){
        w[0x7b8c] -= 4;
        if(w[0x7b92] && !(w[0x7b8c] & 0x0f)) w[0x7b8f]++;
    }
    if(!w[0x7b90]){
        w[0x7b8d] -= 4;
        if(w[0x7b93] && !(w[0x7b8d] & 0x0f)){
            if(w[0x617b] != EMPTY && reel(w, rom, 1) != w[0x617b] && w[0x617d]) w[0x617d]--;
            else w[0x7b90]++;
        }
    }
    if(w[0x7b91]) return;
    w[0x7b8e] -= 4;
    if(!w[0x7b94] || w[0x7b8e] & 0x0f) return;
    want = w[0x617c];
    if(want == EMPTY) w[0x7b91]++;
    else if(want & 0x80){
        w[0x36] = (uint8_t)reel(w, rom, 2);
        if((want & 0x7f) != w[0x36]) w[0x7b91]++;
    }else if(reel(w, rom, 2) == want || !w[0x617d]) w[0x7b91]++;
    else w[0x617d]--;
}
static void slots_close(uint8_t *w){
    w[0x7b83] = 0x80;
    w[STATE] = 0x3a;
    w[QUEUE] = 1;
    w[QUEUE + 1] = 0x34;
}
static void state_slots(uint8_t *w, const uint8_t *rom){
    unsigned v, y;
    w[0x88e3] = 0;
    if(closing(w, 7)) return;
    if(PRESSED_A(w)){
        w[0x96]++;
        if(!w[0x7b92]){
            v = mg_c1_random(w, rom);
            w[0x6179] = (uint8_t)(w[0x2f49] & 4 ? v | 0x3c : v);
            w[0x7b92]++;
        }else if(!w[0x7b93]){
            if(w[0x7b8f]){
                v = reel(w, rom, 0);
                w[0x617b] = (uint8_t)v;
                w[0x36] = rom[C1(0x7ee1) + v];
                if(w[0x6179] & w[0x36]) w[0x617b] = EMPTY;
                else w[0x617d] = 4;
                w[0x7b93]++;
            }
        }else if(!w[0x7b94]){
            if(w[0x7b90]){
                w[0x38] = (uint8_t)reel(w, rom, 0);
                w[0x3a] = (uint8_t)reel(w, rom, 1);
                v = EMPTY;
                if(w[0x3a] == w[0x38]){
                    w[0x36] = rom[C1(0x7ee1) + w[0x38]];
                    v = w[0x3a];
                    if(w[0x6179] & w[0x36]) v |= 0x80;
                    else w[0x617d] = 4;
                }
                w[0x617c] = (uint8_t)v;
                w[0x7b94]++;
            }
        }else if(w[0x7b91]){
            for(y = 0; y < 3; y++) w[0x36 + y] = (uint8_t)reel(w, rom, y);
            v = mg_c1_reels_result(w);
            y = mg_c1_order_at(w);
            w[0x2bb0 + y] = (uint8_t)v;
            w[0x2bae + y] = w[0x62ca];
            order_done(w);
            return;
        }
    }
    if(PRESSED_B(w) && !(w[0x7b92] | w[0x7b93] | w[0x7b94])){ w[0x96]++; slots_close(w); return; }
    reels_step(w, rom);
}
static void state_slots_open(uint8_t *w){
    unsigned x;
    for(x = 0; x < 8; x += 2) w[0x5ffd + x] = w[0x6007 + x] = w[0x6011 + x] = 0x4c;
    w[0x7b95] = w[0x7b97] = w[0x7b8b] = w[0x8992] = 1;
    w[0x7b83] = 0x80;
    w[0x800e] &= 0x7f;
    w[0x7b8a] = 0x0c;
    memset(w + 0x7b8c, 0, 9);
    mg_c1_menu_next(w);
}

/* ---- um quadro do menu ---- */
void mg_c1_menu_state(uint8_t *w, const uint8_t *rom, uint8_t state){
    static const uint8_t MOVES[][3] = {                                    /* estados que so abrem outra janela */
        {0x12, 0x08, 0x00}, {0x13, 0x0a, 0x08}, {0x14, 0x0c, 0x00}, {0x15, 0x0e, 0x04}, {0x1a, 0x12, 0x00}, {0x1d, 0x14, 0x00}, {0x20, 0x16, 0x00},
        {0x22, 0x17, 0x0b}, {0x23, 0x18, 0x00}, {0x25, 0x19, 0x0c}, {0x26, 0x1a, 0x00}, {0x29, 0x1c, 0x00}, {0x2c, 0x1e, 0x00}, {0x2f, 0x21, 0x00},
        {0x33, 0x06, 0x00}, {0x36, 0x26, 0x00}, {0x3b, 0x27, 0x11}, {0x3c, 0x28, 0x11}, {0x3f, 0x2b, 0x12}
    };
    unsigned i;
    for(i = 0; i < sizeof MOVES / sizeof *MOVES; i++) if(MOVES[i][0] == state){ go(w, rom, MOVES[i][1], MOVES[i][2]); return; }
    switch(state){
    case 0x01: if(!w[WINDOW]) mg_c1_menu_next(w); break;
    case 0x02: mg_c1_menu_next(w); break;
    case 0x04:
        if(!(w[0x1d4e] & 0x40)) memset(w + 0x890f, 0, 0x5c);               /* a opcao "memoria" do cursor */
        w[0x632f] = 1;
        w[WINDOW] = 0x29; w[WINDOW + 1] = 3; w[WINDOW + 2] = 0x1f;
        mg_c1_menu_queue(w, rom, 0);
        break;
    case 0x05: state_command(w, rom); break;
    case 0x06: open_commands(w, rom); break;
    case 0x07: slots_close(w); break;
    case 0x08: state_slots(w, rom); break;
    case 0x09: open_items(w, rom); break;
    case 0x0a: state_items(w, rom); break;
    case 0x0b: hands_show(w, rom); go(w, rom, 9, 3); break;
    case 0x0c: state_hands(w, rom); break;
    case 0x0d: open_magic(w, rom); break;
    case 0x0e: state_magic(w, rom); break;
    case 0x0f: w[0x632f] = 0; w[WINDOW + 1] = 0x2a; go(w, rom, 5, 5); break;
    case 0x10: w[0x7bcb] = 0; w[WINDOW] = 0x22; w[STATE] = 1; break;
    case 0x16: state_esper(w, rom); break;
    case 0x17: state_slide(w, rom, 0); break;
    case 0x18: state_slide(w, rom, 1); break;
    case 0x19: open_dance(w, rom); break;
    case 0x1b: state_dance(w, rom); break;
    case 0x1c: rows_open(w, rom, 0x1c, w[0x892b + who(w)], mg_c1_row_rage, 0x13, 9); break;
    case 0x1e: state_rage(w, rom); break;
    case 0x1f: rows_open(w, rom, 0x1f, 0, mg_c1_row_lore, 0x15, 0x0a); break;
    case 0x21: state_lore(w, rom); break;
    case 0x24: state_side(w, rom, 0); break;
    case 0x27: state_side(w, rom, 1); break;
    case 0x28: rows_open(w, rom, 0x28, 0, mg_c1_row_armor, 0x1b, 0x0d); break;
    case 0x2a: state_armor(w, rom); break;
    case 0x2b: open_picked(w, rom, 0x2b, 0x20); break;
    case 0x2d: state_tool(w, rom); break;
    case 0x2e: open_picked(w, rom, 0x2e, 0x40); break;
    case 0x30: state_throw(w, rom); break;
    case 0x31: state_items_redraw(w, rom); break;
    case 0x32: state_slots_open(w); break;
    case 0x34:
        mg_c1_text_colors(w, rom);
        mg_c1_text_colors_clear(w);
        w[STATE] = 0x33;
        w[0x7b95] = w[0x7b97] = 2;
        w[0x7b8b] = w[0x7b8a] = 0;
        w[0x800e] &= 0x7f;
        break;
    case 0x35: w[0x7b82] = 0; go(w, rom, 0x25, 0x10); break;
    case 0x37: state_gauge(w, rom); break;
    case 0x38: state_target(w, rom); break;
    case 0x39:
        if(w[0x7b83] & 0x80) w[0x7b83] = 0x1c;
        mg_c1_text_colors_fade(w, rom);
        w[0x7b83] -= 4;
        if(w[0x7b83] == 0xfc) mg_c1_menu_next(w);
        break;
    case 0x3a:
        if(w[0x7b83] & 0x80) w[0x7b83] = 0;
        mg_c1_text_colors_fade(w, rom);
        w[0x7b83] += 4;
        if(w[0x7b83] == 0x20) mg_c1_menu_next(w);
        break;
    case 0x3d: state_buttons(w, rom); break;
    case 0x3e: slide_step(w, rom, 0, 0xf0); break;
    case 0x40: go(w, rom, 0x2c, 2u * w[0xecba] + 2); break;                /* o alvo foi escolhido ou desistiu: a lista volta */
    case 0x41: w[STATE] = 0x40; target_ask(w, rom); break;                 /* a lista fechou: agora o alvo */
    default: break;
    }
}
void mg_c1_menu_step(uint8_t *w, const uint8_t *rom){ mg_c1_menu_state(w, rom, w[STATE] & 0x7f); }

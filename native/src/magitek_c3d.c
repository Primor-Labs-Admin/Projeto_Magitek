/* Quarto grupo do banco C3: telas Equip, Relic e Status. */
#include <string.h>
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C3(a) (0x30000u + (a))
#define DIM 0x28
#define LIT 0x20
#define BLUE 0x24
#define GREEN 0x2c
#define NONE 0xff
#define FOUND 0x9d89u                                                      /* quantos cabem na casa; a lista vem depois */

static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static void texts(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t list, uint16_t bytes){ w[0x29] = color; mg_c3_text_list(w, rom, list, bytes); }
static void build_at(unsigned at){ mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | at); }
static void put(uint8_t *w, uint8_t v){ mg_hw_wram_put(w, v); }
static void put_n(uint8_t *w, uint8_t v, unsigned n){ while(n--) put(w, v); }
static void done(uint8_t *w, const uint8_t *rom){ put(w, 0); mg_c3_text_ready(w, rom); }
static const uint8_t *item_data(const uint8_t *rom, uint8_t item){ return rom + 0x185000u + 30u * item; }
static uint8_t item_class(const uint8_t *rom, uint8_t item){ return item_data(rom, item)[0] & 7; }
static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void leave_to(uint8_t *w, uint8_t next){ w[0x26] = 0; w[0x27] = next; }
static unsigned newly(const uint8_t *w, unsigned button){ return w[0x08 + (button >> 8 ? 1 : 0)] & (button >> 8 ? button >> 8 : button); }
#define BUTTON_A 0x0080u
#define BUTTON_B 0x8000u

/* ---- quem esta na tela ---- */
uint16_t mg_c3_member_sheet(uint8_t *w){ uint16_t sheet = mg_c3_caster_sheet(w); wr16(w + 0x67, sheet); return sheet; }
/* Endereco de uma casa da ficha: a soma do original nao passa do byte baixo. */
static unsigned field(unsigned sheet, uint8_t n){ return (sheet & 0xff00) | (uint8_t)(sheet + n); }
static uint8_t portrait_task(uint8_t *w){ return w[0x60] = mg_c3_task_add(w, 3, 0x0b12); }
static void portrait_show(uint8_t *w, const uint8_t *rom, uint8_t x, unsigned y){
    mg_c3_portrait_picture(w, rom, w[0x28], x);
    wr16(w + 0x344a + x, y);
    mg_c3_anim_start(w, rom, x);
}
void mg_c3_member_portrait_add(uint8_t *w, const uint8_t *rom){
    uint8_t x = portrait_task(w);
    mg_c3_portrait_column(w, w[0x28], x);
    portrait_show(w, rom, x, 0x38);
}
void mg_c3_gear_portrait_add(uint8_t *w, const uint8_t *rom){ uint8_t x = portrait_task(w); wr16(w + 0x33ca + x, 0xc8); portrait_show(w, rom, x, 0x30); }

/* ---- forca de ataque com uma arma, duas ou uma nas duas maos ---- */
/* $A1 = 1 se a unica arma aceita as duas maos (Gauntlet); $CD = pode levar duas (Genji Glove). */
unsigned mg_c3_grip(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    uint8_t a = w[sheet + 0x1f], b = w[sheet + 0x20], one;
    w[0xcd] = (w[0x11d8] & 0x10) != 0;
    w[0xa1] = 0;
    if(!(w[0x11d8] & 8) || (a == NONE) == (b == NONE)) return 1;
    one = a == NONE ? b : a;
    if(!(item_data(rom, one)[0x13] & 0x40)) return 1;
    w[0xa1] = 1;
    return 0;
}
static void attack_sum(uint8_t *w, unsigned power, uint8_t both, uint8_t two, unsigned to){
    uint8_t *p = w + power;
    if(both){ if(p[0]) p[1] = p[0]; else p[0] = p[1]; }
    else if(!two && p[0]) p[1] = 0;
    wr16(w + to, p[0] + p[1]);
}
void mg_c3_attack_new(uint8_t *w){ attack_sum(w, 0x11ac, w[0xa1], w[0xcd], 0xf3); }
void mg_c3_attack_old(uint8_t *w){ attack_sum(w, 0x300c, w[0xa0], w[0xce], 0xf1); }
/* Guarda os numeros atuais para comparar com o que se vai vestir. */
void mg_c3_gear_keep(uint8_t *w){ memcpy(w + 0x3000, w + 0x11a0, 0x40); w[0xa0] = w[0xa1]; w[0xce] = w[0xcd]; }

/* ---- inventario ---- */
/* Devolve um item; ate 99 iguais por casa. */
void mg_c3_item_return(uint8_t *w, uint8_t item){
    unsigned i;
    w[0xe0] = item;
    if(item == NONE && w[0x1869] != NONE) return;                          /* so a primeira casa vazia "recebe" o nada */
    for(i = 0; i < 256; i++) if(w[0x1869 + i] == item){ if(w[0x1969 + i] != 99) w[0x1969 + i]++; return; }
    for(i = 0; i < 256 && w[0x1869 + i] != NONE; i++){}
    if(i == 256) return;                                                   /* sem casa livre o original nao para de procurar */
    w[0x1969 + i] = 1;
    w[0x1869 + i] = item;
}
/* Lista vazia e a mascara de quem veste ($E7; o bit 15 vem de uma reliquia). */
void mg_c3_fit_list_clear(uint8_t *w){ memset(w + FOUND + 1, NONE, 9); build_at(FOUND + 1); w[0xe0] = 0; }
void mg_c3_fit_mask(uint8_t *w, const uint8_t *rom){
    unsigned who = w[mg_c3_member_sheet(w)];
    wr16(w + 0xe7, rd16(rom + C3(0x9c67) + (uint8_t)(who << 1)) | (w[0x11d8] & 0x20 ? 0x8000u : 0u));
}
/* Casas do inventario com itens das classes `kinds` que servem na pessoa. */
static void fit_list(uint8_t *w, const uint8_t *rom, unsigned kinds, unsigned most){
    unsigned i;
    mg_c3_fit_list_clear(w);
    mg_c3_fit_mask(w, rom);
    for(i = 0; i < most; i++){
        const uint8_t *d = item_data(rom, w[0x1869 + i]);
        if(w[0x1869 + i] == NONE || !(kinds >> (d[0] & 7) & 1) || !(rd16(d + 1) & rd16(w + 0xe7))) continue;
        put(w, (uint8_t)i);
        w[0xe0]++;
    }
    w[FOUND] = w[0xe0];
}
void mg_c3_fit_weapons(uint8_t *w, const uint8_t *rom){ fit_list(w, rom, 1u << 1, 255); }
void mg_c3_fit_shields(uint8_t *w, const uint8_t *rom){ fit_list(w, rom, 1u << 3, 255); }
void mg_c3_fit_relics(uint8_t *w, const uint8_t *rom){ w[0x29] = LIT; fit_list(w, rom, 1u << 5, 256); }
/* Para a casa escolhida: maos (arma ou escudo), cabeca e corpo. */
void mg_c3_fit_gear(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    fit_list(w, rom, w[0x4b] == 2 ? 1u << 4 : w[0x4b] == 3 ? 1u << 2 : 1u << 1 | 1u << 3, 255);
}
/* Mais forte primeiro. */
static void fit_bubble(uint8_t *w){
    unsigned n = --w[0xe7], i, x;
    uint8_t *power = w + 0xac8d, *list = w + FOUND + 1;
    for(i = 0; i < n; i++) for(x = 0; x < n; x++) if(power[x] < power[x + 1]){
        w[0xe0] = power[x]; w[0xe1] = list[x];
        power[x] = power[x + 1]; list[x] = list[x + 1];
        power[x + 1] = w[0xe0]; list[x + 1] = w[0xe1];
    }
}
void mg_c3_fit_sort(uint8_t *w, const uint8_t *rom){
    unsigned i, n = w[FOUND];
    build_at(0xac8d);
    if(n < 2) return;
    wr16(w + 0xe7, n);
    for(i = 0; i < n; i++) put(w, item_data(rom, w[0x1869 + w[FOUND + 1 + i]])[0x14]);
    fit_bubble(w);
}
/* O botao Optimum nunca escolhe os dez itens da lista em ED:82E4. */
static unsigned never_best(const uint8_t *rom, uint8_t item){ return memchr(rom + 0x2d82e4u, item, 10) != NULL; }
uint8_t mg_c3_fit_best(const uint8_t *w, const uint8_t *rom){
    unsigned i = 0;
    while(i < 255 && never_best(rom, w[0x1869 + w[FOUND + 1 + i]])) i++;
    return w[0x1869 + w[FOUND + 1 + i]];
}
/* A melhor arma que se usa com as duas maos, se houver. */
uint8_t mg_c3_fit_best_grip(uint8_t *w, const uint8_t *rom){
    unsigned i, n = w[FOUND];
    if(!n) return NONE;
    wr16(w + 0xcb, n);
    for(i = 0; i < n; i++){
        uint8_t item = w[0x1869 + w[FOUND + 1 + i]];
        if(never_best(rom, item)) continue;
        w[0xc9] = item;
        if(item_data(rom, item)[0x13] & 0x40) return item;
    }
    return mg_c3_fit_best(w, rom);
}
void mg_c3_gear_remove(uint8_t *w){
    unsigned sheet = mg_c3_member_sheet(w), i;
    for(i = 0; i < 4; i++) mg_c3_item_return(w, w[sheet + 0x1f + i]);
    memset(w + sheet + 0x1f, NONE, 4);
}
static void wear(uint8_t *w, unsigned slot, uint8_t item){ w[rd16(w + 0xf3) + 0x1f + slot] = item; mg_c3_item_spend(w, item); }
static void optimum_slot(uint8_t *w, const uint8_t *rom, uint8_t slot, void (*list)(uint8_t *, const uint8_t *)){
    w[0x4b] = slot;
    mg_c3_fit_gear(w, rom);
    if(list) list(w, rom);
    mg_c3_fit_sort(w, rom);
}
/* Botao Optimum: tira tudo e veste o mais forte. */
void mg_c3_gear_optimum(uint8_t *w, const uint8_t *rom){
    unsigned grip;
    mg_c3_caster_equip(w, rom);
    mg_c3_gear_remove(w);
    wr16(w + 0xf3, mg_c3_member_sheet(w));
    grip = w[0x11d8] & 8;
    optimum_slot(w, rom, 0, mg_c3_fit_weapons);
    wear(w, 0, grip ? mg_c3_fit_best_grip(w, rom) : mg_c3_fit_best(w, rom));
    if(!grip){
        optimum_slot(w, rom, 1, w[0x11d8] & 0x10 ? mg_c3_fit_weapons : mg_c3_fit_shields);
        wear(w, 1, mg_c3_fit_best(w, rom));
    }
    optimum_slot(w, rom, 2, NULL);
    wear(w, 2, mg_c3_fit_best(w, rom));
    optimum_slot(w, rom, 3, NULL);
    wear(w, 3, mg_c3_fit_best(w, rom));
}
/* O campo chama isto quando a historia troca o equipamento de alguem ($0201). */
void mg_c3_gear_event(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_party_find(w, rom);
    for(i = 0; i < 4; i++) if(w[0x69 + i] == w[0x201]){ w[0x28] = (uint8_t)i; break; }
    mg_c3_caster_equip(w, rom);
    mg_c3_gear_optimum(w, rom);
}

/* ---- desenho ---- */
/* Nome de item sem o icone de dois pontos; $E0 pede o nome mesmo da casa vazia. */
static void item_letters(uint8_t *w, const uint8_t *rom, uint8_t item, unsigned any){
    unsigned i;
    build_at(0x9e8b);
    for(i = 0; i < 13; i++) put(w, item == NONE && !any ? NONE : rom[0x12b300u + 13u * item + i]);
    put(w, 0);
}
void mg_c3_gear_name(uint8_t *w, const uint8_t *rom, uint8_t item){ item_letters(w, rom, item, w[0xe0]); }
/* Maos vazias mostram o soco, que e o item FF. */
void mg_c3_bare_hands(uint8_t *w){ unsigned sheet = mg_c3_member_sheet(w); w[0xe0] = w[sheet + 0x1f] == NONE && w[sheet + 0x20] == NONE ? NONE : 0; }
static void gear_line(uint8_t *w, const uint8_t *rom, uint8_t slot, unsigned at){
    unsigned sheet;
    if(slot < 2) mg_c3_bare_hands(w);
    wr16(w + 0x9e89, at);
    sheet = mg_c3_member_sheet(w);
    if(slot >= 2) w[0xe0] = 0;
    mg_c3_gear_name(w, rom, w[sheet + 0x1f + slot]);
    mg_c3_text_ready(w, rom);
}
/* As duas maos, a cabeca, o corpo (0 a 3) e as reliquias (4 e 5) de quem esta na tela. */
void mg_c3_gear_hands(uint8_t *w, const uint8_t *rom){ gear_line(w, rom, 0, 0x7a1b); gear_line(w, rom, 1, 0x7a9b); }
void mg_c3_gear_slot(uint8_t *w, const uint8_t *rom, uint8_t slot){ gear_line(w, rom, slot, slot & 1 ? 0x7b9b : 0x7b1b); }
void mg_c3_member_name(uint8_t *w, const uint8_t *rom){ mg_c3_member_sheet(w); w[0x29] = LIT; mg_c3_name(w, rom, 0x7bb7); }
/* Reliquias mudam estados na hora: imunidades e flutuar. */
void mg_c3_gear_status(uint8_t *w){
    unsigned sheet = mg_c3_member_sheet(w), on;
    mg_c3_status_immune(w, w[0x3032], (uint16_t)sheet);
    on = w[0x3034] & 1;
    if(!on && !(w[sheet + 0x15] & 1)) return;
    w[0xe0] = (uint8_t)on;
    w[sheet + 0x15] = on ? 0x81 : 0;
}
static const uint8_t stat_from[4] = {6, 4, 2, 0};                          /* Vigor, Stamina, Speed, Mag.Pwr */
static const uint8_t guard_from[4] = {0x1a, 0x08, 0x1b, 0x0a};             /* Defense, Evade %, Mag.Def, MBlock % */
/* Os nove numeros de `base` na coluna `at`; `colors` aponta as cores, uma por numero. */
static void stats(uint8_t *w, const uint8_t *rom, unsigned base, unsigned at, unsigned power, unsigned colors){
    unsigned i;
    for(i = 0; i < 4; i++){
        mg_c3_number3(w, rom, w[base + stat_from[i]]);
        if(colors) w[0x29] = w[colors + i];
        mg_c3_put_digits(w, (uint16_t)(at + 0x80 * i), 0, 3);
    }
    if(power){ mg_c3_attack_old(w); memcpy(w + 0xf3, w + 0xf1, 2); } else mg_c3_attack_new(w);
    mg_c3_number5(w, rom);
    if(colors) w[0x29] = w[colors + 8];
    mg_c3_put_digits(w, (uint16_t)(at + 0x200), 2, 5);
    for(i = 0; i < 4; i++){
        mg_c3_number3(w, rom, w[base + guard_from[i]]);
        if(colors) w[0x29] = w[colors + 4 + i];
        mg_c3_put_digits(w, (uint16_t)(at + 0x280 + 0x80 * i), 0, 3);
    }
}
void mg_c3_gear_stats(uint8_t *w, const uint8_t *rom){
    mg_c3_caster_equip(w, rom);
    mg_c3_grip(w, rom, mg_c3_member_sheet(w));
    mg_c3_gear_keep(w);
    mg_c3_gear_status(w);
    stats(w, rom, 0x3000, 0x7cb7, 1, 0);
}
static uint8_t versus(unsigned now, unsigned before){ return now == before ? LIT : now < before ? BLUE : DIM; }
void mg_c3_gear_compare(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 8; i++){ uint8_t k = rom[C3(0x9369) + i]; w[0x3040 + i] = versus(w[0x11a0 + k], w[0x3000 + k]); }
    mg_c3_attack_new(w);
    mg_c3_attack_old(w);
    w[0x3048] = versus(rd16(w + 0xf3), rd16(w + 0xf1));
}
/* Apaga a coluna da previa; o original grava em cada linha a distancia dela, que tambem e um bloco vazio. */
void mg_c3_gear_preview_clear(uint8_t *w){ unsigned i, x; for(i = 0; i < 9; i++) for(x = 0; x < 6; x += 2) wr16(w + 0x7cbf + 0x80 * i + x, 0x80 * i); }
/* Numeros de como ficaria com o item apontado. */
void mg_c3_gear_preview(uint8_t *w, const uint8_t *rom){
    unsigned at;
    if(!w[FOUND] || !mg_c3_gear_fits(w, rom)){ mg_c3_gear_preview_clear(w); return; }
    at = mg_c3_member_sheet(w);
    if(w[0x25] != 2) at += 4;                                              /* reliquias */
    at = field(at, w[0x5f]) + 0x1f;
    w[0x64] = w[at];
    w[at] = w[0x1869 + w[FOUND + 1 + w[0x4b]]];
    mg_c3_caster_equip(w, rom);
    mg_c3_grip(w, rom, mg_c3_member_sheet(w));
    mg_c3_gear_compare(w, rom);
    stats(w, rom, 0x11a0, 0x7cbf, 0, 0x3040);
    w[at] = w[0x64];
}
/* As maos sao da mesma classe? So passa com Genji Glove (duas armas). */
uint16_t mg_c3_gear_place(uint8_t *w){ return (uint16_t)field(mg_c3_member_sheet(w), w[0x5f]); }
unsigned mg_c3_gear_fits_row(uint8_t *w, const uint8_t *rom, uint8_t row, uint16_t at){
    uint8_t other;
    w[0xf6] = item_class(rom, w[0x1869 + w[FOUND + 1 + row]]);
    if(w[0x5f] >= 2) return 1;
    other = w[at + (w[0x5f] ? 0x1e : 0x20)];
    if(other == NONE) return 1;
    if(item_class(rom, other) != 3 && (w[0x11d8] & 0x10)) return 1;
    return item_class(rom, other) != w[0xf6];
}
unsigned mg_c3_gear_fits(uint8_t *w, const uint8_t *rom){ uint16_t at = mg_c3_gear_place(w); return mg_c3_gear_fits_row(w, rom, w[0x4b], at); }
void mg_c3_equip_item_name(uint8_t *w, const uint8_t *rom, uint8_t row){ item_letters(w, rom, w[0x1869 + w[FOUND + 1 + row]], 0); }
void mg_c3_equip_row(uint8_t *w, const uint8_t *rom){
    uint16_t at = mg_c3_gear_place(w);
    w[0x29] = mg_c3_gear_fits_row(w, rom, w[0xe5], at) ? LIT : DIM;
    wr16(w + 0x9e89, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), 2));
    mg_c3_equip_item_name(w, rom, w[0xe5]);
    mg_c3_text_ready(w, rom);
}
void mg_c3_equip_rows(uint8_t *w, const uint8_t *rom){
    unsigned i, n = w[FOUND];
    if(!n){ w[0x26] = w[0x27]; return; }
    mg_c3_list_top(w);
    for(i = 0; i < n && i < 9; i++){ mg_c3_equip_row(w, rom); w[0xe5]++; w[0xe6] = (uint8_t)(w[0xe6] + 2) & 0x1f; }
    wr16(w + 0x9bd0, 0);
}
/* Dedo parado sobre a casa enquanto se escolhe o item. */
void mg_c3_slot_finger_add(uint8_t *w){
    uint8_t x = mg_c3_task_add(w, 2, 0x9ddd);
    memcpy(w + 0x33ca + x, w + 0x55, 2);
    memcpy(w + 0x344a + x, w + 0x57, 2);
}
unsigned mg_c3_task_slot_finger(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        w[0x46] |= 1;
        wr16(w + 0x32c9 + x, 0x088d);
        w[0x35ca + x] = 0xc3;
        mg_c3_anim_start(w, rom, x);
        w[0x3649 + x]++;
    }
    if(!(w[0x46] & 1)) return 0;
    mg_c3_anim(w, rom);
    return 1;
}
/* Ate nove itens cabem na tela; acima disso ha barra de rolagem. */
void mg_c3_equip_long_list(uint8_t *w, const uint8_t *rom){
    uint8_t x, n = (uint8_t)(w[FOUND] - 9);
    w[0x4a] = 0;
    x = mg_c3_scroll_add_left(w);
    wr16(w + 0x34ca + x, 0x60);
    wr16(w + 0x354a + x, n ? 0x6000u / n : 0xffffu);
    wr16(w + 0x4f, 0);
    mg_c3_cursor_grid(w, rom, 0x8ea6);
    mg_c3_cursor_place_scroll(w, rom, 0x8eab);
    w[0x5c] = n;
    w[0x5a] = 9;
    w[0x5b] = 1;
}
void mg_c3_equip_list_open(uint8_t *w, const uint8_t *rom){
    uint8_t n = w[FOUND];
    if(!n) return;
    mg_c3_slot_finger_add(w);
    if(n >= 10){ mg_c3_equip_long_list(w, rom); return; }
    w[0x4a] = 0;
    mg_c3_cursor_grid(w, rom, 0x8ea6);
    w[0x54] = n;
    mg_c3_cursor_place(w, rom, 0x8eab);
}
void mg_c3_equip_list_move(uint8_t *w, const uint8_t *rom){
    if(w[FOUND] < 10){ mg_c3_cursor_move(w, rom, 0x8eab); return; }
    w[0x2a] = 5;
    if(!mg_c3_list_page(w, rom)) mg_c3_list_move(w, rom, 0x8eab);
}
/* R-Hand e L-Hand: a mao que segura junto fica azul. */
void mg_c3_hand_labels(uint8_t *w, const uint8_t *rom){
    uint8_t right = GREEN, left = GREEN, a, b;
    if(w[0x11d8] & 8){
        unsigned sheet = mg_c3_member_sheet(w);
        a = w[sheet + 0x1f];
        b = w[sheet + 0x20];
        if(a == NONE && b != NONE && (item_data(rom, b)[0x13] & 0x40)) right = BLUE;
        if(a != NONE && b == NONE && (item_data(rom, a)[0x13] & 0x40)) left = BLUE;
    }
    text(w, rom, right, 0xa2ba);
    text(w, rom, left, 0xa2c3);
}
void mg_c3_gear_title(uint8_t *w, const uint8_t *rom){ mg_c3_text(w, rom, 0xa2ea); }
static void title_equip(uint8_t *w, const uint8_t *rom){ mg_c3_text(w, rom, 0xa309); }
static void title_remove(uint8_t *w, const uint8_t *rom){ mg_c3_text(w, rom, 0xa311); }
/* Cabecalho com as opcoes ($39 = 0) ou com o nome da acao escolhida. */
void mg_c3_gear_options(uint8_t *w, const uint8_t *rom){ mg_c3_gear_title(w, rom); wr16(w + 0x39, 0); }
void mg_c3_gear_action(uint8_t *w, const uint8_t *rom){ mg_c3_gear_title(w, rom); wr16(w + 0x39, 0x100); w[0x29] = GREEN; }
void mg_c3_equip_option_names(uint8_t *w, const uint8_t *rom){ texts(w, rom, LIT, 0xa2a6, 8); }
void mg_c3_relic_option_names(uint8_t *w, const uint8_t *rom){ texts(w, rom, LIT, 0xa2b2, 4); }
/* Base comum de Equip e Relic. */
void mg_c3_gear_base(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_caster_equip(w, rom);
    wr16(w + 0x9bd0, 0x100);
    mg_hw_out(0x2107, 1);
    mg_hw_out(0x2109, 0x42);
    mg_c3_gear_options(w, rom);
    mg_c3_map_clear(w, 0x2000);
    mg_c3_map_clear(w, 0x2800);
    for(i = 0; i < 6; i++) mg_c3_window(w, rom, (uint16_t)(0x947f + 4 * i));
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x0800);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x0400, 0x4049);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x4800);
    mg_c3_member_name(w, rom);
    mg_c3_gear_portrait_add(w, rom);
    texts(w, rom, GREEN, 0xa34d, 0x1c);
    texts(w, rom, GREEN, 0xa369, 8);
    mg_c3_screen_send(0x4000, 0x7849);
}
void mg_c3_equip_worn(uint8_t *w, const uint8_t *rom){
    mg_c3_hand_labels(w, rom);
    w[0x29] = LIT;
    mg_c3_gear_stats(w, rom);
    mg_c3_gear_hands(w, rom);
    mg_c3_gear_slot(w, rom, 2);
    mg_c3_gear_slot(w, rom, 3);
}
void mg_c3_relics_worn(uint8_t *w, const uint8_t *rom){ w[0x29] = LIT; mg_c3_gear_stats(w, rom); mg_c3_gear_slot(w, rom, 4); mg_c3_gear_slot(w, rom, 5); }
/* As duas filas de copia desta tela. */
void mg_c3_gear_queue_right(uint8_t *w){ mg_c3_queue_second(w, 0x4000, 0x7849, 0x880); }
void mg_c3_gear_queue_left(uint8_t *w){ mg_c3_queue_main(w, 0, 0x3849, 0x800); }
void mg_c3_gear_queue_both(uint8_t *w){ mg_c3_gear_queue_right(w); mg_c3_gear_queue_left(w); }
/* Com a descricao aberta, as copias se revezam: um quadro cada. */
void mg_c3_gear_queue_turns(uint8_t *w){ mg_c3_gear_queue_left(w); if(w[0x21e] & 1) mg_c3_gear_queue_right(w); else mg_c3_description_queue(w); }
void mg_c3_equip_draw(uint8_t *w, const uint8_t *rom){
    mg_c3_gear_base(w, rom);
    mg_c3_equip_worn(w, rom);
    texts(w, rom, GREEN, 0xa2ae, 4);
    mg_c3_equip_option_names(w, rom);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_gear_queue_both(w);
}
void mg_c3_relic_draw(uint8_t *w, const uint8_t *rom){
    unsigned sheet;
    mg_c3_gear_base(w, rom);
    sheet = mg_c3_member_sheet(w);
    memcpy(w + 0xb0, w + sheet + 0x23, 2);
    mg_c3_relics_worn(w, rom);
    texts(w, rom, GREEN, 0xa2b6, 4);
    mg_c3_relic_option_names(w, rom);
    mg_c3_description_tiles(w, 0x7849, 0x184);
    mg_c3_screen_send(0x4000, 0x7849);
}
/* Resumo do grupo (Equip com o botao Y): seis casas por pessoa. */
void mg_c3_party_gear_member(uint8_t *w, const uint8_t *rom, uint8_t row){
    unsigned x, sheet = rd16(w + 0x67);
    w[0xe2] = row;
    w[0xe0] = 0;
    for(x = 0; x < 6; x++){
        wr16(w + 0xe4, rom[C3(0x8fd5) + x]);
        wr16(w + 0x9e89, mg_c3_list_place(w, (uint8_t)(rom[C3(0x8fdb) + x] + row), rom[C3(0x8fd5) + x]));
        if(x < 2) mg_c3_bare_hands(w); else w[0xe0] = 0;
        mg_c3_gear_name(w, rom, w[sheet + 0x1f + x]);
        mg_c3_text_ready(w, rom);
    }
}
void mg_c3_party_gear_line(uint8_t *w, const uint8_t *rom, uint8_t slot){
    if(w[0x69 + slot] & 0x80) return;
    memcpy(w + 0x67, w + 0x6d + 2 * slot, 2);
    w[0x29] = LIT;
    mg_c3_name(w, rom, (uint16_t)(0x390d + 0x200 * slot));
    w[0x28] = slot;
    mg_c3_party_gear_member(w, rom, (uint8_t)(4 + 8 * slot));
}
void mg_c3_party_gear_draw(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    mg_hw_out(0x2107, 2);
    mg_c3_map_clear(w, 0x2000);
    mg_c3_window(w, rom, 0x902e);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x0800);
    for(i = 0; i < 4; i++) mg_c3_party_gear_line(w, rom, i);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x0400, 0x4049);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_screen_send(0x4000, 0x7849);
}
/* Sobra do original, sem chamada: descreve a reliquia vestida na casa do dedo. */
void mg_c3_relic_worn_describe(uint8_t *w, const uint8_t *rom){
    unsigned sheet;
    mg_c3_description_item_from(w);
    sheet = mg_c3_member_sheet(w);
    mg_c3_description(w, rom, w[sheet + (w[0x4b] ? 0x24 : 0x23)]);
}
void mg_c3_relic_describe(uint8_t *w, const uint8_t *rom){ mg_c3_description_item_from(w); mg_c3_description(w, rom, w[0x1869 + w[FOUND + 1 + w[0x4b]]]); }

/* ---- estados de Equip e Relic ---- */
/* L e R passam para o proximo membro que pode abrir a tela; ele abre no estado `next`. */
void mg_c3_member_turn(uint8_t *w, const uint8_t *rom, uint8_t next){
    uint8_t step;
    w[0xe0] = next;
    if(w[0xb5] & 0xf0) return;
    step = w[0x08] & 0x10 ? 1 : w[0x08] & 0x20 ? 3 : 0;
    if(!step) return;
    if(w[0x25] == 3){
        mg_c3_relic_leave(w, rom);
        if(w[0x99]){ mg_c3_sound_cursor(w); return; }
    }
    do w[0x28] = (uint8_t)(w[0x28] + step) & 3;
    while((w[0x69 + w[0x28]] & 0x80) || mg_c3_member_refused(w, rom));
    w[0x26] = w[0xe0];
    mg_c3_sound_cursor(w);
}
static void grid_at(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_cursor_grid(w, rom, grid); mg_c3_cursor_place(w, rom, (uint16_t)(grid + 5)); }
#define GRID_EQUIP 0x8e5f                                                  /* Equip, Optimum, Remove, Empty */
#define GRID_SLOTS 0x8e7b
#define GRID_RELIC 0x8ecc                                                  /* Equip, Remove */
#define GRID_RELICS 0x8ee4
static void open_when_ready(uint8_t *w, uint8_t next){ w[0x26] = 1; w[0x27] = next; mg_c3_screen_start(w); }
/* Liga a tela Equip; os outros jeitos de entrar comecam em outro ponto. */
void mg_c3_equip_open(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_window_strips_off(w);
    w[0x46] |= 6;
    w[0x4a] = w[0x49] = 0;
    mg_c3_equip_hdma(w, rom);
    grid_at(w, rom, GRID_EQUIP);
    mg_c3_finger_add(w);
}
static void state_equip_start(uint8_t *w, const uint8_t *rom){ mg_c3_equip_draw(w, rom); open_when_ready(w, 0x36); }
static void state_equip_restart(uint8_t *w, const uint8_t *rom, uint8_t next){
    mg_c3_equip_open(w, rom);
    mg_c3_equip_draw(w, rom);
    mg_c3_gear_action(w, rom);
    if(next == 0x55) title_equip(w, rom); else title_remove(w, rom);
    grid_at(w, rom, GRID_SLOTS);
    open_when_ready(w, next);
}
/* Volta de Relic com o equipamento mexido: refaz ou esvazia. */
static void state_reequip(uint8_t *w, const uint8_t *rom, unsigned best){
    mg_c3_equip_open(w, rom);
    if(best) mg_c3_gear_optimum(w, rom); else mg_c3_gear_remove(w);
    w[0x25] = 2;
    state_equip_start(w, rom);
}
void mg_c3_equip_option(uint8_t *w, const uint8_t *rom){
    switch(w[0x4b]){
    case 0: case 2:
        mg_c3_gear_action(w, rom);
        if(w[0x4b]) title_remove(w, rom); else title_equip(w, rom);
        w[0x26] = w[0x4b] ? 0x56 : 0x55;
        grid_at(w, rom, GRID_SLOTS);
        break;
    case 1: mg_c3_gear_optimum(w, rom); mg_c3_equip_worn(w, rom); w[0x4d] = 0; break;
    case 3: mg_c3_gear_remove(w); mg_c3_equip_worn(w, rom); w[0x4d] = 0; break;
    default: break;
    }
}
static void state_equip_options(uint8_t *w, const uint8_t *rom){
    mg_c3_gear_options(w, rom);
    mg_c3_equip_option_names(w, rom);
    mg_c3_cursor_move(w, rom, GRID_EQUIP + 5);
    if(newly(w, BUTTON_A)){ mg_c3_sound_confirm(); mg_c3_equip_option(w, rom); }
    else if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); mg_c3_caster_equip(w, rom); leave_to(w, 4); }
    else mg_c3_member_turn(w, rom, 0x35);
}
static void back_to_options(uint8_t *w, const uint8_t *rom, uint16_t grid, uint8_t state){ mg_c3_sound_select(w); grid_at(w, rom, grid); w[0x26] = state; }
static void state_equip_slot(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_move(w, rom, GRID_SLOTS + 5);
    mg_c3_hand_labels(w, rom);
    if(newly(w, BUTTON_A)){
        mg_c3_sound_confirm();
        w[0x5f] = w[0x4e];
        w[0x26] = 0x57;
        mg_c3_fit_gear(w, rom);
        mg_c3_fit_sort(w, rom);
        mg_c3_equip_list_open(w, rom);
        w[0x27] = 0x55;
        mg_c3_gear_preview(w, rom);
        mg_c3_map_clear(w, 0);
        mg_c3_frame_wait(w);
        mg_c3_equip_rows(w, rom);
    } else if(newly(w, BUTTON_B)) back_to_options(w, rom, GRID_EQUIP, 0x36);
    else mg_c3_member_turn(w, rom, 0x7e);
}
/* Tira o item da casa apontada a partir de `first`. */
static void undress(uint8_t *w, uint8_t first){
    unsigned at = field(mg_c3_member_sheet(w), w[0x4b]) + first;
    mg_c3_item_return(w, w[at]);
    w[at] = NONE;
}
static void state_equip_remove(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_move(w, rom, GRID_SLOTS + 5);
    if(newly(w, BUTTON_A)){ mg_c3_sound_confirm(); undress(w, 0x1f); mg_c3_equip_worn(w, rom); }
    if(newly(w, BUTTON_B)) back_to_options(w, rom, GRID_EQUIP, 0x36);
    else mg_c3_member_turn(w, rom, 0x7f);
}
/* Fecha a lista de itens e volta as casas. */
static void list_close(uint8_t *w, const uint8_t *rom, uint16_t grid, uint8_t state){
    mg_c3_gear_preview_clear(w);
    wr16(w + 0x9bd0, 0x100);
    w[0x46] &= 0x3e;
    mg_c3_cursor_grid(w, rom, grid);
    w[0x4e] = w[0x5f];
    mg_c3_cursor_place(w, rom, (uint16_t)(grid + 5));
    w[0x26] = state;
}
static void dress(uint8_t *w, unsigned at){
    if(w[at] != NONE) mg_c3_item_return(w, w[at]);
    w[at] = w[0x1869 + w[FOUND + 1 + w[0x4b]]];
    mg_c3_item_spend(w, w[at]);
}
static void state_equip_item(uint8_t *w, const uint8_t *rom){
    mg_c3_equip_list_move(w, rom);
    mg_c3_gear_preview(w, rom);
    if(newly(w, BUTTON_A)){
        if(!mg_c3_gear_fits(w, rom)){ refuse(w); return; }
        mg_c3_sound_confirm();
        dress(w, mg_c3_gear_place(w) + 0x1fu);
        mg_c3_equip_worn(w, rom);
    } else if(newly(w, BUTTON_B)) mg_c3_sound_select(w);
    else return;
    list_close(w, rom, GRID_SLOTS, 0x55);
}
void mg_c3_relic_open(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_window_strips_off(w);
    w[0x4a] = w[0x49] = 0;
    w[0x45] |= 0x10;
    w[0x99] = 0;
    mg_c3_description_add(w);
    mg_c3_equip_hdma(w, rom);
    grid_at(w, rom, GRID_RELIC);
    mg_c3_finger_add(w);
}
static void state_relic_start(uint8_t *w, const uint8_t *rom){ mg_c3_relic_open(w, rom); mg_c3_relic_draw(w, rom); open_when_ready(w, 0x59); }
static void state_relic_restart(uint8_t *w, const uint8_t *rom, uint8_t next){
    mg_c3_relic_open(w, rom);
    mg_c3_relic_draw(w, rom);
    mg_c3_gear_queue_left(w);
    mg_c3_gear_queue_right(w);
    mg_c3_gear_action(w, rom);
    if(next == 0x5a) title_equip(w, rom); else title_remove(w, rom);
    grid_at(w, rom, GRID_RELICS);
    open_when_ready(w, next);
}
static unsigned grip_relic(uint8_t item){ return item == 0xd0 || item == 0xd1 || item == 0xda; }
/* $99 = 1 se trocou uma reliquia que muda o que as maos podem levar. */
void mg_c3_relic_changed(uint8_t *w){
    unsigned sheet = mg_c3_member_sheet(w);
    uint8_t a = w[sheet + 0x23], b = w[sheet + 0x24];
    w[0x99] = (a != w[0xb0] || b != w[0xb1]) && (grip_relic(w[0xb0]) || grip_relic(w[0xb1]) || grip_relic(a) || grip_relic(b));
}
/* Aviso de que o equipamento foi refeito (Config: Reequip) ou retirado. */
void mg_c3_relic_warning(uint8_t *w, const uint8_t *rom){
    unsigned empty = w[0x1d4e] & 0x10, first = w[0xd1] == 0x59;
    mg_c3_gear_title(w, rom);
    mg_c3_text(w, rom, 0xa40f);
    w[0x27] = empty ? 0x6e : 0x6d;
    mg_c3_text(w, rom, empty ? (first ? 0xa3eb : 0xa3fd) : first ? 0xa3f3 : 0xa405);
}
void mg_c3_relic_leave(uint8_t *w, const uint8_t *rom){
    mg_c3_caster_equip(w, rom);
    if(w[mg_c3_member_sheet(w)] != 13){
        mg_c3_relic_changed(w);
        if(w[0x99]){
            w[0x46] &= 0xf9;
            mg_c3_gear_queue_left(w);
            mg_c3_gear_queue_right(w);
            mg_c3_relic_warning(w, rom);
            w[0x22] = 0xf0;
            w[0x26] = 0x6c;
            return;
        }
    }
    leave_to(w, 4);
}
static void state_relic_options(uint8_t *w, const uint8_t *rom){
    mg_c3_gear_queue_right(w);
    mg_c3_gear_options(w, rom);
    mg_c3_relic_option_names(w, rom);
    mg_c3_cursor_move(w, rom, GRID_RELIC + 5);
    if(newly(w, BUTTON_A)){
        unsigned remove = w[0x4b] != 0;
        mg_c3_sound_confirm();
        mg_c3_gear_action(w, rom);
        if(remove) title_remove(w, rom); else title_equip(w, rom);
        grid_at(w, rom, GRID_RELICS);
        w[0x26] = remove ? 0x5c : 0x5a;
        return;
    }
    if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); mg_c3_relic_leave(w, rom); }
    w[0xd1] = w[0x26];
    mg_c3_member_turn(w, rom, 0x58);
}
static void state_relic_slot(uint8_t *w, const uint8_t *rom){
    mg_c3_gear_queue_turns(w);
    mg_c3_cursor_move(w, rom, GRID_RELICS + 5);
    if(newly(w, BUTTON_A)){
        mg_c3_sound_confirm();
        w[0x5f] = w[0x4e];
        w[0x26] = 0x5b;
        mg_c3_fit_relics(w, rom);
        mg_c3_fit_sort(w, rom);
        mg_c3_equip_list_open(w, rom);
        w[0x27] = 0x5a;
        mg_c3_map_clear(w, 0);
        mg_c3_frame_wait(w);
        mg_c3_equip_rows(w, rom);
        mg_c3_gear_preview(w, rom);
        mg_c3_gear_queue_right(w);
        mg_c3_frame_wait(w);
        return;
    }
    if(newly(w, BUTTON_B)){ back_to_options(w, rom, GRID_RELIC, 0x59); return; }
    w[0xd1] = w[0x26];
    mg_c3_member_turn(w, rom, 0x79);
}
static void state_relic_item(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    mg_c3_gear_queue_turns(w);
    mg_c3_equip_list_move(w, rom);
    mg_c3_gear_preview(w, rom);
    mg_c3_relic_describe(w, rom);
    if(newly(w, BUTTON_A)){ mg_c3_sound_confirm(); dress(w, mg_c3_gear_place(w) + 0x23u); mg_c3_relics_worn(w, rom); }
    else if(newly(w, BUTTON_B)) mg_c3_sound_select(w);
    else return;
    w[0x45] |= 0x10;
    list_close(w, rom, GRID_RELICS, 0x5a);
}
static void state_relic_remove(uint8_t *w, const uint8_t *rom){
    mg_c3_gear_queue_right(w);
    mg_c3_cursor_move(w, rom, GRID_RELICS + 5);
    if(newly(w, BUTTON_A)){ mg_c3_sound_confirm(); undress(w, 0x23); mg_c3_relics_worn(w, rom); }
    if(newly(w, BUTTON_B)){ back_to_options(w, rom, GRID_RELIC, 0x59); return; }
    w[0xd1] = w[0x26];
    mg_c3_member_turn(w, rom, 0x7a);
}
/* Aviso na tela por quatro segundos ou ate um botao. */
static void state_relic_wait(uint8_t *w){
    if(!w[0x22]){ w[0x26] = 0; return; }
    w[0x22]--;
    if((w[0x08] & 0x30) || newly(w, BUTTON_B)) w[0x26] = 0;
}
static void state_party_gear(uint8_t *w, const uint8_t *rom){ mg_c3_screen_off(w); mg_c3_party_gear_hdma(w); mg_c3_party_gear_draw(w, rom); open_when_ready(w, 0x39); }
static void state_party_gear_wait(uint8_t *w){ if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); leave_to(w, 4); } }

/* ---- Status ---- */
/* Nome de um comando de batalha; negativo = espacos. */
static unsigned times7(uint8_t *w, uint8_t n){
    unsigned v;
    w[0xe2] = n;
    w[0xe0] = (uint8_t)(n << 2);
    v = (uint8_t)(n << 1) + w[0xe0];
    return (uint8_t)((uint8_t)v + n + (v >> 8));
}
/* Runic e SwdTech ficam azuis sem a arma certa. */
void mg_c3_command_color(uint8_t *w, uint8_t command){
    uint8_t arms = w[0x11da] | w[0x11db];
    w[0x29] = (command == 0x0b && !(arms & 0x80)) || (command == 0x07 && !(arms & 2)) ? BLUE : LIT;
}
void mg_c3_command_name(uint8_t *w, const uint8_t *rom, uint8_t command){
    unsigned at, i;
    if(command & 0x80) put_n(w, 0xff, 7);
    else {
        mg_c3_command_color(w, command);
        at = times7(w, command);
        for(i = 0; i < 7; i++) put(w, rom[0x18cea0u + at + i]);
    }
    done(w, rom);
}
void mg_c3_command_line(uint8_t *w, const uint8_t *rom, uint8_t command, uint16_t at){ mg_c3_text_begin(w, at); mg_c3_command_name(w, rom, command); }
/* Comando que vale agora na casa `at`: FF se ainda nao se usa, ou o que a reliquia troca. */
uint8_t mg_c3_command_now(uint8_t *w, const uint8_t *rom, uint16_t at){
    uint8_t c = w[at + 0x16], i;
    if(c == 0x02 && !mg_c3_shows_mp(w)) return NONE;
    if(c == 0x03 && !(w[0x1dd1] & 4)) return NONE;
    if(c == 0x11 && !(w[0x11e4] & 4)) return NONE;
    if(c == 0x13 && !w[0x1d4c]) return NONE;
    w[0xe0] = c;
    for(i = 0; i < 5; i++) if((w[0x11d6] & 0x40 >> i) && rom[C3(0x6198) + i] == c) return rom[C3(0x619d) + i];
    return c;
}
void mg_c3_status_commands(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 4; i++){
        mg_c3_text_begin(w, (uint16_t)(0x7bf1 + 0x80 * i));
        mg_c3_command_name(w, rom, mg_c3_command_now(w, rom, (uint16_t)(rd16(w + 0x67) + i)));
    }
}
/* Experiencia total ate o nivel, vezes oito, em $F1. */
void mg_c3_exp_total(uint8_t *w, const uint8_t *rom, uint8_t level){
    unsigned x = 0, end = (uint8_t)(level << 1);
    uint32_t sum = 0;
    wr16(w + 0xeb, end);
    do { sum += rd16(rom + 0x2d8220u + x); x += 2; } while((x & 0xffffu) != end);
    sum = (sum & 0xffffffu) << 3;
    wr16(w + 0xf1, sum);
    wr16(w + 0xf3, sum >> 16);
}
/* Quanto falta para o proximo nivel. */
void mg_c3_exp_left(uint8_t *w, const uint8_t *rom){
    const uint8_t *s = w + rd16(w + 0x67);
    uint32_t v;
    if(s[8] == 99){ wr16(w + 0xf1, 0); w[0xf3] = 0; return; }
    mg_c3_exp_total(w, rom, s[8]);
    v = (rd16(w + 0xf1) | (uint32_t)w[0xf3] << 16) - (rd16(s + 0x11) | (uint32_t)s[0x13] << 16);
    wr16(w + 0xf1, v & 0xffff);
    w[0xf3] = (uint8_t)(v >> 16);
}
void mg_c3_word_clear(uint8_t *w){ build_at(0x9e8b); put_n(w, 0xff, 8); put(w, 0); }
/* Icones dos estados em cima do retrato. */
void mg_c3_status_marks(uint8_t *w, const uint8_t *rom){
    unsigned sheet = rd16(w + 0x67), i;
    uint8_t s = w[sheet + 0x14], bits;
    wr16(w + 0xe7, 0x2050);
    mg_c3_text_begin(w, 0x399d);
    if(s & 0x80){
        build_at(0x9e8b);
        for(i = 0; i < 8; i++) put(w, rom[C3(0x371b) + i]);
        put(w, 0);
        w[0x29] = DIM;
        mg_c3_text_ready(w, rom);
        return;
    }
    w[0xe2] = (uint8_t)((s & 7) << 1);
    w[0xe1] = bits = (uint8_t)((w[sheet + 0x15] & 0x80) | (s & 0x70) | w[0xe2]);
    if(bits){
        for(i = 0; i < 7; i++, bits = (uint8_t)(bits << 1)) if(bits & 0x80){
            uint8_t x = mg_c3_task_add(w, 3, 0x7b42);
            wr16(w + 0x3649 + x, 0x100);
            memcpy(w + 0x32c9 + x, rom + 0x18ec25u + 2 * i, 2);
            wr16(w + 0x33ca + x, w[0xe7]);
            wr16(w + 0x344a + x, w[0xe8]);
            w[0x35ca + x] = 0xd8;
            w[0xe7] = (uint8_t)(w[0xe7] + 10);
        }
        wr16(w + 0xf1, 14);
        w[0x29] = LIT;
    }
    mg_c3_word_clear(w);
    mg_c3_text_ready(w, rom);
}
static void sheet_number(uint8_t *w, const uint8_t *rom, unsigned from, uint16_t at){ mg_c3_number3(w, rom, w[from]); mg_c3_put_digits(w, at, 0, 3); }
/* Todos os numeros da ficha do personagem `who`. */
void mg_c3_status_sheet(uint8_t *w, const uint8_t *rom, uint8_t who){
    static const uint16_t stat_at[4] = {0x7ee1, 0x7f61, 0x7fe1, 0x8861}, guard_at[4] = {0x7efd, 0x7f7d, 0x7ffd, 0x887d};
    unsigned i;
    mg_c2_equip_update(w, rom, who);
    mg_c3_grip(w, rom, (uint16_t)rd16(w + 0x67));
    w[0x29] = LIT;
    for(i = 0; i < 4; i++) sheet_number(w, rom, 0x11a0u + stat_from[i], stat_at[i]);
    mg_c3_attack_new(w);
    mg_c3_number5(w, rom);
    mg_c3_put_digits(w, 0x7e7d, 2, 5);
    for(i = 0; i < 4; i++) sheet_number(w, rom, 0x11a0u + guard_from[i], guard_at[i]);
    mg_c3_name(w, rom, 0x398f);
    mg_c3_esper_name(w, rom, 0x39b1);
    mg_c3_status_commands(w, rom);
    w[0x29] = LIT;
    mg_c3_member_numbers(w, rom, 0x6096);
    memcpy(w + 0xf1, w + rd16(w + 0x67) + 0x11, 3);
    mg_c3_number8(w, rom);
    mg_c3_put_digits(w, 0x7cd7, 0, 8);
    mg_c3_exp_left(w, rom);
    mg_c3_number8(w, rom);
    mg_c3_put_digits(w, 0x7dd7, 0, 8);
    w[0x47] = 0;
    mg_c3_tasks_run(w, rom);
    mg_c3_status_marks(w, rom);
}
void mg_c3_status_member(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x67, w + 0x6d + 2 * w[0x28], 2); mg_c3_status_sheet(w, rom, w[0x69 + w[0x28]]); }
void mg_c3_status_base(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x1800);
    for(i = 0; i < 4; i++) mg_c3_map_clear(w, (uint16_t)(0x4000 + 0x800 * i));
    mg_c3_window(w, rom, 0x5f81);
    mg_c3_window(w, rom, 0x5f79);
    mg_c3_window(w, rom, 0x5f7d);
}
void mg_c3_status_words(uint8_t *w, const uint8_t *rom){ texts(w, rom, LIT, 0x645b, 8); texts(w, rom, BLUE, 0x6455, 6); }
void mg_c3_status_labels(uint8_t *w, const uint8_t *rom){ texts(w, rom, GREEN, 0x6437, 0x1e); texts(w, rom, GREEN, 0x6463, 12); }
void mg_c3_status_all_words(uint8_t *w, const uint8_t *rom){ mg_c3_status_words(w, rom); mg_c3_status_labels(w, rom); }
void mg_c3_status_send(void){ mg_c3_screen_send(0x1000, 0x5849); mg_c3_screen_send(0, 0x3849); mg_c3_screen_send(0x4000, 0x7849); mg_c3_screen_send(0x4800, 0x8849); }
/* Os comandos que Gogo pode copiar: um de cada, entre os de quem ja entrou no jogo. */
void mg_c3_mimic_list(uint8_t *w, const uint8_t *rom){
    unsigned x, y, n = 1;
    build_at(0x9e09);
    for(x = 0; x < 16; x++){
        unsigned here = rd16(w + 0x1edc) & rd16(rom + C3(0x9c67) + 2 * x), sheet = rd16(rom + C3(0x6969) + 2 * x);
        for(y = 0; y < 4; y++) put(w, here ? w[sheet + 0x16 + y] : 0xff);
    }
    for(x = 0; x < 64; x++) for(y = x + 1; y <= 64; y++) if(w[0x9e09 + y] == w[0x9e09 + x]) w[0x9e09 + y] = 0xff;
    build_at(0x9d8a);
    put(w, 0xff);
    for(x = 0; x < 64; x++){
        uint8_t c = w[0x9e09 + x];
        if((c & 0x80) || c == 0x12) continue;
        w[0xe0] = c;
        if(rom[0xffe00u + (uint8_t)(c << 1)] & 1){ put(w, c); n++; }
    }
    w[0x9d89] = (uint8_t)n;
}
void mg_c3_mimic_window(uint8_t *w, const uint8_t *rom){
    unsigned x, n = w[0x9d89];
    uint8_t rows;
    build_at(0xaa8d);
    for(x = 0; x < 8; x++) put(w, rom[C3(0x5f85) + x]);
    w[0xe2] = (uint8_t)n;
    rows = (uint8_t)(3 * n) & 0xfe;
    if(rows) rows = (uint8_t)(rows + 2);
    w[0xaa90] = w[0xaa94] = rows >> 1;
    w[0xe9] = 0x7e;
    mg_c3_window_pointed(w, rom, 0xaa8d);
    w[0xe9] = 0x7e;
    mg_c3_window_pointed(w, rom, 0xaa91);
    wr16(w + 0xe5, n);
    for(x = 0; x < n; x++) mg_c3_command_line(w, rom, w[0x9d8a + x], (uint16_t)(0x80c9 + 0x80 * x));
    mg_c3_mimic_shade(w);
}
void mg_c3_mimic_shade(uint8_t *w){
    unsigned row, x;
    for(row = 0; row < 6; row++) for(x = 0; x < 0x12; x += 2) w[0x61ca + 0x40 * row + x] = 0x3d;
    wr16(w + 0xe7, 0x61ca + 0x40 * row);
    w[0xe9] = 0x7e;
}
void mg_c3_mimic_commands(uint8_t *w, const uint8_t *rom){ mg_c3_mimic_list(w, rom); mg_c3_mimic_window(w, rom); }
void mg_c3_status_draw(uint8_t *w, const uint8_t *rom){
    mg_c3_status_base(w, rom);
    mg_c3_mimic_commands(w, rom);
    mg_c3_status_all_words(w, rom);
    mg_c3_status_member(w, rom);
    mg_c3_status_send();
    mg_c3_member_portrait_add(w, rom);
}
/* Troca de personagem sem apagar a tela. */
void mg_c3_status_next(uint8_t *w, const uint8_t *rom){
    mg_c3_status_words(w, rom);
    mg_c3_status_member(w, rom);
    mg_c3_portrait_remove_first(w);
    mg_c3_member_portrait_add(w, rom);
    wr16(w + 0x14, 0); wr16(w + 0x16, 0x3849); wr16(w + 0x12, 0x800);
    wr16(w + 0x1b, 0x4000); wr16(w + 0x1d, 0x7849); wr16(w + 0x19, 0x800);
    mg_c3_tasks_run(w, rom);
    mg_c3_frame_wait(w);
    wr16(w + 0x1b, 0); wr16(w + 0x14, 0x4800); wr16(w + 0x16, 0x8849);
    mg_c3_frame_wait(w);
}
#define GRID_COMMANDS 0x370e
#define GRID_MIMIC 0x6412
/* So Gogo (12) tem dedo nesta tela, para trocar comandos. */
void mg_c3_status_finger(uint8_t *w, const uint8_t *rom){
    if(w[mg_c3_caster_sheet(w)] != 12){ w[0x46] &= 0xf9; return; }
    grid_at(w, rom, GRID_COMMANDS);
    w[0x46] |= 6;
    mg_c3_finger_add(w);
}
static void state_status(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_status_hdma(w);
    mg_c3_status_draw(w, rom);
    mg_c3_status_finger(w, rom);
    open_when_ready(w, 0x0c);
}
static void state_status_wait(uint8_t *w, const uint8_t *rom){
    unsigned sheet;
    uint8_t step = w[0x08] & 0x10 ? 1 : w[0x08] & 0x20 ? 3 : 0;
    mg_c3_queue_main(w, 0x4000, 0x7849, 0x800);
    if(step){
        w[0x79] = w[0x28];
        do w[0x28] = (uint8_t)(w[0x28] + step) & 3; while(w[0x69 + w[0x28]] & 0x80);
        if(w[0x28] != w[0x79]) mg_c3_sound_cursor(w);
        mg_c3_status_finger(w, rom);
        mg_c3_status_next(w, rom);
        return;
    }
    if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); leave_to(w, 4); return; }
    sheet = mg_c3_caster_sheet(w);
    if(w[sheet] != 12) return;
    mg_c3_cursor_move(w, rom, GRID_COMMANDS + 5);
    if(!newly(w, BUTTON_A)) return;
    mg_c3_sound_confirm();
    wr16(w + 0xe7, w[0x4b]);
    if(w[sheet + w[0x4b] + 0x16] == 0x12) return;                          /* Mimic nao sai */
    mg_c3_finger_member_hold(w);
    w[0x5e] = w[0x4e];
    w[0x64] = w[0x4b];
    w[0x20] = 6;
    wr16(w + 0x9c, 12);
    w[0x27] = 0x6a;
    w[0x26] = 0x65;
    mg_c3_cursor_grid(w, rom, GRID_MIMIC);
    w[0x54] = w[0x9d89];
    mg_c3_cursor_place(w, rom, GRID_MIMIC + 5);
}
static void state_mimic(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_move(w, rom, GRID_MIMIC + 5);
    if(newly(w, BUTTON_A)){
        mg_c3_sound_confirm();
        w[0x65] = 0;
        w[0xe0] = w[0x9d8a + w[0x4b]];
        w[(uint16_t)(mg_c3_caster_sheet(w) + rd16(w + 0x64)) + 0x16] = w[0xe0];
        mg_c3_status_commands(w, rom);
    } else if(newly(w, BUTTON_B)) mg_c3_sound_select(w);
    else return;
    w[0x46] &= 0xfe;
    w[0x20] = 6;
    wr16(w + 0x9c, 0xfff4);
    w[0x27] = 0x0c;
    w[0x26] = 0x65;
    mg_c3_cursor_grid(w, rom, GRID_COMMANDS);
    w[0x4e] = w[0x5e];
    mg_c3_cursor_place(w, rom, GRID_COMMANDS + 5);
}
/* Ficha aberta pela escolha de grupo: personagem $C9, que pode estar fora dele. */
void mg_c3_status_guest(uint8_t *w, const uint8_t *rom){
    uint8_t x;
    mg_c3_status_base(w, rom);
    mg_c3_status_all_words(w, rom);
    w[0x28] = w[0xc9];
    memcpy(w + 0x67, rom + C3(0x6969) + (uint8_t)(w[0xc9] << 1), 2);
    mg_c3_status_sheet(w, rom, w[0xc9]);
    mg_c3_status_send();
    x = portrait_task(w);
    wr16(w + 0x33ca + x, w[0x1850 + w[0x28]] & 0x20 ? 0x1a : 0x0e);
    mg_c3_portrait_picture(w, rom, 0, x);
    wr16(w + 0x344a + x, 0x38);
    mg_c3_anim_start(w, rom, x);
}
static void state_guest(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    w[0x22] = w[0x200];
    w[0x200] = w[0x25] = 0;
    w[0x43] &= 0xbf;
    mg_c3_status_hdma(w);
    mg_c3_status_guest(w, rom);
    open_when_ready(w, 0x43);
}
static void state_guest_wait(uint8_t *w){ if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); leave_to(w, w[0x4c]); w[0x200] = w[0x22]; } }

/* Um quadro do estado `state`, se ele for destas telas. */
unsigned mg_c3_state_gear(uint8_t *w, const uint8_t *rom, uint8_t state){
    switch(state){
    case 0x0b: state_status(w, rom); break;
    case 0x0c: state_status_wait(w, rom); break;
    case 0x35: mg_c3_equip_open(w, rom); state_equip_start(w, rom); break;
    case 0x36: state_equip_options(w, rom); break;
    case 0x38: state_party_gear(w, rom); break;
    case 0x39: state_party_gear_wait(w); break;
    case 0x42: state_guest(w, rom); break;
    case 0x43: state_guest_wait(w); break;
    case 0x55: state_equip_slot(w, rom); break;
    case 0x56: state_equip_remove(w, rom); break;
    case 0x57: state_equip_item(w, rom); break;
    case 0x58: state_relic_start(w, rom); break;
    case 0x59: state_relic_options(w, rom); break;
    case 0x5a: state_relic_slot(w, rom); break;
    case 0x5b: state_relic_item(w, rom); break;
    case 0x5c: state_relic_remove(w, rom); break;
    case 0x6a: state_mimic(w, rom); break;
    case 0x6b: if(newly(w, BUTTON_B)){ mg_c3_sound_select(w); leave_to(w, 4); } break;
    case 0x6c: state_relic_wait(w); break;
    case 0x6d: state_reequip(w, rom, 1); break;
    case 0x6e: state_reequip(w, rom, 0); break;
    case 0x79: state_relic_restart(w, rom, 0x5a); break;
    case 0x7a: state_relic_restart(w, rom, 0x5c); break;
    case 0x7e: state_equip_restart(w, rom, 0x55); break;
    case 0x7f: state_equip_restart(w, rom, 0x56); break;
    default: return 0;
    }
    return 1;
}

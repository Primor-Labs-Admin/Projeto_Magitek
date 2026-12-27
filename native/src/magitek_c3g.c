/* Setimo grupo do banco C3: ordem do grupo na batalha final, coliseu e o descompactador (C2:FF6D). */
#include <string.h>
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C3(a) (0x30000u + (a))
#define DIM 0x28
#define LIT 0x20
#define NONE 0xff
#define BUTTON_A 0x80                                                      /* em $08 */
#define BUTTON_B 0x80                                                      /* em $09 */
#define START 0x10
#define NAMES 0x9e8b
#define MONSTERS 0x127000u                                                 /* D2: desenho dos inimigos */

static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static unsigned sheet_of(const uint8_t *rom, uint8_t who){ return rd16(rom + C3(0x6969) + 2u * who); }

/* ---- ordem do grupo na batalha final ---- */
#define PLACES 12
#define ORDER 0x205                                                        /* quem ja foi escolhido */
#define PEOPLE 0x9d8a                                                      /* quem ha para escolher, depois da opcao Reset */
#define COLORS 0xaa8d
#define GRID_ORDER 0xac63
void mg_c3_order_clear(uint8_t *w){
    memset(w + ORDER, NONE, PLACES);
    memset(w + COLORS, LIT, PLACES);
    w[0x4a] = 0;
}
/* Todos os do grupo que tem ficha de personagem. */
void mg_c3_order_people(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    w[0xe6] = 0;
    for(i = 0; i < 16; i++){
        if(!(w[0x1850 + i] & 0x40) || !(w[0x1850 + i] & 7)) continue;
        wr16(w + 0xe7, i);
        if(w[sheet_of(rom, i)] < 14) w[PEOPLE + w[0xe6]++] = i;
    }
}
static void order_next(uint8_t *w){ wr16(w + 0xf5, rd16(w + 0xf5) + 0x80); }
static void order_line(uint8_t *w, const uint8_t *rom, uint8_t who){
    unsigned i;
    mg_c3_text_begin(w, (uint16_t)rd16(w + 0xf5));
    if(!(who & 0x80)) mg_c3_name_letters(w, rom, (uint16_t)sheet_of(rom, who));
    else {
        for(i = 0; i < 6; i++) mg_hw_wram_put(w, NONE);
        mg_c3_text_ready(w, rom);
    }
    order_next(w);
}
void mg_c3_order_left(uint8_t *w, const uint8_t *rom){
    unsigned i;
    wr16(w + 0xf5, 0x3a15);
    for(i = 0; i < PLACES; i++){ w[0x29] = w[COLORS + i]; order_line(w, rom, w[PEOPLE + i]); }
}
void mg_c3_order_right(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x29] = LIT;
    wr16(w + 0xf5, 0x3a31);
    for(i = 0; i < PLACES; i++) order_line(w, rom, w[ORDER + i]);
}
void mg_c3_order_numbers(uint8_t *w, const uint8_t *rom){
    static const uint16_t column[2] = {0x3a0f, 0x3a2b};
    unsigned c, i;
    for(c = 0; c < 2; c++){
        w[0xe6] = 1;
        wr16(w + 0xf5, column[c]);
        wr16(w + 0xf1, PLACES);
        for(i = 0; i < PLACES; i++){
            uint16_t at = (uint16_t)rd16(w + 0xf5);
            mg_c3_number3(w, rom, w[0xe6]);
            mg_c3_put_digits(w, at, 1, 3);
            w[0xe6]++;
            order_next(w);
        }
    }
}
void mg_c3_order_draw(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2107, 2);
    mg_c3_window(w, rom, 0xab49);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x800);
    w[0x29] = LIT;
    mg_c3_text_list(w, rom, 0xac84, 6);
    mg_c3_order_numbers(w, rom);
    mg_c3_order_people(w, rom);
    mg_c3_order_left(w, rom);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x400, 0x4049);
}
void mg_c3_order_take(uint8_t *w){
    w[COLORS - 1 + w[0x4b]] = DIM;
    w[ORDER + w[0x4a]] = w[PEOPLE - 1 + w[0x4b]];
    w[0x4a]++;
}
/* Quem ficou de fora entra no fim, na ordem da lista. */
void mg_c3_order_fill(uint8_t *w){
    unsigned i;
    if(w[0x4a] == PLACES) return;
    for(i = 0; i < PLACES; i++) if(w[COLORS + i] == LIT) w[ORDER + w[0x4a]++] = w[PEOPLE + i];
}
static void state_order(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_scroll_clear(w);
    w[0x46] = 2;
    mg_c3_cursor_grid(w, rom, GRID_ORDER);
    mg_c3_cursor_place(w, rom, GRID_ORDER + 5);
    mg_c3_finger_add(w);
    memset(w + PEOPLE - 1, NONE, 16);
    mg_c3_order_clear(w);
    mg_c3_order_draw(w, rom);
    mg_c3_party_gear_hdma(w);
    w[0x27] = 0x74;
    w[0x26] = 1;
    mg_c3_queue_main(w, 0, 0x3849, 0x800);
    mg_c3_screen_start(w);
}
static void state_order_pick(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_order_left(w, rom);
    mg_c3_order_right(w, rom);
    mg_c3_cursor_move(w, rom, GRID_ORDER + 5);
    mg_c3_queue_main(w, 0, 0x3849, 0x800);
    if(w[0x09] & BUTTON_B){                                                /* devolve o ultimo escolhido */
        uint8_t who;
        mg_c3_sound_select(w);
        if(!w[0x4a]) return;
        w[0x4a]--;
        who = w[ORDER + w[0x4a]];
        w[ORDER + w[0x4a]] = NONE;
        for(i = 0; i < PLACES && w[PEOPLE + i] != who; i++) {}
        w[COLORS + i] = LIT;
        return;
    }
    if(!(w[0x09] & START)){
        if(!(w[0x08] & BUTTON_A)) return;
        mg_c3_sound_confirm();
        if(!w[0x4b]){ mg_c3_order_clear(w); w[0x4e]++; return; }           /* Reset */
        if(w[0x4b] != PLACES + 1){
            if((w[PEOPLE - 1 + w[0x4b]] & 0x80) || w[COLORS - 1 + w[0x4b]] != LIT) return;
            mg_c3_order_take(w);
            if(w[0x4a] == PLACES) w[0x4e] = PLACES + 1;
            return;
        }
    }
    mg_c3_sound_confirm();                                                 /* End */
    mg_c3_order_fill(w);
    w[0x27] = NONE;
    w[0x26] = 0;
}

/* ---- coliseu: item apostado ---- */
void mg_c3_bet_draw(uint8_t *w, const uint8_t *rom){
    static const uint16_t window[4] = {0xad8e, 0xad8a, 0xad92, 0xad96};
    unsigned i;
    mg_hw_out(0x2107, 1);
    for(i = 0; i < 4; i++) mg_c3_window(w, rom, window[i]);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0x4800);
    mg_c3_map_clear(w, 0x5000);
    mg_c3_map_clear(w, 0x5800);
    mg_c3_map_clear(w, 0x4000);
    text(w, rom, 0x2c, 0xad9a);
    w[0x29] = LIT;
    mg_c3_description_tiles(w, 0x7849, 0x184);
    mg_c3_text(w, rom, 0xada6);
    mg_c3_glyphs_rare(w, rom);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_screen_send(0x4800, 0x8849);
    mg_c3_map_clear(w, 0x800);
    mg_c3_items_draw(w, rom);
    mg_c3_item_describe(w, rom);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x400, 0x4049);
}
static void state_bet(uint8_t *w, const uint8_t *rom){
    w[0x201] = 0;
    mg_c3_item_return(w, w[0x205]);
    mg_c3_items_start(w, rom);
    mg_c3_cursor_place_scroll(w, rom, 0x7d30);
    mg_c3_bet_draw(w, rom);
    mg_d4_gradient(w, rom, 0);
    mg_c3_items_ready(w, rom);
    mg_c3_font_color(w);
    w[0x45] |= 1;
    mg_c3_frame_wait(w);
    w[0x27] = 0x72;
    w[0x46] = 2;
    mg_c3_finger_add(w);
    mg_c3_screen_start(w);
}
static void state_bet_pick(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    w[0x2a] = 0;
    mg_c3_queue_main(w, 0, 0x3849, 0x800);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_item_move(w, rom);
    mg_c3_item_describe(w, rom);
    if(w[0x08] & BUTTON_A){
        uint8_t item = w[0x1869 + w[0x4b]];
        if(item != NONE){
            w[0x205] = item;
            mg_c3_sound_confirm();
            w[0x27] = 0x75;
            w[0x26] = 0;
            return;
        }
        refuse(w);
    }
    if(w[0x09] & BUTTON_B){
        mg_c3_sound_select(w);
        w[0x205] = w[0x27] = NONE;
        w[0x26] = 0;
    }
}

/* ---- coliseu: quem luta ---- */
#define GRID_FIGHTER 0xb332
#define STRIKER 0x29                                                       /* a aposta que traz Shadow de volta */
/* Adversario, premio e se o premio fica escondido, pela aposta. */
void mg_c3_match_find(uint8_t *w, const uint8_t *rom){
    const uint8_t *match = rom + 0x1fb600u + 4u * w[0x205];
    w[0x206] = match[0];
    w[0x207] = match[2];
    w[0x209] = match[3];
}
static void blank_tile(uint8_t *w){
    unsigned i;
    wr16(w + 0xe3, 0x10);
    for(i = 0; i < 16; i++) mg_hw_out16(0x2118, 0);
}
/* Um bloco de 8x8 com 4 planos de cor, ou com 3 e o quarto vazio. */
static unsigned monster_tile(uint8_t *w, const uint8_t *rom, unsigned at){
    const uint8_t *from = rom + ((w[0xf5] | (unsigned)w[0xf6] << 8 | (unsigned)w[0xf7] << 16) - 0xc00000u + at);
    unsigned i;
    wr16(w + 0xe3, w[0xff] ? 8 : 16);
    for(i = 0; i < (w[0xff] ? 8u : 16u); i++) mg_hw_out16(0x2118, rd16(from + 2 * i));
    if(!w[0xff]) return at + 32;
    for(i = 16; i < 24; i++) mg_hw_out16(0x2118, from[i]);
    return at + 24;
}
/* Quantas linhas e colunas vazias ha antes do inimigo, para encosta-lo no chao da janela. */
void mg_c3_monster_place(uint8_t *w, const uint8_t *rom){
    unsigned small = w[0x99] == 8, step = small ? 1 : 2, rows = small ? 8 : 16, i, carry = 1, at;
    const uint8_t *shape = w + 0x9d89;
    int top;
    memset(w + 0xe3, 0, 3);
    if(small) for(i = 0; !shape[i]; i++) {}                                /* o jogo so para em um bloco cheio */
    else for(i = 0; i < rows && !shape[i * step] && !shape[i * step + 1]; i++) {}
    top = (uint8_t)i;
    for(i = 0; i < rows; i++) w[0xe3] |= shape[i * step];
    for(;;){
        unsigned out = w[0xe3] & 1;
        w[0xe3] = (uint8_t)(w[0xe3] >> 1 | carry << 7);
        if(out) break;
        w[0xe4]++;
        carry = 0;
    }
    w[0xe4] &= 0xfe;
    at = (rd16(w + 0xe4) + (small ? 0x3a51 : 0x3849)) & 0xffff;
    wr16(w + 0xe7, at);
    switch(rom[0x2ce800u + w[0x206]]){                                     /* altura em que o inimigo fica */
    case 0: w[0xe0] = 0; wr16(w + 0x91, at - 0xc0); return;
    case 1: break;
    case 2: top = (int8_t)(top - 1) < 0 ? 0 : top - 1; break;
    case 3: top++; break;
    default: top = (int8_t)(top - 3) < 0 ? 0 : top - 3; break;
    }
    w[0xe0] = (uint8_t)top;
    wr16(w + 0x91, 0x40u * w[0xe0] + at);
}
void mg_c3_monster_palette(uint8_t *w, const uint8_t *rom){
    unsigned i, at = 0x127820u + 16u * (rd16(w + 0xf1) & 0x3ff);
    mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | 0x30a9);
    for(i = 0; i < 32; i++) mg_hw_wram_put(w, rom[at + i]);
}
/* Desenho do adversario no video: a mascara diz quais blocos existem. */
void mg_c3_monster_load(uint8_t *w, const uint8_t *rom){
    const uint8_t *data;
    unsigned at = 0, big, mask, sum, i;
    mg_c3_match_find(w, rom);
    data = rom + MONSTERS + 5u * w[0x206];
    mg_hw_out16(0x2116, 0x5010);
    w[0xe7] = data[0];
    w[0xe8] = data[1] & 0x7f;
    w[0xff] = data[1] >> 7;
    w[0xf2] = data[2];
    w[0xf1] = data[3];
    w[0xe9] = data[4];
    sum = rd16(w + 0xe7) * 8;
    wr16(w + 0xf9, sum);
    wr16(w + 0xfb, sum >> 16);
    sum += 0x297000u + 0xc00000u;
    wr16(w + 0xf5, sum);
    wr16(w + 0xf7, ((unsigned)w[0xf8] << 8) + (sum >> 16));
    big = data[2] >> 7;
    wr16(w + 0xe3, big ? 0xa822 : 0xa820);
    w[0xe5] = 0xd2;
    w[0xe6] = w[0x99] = big ? 32 : 8;
    w[0xea] = data[2] >> 6 & 1;
    mask = rd16(rom + 0x12a820u + 2 * big) + rd16(w + 0xe9) * (big ? 32 : 8);
    wr16(w + 0xe0, mask);
    w[0xe2] = 0xd2;
    do {
        uint8_t row = rom[0x120000u + rd16(w + 0xe0)];
        w[0x9d88 + w[0xe6]] = row;
        for(i = 0; i < 8; i++, row = (uint8_t)(row << 1)){
            if(row & 0x80) at = monster_tile(w, rom, at);
            else blank_tile(w);
        }
        wr16(w + 0xe0, rd16(w + 0xe0) + 1);
    } while(--w[0xe6]);
    mg_c3_monster_place(w, rom);
    mg_c3_monster_palette(w, rom);
}
/* Mapa da tela com os blocos do inimigo em sequencia. */
void mg_c3_monster_map(uint8_t *w){
    unsigned size = w[0x99] == 8 ? 8 : 16, x;
    memcpy(w + 0xed, w + 0x91, 2);
    w[0xef] = 0x7e;
    wr16(w + 0xe0, size);
    wr16(w + 0xe7, 0x2c01);
    for(wr16(w + 0xf1, size); rd16(w + 0xf1); wr16(w + 0xf1, rd16(w + 0xf1) - 1)){
        for(x = 0; x < size; x++){
            wr16(w + (uint16_t)(rd16(w + 0xed) + 2 * x), rd16(w + 0xe7));
            wr16(w + 0xe7, rd16(w + 0xe7) + 1);
        }
        wr16(w + 0xed, rd16(w + 0xed) + 0x40);
    }
}
static void walker_shape(uint8_t *w, const uint8_t *rom, uint8_t kind, uint8_t x){ memcpy(w + 0x32c9 + x, rom + 0x18e917u + (uint8_t)(kind << 1), 2); }
static void walker_place(uint8_t *w, uint8_t x){
    w[0x35ca + x] = 0xd8;
    w[0x33ca + x] = w[0xe1];
    w[0x344a + x] = w[0xe2];
    w[0x33cb + x] = w[0x344b + x] = 0;
}
#define IMP 0x20
#define IMP_WALKER 0x0f
static void fighter_walker(uint8_t *w, const uint8_t *rom, uint8_t who, uint8_t x){
    unsigned sheet = sheet_of(rom, who & 0x7f);
    walker_shape(w, rom, (w[sheet + 0x14] & IMP) ? IMP_WALKER : w[sheet + 1], x);
    walker_place(w, x);
}
static void place_at(uint8_t *w, uint8_t x, uint8_t y){ w[0xe1] = x; w[0xe2] = y; }
void mg_c3_fighter_line(uint8_t *w, const uint8_t *rom, uint8_t slot){
    unsigned sheet = rd16(w + 0x6d + 2 * slot);
    uint8_t x;
    if(!sheet) return;
    wr16(w + 0x67, sheet);
    mg_c3_name(w, rom, (uint16_t)(0x7e4f + 14 * slot));
    x = mg_c3_task_add(w, 2, 0x7a5f);
    place_at(w, (uint8_t)(0x20 + 0x38 * slot), 0xa8);
    fighter_walker(w, rom, w[0x69 + slot], x);
}
/* A aposta da Striker traz Shadow, se ele ainda pode voltar. */
void mg_c3_shadow_check(uint8_t *w){ if(w[0x205] == STRIKER && (w[0x1ebd] & 0x80)) w[0x201] = 1; }
#define SHADOW 3
void mg_c3_shadow_name(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 16; i++){
        wr16(w + 0xe7, 2 * i);
        if(w[sheet_of(rom, (uint8_t)i)] != SHADOW) continue;
        wr16(w + 0x67, sheet_of(rom, (uint8_t)i));
        mg_c3_name(w, rom, 0x7c11);
        return;
    }
}
void mg_c3_shadow_draw(uint8_t *w, const uint8_t *rom){
    uint8_t x;
    mg_c3_shadow_name(w, rom);
    w[0x47] |= 2;
    x = mg_c3_task_add(w, 2, 0x7a5f);
    w[0x3649 + x] = 1;
    w[0x364a + x] |= 2;
    place_at(w, 0x38, 0x68);
    walker_shape(w, rom, SHADOW, x);
    walker_place(w, x);
}
static void item_at(uint8_t *w, const uint8_t *rom, uint16_t at, uint8_t item){
    mg_c3_text_begin(w, at);
    mg_c3_item_letters(w, rom, item);
    w[0x9e98] = 0;                                                         /* sem o sinal da quantidade */
    mg_c3_text_ready(w, rom);
}
void mg_c3_bet_name(uint8_t *w, const uint8_t *rom){ item_at(w, rom, 0x792b, w[0x205]); }
void mg_c3_prize_name(uint8_t *w, const uint8_t *rom){
    if(w[0x209]) mg_c3_text(w, rom, 0xb427);                               /* ????????? */
    else item_at(w, rom, 0x790d, w[0x207]);
}
void mg_c3_monster_name(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x9e89, 0x7c4f);
    mg_c3_rage_names_from(w);
    mg_c3_list_name(w, rom, w[0x206]);
    mg_c3_text_ready(w, rom);
}
void mg_c3_arena_draw(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_hw_out(0x2107, 1);
    for(i = 0; i < 3; i++) mg_c3_window(w, rom, (uint16_t)(0xb33f + 4 * i));
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0x4000);
    w[0x29] = LIT;
    for(i = 0; i < 4; i++) mg_c3_fighter_line(w, rom, (uint8_t)i);
    mg_c3_text(w, rom, 0xb40f);
    mg_c3_monster_name(w, rom);
    mg_c3_bet_name(w, rom);
    mg_c3_prize_name(w, rom);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_hw_out16(0x2116, 0x5000);
    blank_tile(w);
    mg_c3_map_clear(w, 0);
    mg_c3_shadow_check(w);
    if(w[0x201]) mg_c3_shadow_draw(w, rom); else mg_c3_monster_map(w);
    mg_c3_screen_send(0, 0x3849);
}
/* Nome e boneco de quem o dedo aponta. */
unsigned mg_c3_task_fighter(uint8_t *w, const uint8_t *rom){
    unsigned sheet = rd16(w + 0x6d + 2 * w[0x4b]);
    uint8_t x;
    if(!sheet){ mg_c3_text(w, rom, 0xb406); return 1; }
    wr16(w + 0x67, sheet);
    mg_c3_name(w, rom, 0x7c75);
    w[0x47] |= 2;
    x = mg_c3_task_add(w, 2, 0x7b42);
    w[0x3649 + x] = 1;
    place_at(w, 0xb8, 0x68);
    fighter_walker(w, rom, w[0x69 + w[0x4b]], x);
    return 1;
}
unsigned mg_c3_task_arena_sign(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        wr16(w + 0x32c9 + x, 0xec87);
        wr16(w + 0x33ca + x, 0x70);
        wr16(w + 0x344a + x, 0x60);
        w[0x3649 + x]++;
        w[0x35ca + x] = 0xd8;
        mg_c3_anim_start(w, rom, x);
    }
    mg_c3_anim(w, rom);
    return 1;
}
#define UNPACKED 0xb68d
static void unpack_at(uint8_t *w, const uint8_t *rom, unsigned from){
    wr16(w + 0xf3, from);
    w[0xf5] = (uint8_t)(from >> 16);
    wr16(w + 0xf6, UNPACKED);
    w[0xf8] = 0x7e;
    mg_c2_unpack(w, rom);
}
/* O cenario do coliseu: desenhos, mapa e cores. */
void mg_c3_arena_scene(uint8_t *w, const uint8_t *rom){
    static const uint16_t vram[2] = {0x6800, 0x7000};
    unsigned i, k;
    for(k = 0; k < 2; k++){
        const uint8_t *from = rom + 0x27168cu + 6 * k;
        unpack_at(w, rom, rd16(from) | (unsigned)from[2] << 16);
        mg_hw_out16(0x2116, vram[k]);
        wr16(w + 0xe7, 0x1000);
        for(i = 0; i < 0x1000; i += 2) mg_hw_out16(0x2118, rd16(w + UNPACKED + i));
    }
    unpack_at(w, rom, 0xe70000u | rd16(rom + 0x27187au));
    for(i = 0; i < 0x580; i += 2) wr16(w + 0x5949 + i, rd16(w + UNPACKED + i) - 0x380);
    wr16(w + 0xe7, 0x0ab0);
    w[0xe9] = 0xe7;
    mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | 0x30c9);
    for(i = 0; i < 0x60; i++) mg_hw_wram_put(w, rom[0x270ab0u + i]);
}
void mg_c3_arena_load(uint8_t *w, const uint8_t *rom){
    mg_c3_unused_clear(w);
    mg_c3_load_font(rom);
    mg_c3_palette_base_load(w, rom);
    mg_c3_portrait_palettes(w, rom);
    mg_c3_load_cursor(rom);
    mg_c3_palette_map_load(w, rom);
    mg_c3_palette_cursor_load(w, rom);
    mg_c3_portraits_load(w, rom);
    mg_c3_load_party_sprites(w, rom);
    mg_c3_monster_load(w, rom);
    mg_c3_arena_scene(w, rom);
}
static void arena_sign_add(uint8_t *w){ mg_c3_task_add(w, 1, 0xb2f3); }
static void state_arena(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    w[0x43] = 0;
    mg_c3_wallpaper(w, rom);
    mg_c3_party_find(w, rom);
    mg_d4_gradient(w, rom, 2);
    mg_c3_window_strips(w);
    mg_c3_arena_load(w, rom);
    w[0x46] = 2;
    mg_c3_cursor_grid(w, rom, GRID_FIGHTER);
    mg_c3_cursor_place(w, rom, GRID_FIGHTER + 5);
    mg_c3_finger_add(w);
    arena_sign_add(w);
    mg_c3_strips(w, 0x18f0);
    mg_c3_arena_draw(w, rom);
    w[0x45] |= 1;
    mg_c3_font_color(w);
    mg_c3_task_add(w, 1, 0xb2a5);
    w[0x27] = 0x76;
    w[0x26] = 1;
    mg_c3_scroll_clear(w);
    mg_c3_queue_main(w, 0, 0x3849, 0x800);
    mg_c3_screen_start(w);
    mg_c3_queue_main(w, 0x4000, 0x7849, 0x800);
}
static void state_arena_pick(uint8_t *w, const uint8_t *rom){
    uint8_t who;
    mg_c3_queue_main(w, 0x4000, 0x7849, 0x800);
    mg_c3_cursor_move(w, rom, GRID_FIGHTER + 5);
    if(!(w[0x08] & BUTTON_A)) return;
    who = w[0x69 + w[0x4b]];
    if(who & 0x80){ refuse(w); return; }
    w[0x208] = who;
    mg_c3_sound_confirm();
    w[0x27] = NONE;
    w[0x26] = 0;
}
unsigned mg_c3_state_arena(uint8_t *w, const uint8_t *rom, uint8_t state){
    switch(state){
    case 0x71: state_bet(w, rom); break;
    case 0x72: state_bet_pick(w, rom); break;
    case 0x73: state_order(w, rom); break;
    case 0x74: state_order_pick(w, rom); break;
    case 0x75: state_arena(w, rom); break;
    case 0x76: state_arena_pick(w, rom); break;
    default: return 0;
    }
    return 1;
}
/* Descompacta [$F3] em [$F6]. Um byte de sinais para cada 8 pedacos: 1 = byte solto, 0 = repeticao de 3 a 34
 * bytes ja escritos, achados numa janela de 2 KiB (7F:F800). */
void mg_c2_unpack(uint8_t *w, const uint8_t *rom){
    const uint8_t *from = rom + ((rd16(w + 0xf3) | (unsigned)w[0xf5] << 16) - 0xc00000u);
    uint8_t *window = w + 0x1f800;
    unsigned y = 2, x = 0x7de, size = rd16(from);
    wr16(w + 0xfc, size);
    mg_hw_wram_seek(rd16(w + 0xf6) | (unsigned)(w[0xf8] & 1) << 16);
    memset(window, 0, 0x800);
    w[0xfe] = 1;
    do {
        unsigned literal;
        if(!--w[0xfe]){ w[0xfe] = 8; w[0xff] = from[y++]; }
        literal = w[0xff] & 1;
        w[0xff] >>= 1;
        if(literal){
            mg_hw_wram_put(w, from[y]);
            window[x] = from[y];
            x = (x + 1) & 0x7ff;
        } else {
            unsigned at = from[y] | (from[y + 1] & 7u) << 8;
            y++;
            wr16(w + 0xf9, y);
            for(w[0xfb] = (uint8_t)((from[y] >> 3) + 3); w[0xfb]; w[0xfb]--){
                uint8_t c = window[at];
                mg_hw_wram_put(w, c);
                window[x] = c;
                x = (x + 1) & 0x7ff;
                at = (at + 1) & 0x7ff;
            }
        }
        y++;
    } while(y != size);
}

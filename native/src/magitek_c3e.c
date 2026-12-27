/* Quinto grupo do banco C3: nomes dos personagens, escolha de grupos e lojas. */
#include <string.h>
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t rd24(const uint8_t *p){ return rd16(p) | (uint32_t)p[2] << 16; }
static void wr24(uint8_t *p, uint32_t v){ wr16(p, v); p[2] = (uint8_t)(v >> 16); }
#define C3(a) (0x30000u + (a))
#define DIM 0x28
#define LIT 0x20
#define BLUE 0x24
#define GREEN 0x2c
#define NONE 0xff
#define BUTTON_A 0x80                                                      /* em $08 */
#define BUTTON_L 0x20
#define BUTTON_R 0x10
#define BUTTON_B 0x80                                                      /* em $09 */
#define BUTTON_START 0x10
#define RIGHT 1                                                            /* em $0B, com repeticao */
#define LEFT 2
#define DOWN 4
#define UP 8

static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static void build_at(unsigned at){ mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | at); }
static void put(uint8_t *w, uint8_t v){ mg_hw_wram_put(w, v); }
static const uint8_t *item_data(const uint8_t *rom, uint8_t item){ return rom + 0x185000u + 30u * item; }
static uint8_t item_class(const uint8_t *rom, uint8_t item){ return item_data(rom, item)[0] & 7; }
static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void leave_to(uint8_t *w, uint8_t next){ w[0x26] = 0; w[0x27] = next; }
static void grid_at(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_cursor_grid(w, rom, grid); mg_c3_cursor_place(w, rom, (uint16_t)(grid + 5)); }
static void queue_top(uint8_t *w){ mg_c3_queue_main(w, 0, 0x3849, 0x800); }
static void queue_front(uint8_t *w){ mg_c3_queue_main(w, 0x4000, 0x7849, 0x800); }
static void hdma(uint8_t *w, unsigned channel, uint8_t reg, unsigned table, uint8_t bank){
    unsigned at = 0x4300 + 16 * channel;
    mg_hw_out((uint16_t)at, 2);
    mg_hw_out((uint16_t)(at + 1), reg);
    mg_hw_out16((uint16_t)(at + 2), table);
    mg_hw_out((uint16_t)(at + 4), bank);
    mg_hw_out((uint16_t)(at + 7), bank);
    w[0x43] |= (uint8_t)(1u << channel);
}
/* Ficha do personagem `who`, e se ele ja entrou no jogo. */
static unsigned sheet_of(const uint8_t *rom, unsigned who){ return rd16(rom + C3(0x6969) + 2 * who); }
static unsigned joined(const uint8_t *w, const uint8_t *rom, unsigned who){ return rd16(w + 0x1edc) & rd16(rom + C3(0x9c67) + 2 * who); }
/* Desenho parado do boneco de numero `look`, pela tabela do banco D8. */
static void walker_shape(uint8_t *w, const uint8_t *rom, uint8_t look, unsigned x){ memcpy(w + 0x32c9 + x, rom + 0x18e917u + (uint8_t)(look << 1), 2); }
static void portrait_colors(uint8_t *w, const uint8_t *rom, uint8_t face){
    memcpy(w + 0x3149, rom + 0x2d5860u + 32u * rom[C3(0x6f00) + face], 32);
    w[0xe3] = 0;
}

/* ---- nome do personagem ---- */
#define GRID_LETTERS 0x6647
#define NAME_AT 0x4229
#define ALPHABET 0x18e8c8u
static uint8_t *name_letter(uint8_t *w){ wr16(w + 0xe7, w[0x28]); return w + (uint16_t)(rd16(w + 0x67) + w[0x28]) + 2; }
/* Escreve a letra escolhida na posicao atual. */
void mg_c3_letter_put(uint8_t *w, const uint8_t *rom){ *name_letter(w) = rom[ALPHABET + (uint8_t)(w[0x4b] + w[0x4a])]; }
/* Apaga a letra atual, e na volta tambem a anterior. */
void mg_c3_letter_erase(uint8_t *w, unsigned previous){
    uint8_t *at = name_letter(w);
    at[0] = NONE;
    if(previous) at[-1] = NONE;
}
/* O dedo comeca na primeira posicao vazia, ou na ultima. */
void mg_c3_letter_first(uint8_t *w){
    const uint8_t *name = w + rd16(w + 0x67) + 2;
    uint8_t i = 0;
    while(i < 6 && name[i] != NONE) i++;
    w[0x28] = i < 6 ? i : 5;
}
/* Quadro de letras de 7 linhas; as com acento usam uma segunda letra em cima. */
void mg_c3_alphabet(uint8_t *w, const uint8_t *rom, uint16_t map, uint16_t letters){
    unsigned y = 0, x;
    wr16(w + 0xe7, letters);
    w[0xe9] = 0xd8;
    wr16(w + 0xeb, map);
    w[0xed] = 0x7e;
    for(w[0xe5] = 7; w[0xe5]; w[0xe5]--){
        x = 0;
        for(w[0xe6] = 10; w[0xe6]; w[0xe6]--){
            uint8_t c = rom[0x180000u + letters + y++], *to = w + rd16(w + 0xeb) + x;
            if(c >= 0x53) w[0xe1] = NONE;
            else if(c >= 0x49){ w[0xe1] = 0x52; c = (uint8_t)(c + 0x17); }
            else if(c >= 0x20){ w[0xe1] = 0x51; c = (uint8_t)(c + 0x40); }
            w[0xe0] = c;
            to[0] = w[0xe1];
            to[0x40] = c;
            to[1] = to[0x41] = w[0x29];
            x += w[0xe6] == 6 ? 6 : 4;
        }
        wr16(w + 0xeb, rd16(w + 0xeb) + 0x80);
    }
}
void mg_c3_naming_draw(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0x2000);
    mg_c3_window(w, rom, 0x6765);
    mg_c3_window(w, rom, 0x6769);
    mg_c3_window(w, rom, 0x676d);
    mg_c3_window(w, rom, 0x6761);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x800);
    mg_c3_map_clear(w, 0x1000);
    w[0x29] = LIT;
    mg_c3_alphabet(w, rom, 0x395b, 0xe8c8);
    mg_c3_name(w, rom, NAME_AT);
    mg_c3_text(w, rom, 0x68e3);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x400, 0x4049);
    mg_c3_screen_send(0x800, 0x4849);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_screen_send(0x4000, 0x7849);
}
void mg_c3_naming_hdma(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x9bc9, rom + C3(0x6896), 13);
    hdma(w, 5, 0x0e, 0x9bc9, 0x7e);
    hdma(w, 6, 0x0d, 0x6889, 0xc3);
}
void mg_c3_naming_colors(uint8_t *w, const uint8_t *rom){ portrait_colors(w, rom, w[rd16(w + 0x67) + 1]); }
void mg_c3_naming_portrait(uint8_t *w, const uint8_t *rom){
    mg_hw_out16(0x2116, 0x2600);
    mg_c3_load_portrait(rom, (uint16_t)rd16(rom + C3(0x6f1b) + 2 * w[rd16(w + 0x67) + 1]));
}
void mg_c3_naming_portrait_add(uint8_t *w, const uint8_t *rom){
    uint8_t x = mg_c3_task_add(w, 3, 0x0b12);
    wr16(w + 0x32c9 + x, 0x0b8c);
    wr16(w + 0x33ca + x, 0x10);
    wr16(w + 0x344a + x, 0x10);
    w[0x35ca + x] = 0xc3;
    mg_c3_anim_start(w, rom, x);
}
/* Seta em cima da letra que se vai trocar. */
unsigned mg_c3_task_letter_arrow(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        wr16(w + 0x32c9 + x, 0xb452);
        wr16(w + 0x344a + x, 0x40);
        w[0x33cb + x] = 0;
        w[0x35ca + x] = 0xc3;
        mg_c3_anim_start(w, rom, x);
        w[0x3649 + x]++;
    }
    w[0x33ca + x] = rom[C3(0x68dd) + w[0x28]];
    mg_c3_anim(w, rom);
    return 1;
}
static void state_naming(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    memcpy(w + 0x67, w + 0x201, 2);
    mg_c3_scroll_clear(w);
    w[0x46] = 2;
    w[0x4a] = 0;
    grid_at(w, rom, GRID_LETTERS);
    mg_c3_finger_add(w);
    mg_c3_naming_draw(w, rom);
    mg_c3_letter_first(w);
    mg_c3_naming_hdma(w, rom);
    mg_c3_naming_colors(w, rom);
    mg_c3_naming_portrait(w, rom);
    mg_c3_naming_portrait_add(w, rom);
    mg_c3_task_add(w, 2, 0x68a3);
    w[0x27] = 0x5f;
    w[0x26] = 1;
    mg_c3_screen_start(w);
}
/* So sai com pelo menos uma letra. */
void mg_c3_naming_finish(uint8_t *w){
    const uint8_t *name = w + rd16(w + 0x67) + 2;
    unsigned i = 0;
    while(i < 6 && name[i] == NONE) i++;
    if(i == 6){ refuse(w); return; }
    mg_c3_sound_confirm();
    w[0x205] = 0;
    leave_to(w, 0xff);
}
static void state_naming_letters(uint8_t *w, const uint8_t *rom){
    mg_c3_queue_main(w, 0, 0x3849, 0x1000);
    mg_c3_cursor_move(w, rom, GRID_LETTERS + 5);
    mg_c3_name(w, rom, NAME_AT);
    if(w[0x09] & BUTTON_START){ mg_c3_naming_finish(w); return; }
    if(w[0x08] & BUTTON_A){
        mg_c3_sound_confirm();
        mg_c3_letter_put(w, rom);
        if(w[0x28] != 5) w[0x28]++;
        return;
    }
    if(!(w[0x09] & BUTTON_B)) return;
    mg_c3_sound_menu(0x24);
    if(!w[0x28]) return;
    if(w[0x28] == 5 && *name_letter(w) != NONE){ mg_c3_letter_erase(w, 0); return; }
    mg_c3_letter_erase(w, 1);
    w[0x28]--;
}

/* ---- escolha de grupos ---- */
/* $201 = quantos grupos (bit 7: comecar com todos vazios). As casas ficam em
 * 7E:9D89: 16 de quem esta livre e depois 4 por grupo. */
#define CELLS 0x9d89u
#define GRID_FREE 0x74be
static uint8_t cell_now(const uint8_t *w){ return (uint8_t)(w[0x4b] + w[0x4a] + w[0x5a]); }
static uint8_t cell_held(const uint8_t *w){ return (uint8_t)(w[0x28] + w[0x49] + w[0x5b]); }
static unsigned parties(const uint8_t *w){ return w[0x201] & 0x7f; }
static uint16_t grid_party(const uint8_t *w){ return parties(w) == 1 ? 0x74e3 : parties(w) == 2 ? 0x74f0 : 0x7505; }

/* Quem ja esta em outro grupo da historia nao pode ser trocado ($202). */
static unsigned locked(uint8_t *w, const uint8_t *rom, uint8_t who){
    memcpy(w + 0xe7, rom + C3(0x7c0f) + (uint8_t)(who << 1), 2);
    return rd16(w + 0x202) & rd16(w + 0xe7);
}
/* Marca em cima de quem esta preso ao grupo: pisca com o boneco. */
static void lock_mark(uint8_t *w, const uint8_t *rom, uint8_t kind){
    unsigned parent = w[0x2d];
    uint8_t x;
    w[0xe6] = kind;
    if(w[0x200] != 4 || (w[0x35c9 + parent] & 0x80) || !locked(w, rom, w[0x35c9 + parent])) return;
    x = mg_c3_task_add(w, 3, kind ? 0x7a5f : 0x7b42);
    w[0x35c9 + x] = NONE;
    parent = rd16(w + 0x374a + x);
    memcpy(w + 0x33ca + x, w + 0x33ca + parent, 2);
    memcpy(w + 0x344a + x, w + 0x344a + parent, 2);
    wr16(w + 0x32c9 + x, 0xeba9);
    w[0x35ca + x] = 0xd8;
}
/* Boneco de quem esta livre: some quando a tela fecha. */
unsigned mg_c3_task_walker(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        w[0x47] |= 1;
        w[0x3649 + x]++;
        mg_c3_anim_start(w, rom, x);
        lock_mark(w, rom, w[0x36ca + x]);
    }
    if(!(w[0x47] & 1)) return 0;
    mg_c3_anim(w, rom);
    return 1;
}
/* Desenhos avulsos do menu: bonecos dos grupos e icones de estado. */
unsigned mg_c3_task_icon(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d], kind = step >> 1;
    if(kind < 3){
        if(!kind) w[0x47] |= 1;
        kind = (uint8_t)(kind + 3);
        w[0x3649 + x] = kind;
        mg_c3_anim_start(w, rom, x);
        if(kind == 3) lock_mark(w, rom, 0);
    }
    if(kind == 3){
        if(!(w[0x47] & 1)) return 0;
        mg_c3_anim(w, rom);
        return 1;
    }
    kind = w[0x47] & (kind == 4 ? 2 : 4);                                  /* o quadro acabou: desenha pela ultima vez */
    mg_c3_anim(w, rom);
    return !kind;
}
/* Setas do pe da ficha de item. */
unsigned mg_c3_task_detail_arrow(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        wr16(w + 0x32c9 + x, 0xec6f);
        wr16(w + 0x33ca + x, 8);
        w[0x35ca + x] = 0xd8;
        w[0x3649 + x]++;
        mg_c3_anim_start(w, rom, x);
    }
    if(w[0x99] & 0x80) return 0;
    memcpy(w + 0x32c9 + x, rom + 0x18ec6bu + (w[0x99] ? 2 : 0), 2);
    mg_c3_anim(w, rom);
    return 1;
}

/* Todos os que ja entraram e tem o grupo `party`. */
static void members_put(uint8_t *w, uint8_t party){
    unsigned x;
    for(x = 0; x < 16; x++) if((w[0x1850 + x] & 0x40) && (w[0x1850 + x] & 7) == party) put(w, (uint8_t)x);
    put(w, NONE);
}
/* Poe cada um na casa da sua posicao dentro do grupo. */
void mg_c3_party_places(uint8_t *w, uint16_t from){
    uint8_t who;
    while(!((who = w[CELLS + from]) & 0x80)){
        w[0xe1] = who;
        w[(uint16_t)(rd16(w + 0xe7) + (w[0x1850 + who] >> 3 & 3))] = who;
        from++;
    }
    w[0xe1] = who;
}
void mg_c3_party_cells(uint8_t *w, const uint8_t *rom){
    unsigned x = 0, i, n = parties(w);
    w[0xe6] = w[0x201] & 7;
    w[0xe9] = 0x7e;
    do {
        memcpy(w + 0xe7, rom + C3(0x77e6) + x, 2);
        mg_c3_party_places(w, (uint16_t)rd16(rom + C3(0x77e8) + x));
        x += 4;
    } while(--w[0xe6]);
    build_at(0x9d99);
    n = n == 1 || n == 2 ? n : 7;
    for(i = 0; i < n; i++) for(x = 0; x < 4; x++) put(w, w[0x9dc1 + 0x10 * i + x]);
}
/* A que grupo pertence cada casa. */
void mg_c3_party_numbers(uint8_t *w){
    unsigned i, n = w[0x201] & 7;
    build_at(0x9e51);
    for(i = 0; i < 16; i++) put(w, 0);
    n = n == 1 || n == 2 ? n : 7;
    for(i = 0; i < 4 * n; i++) put(w, (uint8_t)(i / 4 + 1));
}
void mg_c3_party_lists(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xe7, 0x9db9);
    w[0xe6] = w[0x201] & 7;
    w[0xe0] = 1;
    do {
        build_at(rd16(w + 0xe7));
        members_put(w, w[0xe0]);
        wr16(w + 0xe7, rd16(w + 0xe7) + 0x10);
        w[0xe0]++;
    } while(--w[0xe6]);
    mg_c3_party_cells(w, rom);
    mg_c3_party_numbers(w);
}
static uint8_t walker_add(uint8_t *w, const uint8_t *rom, uint16_t handler, uint8_t who){
    uint8_t x = mg_c3_task_add(w, 2, handler);
    w[0x35c9 + x] = who;
    walker_shape(w, rom, w[sheet_of(rom, who) + 1], x);
    w[0x35ca + x] = 0xd8;
    return x;
}
void mg_c3_free_walkers(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 16; i++) if(!(w[CELLS + i] & 0x80)){
        uint8_t x = walker_add(w, rom, 0x7a5f, w[CELLS + i]);
        wr16(w + 0x33ca + x, rom[C3(0x76ca) + i]);
        wr16(w + 0x344a + x, rom[C3(0x76da) + i]);
    }
}
void mg_c3_party_walkers(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0xe6] = w[0x201] & 7;
    wr16(w + 0xf3, 0x9dc1);
    w[0xf5] = 0x7e;
    wr16(w + 0xe4, 0u - 80u * w[0x99]);
    do {
        for(i = 0; i < 4; i++){
            uint8_t who = w[0xf6] = w[rd16(w + 0xf3) + i], x;
            if(who & 0x80) continue;
            x = walker_add(w, rom, 0x7b42, who);
            wr16(w + 0x33ca + x, rom[C3(0x78e3) + i] + rd16(w + 0xe4));
            wr16(w + 0x344a + x, rom[C3(0x78e7) + i]);
        }
        wr16(w + 0xf3, rd16(w + 0xf3) + 0x10);
        wr16(w + 0xe4, rd16(w + 0xe4) + 0x50);
    } while(--w[0xe6]);
}
/* Quais das 44 casas nao se pode mexer. */
void mg_c3_party_locks(uint8_t *w, const uint8_t *rom){
    unsigned i;
    build_at(0xac8d);
    for(i = 0; i < 0x2c; i++) put(w, !(w[CELLS + i] & 0x80) && locked(w, rom, w[CELLS + i]) ? 0xff : 0);
}
void mg_c3_parties_show(uint8_t *w, const uint8_t *rom){
    mg_c3_party_lists(w, rom);
    mg_c3_party_walkers(w, rom);
    mg_c3_free_walkers(w, rom);
    mg_c3_party_locks(w, rom);
}
void mg_c3_parties_start(uint8_t *w, const uint8_t *rom){
    unsigned i;
    memset(w + CELLS, 0xff, 0xa0);
    build_at(CELLS);
    if(w[0x201] & 0x80) for(i = 0; i < 16; i++) w[0x1850 + i] &= 0xf8;
    members_put(w, 0);
    mg_c3_parties_show(w, rom);
}
/* Depois de uma troca: refaz os grupos, sem mexer nos livres. */
void mg_c3_parties_refresh(uint8_t *w, const uint8_t *rom){
    memset(w + 0x9d99, 0xff, 0x90);
    mg_c3_party_lists(w, rom);
    mg_c3_party_walkers(w, rom);
    mg_c3_free_walkers(w, rom);
}
/* "Form N group(s)": o algarismo vem de uma letra montada em $F7. */
void mg_c3_parties_count(uint8_t *w, const uint8_t *rom, uint16_t at){
    w[0xf9] = (uint8_t)((w[0x201] & 7) + 0xb4);
    w[0xfa] = 0;
    wr16(w + 0xf7, at);
    wr16(w + 0xe7, 0xf7);
    w[0xe9] = 0;
    mg_c3_text_pointed(w, rom);
}
void mg_c3_parties_title(uint8_t *w, const uint8_t *rom){ text(w, rom, LIT, 0x7a95); mg_c3_parties_count(w, rom, 0x3927); }
void mg_c3_parties_windows(uint8_t *w, const uint8_t *rom){
    unsigned n;
    for(n = parties(w); n; n--) mg_c3_window(w, rom, (uint16_t)(0x75a8 + 4 * n));
}
void mg_c3_parties_draw(uint8_t *w, const uint8_t *rom){
    mg_c3_window(w, rom, 0x75a0);
    mg_c3_window(w, rom, 0x759c);
    mg_c3_window(w, rom, 0x75a4);
    mg_c3_window(w, rom, 0x75a8);
    mg_c3_window(w, rom, 0x7598);
    mg_c3_parties_windows(w, rom);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_map_clear(w, 0);
    text(w, rom, BLUE, 0x7aae);
    mg_c3_parties_title(w, rom);
    mg_c3_screen_send(0, 0x3849);
}
void mg_c3_parties_hdma(uint8_t *w){ hdma(w, 5, 0x0e, 0x75e4, 0xc3); }

/* Rosto de quem esta debaixo do dedo. */
void mg_c3_pointed_picture(uint8_t *w, const uint8_t *rom){
    uint8_t who = w[CELLS + cell_now(w)], face;
    const uint8_t *s;
    wr16(w + 0x1b, 0x2600);
    wr16(w + 0x19, 0x320);
    if(who & 0x80){ wr16(w + 0x1d, 0x9f51); w[0x1f] = 0x7e; return; }
    s = w + sheet_of(rom, who);
    face = s[0x14] & 0x20 ? 0x0f : s[0] == 1 ? 1 : s[1];
    wr16(w + 0x1d, rd16(rom + C3(0x6f1b) + 2 * face) + 0x1d00);
    w[0x1f] = 0xed;
}
void mg_c3_pointed_colors(uint8_t *w, const uint8_t *rom){
    uint8_t who = w[CELLS + cell_now(w)];
    const uint8_t *s = w + sheet_of(rom, who & 0x80 ? 0 : who);
    portrait_colors(w, rom, s[0x14] & 0x20 ? 0x0f : s[1]);
}
void mg_c3_pointed_clear(uint8_t *w){ memset(w + 0x3a09, 0, 0x180); }
/* Nome, nivel e pontos de quem esta debaixo do dedo. */
void mg_c3_pointed_sheet(uint8_t *w, const uint8_t *rom){
    uint8_t who;
    mg_c3_pointed_clear(w);
    who = w[CELLS + cell_now(w)];
    if(who & 0x80) return;
    w[0xc9] = who;
    wr16(w + 0x67, sheet_of(rom, who));
    w[0x29] = BLUE;
    mg_c3_text_list(w, rom, 0x79c9, 6);
    w[0x48] = 1;
    mg_c3_status_icons(w, rom, 0x3a5b, 0x3048);
    mg_c3_name(w, rom, 0x3adb);
    mg_c3_esper_name(w, rom, 0x3b5b);
    mg_c3_text(w, rom, 0x79de);
    mg_c3_text(w, rom, 0x79e2);
    mg_c3_member_numbers(w, rom, 0x79e6);
}
void mg_c3_pointed_show(uint8_t *w, const uint8_t *rom){
    w[0x47] |= 6;
    mg_c3_pointed_picture(w, rom);
    mg_c3_pointed_colors(w, rom);
    mg_c3_pointed_sheet(w, rom);
}
/* Sobra do original, sem chamada: poe cada personagem da lista na casa do grupo em que ele esta ([$E7]). */
void mg_c3_places_put(uint8_t *w){
    unsigned i, to = rd16(w + 0xe7) | (unsigned)(w[0xe9] & 1) << 16;
    for(i = 0; ; i++){
        uint8_t who = w[0xe1] = w[0x9d89 + i];
        if(who & 0x80) return;
        w[to + (w[0x1850 + who] >> 3 & 3)] = who;
    }
}
/* Retrato grande no canto. */
void mg_c3_corner_portrait_add(uint8_t *w, const uint8_t *rom){
    uint8_t x = mg_c3_task_add(w, 3, 0x0b12);
    w[0x60] = x;
    wr16(w + 0x33ca + x, 0x1a);
    memcpy(w + 0x32c9 + x, rom + C3(0x0ae9) + (uint8_t)(w[0x28] << 1), 2);
    w[0x35ca + x] = 0xc3;
    w[0x344b + x] = 0;
    mg_c3_anim_start(w, rom, x);
}
void mg_c3_pointed_portrait_add(uint8_t *w, const uint8_t *rom){
    w[0x28] = 0;
    mg_c3_corner_portrait_add(w, rom);
    w[0x344a + w[0x60]] = 0x2f;
    mg_c3_send_second(w);
    mg_c3_pointed_picture(w, rom);
    mg_c3_pointed_colors(w, rom);
}
/* Passa o dedo da lista de livres para os grupos, na coluna mais perto. */
static void column_near(uint8_t *w, const uint8_t *rom, unsigned table, unsigned pairs){
    const uint8_t *p = rom + C3(table);
    for(; pairs--; p += 2) if(p[0] == w[0x5e]){ w[0x4d] = p[1]; return; }
}
void mg_c3_finger_to_parties(uint8_t *w, const uint8_t *rom){
    uint16_t grid = grid_party(w);
    unsigned last = parties(w) == 1 ? 1 : 3;
    w[0x5e] = w[0x4d];
    mg_c3_cursor_grid(w, rom, grid);
    if(parties(w) == 1 || parties(w) == 2){ w[0x4d] = w[0x5e] < last ? w[0x5e] : (uint8_t)last; }
    else column_near(w, rom, 0x7466, 8);
    mg_c3_cursor_place_down(w, rom, (uint16_t)(grid + 5));
}
void mg_c3_finger_to_free(uint8_t *w, const uint8_t *rom){ column_near(w, rom, 0x7476, 6); }
void mg_c3_parties_finger(uint8_t *w, const uint8_t *rom){
    if(!w[0x4a]){ mg_c3_cursor_move(w, rom, GRID_FREE + 5); return; }
    mg_c3_cursor_buttons(w);
    mg_c3_cursor_place_down(w, rom, (uint16_t)(grid_party(w) + 5));
}
/* Anda com o dedo; 0 se ele acabou de mudar de lado. */
unsigned mg_c3_parties_move(uint8_t *w, const uint8_t *rom){
    mg_c3_pointed_show(w, rom);
    if((w[0x0b] & DOWN) && w[0x4e] == 1 && !w[0x4a]){
        w[0x4a] = 0x10;
        w[0x5a] = (uint8_t)(w[0x99] << 2);
        mg_c3_finger_to_parties(w, rom);
    } else if((w[0x0b] & UP) && !w[0x4e] && w[0x4a]){
        w[0x5e] = w[0x4d];
        w[0x4a] = w[0x5a] = 0;
        mg_c3_cursor_grid(w, rom, GRID_FREE);
        w[0x4e] = 1;
        mg_c3_finger_to_free(w, rom);
        mg_c3_cursor_place(w, rom, GRID_FREE + 5);
    } else {
        mg_c3_parties_finger(w, rom);
        return 1;
    }
    mg_c3_sound_cursor(w);
    return 0;
}
/* Grupo, posicao e fileira que a casa `cell` da a quem ficar nela. */
static uint8_t cell_role(const uint8_t *w, const uint8_t *rom, uint8_t cell, uint8_t *who, uint8_t *row){
    *who = w[CELLS + cell];
    if(*who & 0x80){ *row = 0; return w[0x9e51 + cell] | rom[C3(0x73af) + cell]; }
    *row = w[0x1850 + *who] & 0x20;
    return w[0x1850 + *who] & 0xdf;
}
/* Troca as duas casas; cada um leva a propria fileira. */
void mg_c3_cells_swap(uint8_t *w, const uint8_t *rom){
    uint8_t held = cell_held(w), now = cell_now(w);
    w[0xe0] = cell_role(w, rom, held, w + 0xe5, w + 0xe1);
    w[0xe2] = cell_role(w, rom, now, w + 0xe6, w + 0xe3);
    if((w[0xe0] & 0x40) && !(w[CELLS + held] & 0x80)) w[0x1850 + w[CELLS + held]] = w[0xe2] | w[0xe1];
    if((w[0xe2] & 0x40) && !(w[CELLS + now] & 0x80)) w[0x1850 + w[CELLS + now]] = w[0xe0] | w[0xe3];
    w[CELLS + now] = w[0xe5];
    w[CELLS + held] = w[0xe6];
}
/* So sai quando nenhum grupo esta vazio. */
void mg_c3_parties_finish(uint8_t *w, const uint8_t *rom){
    unsigned x = 0, end = (uint8_t)(w[0x201] << 2);
    wr16(w + 0xf3, end);
    do {
        unsigned i;
        w[0xe0] = 0;
        for(i = 0; i < 4; i++, x++) if(!(w[0x9d99 + x] & 0x80)) w[0xe0]++;
        if(!w[0xe0]){
            mg_c3_sound_menu(0x22);
            w[0x29] = LIT;
            if((w[0x201] & 7) == 1) mg_c3_text(w, rom, 0x7ace);
            else { mg_c3_text(w, rom, 0x7ab7); mg_c3_parties_count(w, rom, 0x392f); }
            w[0x20] = 0x20;
            w[0x26] = 0x69;
            return;
        }
    } while(x != end);
    mg_c3_sound_select(w);
    w[0x205] = 0;
    w[0x27] = 0xff;
    w[0x26] = 0x67;
}
static void parties_screen(uint8_t *w){
    mg_c3_screen_off(w);
    mg_c3_scroll_clear(w);
    mg_hw_out(0x2107, 3);
    w[0x43] &= 0x3f;
    w[0x46] = 2;
    w[0x47] |= 6;
}
static void parties_open(uint8_t *w, const uint8_t *rom){
    mg_c3_finger_add(w);
    mg_c3_parties_hdma(w);
    mg_c3_parties_draw(w, rom);
    mg_c3_pointed_portrait_add(w, rom);
    mg_c3_pointed_sheet(w, rom);
    queue_top(w);
    w[0x27] = 0x2d;
    w[0x26] = 0x66;
    mg_c3_screen_start(w);
}
static void state_parties(uint8_t *w, const uint8_t *rom){
    parties_screen(w);
    w[0x4a] = w[0x5a] = w[0x99] = 0;
    mg_c3_parties_start(w, rom);
    grid_at(w, rom, GRID_FREE);
    parties_open(w, rom);
}
/* Volta da ficha de um personagem, com o dedo onde estava. */
static void state_parties_back(uint8_t *w, const uint8_t *rom){
    parties_screen(w);
    w[0x99] = w[0x5d];
    mg_c3_parties_show(w, rom);
    if(!w[0x90]){
        mg_c3_cursor_grid(w, rom, GRID_FREE);
        memcpy(w + 0x4d, w + 0x8e, 2);
        mg_c3_cursor_place(w, rom, GRID_FREE + 5);
    } else {
        w[0x4a] = w[0x90];
        w[0x5a] = w[0x8d];
        mg_c3_finger_to_parties(w, rom);
        memcpy(w + 0x4d, w + 0x8e, 2);
        w[0x59] = w[0x79];
        memcpy(w + 0x53, w + 0x7a, 2);
        mg_c3_parties_finger(w, rom);
    }
    parties_open(w, rom);
}
static void state_parties_pick(uint8_t *w, const uint8_t *rom){
    if(!mg_c3_parties_move(w, rom)) return;
    if(w[0x08] & BUTTON_A){
        uint8_t x;
        if(w[0xac8d + cell_now(w)] & 0x80){ refuse(w); return; }
        mg_c3_sound_confirm();
        w[0x28] = w[0x4b];
        w[0x49] = w[0x4a];
        w[0x5b] = w[0x5a];
        w[0x26] = 0x2e;
        x = mg_c3_finger_item_hold(w);
        if(w[0x4a]) w[0x3649 + x] = 2;
    } else if(w[0x09] & (BUTTON_START | BUTTON_B)) mg_c3_parties_finish(w, rom);
}
static void state_parties_place(uint8_t *w, const uint8_t *rom){
    if(!mg_c3_parties_move(w, rom)) return;
    if(w[0x08] & BUTTON_A){
        w[0xe0] = cell_now(w);
        if(w[0xac8d + w[0xe0]] & 0x80){ refuse(w); return; }
        if(cell_held(w) != w[0xe0]){
            mg_c3_sound_confirm();
            w[0x47] &= 0xf8;
            mg_c3_cells_swap(w, rom);
            mg_c3_tasks_run(w, rom);
            mg_c3_parties_refresh(w, rom);
            w[0x26] = 0x2d;
            w[0x46] &= 0xfa;
            return;
        }
        if(!(w[CELLS + w[0xe0]] & 0x80)){                                   /* duas vezes o mesmo: abre a ficha */
            mg_c3_sound_confirm();
            w[0x79] = w[0x59];
            memcpy(w + 0x7a, w + 0x53, 2);
            memcpy(w + 0x8e, w + 0x4d, 2);
            w[0x90] = w[0x4a];
            w[0x8d] = w[0x5a];
            w[0x5d] = w[0x99];
            w[0x27] = 0x42;
            w[0x26] = 0x67;
            w[0x4c] = 0x7d;
            return;
        }
        refuse(w);
    }
    if(!(w[0x09] & BUTTON_B)) return;
    mg_c3_sound_select(w);
    w[0x26] = 0x2d;
    w[0x46] &= 0xfa;
}
/* O aviso de grupo vazio fica meio segundo. */
static void state_parties_warning(uint8_t *w, const uint8_t *rom){
    if(!w[0x20]){ w[0x26] = 0x2d; mg_c3_parties_title(w, rom); }
    mg_c3_pointed_show(w, rom);
}
static void state_parties_fade(uint8_t *w, const uint8_t *rom, void (*fade)(uint8_t *)){
    fade(w);
    wr16(w + 0x20, 8);
    w[0x26] = 0x68;
    mg_c3_pointed_show(w, rom);
}
static void state_parties_wait(uint8_t *w, const uint8_t *rom){
    if(!rd16(w + 0x20)) w[0x26] = w[0x27];
    mg_c3_pointed_show(w, rom);
}

/* ---- lojas ---- */
#define GRID_SHOP 0xb895                                                   /* Buy, Sell, Exit */
#define GRID_GOODS 0xb8af
#define GRID_BAG 0x7d2b
#define SHOPS 0x47ac0u                                                     /* 9 bytes por loja: tipo e 8 itens */
#define PRICES 0x9f09u
#define FITS 0xaa8du                                                       /* 16 casas por item da loja */
static uint8_t good_now(const uint8_t *w){ return w[CELLS + w[0x4b]]; }    /* item da loja debaixo do dedo */
static uint8_t bag_now(const uint8_t *w){ return w[0x1869 + w[0x4b]]; }    /* item do inventario debaixo do dedo */

void mg_c3_shop_hdma(uint8_t *w){ hdma(w, 5, 0x12, 0xc037, 0xc3); }
void mg_c3_shop_clear(uint8_t *w){ unsigned i; for(i = 0; i < 4; i++) mg_c3_map_clear(w, (uint16_t)(0x800 * i)); }
/* Nome da loja no alto. */
void mg_c3_shop_title(uint8_t *w, const uint8_t *rom){
    w[0x29] = GREEN;
    wr16(w + 0x67, 9u * w[0x201]);
    mg_c3_text(w, rom, (uint16_t)rd16(rom + C3(0xc00c) + 2 * (rom[SHOPS + 9u * w[0x201]] & 7)));
}
/* Nome e dinheiro. */
void mg_c3_shop_top(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 3; i++) mg_c3_map_clear(w, (uint16_t)(0x4000 + 0x800 * i));
    mg_c3_shop_title(w, rom);
    text(w, rom, GREEN, 0xc338);
    w[0x29] = LIT;
    memcpy(w + 0xf1, w + 0x1860, 3);
    mg_c3_number8(w, rom);
    mg_c3_put_digits(w, 0x7a33, 1, 8);
}
void mg_c3_shop_draw(uint8_t *w, const uint8_t *rom){
    static const uint8_t windows[15] = {0x1b, 0x1f, 0x23, 0x27, 0x2b, 0x2f, 0x33, 0x3b, 0x37, 0x3f, 0x53, 0x4b, 0x43, 0x4f, 0x47};
    unsigned i;
    for(i = 0; i < 3; i++) mg_c3_map_clear(w, (uint16_t)(0x2000 + 0x800 * i));
    for(i = 0; i < 15; i++) mg_c3_window(w, rom, (uint16_t)(0xbc00 + windows[i]));
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_screen_send(0x1800, 0x6849);
    mg_c3_shop_clear(w);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x800, 0x4849);
    mg_c3_shop_top(w, rom);
    mg_c3_text(w, rom, 0xc326);
    mg_c3_text(w, rom, 0xc36f);
    mg_c3_description_add(w);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_screen_send(0x4800, 0x8849);
}
/* "Owned" e "Equipped". */
void mg_c3_shop_labels(uint8_t *w, const uint8_t *rom){ text(w, rom, GREEN, 0xc342); mg_c3_text(w, rom, 0xc34b); w[0x29] = LIT; }

/* Preco nesta loja: algumas cobram mais ou menos conforme quem vai na frente ($202). */
uint16_t mg_c3_shop_price(uint8_t *w, const uint8_t *rom, uint16_t price){
    uint8_t leader = w[0x202], kind = rom[SHOPS + rd16(w + 0x67)] >> 3 & 7;
    unsigned some = leader == 6 || leader == 8 || leader == 0;
    enum { SAME, MORE, TWICE, HALF } how = SAME;
    switch(kind){
    case 1: how = MORE; break;
    case 2: how = TWICE; break;
    case 3: how = HALF; break;
    case 4: how = some ? HALF : MORE; break;
    case 5: how = some ? MORE : HALF; break;
    case 6: how = leader == 4 ? HALF : SAME; break;
    default: break;
    }
    if(how == TWICE) return (uint16_t)(price << 1);
    if(how == HALF) return price >> 1;
    if(how == SAME) return price;
    wr16(w + 0xe7, price);
    return (uint16_t)((price >> 1) + price);
}
void mg_c3_good_price(uint8_t *w, const uint8_t *rom, uint8_t item){
    uint16_t price = mg_c3_shop_price(w, rom, (uint16_t)rd16(item_data(rom, item) + 0x1c));
    wr16(w + 0xf3, price);
    wr16(w + PRICES + 2 * rd16(w + 0xf1), price);
}
void mg_c3_good_letters(uint8_t *w, const uint8_t *rom, uint8_t item){
    unsigned i;
    build_at(0x9e8b);
    for(i = 0; i < 13; i++) put(w, rom[0x12b300u + 13u * item + i]);
    put(w, 0);
}
/* Quantos de cada item a venda o jogador ja tem. */
void mg_c3_goods_owned(uint8_t *w){
    unsigned i;
    build_at(0x9dc9);
    for(i = 0; i < 8; i++){
        const uint8_t *at = memchr(w + 0x1869, w[CELLS + i], 256);
        put(w, at ? at[0x100] : 0);
    }
}
void mg_c3_owned_draw(uint8_t *w, const uint8_t *rom){ mg_c3_number3(w, rom, w[0x64]); mg_c3_put_digits(w, 0x7b3f, 1, 3); }
void mg_c3_good_owned(uint8_t *w){ w[0x64] = w[0x9dc9 + w[0x4b]]; }
void mg_c3_good_owned_draw(uint8_t *w, const uint8_t *rom){ mg_c3_good_owned(w); mg_c3_owned_draw(w, rom); }
/* Quantos deste item o grupo todo esta usando. */
void mg_c3_worn_draw(uint8_t *w, const uint8_t *rom, uint8_t item){
    unsigned i, y;
    w[0xe0] = item;
    w[0x65] = 0;
    for(i = 0; i < 16; i++){
        const uint8_t *s = w + sheet_of(rom, i);
        if(joined(w, rom, i) && s[0] < 14) for(y = 0; y < 6; y++) if(w[0x161f + 0x25 * i + y] == item) w[0x65]++;
    }
    wr16(w + 0xe7, 0x161f + 0x25 * 16);
    w[0xe9] = 0;
    mg_c3_number3(w, rom, w[0x65]);
    mg_c3_put_digits(w, 0x7c3f, 1, 3);
}
/* Forca ou defesa do item. */
void mg_c3_good_power(uint8_t *w, const uint8_t *rom, uint8_t item){
    uint8_t c = item_class(rom, item);
    if(c == 0 || c == 6) return;
    w[0x29] = LIT;
    mg_c3_number3(w, rom, item_data(rom, item)[0x14]);
    mg_c3_put_digits(w, 0x7ba9, 0, 3);
    text(w, rom, GREEN, c == 1 ? 0xc357 : 0xc361);
    mg_c3_text(w, rom, 0xc36b);
    w[0x29] = LIT;
}
/* Para cada item, como ficaria cada personagem: 1 ja usa, 2 melhor, 3 pior, 4 igual. */
static uint8_t compare(const uint8_t *w, const uint8_t *rom, uint8_t worn){
    uint8_t p;
    if(worn == NONE) return 2;
    p = item_data(rom, worn)[0x14];
    return p == w[0x9e] ? 4 : p > w[0x9e] ? 3 : 2;
}
static uint8_t compare_member(const uint8_t *w, const uint8_t *rom, unsigned sheet, uint8_t kind){
    const uint8_t *worn = w + sheet + 0x1f;
    uint8_t item = w[0x9f], a = worn[0], b = worn[1];
    if(kind == 2 || kind == 4){ a = worn[kind == 2 ? 3 : 2]; return a == item ? 1 : compare(w, rom, a); }
    if(kind == 5) return worn[4] == item || worn[5] == item;
    if(a == item || b == item) return 1;
    if(kind == 3) return item_class(rom, b) == 3 ? compare(w, rom, b) : item_class(rom, a) == 3 ? compare(w, rom, a) : 2;
    if(a != NONE && item_class(rom, a) == 1) return compare(w, rom, a);
    if(b == NONE) return 2;
    return compare(w, rom, item_class(rom, b) == 1 ? b : a);
}
void mg_c3_goods_compare(uint8_t *w, const uint8_t *rom){
    unsigned i, who;
    memset(w + FITS, 0, 0x80);
    for(i = 0; i < 8; i++){
        uint8_t item = w[CELLS + i], kind = item_class(rom, item);
        wr16(w + 0xf3, FITS + 16 * i);
        build_at(FITS + 16 * i);
        w[0x9f] = item;
        w[0x9e] = item_data(rom, item)[0x14];
        for(who = 0; who < 16; who++){
            if(kind < 1 || kind > 5) put(w, 0);
            else if(joined(w, rom, who)) put(w, compare_member(w, rom, sheet_of(rom, who), kind));
        }
    }
    wr16(w + 0xf3, FITS + 0x80);
}
/* A lista do que esta a venda, com precos. */
void mg_c3_goods_draw(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_shop_top(w, rom);
    mg_c3_text(w, rom, 0xc385);
    mg_c3_shop_labels(w, rom);
    w[0xe6] = 0;
    for(i = 0; i < 8; i++){
        uint8_t item = rom[SHOPS + rd16(w + 0x67) + 1 + i];
        wr16(w + 0xf1, i);
        memcpy(w + 0x9e89, rom + C3(0xb9fc) + 2 * i, 2);
        w[CELLS + i] = item;
        if(item == NONE) continue;
        mg_c3_good_letters(w, rom, item);
        mg_c3_text_ready(w, rom);
        mg_c3_good_price(w, rom, item);
        mg_c3_number5(w, rom);
        mg_c3_put_digits(w, (uint16_t)(rd16(w + 0x9e89) + 0x1a), 0, 5);
        w[0xe6]++;
    }
    wr16(w + 0xf1, 8);
    w[0x54] = w[0xe6];
    mg_c3_goods_owned(w);
    mg_c3_good_owned_draw(w, rom);
    mg_c3_worn_draw(w, rom, good_now(w));
}
/* Bonecos de quem ja entrou, para mostrar a quem o item serve. */
void mg_c3_shop_people(uint8_t *w, const uint8_t *rom){
    unsigned i;
    build_at(0x9e09);
    for(i = 0; i < 16; i++) if(joined(w, rom, i) && w[sheet_of(rom, i)] < 14) put(w, w[sheet_of(rom, i)]);
    put(w, NONE);
}
void mg_c3_shop_party(uint8_t *w){
    unsigned i;
    build_at(0x9e01);
    for(i = 0; i < 4; i++){ unsigned sheet = rd16(w + 0x6d + 2 * i); put(w, sheet ? w[sheet] : NONE); }
}
void mg_c3_shop_walkers_add(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_shop_people(w, rom);
    mg_c3_shop_party(w);
    for(i = 0; !(w[0x9e09 + i] & 0x80); i++){
        uint8_t who = w[0x9e09 + i], x = mg_c3_task_add(w, 2, 0xc141);
        w[0x35c9 + x] = who;
        walker_shape(w, rom, who, x);
        wr16(w + 0x33ca + x, rom[C3(0xc0ed) + i]);
        wr16(w + 0x344a + x, rom[C3(0xc0fb) + i]);
        w[0x35ca + x] = 0xd8;
    }
}
void mg_c3_shop_arrows_add(uint8_t *w){ uint8_t i; for(i = 0; i < 14; i++) w[0x35c9 + mg_c3_task_add(w, 4, 0xc253)] = i; }
/* O item debaixo do dedo serve em `who`? */
static unsigned suits(uint8_t *w, const uint8_t *rom, uint8_t who){
    w[0x11d8] = 0;
    memcpy(w + 0xe7, rom + C3(0x9c67) + (uint8_t)(who << 1), 2);
    return (rd16(item_data(rom, good_now(w)) + 1) & rd16(w + 0xe7)) != 0;
}
uint8_t mg_c3_shop_verdict(uint8_t *w, const uint8_t *rom){
    unsigned at = 16u * w[0x4b];
    if(!suits(w, rom, w[0x9e09 + w[0xe0]])) return 0;
    return w[FITS + ((at & 0xff00u) | (uint8_t)(at + w[0xe0]))];
}
/* Marca embaixo de quem esta no grupo que caminha. */
void mg_c3_shop_party_mark(uint8_t *w){
    uint8_t who = w[0x35c9 + w[0x2d]], i, x;
    unsigned from;
    for(i = 0; i < 4; i++) if(who == w[0x9e01 + i]){
        x = mg_c3_task_add(w, 0, 0x7b42);
        w[0x35c9 + x] = 0;
        from = rd16(w + 0x374a + x);
        memcpy(w + 0x33ca + x, w + 0x33ca + from, 2);
        wr16(w + 0x344a + x, rd16(w + 0x344a + from) - 2);
        wr16(w + 0x32c9 + x, 0xeba9);
        w[0x35ca + x] = 0xd8;
    }
}
unsigned mg_c3_task_shop_walker(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    unsigned shape;
    if(!step){
        w[0x47] |= 1;
        w[0x3649 + x]++;
        memcpy(w + 0x34ca + x, w + 0x32c9 + x, 2);
        mg_c3_anim_start(w, rom, x);
        if(!(w[0x47] & 8)) mg_c3_shop_party_mark(w);
    }
    if(!(w[0x47] & 1)) return 0;
    shape = rd16(w + 0x34ca + x);
    if(!(w[0x47] & 8) && suits(w, rom, w[0x35c9 + x])) shape += 9;          /* bracos para cima */
    wr16(w + 0x32c9 + x, shape);
    mg_c3_anim(w, rom);
    return 1;
}
unsigned mg_c3_task_shop_arrow(uint8_t *w, const uint8_t *rom, uint8_t step){
    static const uint8_t shapes[5] = {0, 0, 0x0c, 0x18, 0x24};
    uint8_t x = w[0x2d], i = w[0x35c9 + x], verdict;
    if(!step){
        wr16(w + 0x32c9 + x, 0xebcd);
        wr16(w + 0x34ca + x, 0xebcd);
        w[0x3649 + x]++;
        w[0x35ca + x] = 0xd8;
        w[0x33ca + x] = rom[0x18ebb1u + i];
        w[0x344a + x] = rom[0x18ebbfu + i];
        mg_c3_anim_start(w, rom, x);
    }
    if(!(w[0x47] & 1)) return 0;
    w[0xe0] = i;
    verdict = mg_c3_shop_verdict(w, rom);
    if(!verdict) return 1;
    wr16(w + 0x32c9 + x, rd16(w + 0x34ca + x) + shapes[verdict < 5 ? verdict : 3]);
    mg_c3_anim(w, rom);
    return 1;
}

/* Total: preco vezes quantidade, em $F1. */
static void total(uint8_t *w, unsigned price){
    uint32_t v = (uint32_t)price * w[0x28];
    wr16(w + 0xed, (price & 0xff) * w[0x28]);
    w[0xef] = 0;
    wr24(w + 0xf1, v);
}
void mg_c3_buy_total(uint8_t *w){ total(w, rd16(w + PRICES + (uint8_t)(w[0x4b] << 1))); }
void mg_c3_sell_total(uint8_t *w, const uint8_t *rom){ total(w, rd16(item_data(rom, bag_now(w)) + 0x1c) >> 1); }
void mg_c3_amount_draw(uint8_t *w, const uint8_t *rom){ text(w, rom, GREEN, 0xc33d); w[0x29] = LIT; mg_c3_number3(w, rom, w[0x28]); mg_c3_put_digits(w, 0x7a2b, 1, 3); }
static void total_draw(uint8_t *w, const uint8_t *rom){ mg_c3_number8(w, rom); mg_c3_put_digits(w, 0x7aa1, 1, 8); }
void mg_c3_buy_amount(uint8_t *w, const uint8_t *rom){ mg_c3_amount_draw(w, rom); mg_c3_buy_total(w); total_draw(w, rom); }
void mg_c3_sell_amount(uint8_t *w, const uint8_t *rom){ mg_c3_amount_draw(w, rom); mg_c3_sell_total(w, rom); total_draw(w, rom); }
/* Tela de "How many?". */
void mg_c3_amount_screen(uint8_t *w, const uint8_t *rom){
    queue_front(w);
    mg_c3_shop_top(w, rom);
    mg_c3_shop_labels(w, rom);
    wr16(w + 0x9e89, 0x7a0f);
}
void mg_c3_buy_screen(uint8_t *w, const uint8_t *rom){
    mg_c3_good_power(w, rom, good_now(w));
    mg_c3_good_owned_draw(w, rom);
    mg_c3_worn_draw(w, rom, good_now(w));
    mg_c3_good_letters(w, rom, good_now(w));
    mg_c3_text_ready(w, rom);
    w[0x28] = 1;
    mg_c3_buy_amount(w, rom);
}
void mg_c3_bag_owned_draw(uint8_t *w, const uint8_t *rom){ w[0x64] = w[0x1969 + w[0x4b]]; mg_c3_owned_draw(w, rom); }
void mg_c3_sell_screen(uint8_t *w, const uint8_t *rom){
    mg_c3_bag_owned_draw(w, rom);
    mg_c3_worn_draw(w, rom, bag_now(w));
    mg_c3_good_power(w, rom, bag_now(w));
    mg_c3_good_letters(w, rom, bag_now(w));
    mg_c3_text_ready(w, rom);
    w[0x28] = 1;
    mg_c3_sell_amount(w, rom);
}
void mg_c3_amount_show(uint8_t *w){
    wr16(w + 0x3b, 0x100);
    wr16(w + 0x39, 0);
    mg_c3_popup_clear(w);
    mg_c3_description_tiles(w, 0x7849, 0x484);
}
static void amount_open(uint8_t *w, const uint8_t *rom, unsigned selling){
    wr16(w + 0x55, 8);
    wr16(w + 0x57, 0x34);
    w[0x26] = selling ? 0x2a : 0x27;
    mg_c3_amount_screen(w, rom);
    if(selling) mg_c3_sell_screen(w, rom); else mg_c3_buy_screen(w, rom);
    mg_c3_text(w, rom, selling ? 0xc3b1 : 0xc396);
    mg_c3_amount_show(w);
}
static void shop_pause(uint8_t *w){ w[0x26] = 0x28; w[0x20] = 0x20; }
static void shop_says(uint8_t *w, const uint8_t *rom, uint16_t words){ mg_c3_sound_menu(0x22); mg_c3_text(w, rom, words); shop_pause(w); }
/* Quantos cabem ate 99, contando os vestidos. */
void mg_c3_buy_room(uint8_t *w){ w[0x69] = (uint8_t)(w[0x64] + w[0x65]); w[0x6a] = (uint8_t)(99 - w[0x69]); }
void mg_c3_buy_choose(uint8_t *w, const uint8_t *rom){
    uint8_t item = good_now(w);
    if(!item_class(rom, item)){                                            /* ferramenta: so uma */
        mg_c3_good_owned(w);
        if(w[0x64]){ shop_says(w, rom, 0xc3f5); return; }
    }
    if(!w[0x1862] && rd16(w + PRICES + (uint8_t)(w[0x4b] << 1)) > rd16(w + 0x1860)){ shop_says(w, rom, 0xc3ce); return; }
    if(w[0x69] >= 99){ shop_says(w, rom, 0xc3e2); return; }
    mg_c3_sound_confirm();
    amount_open(w, rom, 0);
}
static void goods_open(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x39, 0x100);
    wr16(w + 0x3b, 0);
    mg_c3_goods_draw(w, rom);
    mg_c3_goods_compare(w, rom);
    w[0x26] = 0x26;
}
static void bag_arrows(uint8_t *w, const uint8_t *rom){
    uint8_t x;
    mg_c3_items_draw(w, rom);
    x = mg_c3_scroll_add(w);
    wr16(w + 0x354a + x, 0x70);
    wr16(w + 0x34ca + x, 0x58);
}
void mg_c3_bag_open(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2107, 1);
    w[0x5c] = 0xf5;
    w[0x5a] = 10;
    w[0x5b] = 1;
    mg_c3_cursor_grid(w, rom, GRID_BAG);
    memcpy(w + 0x4f, w + 0x4d, 2);
    w[0x50] = (uint8_t)(w[0x50] + w[0x4a]);
    mg_c3_cursor_place_scroll(w, rom, GRID_BAG + 5);
    bag_arrows(w, rom);
}
static void bag_shown(uint8_t *w, const uint8_t *rom){
    mg_c3_shop_top(w, rom);
    mg_c3_text(w, rom, 0xc326);
    mg_c3_text(w, rom, 0xc3a2);
    w[0x26] = 0x29;
}
static void bag_reopen(uint8_t *w, const uint8_t *rom){ bag_arrows(w, rom); bag_shown(w, rom); }
/* Volta para Buy, Sell, Exit. */
void mg_c3_shop_back(uint8_t *w, const uint8_t *rom){
    w[0x46] &= 0x3f;
    w[0x47] = 0;
    grid_at(w, rom, GRID_SHOP);
    queue_top(w);
    mg_c3_shop_clear(w);
    mg_c3_frame_wait(w);
    queue_front(w);
    mg_c3_shop_top(w, rom);
    mg_c3_text(w, rom, 0xc326);
    mg_c3_text(w, rom, 0xc36f);
    wr16(w + 0x39, 0);
    wr16(w + 0x3b, 0);
    w[0x26] = 0x25;
}
/* Fecha a compra: guarda os itens e tira o dinheiro. */
void mg_c3_buy(uint8_t *w, const uint8_t *rom){
    uint8_t item = good_now(w), *at = memchr(w + 0x1869, item, 256);
    if(at) at[0x100] = (uint8_t)(at[0x100] + w[0x28]);
    else if((at = memchr(w + 0x1869, NONE, 256)) != NULL){ at[0] = item; at[0x100] = w[0x28]; }
    mg_c3_buy_total(w);
    wr24(w + 0x1860, rd24(w + 0x1860) - rd24(w + 0xf1));
    mg_c3_gold_cap(w);
    mg_c3_text(w, rom, 0xc3bd);
    shop_pause(w);
}
void mg_c3_sell(uint8_t *w, const uint8_t *rom){
    unsigned at = 0x1869u + w[0x4b];
    mg_c3_sell_total(w, rom);
    wr24(w + 0x1860, rd24(w + 0x1860) + rd24(w + 0xf1));
    if(w[0x64] == w[0x28]){ w[at] = NONE; w[at + 0x100] = 0; }
    else w[at + 0x100] = (uint8_t)(w[at + 0x100] - w[0x28]);
    mg_c3_gold_cap(w);
    mg_c3_text(w, rom, 0xc3bd);
    w[0x26] = 0x2b;
    w[0x20] = 0x20;
}
static void state_shop(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_scroll_clear(w);
    mg_c3_window_strips_off(w);
    mg_hw_out(0x2107, 3);
    w[0x43] &= 0x3f;
    w[0x46] = 2;
    w[0x4a] = 0;
    grid_at(w, rom, GRID_SHOP);
    mg_c3_finger_add(w);
    mg_c3_shop_draw(w, rom);
    mg_c3_item_hdma(w, rom);
    mg_c3_shop_hdma(w);
    w[0x27] = 0x25;
    w[0x26] = 1;
    mg_c3_screen_start(w);
}
static void state_shop_options(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_move(w, rom, GRID_SHOP + 5);
    if(w[0x08] & BUTTON_A){
        mg_c3_sound_confirm();
        if(w[0x4b] == 0){
            grid_at(w, rom, GRID_GOODS);
            w[0x47] &= 0xf7;
            mg_c3_shop_walkers_add(w, rom);
            mg_c3_shop_arrows_add(w);
            goods_open(w, rom);
            return;
        }
        if(w[0x4b] == 1){
            queue_front(w);
            mg_c3_bag_open(w, rom);
            bag_shown(w, rom);
            return;
        }
    } else if(w[0x09] & BUTTON_B) mg_c3_sound_select(w);
    else return;
    w[0x205] = 0;
    leave_to(w, 0xff);
}
static void state_buy(uint8_t *w, const uint8_t *rom){
    w[0x45] |= 0x10;
    queue_front(w);
    mg_c3_cursor_move(w, rom, GRID_GOODS + 5);
    mg_c3_good_owned_draw(w, rom);
    mg_c3_worn_draw(w, rom, good_now(w));
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); mg_c3_shop_back(w, rom); return; }
    if(w[0x08] & BUTTON_A){ mg_c3_buy_room(w); mg_c3_buy_choose(w, rom); }
}
static void amount_describe(uint8_t *w, const uint8_t *rom, uint8_t item){
    w[0x45] = (w[0x45] & 0xef) | 0x20;
    mg_c3_description_item_from(w);
    mg_c3_description(w, rom, item);
}
static unsigned can_pay(const uint8_t *w){ return rd24(w + 0x1860) >= rd24(w + 0xf1); }
static void state_buy_amount(uint8_t *w, const uint8_t *rom){
    uint8_t keys = w[0x0b], n;
    amount_describe(w, rom, good_now(w));
    mg_c3_buy_total(w);
    mg_c3_buy_amount(w, rom);
    if(keys & RIGHT){
        mg_c3_sound_cursor(w);
        if(w[0x28] != w[0x6a]){
            w[0x28]++;
            mg_c3_buy_total(w);
            if(!can_pay(w)) w[0x28]--;
            return;
        }
        keys = 0;
    } else if(keys & LEFT){
        mg_c3_sound_cursor(w);
        if(w[0x28] == 1) keys = 0; else w[0x28]--;
    }
    if(keys & UP){
        mg_c3_sound_cursor(w);
        n = (uint8_t)(w[0x28] + 10);
        if(n <= w[0x6a]) w[0x28] = n;
        mg_c3_buy_total(w);
        if(!can_pay(w)) w[0x28] = (uint8_t)(w[0x28] - 10);
        return;
    }
    if(keys & DOWN){
        mg_c3_sound_cursor(w);
        n = (uint8_t)(w[0x28] - 10);
        if(n & 0x80) w[0x28] = 1;
        else if(n){ w[0x28] = n; return; }
    }
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); goods_open(w, rom); return; }
    if(w[0x08] & BUTTON_A){ mg_c3_sound_play(w, 0xbf); mg_c3_buy(w, rom); }
}
static void state_bag(uint8_t *w, const uint8_t *rom){
    w[0x45] |= 0x10;
    w[0x2a] = 0;
    queue_top(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_item_move(w, rom);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); mg_c3_shop_back(w, rom); return; }
    if(!(w[0x08] & BUTTON_A)) return;
    if(bag_now(w) == NONE){ refuse(w); return; }
    mg_c3_sound_confirm();
    w[0x46] &= 0x3f;
    mg_c3_map_clear(w, 0);
    queue_top(w);
    mg_c3_frame_wait(w);
    amount_open(w, rom, 1);
}
static void state_sell_amount(uint8_t *w, const uint8_t *rom){
    uint8_t keys = w[0x0b], n;
    amount_describe(w, rom, bag_now(w));
    mg_c3_sell_total(w, rom);
    mg_c3_sell_amount(w, rom);
    if(keys & RIGHT){
        mg_c3_sound_cursor(w);
        if(w[0x28] != w[0x64]) w[0x28]++;
        keys = 0;
    } else if(keys & LEFT){
        mg_c3_sound_cursor(w);
        if(w[0x28] == 1) keys = 0; else w[0x28]--;
    }
    if(keys & UP){
        mg_c3_sound_cursor(w);
        n = (uint8_t)(w[0x28] + 10);
        w[0x28] = n <= w[0x64] ? n : w[0x64];
    } else if(keys & DOWN){
        mg_c3_sound_cursor(w);
        n = (uint8_t)(w[0x28] - 10);
        if(n & 0x80) w[0x28] = 1; else if(n) w[0x28] = n;
    }
    if(w[0x09] & BUTTON_B){
        mg_c3_sound_select(w);
        wr16(w + 0x39, 0);
        wr16(w + 0x3b, 0);
        mg_c3_shop_top(w, rom);
        mg_c3_text(w, rom, 0xc326);
        bag_reopen(w, rom);
        return;
    }
    if(w[0x08] & BUTTON_A){ mg_c3_sound_play(w, 0xbf); mg_c3_sell(w, rom); }
}
static void state_sold(uint8_t *w, const uint8_t *rom){
    if(w[0x20]) return;
    wr16(w + 0x39, 0);
    wr16(w + 0x3b, 0);
    bag_reopen(w, rom);
}

/* Um quadro do estado `state`, se ele for destas telas. */
unsigned mg_c3_state_shop(uint8_t *w, const uint8_t *rom, uint8_t state){
    switch(state){
    case 0x24: state_shop(w, rom); break;
    case 0x25: state_shop_options(w, rom); break;
    case 0x26: state_buy(w, rom); break;
    case 0x27: state_buy_amount(w, rom); break;
    case 0x28: if(!w[0x20]) goods_open(w, rom); break;
    case 0x29: state_bag(w, rom); break;
    case 0x2a: state_sell_amount(w, rom); break;
    case 0x2b: state_sold(w, rom); break;
    case 0x2c: state_parties(w, rom); break;
    case 0x2d: state_parties_pick(w, rom); break;
    case 0x2e: state_parties_place(w, rom); break;
    case 0x5d: state_naming(w, rom); break;
    case 0x5f: state_naming_letters(w, rom); break;
    case 0x66: state_parties_fade(w, rom, mg_c3_fade_in_add); break;
    case 0x67: state_parties_fade(w, rom, mg_c3_fade_out_add); break;
    case 0x68: state_parties_wait(w, rom); break;
    case 0x69: state_parties_warning(w, rom); break;
    case 0x7d: state_parties_back(w, rom); break;
    default: return 0;
    }
    return 1;
}

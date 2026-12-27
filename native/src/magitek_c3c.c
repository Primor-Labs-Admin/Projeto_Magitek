/* Terceiro grupo do banco C3: controle, quadro do menu, janelinha de descricao,
 * tela Item e tela Skills com as suas sete listas. */
#include <string.h>
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
#define C3(a) (0x30000u + (a))
#define DIM 0x28
#define LIT 0x20
#define BLUE 0x24
#define GREEN 0x2c
#define SPELL_DATA 0x46ac0u                                                /* 14 bytes por golpe */
#define ITEM_DATA 0x185000u                                                /* 30 bytes por item */

static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static void texts(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t list, uint16_t bytes){ w[0x29] = color; mg_c3_text_list(w, rom, list, bytes); }
static void build_at(unsigned at){ mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | at); }
static void put(uint8_t *w, uint8_t v){ mg_hw_wram_put(w, v); }
static void put_n(uint8_t *w, uint8_t v, unsigned n){ while(n--) put(w, v); }
static void done(uint8_t *w, const uint8_t *rom){ put(w, 0); mg_c3_text_ready(w, rom); }
static uint8_t peek(const uint8_t *w, const uint8_t *rom, uint8_t bank, unsigned at){
    at += (unsigned)bank << 16;                                            /* [dp],Y passa de um banco para o seguinte */
    if((at >> 17) == 0x3f) return w[at & 0x1ffffu];
    return at >= 0xc00000u && at < 0xf00000u ? rom[at - 0xc00000u] : 0;
}
static unsigned slot_sheet(const uint8_t *w, unsigned slot){ return rd16(w + 0x6d + 2 * slot); }
static void sheet_first(uint8_t *w){ wr16(w + 0x67, mg_c3_caster_sheet(w)); }
static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void leave_to(uint8_t *w, uint8_t next){ w[0x26] = 0; w[0x27] = next; }

/* ---- controle ---- */
/* Botoes de fabrica ou os que Config guardou em $1D50. */
void mg_c3_buttons_custom(uint8_t *w){ memcpy(w + 0x220, w + 0x1d50, 4); }
void mg_c3_buttons_default(uint8_t *w){ memcpy(w + 0x220, "\x12\x34\x56\x06", 4); }
void mg_c3_pad_reset(uint8_t *w){
    w[0x229] = 8;
    w[0x22a] = w[0x226] = 3;
    w[0x225] = 0x20;
    if(w[0x1d54] & 0x40) mg_c3_buttons_custom(w); else mg_c3_buttons_default(w);
}
/* Cada botao real aciona uma acao do jogo, segundo $0220. */
void mg_c3_pad_action(uint8_t *w, const uint8_t *rom, uint8_t pair){
    uint8_t to = w[0x220 + pair];
    unsigned pad = rd16(w + 0xeb), out = rd16(w + 0x06);
    if(pad & rd16(w + 0xe7)) out |= rd16(rom + C3(0xa5b4) + 2 * (to >> 4));
    if(pad & rd16(w + 0xe9)) out |= rd16(rom + C3(0xa5b4) + 2 * (to & 15));
    wr16(w + 0x06, out);
}
void mg_c3_pad_actions(uint8_t *w, const uint8_t *rom){
    static const uint16_t real[4][2] = {{0x0080, 0x8000}, {0x0040, 0x4000}, {0x0020, 0x0010}, {0x1000, 0x2000}};
    uint8_t i;
    wr16(w + 0x06, rd16(w + 0xeb) & 0x0f00);
    for(i = 0; i < 4; i++){ wr16(w + 0xe7, real[i][0]); wr16(w + 0xe9, real[i][1]); mg_c3_pad_action(w, rom, i); }
}
/* $06 = apertados, $08 = apertados agora, $0A = com repeticao. */
void mg_c3_pad_state(uint8_t *w, const uint8_t *rom, uint16_t pad){
    memcpy(w + 0x213, w + 0xe0, 2);
    memcpy(w + 0x215, w + 0xe7, 6);
    wr16(w + 0xeb, pad);
    wr16(w + 0xe0, rd16(w + 0x0c) & 0xfff0);
    mg_c3_pad_actions(w, rom);
    wr16(w + 0x08, ~rd16(w + 0x0c) & rd16(w + 0x06));
    memcpy(w + 0x0c, w + 0x06, 2);
    wr16(w + 0x04, mg_hw_pad(0) | mg_hw_pad(1));
}
/* Conta ate zero: 1 = acabou agora (ou ja estava em zero, se `idle`). */
static unsigned count(uint8_t *n, unsigned idle){ if(!*n && idle) return 1; return !--*n; }
void mg_c3_pad_repeat(uint8_t *w){
    if((rd16(w + 0x06) & 0xfff0) != rd16(w + 0xe0)){ w[0x227] = w[0x229]; w[0x228] = w[0x22a]; }
    else if(count(w + 0x227, 1) && count(w + 0x228, 0)){
        w[0x228] = w[0x22a];
        memcpy(w + 0x0a, w + 0x06, 2);
        return;
    }
    memcpy(w + 0x0a, w + 0x08, 2);
}
/* O botao de confirmar repete num ritmo proprio. */
void mg_c3_pad_repeat_confirm(uint8_t *w){
    if(!(w[0x06] & 0x80)){ w[0x225] = 0x20; w[0x226] = w[0x22a]; }
    else if(count(w + 0x225, 1) && count(w + 0x226, 0)){ w[0x226] = w[0x22a]; w[0x0a] |= 0x80; return; }
    w[0x0a] = w[0x08];
}
static void pad_restore(uint8_t *w){ memcpy(w + 0xe0, w + 0x213, 2); memcpy(w + 0xe7, w + 0x215, 6); }
/* Leitura na batalha: cada personagem pode ter o seu controle. */
void mg_c3_pad_battle(uint8_t *w, const uint8_t *rom){
    unsigned second = (w[0x1d54] & 0x80) && (w[0x1d4f] & rom[C3(0xa53d) + w[0x201]]);
    mg_c3_pad_state(w, rom, mg_hw_pad(second));
    mg_c3_pad_repeat(w);
    mg_c3_pad_repeat_confirm(w);
    pad_restore(w);
}
void mg_c3_pad_menu(uint8_t *w, const uint8_t *rom){ mg_c3_pad_state(w, rom, mg_hw_pad(0)); mg_c3_pad_repeat(w); pad_restore(w); }
void mg_c3_pad_plain(uint8_t *w, const uint8_t *rom){ mg_c3_pad_state(w, rom, mg_hw_pad(0)); pad_restore(w); }

/* ---- quadro ---- */
/* Os quatro relogios de evento do jogo andam tambem com o menu aberto. */
void mg_c0_timers(uint8_t *w){
    unsigned i;
    w[0x1dd1] &= 0x9f;
    if(w[0x1188] & 0x10) w[0x1dd1] |= 0x40;
    for(i = 0; i < 4; i++){
        uint8_t *t = w + 0x1188 + 6 * i;
        if(t[0] & 0x80) continue;
        if(rd16(t + 1)) add16(t + 1, 0xffff);
        else if(t[0] & 0x20) w[0x1dd1] |= 0x20;
    }
}
/* O que a interrupcao de video faz; $24 diz que o menu ja terminou o quadro. */
void mg_c3_vblank(uint8_t *w){
    if(w[0x24]){
        mg_c3_send_frame(w);
        add16(w + 0xcf, 1);
        if(rd16(w + 0x20)) add16(w + 0x20, 0xffff);
    }
    mg_c0_timers(w);
    mg_c3_clock_tick(w);
    w[0x23]++;
    w[0x24] = 0;
}
/* Espera a tela, manda o quadro e acerta brilho, HDMA e mosaico. */
void mg_c3_frame_wait(uint8_t *w){
    mg_hw_out(0x4200, 0x81);
    w[0x24] = 0x81;
    mg_hw_wait();
    mg_c3_vblank(w);
    mg_hw_out(0x2100, w[0x44]);
    mg_hw_out(0x420c, w[0x43]);
    mg_hw_out(0x2106, w[0xb5]);
    w[0xae] = 0;
}
void mg_c3_frame(uint8_t *w, const uint8_t *rom){
    mg_c3_frame_wait(w);
    if(w[0x46] & 0x20) mg_c3_list_slide(w, rom);
    mg_c3_pad_menu(w, rom);
    if(w[0x20]) memset(w + 0x08, 0, 4);                                    /* transicao: ignora o controle */
}
void mg_c3_screen_start(uint8_t *w){ w[0x44] = 1; mg_c3_frame_wait(w); }
/* Estado que so desliza a tela para o lado durante $20 quadros. */
void mg_c3_state_slide(uint8_t *w){
    unsigned x;
    if(!w[0x20]) w[0x26] = w[0x27];
    x = rd16(w + 0x35) + rd16(w + 0x9c);
    wr16(w + 0x35, x);
    wr16(w + 0x39, x);
    wr16(w + 0x3d, x);
}
/* Config: as duas paginas rolam ate a outra aparecer. */
void mg_c3_state_config_down(uint8_t *w, const uint8_t *rom){
    if(!w[0x20]) { w[0x4a] = 1; mg_c3_config_page2(w, rom); }
    else if(!w[0x4a]){ add16(w + 0x37, 0x10); return; }
    w[0x26] = 0x0e;
}
void mg_c3_state_config_up(uint8_t *w, const uint8_t *rom){
    if(w[0x20]){ if(w[0x4a]){ add16(w + 0x37, 0xfff0); return; } }
    else {
        w[0x4a] = 0;
        wr16(w + 0x37, 0xfffb);
        mg_c3_cursor_grid(w, rom, 0x3867);
        w[0x4e] = 8;
        mg_c3_cursor_place(w, rom, 0x386c);
    }
    w[0x26] = 0x0e;
}

/* ---- letras largas das descricoes ---- */
void mg_c3_glyphs_clear(uint8_t *w, uint16_t bytes){ memset(w + 0xa271, 0, bytes); }
/* Copia as letras prontas para a VRAM `vram`. */
void mg_c3_glyphs_queue(uint8_t *w, uint16_t vram){ mg_c3_queue_second(w, vram, 0xa271, 0x120); }
void mg_c3_glyphs_send(uint8_t *w, uint16_t vram){ mg_c3_glyphs_queue(w, vram); w[0x45] &= 0xfe; mg_c3_send_second(w); }
void mg_c3_description_queue(uint8_t *w){ mg_c3_queue_second(w, 0x6800, 0xa271, 0x700); w[0x45] &= 0xfe; }
/* Desenha a letra `c` - 0x80 de largura variavel na coluna $8D, com sombra. */
void mg_c3_glyph(uint8_t *w, const uint8_t *rom, uint8_t c){
    unsigned from = 0x490c0u + ((22u * c + rd16(w + 0xeb)) & 0xffffu), shift = w[0x8d] & 7, row, a;
    unsigned to = 0xa271u + ((((w[0x8d] & 0xf8u) << 2) + rd16(w + 0xed)) & 0xffffu);
    uint32_t bits = 0;
    for(row = 0; row < 11; row++, to += 2, from += 2){
        uint8_t *p = w + to;
        bits = rd16(rom + from) << 8;
        bits = shift < 4 ? bits << (4 - shift) : bits >> (shift - 4);
        a = bits & 0xffff;
        p[0x48] |= (uint8_t)a; a = (a & 0xff00) | p[0x48];
        p[0x4b] |= (uint8_t)(a >> 1);
        a = (bits >> 8) & 0xffff;
        p[0x28] |= (uint8_t)a; a = (a & 0xff00) | p[0x28];
        p[0x2b] |= (uint8_t)(a >> 1);
        p[0x08] |= (uint8_t)(bits >> 16);
        p[0x0b] |= p[0x08] >> 1;
    }
    wr16(w + 0xe7, bits & 0xffff);
    wr16(w + 0xe9, bits >> 16);
    w[0xe5] = 0;
    w[0x8d] = (uint8_t)(w[0x8d] + rom[0x48fc0u + (uint8_t)(c + 0x20)]);
}
static void glyph_char(uint8_t *w, const uint8_t *rom, uint8_t c){ wr16(w + 0xeb, 0); mg_c3_glyph(w, rom, (uint8_t)(c - 0x80)); }
/* Uma palavra de seis letras, montada em 9E89. */
void mg_c3_glyph_word(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_glyphs_clear(w, 0x240);
    w[0x8d] = 0;
    wr16(w + 0xed, 0);
    for(i = 0; i < 6; i++) glyph_char(w, rom, w[0x9e89 + i]);
    w[0xf1] = 0;
    mg_c3_glyphs_queue(w, 0x2080);
}
/* Carrega de uma vez as oito letras que a tela Item usa soltas. */
void mg_c3_glyphs_rare(uint8_t *w, const uint8_t *rom){
    unsigned i;
    uint8_t c;
    memcpy(w + 0x9ec9, rom + 0x18e90eu, 9);
    wr16(w + 0xf1, 0x6c00);
    for(i = 0; (c = w[0x9ec9 + i]) != 0; i++){
        wr16(w + 0xeb, 0);
        wr16(w + 0xf3, 0x40);
        mg_c3_glyphs_clear(w, 0x40);
        w[0x8d] = 0;
        wr16(w + 0xed, 0);
        mg_c3_glyph(w, rom, (uint8_t)(c - 0x80));
        mg_c3_glyphs_send(w, (uint16_t)rd16(w + 0xf1));
        add16(w + 0xf1, 0x20);
    }
    mg_c3_queue_second_none(w);
}
/* Blocos numerados em sequencia de dois em dois, ate `end` (de $EB). */
void mg_c3_tiles_row(uint8_t *w, uint16_t at, uint16_t end, uint16_t tile){
    unsigned to = rd16(w + 0xeb), y;
    for(y = at; y != end; y += 2, tile = (uint16_t)(tile + 2)) wr16(w + to + y, tile);
    wr16(w + 0xe7, end);
    wr16(w + 0xe0, tile);
}
static void tiles_base(uint8_t *w, unsigned map){ wr16(w + 0xeb, map); w[0xed] = 0x7e; }
/* As duas linhas de letras largas de uma descricao. */
void mg_c3_description_tiles(uint8_t *w, uint16_t map, uint16_t at){
    static const uint16_t first[4] = {0x3500, 0x3501, 0x3538, 0x3539};
    unsigned i;
    tiles_base(w, map);
    for(i = 0; i < 4; i++) mg_c3_tiles_row(w, (uint16_t)(at + 0x40 * i), (uint16_t)(at + 0x40 * i + 0x38), first[i]);
}
void mg_c3_word_tiles(uint8_t *w){
    tiles_base(w, 0x7849);
    mg_c3_tiles_row(w, 0x580, 0x598, 0x2410);
    mg_c3_tiles_row(w, 0x5c0, 0x5d8, 0x2411);
}
/* Tarefa que escreve a descricao de 7E:9EC9 letra por letra. */
static unsigned describe(uint8_t *w, const uint8_t *rom, unsigned step){
    uint8_t x = w[0x2d], c;
    unsigned at;
    if(step != 2){
        if(!step) mg_c3_popup_clear(w);
        w[0x8d] = 0;
        w[0x3649 + x] = 1;
        wr16(w + 0x33ca + x, 0);
        wr16(w + 0x344a + x, 0);
    }
    if(w[0x26] == 0x17){ mg_c3_popup_clear(w); mg_c3_description_queue(w); return 0; }
    if(((w[0x46] & 0xc0) && (w[0x06] & 0x30)) || (!(w[0x45] & 0x20) && (w[0x07] & 15)) || (w[0x45] & 0x10)){ w[0x3649 + x] = 0; return 1; }
    memcpy(w + 0xed, w + 0x344a + x, 2);
    at = rd16(w + 0x33ca + x);
    c = w[0x9ec9 + at];
    if(!c){ w[0x45] |= 1; w[0x3649 + x] = 2; return 1; }
    if(c == 1){ w[0x8d] = 0; wr16(w + 0x344a + x, 0x380); }
    else glyph_char(w, rom, c);
    wr16(w + 0x33ca + x, at + 1);
    mg_c3_description_queue(w);
    return 1;
}
unsigned mg_c3_task_describe(uint8_t *w, const uint8_t *rom, uint8_t step){ return describe(w, rom, step); }
/* Comeca a janela de descricao. */
void mg_c3_description_add(uint8_t *w){ mg_c3_popup_clear(w); mg_c3_description_queue(w); mg_c3_task_add(w, 0, 0xa80e); }

/* Prepara a descricao numero `n`: ponteiros em $E7, textos em $EB. */
void mg_c3_description(uint8_t *w, const uint8_t *rom, uint8_t n){
    unsigned at;
    if(n == 0xff){ put(w, 0xff); put(w, 0); return; }
    at = rd16(w + 0xe7) + 2u * n;
    at = peek(w, rom, w[0xe9], at) | (unsigned)peek(w, rom, w[0xe9], at + 1) << 8;
    for(;; at++){
        uint8_t c = peek(w, rom, w[0xed], rd16(w + 0xeb) + (at & 0xffffu));
        put(w, c);
        if(!c){                                                            /* zero depois de 1C-1F e parametro, nao fim */
            c = peek(w, rom, w[0xed], rd16(w + 0xeb) + ((at - 1) & 0xffffu));
            if(c < 0x1c || c > 0x1f) return;
        }
    }
}
static void describe_from(uint8_t *w, uint8_t bank, unsigned table, unsigned words){ wr16(w + 0xe7, table); wr16(w + 0xeb, words); w[0xe9] = w[0xed] = bank; }
void mg_c3_description_item_from(uint8_t *w){ describe_from(w, 0xed, 0x7aa0, 0x6400); build_at(0x9ec9); }
void mg_c3_description_magic_from(uint8_t *w){ describe_from(w, 0xd8, 0xcf80, 0xc9a0); }
void mg_c3_description_bonus_from(uint8_t *w){ describe_from(w, 0xed, 0xffd0, 0xfe00); }
void mg_c3_description_esper_from(uint8_t *w){ describe_from(w, 0xcf, 0xfe40, 0x3940); }
/* Descricao da linha escolhida na lista em 9D89. */
void mg_c3_description_chosen(uint8_t *w, const uint8_t *rom){ build_at(0x9ec9); mg_c3_description(w, rom, w[0x9d89 + w[0x4b]]); }
void mg_c3_description_esper(uint8_t *w, const uint8_t *rom){ mg_c3_description_esper_from(w); mg_c3_description_chosen(w, rom); }
void mg_c3_description_magic(uint8_t *w, const uint8_t *rom){ mg_c3_description_magic_from(w); mg_c3_description_chosen(w, rom); }
void mg_c3_description_lore(uint8_t *w, const uint8_t *rom){ describe_from(w, 0xed, 0x7a70, 0x77a0); mg_c3_description_chosen(w, rom); }
void mg_c3_description_blitz(uint8_t *w, const uint8_t *rom){ describe_from(w, 0xcf, 0xffae, 0xfd00); mg_c3_description_chosen(w, rom); }
void mg_c3_description_bushido(uint8_t *w, const uint8_t *rom){ describe_from(w, 0xcf, 0xff9e, 0xfc00); mg_c3_description_chosen(w, rom); }

/* ---- listas que rolam ---- */
/* Endereco no mapa 0 da linha `row` e coluna `col`. */
uint16_t mg_c3_list_place(uint8_t *w, uint8_t row, uint16_t col){
    unsigned at = (row | (unsigned)w[0] << 8) << 6;
    wr16(w + 0xe7, at);
    return (uint16_t)(0x3849 + rd16(w + 0xe7) + 2u * col);
}
static void text_at(uint8_t *w, unsigned at){ wr16(w + 0x9e89, at); }
/* Primeira linha ($E6) e primeira casa ($E5) que aparecem. */
void mg_c3_list_top(uint8_t *w){ w[0xe6] = (uint8_t)(w[0x49] << 1) & 0x1f; w[0xe5] = (uint8_t)(w[0x4a] * w[0x5b]); }
static void row_next(uint8_t *w, unsigned step){ w[0xe6] = (uint8_t)(w[0xe6] + step) & 0x1f; }
/* Nome fixo de $EB letras tirado da tabela em $EF. */
void mg_c3_list_name(uint8_t *w, const uint8_t *rom, uint8_t n){
    unsigned size = w[0xeb], at = rd16(w + 0xef) + ((unsigned)((int)n * (int8_t)size) & 0xffffu), i;
    build_at(0x9e8b);
    for(i = 0; i < rd16(w + 0xeb); i++) put(w, peek(w, rom, w[0xf1], at + i));
    put(w, 0);
}
static void names_from(uint8_t *w, unsigned size, uint8_t bank, unsigned at){ wr16(w + 0xeb, size); wr16(w + 0xef, at); w[0xf1] = bank; }
static void blank(uint8_t *w, const uint8_t *rom, unsigned n){ build_at(0x9e8b); put_n(w, 0xff, n); done(w, rom); }
/* Rolagem suave: a tabela de HDMA desloca as linhas por tres quadros. */
void mg_c3_list_slide(uint8_t *w, const uint8_t *rom){
    unsigned x, i, at = 2u * (w[0x20] + (w[0x42] & 0x80 ? 3u : 0u));
    for(x = 0x12; w[0x9849 + x] != 0x1e; x += 9)
        for(i = 0; i < 3; i++) add16(w + 0x984a + x + 3 * i, rd16(rom + C3(0x815f) + 12 * i + at));
}
unsigned mg_c3_task_list_slide(uint8_t *w, const uint8_t *rom, uint8_t step){
    (void)rom;
    if(step < 4) wr16(w + 0x41, step ? 4 : 0xfffc);
    if(step < 6){ w[0x3649 + w[0x2d]] = 3; w[0x20] = 3; }
    if(w[0x20]){ w[0x46] |= 0x20; return 1; }
    wr16(w + 0x41, 0);
    w[0x46] &= 0xdf;
    return 0;
}
/* Uma linha da lista aberta ($2A). */
void mg_c3_list_row(uint8_t *w, const uint8_t *rom){
    switch(w[0x2a]){
    case 0: mg_c3_item_row(w, rom); break;
    case 1: mg_c3_magic_row(w, rom); break;
    case 2: mg_c3_lore_row(w, rom); break;
    case 3: mg_c3_rage_row(w, rom); break;
    case 4: mg_c3_esper_row(w, rom); break;
    default: mg_c3_equip_row(w, rom); break;
    }
}
void mg_c3_list_back(uint8_t *w, const uint8_t *rom){
    w[0x4a]--;
    w[0x49]--;
    mg_c3_list_top(w);
    mg_c3_list_row(w, rom);
    w[0x3649 + mg_c3_task_add(w, 0, 0x8183)] = 0;
}
void mg_c3_list_ahead(uint8_t *w, const uint8_t *rom){
    w[0xe5] = (uint8_t)((w[0x5a] + w[0x4a]) * w[0x5b]);
    w[0xe6] = (uint8_t)((w[0x49] + w[0x5a]) << 1) & 0x1f;
    w[0x4a]++;
    w[0x49]++;
    mg_c3_list_row(w, rom);
    w[0x3649 + mg_c3_task_add(w, 0, 0x8183)] = 1;
}
/* Direcional numa lista que rola; dos lados tambem muda de linha. */
void mg_c3_list_buttons(uint8_t *w, const uint8_t *rom){
    uint8_t pad = w[0x0b], last;
    if(w[0x20]) return;
    if(pad & 8){
        if(w[0x4e]){ w[0x50]--; w[0x4e]--; }
        else if(w[0x4a]){ w[0x50]--; mg_c3_list_back(w, rom); }
        else return;
        mg_c3_sound_cursor(w);
        return;
    }
    if(pad & 4){
        if((uint8_t)(w[0x54] - 1) == w[0x4e]){
            if(w[0x4a] == w[0x5c]) return;
            w[0x50]++;
            mg_c3_list_ahead(w, rom);
            mg_c3_sound_cursor(w);
            return;
        }
        w[0x50]++;
        w[0x4e]++;
        mg_c3_sound_cursor(w);
    }
    pad = w[0x0b];
    last = (uint8_t)(w[0x53] - 1);
    if(pad & 2){
        if(w[0x4d]){ w[0x4d]--; w[0x4f]--; }
        else if(w[0x4e]){ w[0x4e]--; w[0x50]--; w[0x4d] = w[0x4f] = last; }
        else if(w[0x4a]){ mg_c3_list_back(w, rom); w[0x4d] = w[0x4f] = (uint8_t)(w[0x53] - 1); w[0x50]--; }
        else return;
        mg_c3_sound_cursor(w);
    } else if(pad & 1){
        if(last != w[0x4d]){ w[0x4d]++; w[0x4f]++; }
        else if((uint8_t)(w[0x54] - 1) != w[0x4e]){ w[0x4d] = w[0x4f] = 0; w[0x4e]++; w[0x50]++; }
        else if(w[0x4a] != w[0x5c]){ mg_c3_list_ahead(w, rom); w[0x4d] = w[0x4f] = 0; w[0x50]++; }
        else return;
        mg_c3_sound_cursor(w);
    }
}
void mg_c3_list_move(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_list_buttons(w, rom); mg_c3_cursor_place_scroll(w, rom, grid); }
/* Tabela de HDMA que rola a lista: comeco fixo, uma faixa por bloco e o fim. */
static void slide_table(uint8_t *w, const uint8_t *from, unsigned end, unsigned size){
    unsigned x, down = (uint8_t)(w[0x49] << 4);
    memcpy(w + 0x9849, from, size);
    for(x = 0x12; x < end; x += 3) add16(w + 0x984a + x, down);
}
void mg_c3_item_slide_table(uint8_t *w, const uint8_t *rom){ slide_table(w, rom + C3(0x7ee7), 0x6c, 0x70); }
void mg_c3_skill_slide_table(uint8_t *w, const uint8_t *rom){ slide_table(w, rom + C3(0x4e7f), 0x5a, 0x5e); }
void mg_c3_equip_slide_table(uint8_t *w, const uint8_t *rom){ slide_table(w, rom + C3(0x9571), 0x63, 0x67); }
static void hdma(unsigned channel, uint8_t reg, unsigned table, uint8_t bank){
    unsigned at = 0x4300 + 16 * channel;
    mg_hw_out((uint16_t)at, 2);
    mg_hw_out((uint16_t)(at + 1), reg);
    mg_hw_out16((uint16_t)(at + 2), table);
    mg_hw_out((uint16_t)(at + 4), bank);
    mg_hw_out((uint16_t)(at + 7), bank);
}
static void list_hdma(uint8_t *w, const uint8_t *rom, unsigned bars, unsigned columns, unsigned copy, void (*table)(uint8_t *, const uint8_t *)){
    hdma(5, 0x12, bars, 0xc3);
    w[0x43] |= 0x20;
    table(w, rom);
    memcpy(w + copy, rom + C3(columns), 13);
    hdma(6, 0x0d, copy, 0x7e);
    hdma(7, 0x0e, 0x9849, 0x7e);
    w[0x43] |= 0xc0;
}
void mg_c3_item_hdma(uint8_t *w, const uint8_t *rom){ list_hdma(w, rom, 0x7f57, 0x7eda, 0x9a09, mg_c3_item_slide_table); }
void mg_c3_skill_hdma(uint8_t *w, const uint8_t *rom){ list_hdma(w, rom, 0x4e26, 0x4e72, 0x9a09, mg_c3_skill_slide_table); }
void mg_c3_equip_hdma(uint8_t *w, const uint8_t *rom){ list_hdma(w, rom, 0x95d8, 0x9564, 0x9bc9, mg_c3_equip_slide_table); }
/* So as faixas do mapa 1, para o resumo de equipamento do grupo. */
void mg_c3_party_gear_hdma(uint8_t *w){ hdma(5, 0x0e, 0x95d8, 0xc3); w[0x43] |= 0x20; }
/* Ficha de Status: so a rolagem por faixas. */
void mg_c3_status_hdma(uint8_t *w){ hdma(5, 0x12, 0x622a, 0xc3); w[0x43] |= 0x20; }
/* L e R andam uma pagina inteira; 1 = ja tratou o botao. */
unsigned mg_c3_list_page(uint8_t *w, const uint8_t *rom){
    uint8_t n;
    if(w[0x20]) return 0;
    if(w[0x0a] & 0x10){
        if(w[0x4a] == w[0x5c]){ w[0x4e] = (uint8_t)(w[0x54] - 1); w[0x50] = (uint8_t)(w[0x4e] + w[0x4a]); return 1; }
        n = (uint8_t)(w[0x5c] - w[0x4a]);
        if(n >= w[0x5a]) n = w[0x5a];
        w[0xe0] = n;
    } else if(w[0x0a] & 0x20){
        if(!w[0x4a]){ w[0x50] = w[0x4e] = 0; return 1; }
        n = w[0x4a] >= w[0x5a] ? w[0x5a] : w[0x4a];
        w[0xe0] = n;
        n = (uint8_t)-n;
    } else return 0;
    w[0x4a] = (uint8_t)(w[0x4a] + n);
    w[0x50] = (uint8_t)(w[0x50] + n);
    mg_c3_sound_cursor(w);
    mg_c3_list_redraw(w, rom);
    return 1;
}
void mg_c3_list_redraw(uint8_t *w, const uint8_t *rom){
    switch(w[0x2a]){
    case 0: mg_c3_item_slide_table(w, rom); mg_c3_item_rows(w, rom); return;
    case 5: mg_c3_equip_slide_table(w, rom); mg_c3_equip_rows(w, rom); return;
    default: break;
    }
    mg_c3_skill_slide_table(w, rom);
    switch(w[0x2a]){
    case 1: mg_c3_magic_rows(w, rom); break;
    case 2: mg_c3_lore_rows(w, rom); break;
    case 3: mg_c3_rage_rows(w, rom); break;
    default: mg_c3_esper_rows(w, rom); break;
    }
}
/* Barra ao lado da lista: quanto anda por linha e onde comeca. */

/* ---- tela Item ---- */
uint8_t mg_c3_item_held(const uint8_t *w){ return w[0x1869 + w[0x28]]; }
static const uint8_t *item_data(const uint8_t *rom, uint8_t item){ return rom + ITEM_DATA + 30u * item; }
/* Apaga o que nao da para usar aqui. */
void mg_c3_item_color(uint8_t *w, const uint8_t *rom, uint8_t at){
    uint8_t item = w[0x1869 + at], can;
    const uint8_t *d = item_data(rom, item);
    if(w[0x200] == 3 || w[0x200] == 7) can = 1;                            /* loja e coliseu mostram tudo */
    else switch(item){
    case 0xef: can = 0; break;
    case 0xff: can = 1; break;
    case 0xf6: case 0xf7: can = w[0x201] & 0x80; break;                    /* so onde se pode salvar */
    case 0xfd: can = w[0x201] & 2; break;
    default: can = (d[0] & 7) == 6 && (d[0] & 0x40); break;
    }
    w[0x29] = can ? LIT : DIM;
}
/* Nome do item na escrita em andamento, com o sinal que separa a quantidade. */
void mg_c3_item_letters(uint8_t *w, const uint8_t *rom, uint8_t item){
    unsigned i;
    for(i = 0; i < 13; i++) put(w, rom[0x12b300u + 13u * item + i]);
    put(w, 0xc1);
    put(w, 0);
}
void mg_c3_item_name(uint8_t *w, const uint8_t *rom, uint8_t at){
    uint8_t item = w[0x1869 + at];
    build_at(0x9e8b);
    if(item == 0xff){ put_n(w, 0xff, 16); put(w, 0); return; }
    mg_c3_item_letters(w, rom, item);
}
/* Palavra que diz o tipo do item, ao lado do nome. */
void mg_c3_item_kind(uint8_t *w, const uint8_t *rom){
    uint8_t icon = w[0x9e8b], k;
    unsigned i, sum;
    add16(w + 0x9e89, 0x24);
    build_at(0x9e8b);
    if(icon == 0xff) put_n(w, 0xff, 7);
    else {
        k = (uint8_t)(icon - 0xd8);
        w[0xe0] = k;
        w[0xe2] = (uint8_t)(k << 2);
        sum = (uint8_t)(k << 1) + w[0xe2];
        sum = (uint8_t)((uint8_t)sum + k + (sum >> 8));
        for(i = 0; i < 7; i++) put(w, rom[0x126f00u + sum + i]);
    }
    done(w, rom);
}
void mg_c3_item_row(uint8_t *w, const uint8_t *rom){
    uint8_t at = w[0xe5];
    mg_c3_item_color(w, rom, at);
    mg_c3_number3(w, rom, w[0x1969 + at]);
    mg_c3_put_digits(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), 0x11), 1, 3);
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), 3));
    mg_c3_item_name(w, rom, w[0xe5]);
    mg_c3_text_ready(w, rom);
    mg_c3_item_kind(w, rom);
}
void mg_c3_item_rows(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_list_top(w);
    for(i = 0; i < 10; i++){ mg_c3_item_row(w, rom); w[0xe5]++; row_next(w, 2); }
}
void mg_c3_items_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_item_rows(w, rom); }
/* Quantas linhas estao em uso, no alto da tela. */
void mg_c3_items_count(uint8_t *w){
    unsigned i, n = 0;
    for(i = 0; i < 256; i++) n += w[0x1869 + i] != 0xff;
    w[0x64] = (uint8_t)n;
}
void mg_c3_rares_count(uint8_t *w){ unsigned i = 0; while(!(w[0x9d89 + i] & 0x80)) i++; w[0x64] = (uint8_t)i; }
void mg_c3_count_draw(uint8_t *w, const uint8_t *rom){ mg_c3_number3(w, rom, w[0x64]); mg_c3_put_digits(w, 0x7abf, 0, 3); }
void mg_c3_count_clear(uint8_t *w, const uint8_t *rom){ mg_c3_text(w, rom, 0x8e4a); }
void mg_c3_item_describe(uint8_t *w, const uint8_t *rom){
    mg_c3_description_item_from(w);
    mg_c3_description(w, rom, w[0x1869 + w[0x4b]]);
    mg_c3_items_count(w);
    w[0x29] = LIT;
    mg_c3_count_draw(w, rom);
}
void mg_c3_rare_describe(uint8_t *w, const uint8_t *rom){
    describe_from(w, 0xce, 0xfb60, 0xfcb0);
    mg_c3_description_chosen(w, rom);
    mg_c3_rares_count(w);
    w[0x29] = LIT;
    mg_c3_count_draw(w, rom);
}
void mg_c3_item_move(uint8_t *w, const uint8_t *rom){ mg_c3_list_move(w, rom, 0x7d30); }
void mg_c3_item_options_move(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_move(w, rom, 0x7d9d); memcpy(w + 0x234, w + 0x4d, 2); }
void mg_c3_item_screen(uint8_t *w, const uint8_t *rom){
    static const uint16_t window[6] = {0x7e23, 0x7e27, 0x7e17, 0x7e13, 0x7e1b, 0x7e1f};
    unsigned i;
    mg_hw_out(0x2107, 1);
    for(i = 0; i < 6; i++) mg_c3_window(w, rom, window[i]);
    mg_c3_screen_send(0x1000, 0x5849);
    for(i = 0; i < 4; i++) mg_c3_map_clear(w, (uint16_t)(0x4000 + 0x800 * i));
    text(w, rom, GREEN, 0x8d16);
    texts(w, rom, LIT, 0x8d10, 6);
    mg_c3_description_tiles(w, 0x7849, 0x184);
    mg_c3_glyphs_rare(w, rom);
    mg_c3_map_clear(w, 0x0800);
    mg_c3_items_draw(w, rom);
    mg_c3_item_describe(w, rom);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x0400, 0x4049);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_screen_send(0x4800, 0x8849);
}
/* Lista de itens raros: um bit para cada em $1EBA. */
static void bits_list(uint8_t *w, const uint8_t *bits, unsigned bytes){
    unsigned i;
    for(i = 0; i < 8 * bytes; i++) put(w, bits[i >> 3] >> (i & 7) & 1 ? (uint8_t)i : 0xff);
    w[0xe0] = (uint8_t)i;
}
void mg_c3_rares_list(uint8_t *w){
    unsigned i;
    build_at(0x9d89);
    put_n(w, 0xff, 20);
    build_at(0x9d89);
    memcpy(w + 0xef, w + 0x1eba, 3);
    w[0xf2] = 0;                                                           /* o quarto byte e lido e desprezado */
    for(i = 0; i < 32; i++) if(w[0xef + (i >> 3)] >> (i & 7) & 1) put(w, (uint8_t)i);
    w[0xe0] = 32;
    w[0xe1] = 0;
}
void mg_c3_rare_names_from(uint8_t *w){ names_from(w, 13, 0xce, 0xfba0); }
void mg_c3_rare_name(uint8_t *w, const uint8_t *rom, uint16_t col){
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), col));
    if(w[0x9d89 + w[0xe5]] == 0xff) return;
    mg_c3_list_name(w, rom, w[0x9d89 + w[0xe5]]);
    mg_c3_text_ready(w, rom);
}
void mg_c3_rare_row(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    mg_c3_rare_names_from(w); mg_c3_rare_name(w, rom, 3); w[0xe5]++;
    mg_c3_rare_names_from(w); mg_c3_rare_name(w, rom, 0x11); w[0xe5]++;
}
void mg_c3_rare_rows(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_list_top(w);
    w[0xe5] = 0;
    for(i = 0; i < 10; i++){ mg_c3_rare_row(w, rom); row_next(w, 2); }
}
void mg_c3_rares_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_rares_list(w); mg_c3_rare_rows(w, rom); }

/* ---- detalhes de um equipamento, abertos na tela Item ---- */
/* O dedo ao lado do detalhe. */
void mg_c3_detail_arrow_add(uint8_t *w){ uint8_t x; w[0x99] = 1; x = mg_c3_task_add(w, 1, 0x7a19); wr16(w + 0x344a + x, 0x80); }
void mg_c3_detail_start(uint8_t *w){ w[0x46] &= 0x3f; w[0x45] |= 0x10; }
/* Encaixa depois do nome as palavras "can be used by". */
void mg_c3_detail_title(uint8_t *w, const uint8_t *rom){
    unsigned x = 1;
    while(x < 13 && w[0x9e8b + x] != 0xff) x++;
    memcpy(w + 0x9e8b + x, rom + C3(0x8d34), 17);
}
/* Nomes de quem ja entrou no jogo e pode usar o item (lista em 9D89). */
void mg_c3_detail_people(uint8_t *w, const uint8_t *rom){
    unsigned x, i, sheet;
    uint8_t who;
    build_at(0x9e09);
    for(x = 0; x < 16 && !((who = w[0x9d89 + x]) & 0x80); x++){
        w[0xe5] = who;
        wr16(w + 0xe7, 0);
        wr16(w + 0xf3, x);
        for(i = 0, sheet = 0; i < 16; i++, sheet += 0x25){
            if(who == w[0x1600 + sheet]){
                if(rd16(w + 0x1edc) & rd16(rom + C3(0x9c67) + 2 * i)) put(w, w[0xe7]);
                break;
            }
            w[0xe7]++;
        }
    }
    put(w, 0xff);
    for(x = 0; x < 14 && !((who = w[0x9e09 + x]) & 0x80); x++){
        memcpy(w + 0x67, rom + C3(0x6969) + 2u * who, 2);
        mg_c3_name(w, rom, (uint16_t)rd16(rom + C3(0x8653) + 2 * x));
    }
}
static void built_from_e8b(uint8_t *w, const uint8_t *rom){ mg_c3_text_ready(w, rom); }
/* Bonus de um atributo: -7 a +7. */
void mg_c3_detail_bonus(uint8_t *w, const uint8_t *rom, uint8_t at){ memcpy(w + 0x9e8b, rom + C3(0x8880) + at, 2); built_from_e8b(w, rom); }
void mg_c3_detail_dodge(uint8_t *w, const uint8_t *rom, uint8_t at){ memcpy(w + 0x9e8b, rom + C3(0x8854) + at, 3); built_from_e8b(w, rom); }
/* Esquiva fisica (metade baixa) e magica (metade alta). */
void mg_c3_detail_dodges(uint8_t *w, const uint8_t *rom, uint8_t dodge){
    text_at(w, 0x8743);
    mg_c3_detail_dodge(w, rom, (uint8_t)((dodge & 15) << 2));
    text_at(w, 0x8843);
    mg_c3_detail_dodge(w, rom, (dodge & 0xf0) >> 2);
}
/* Elementos marcados em `bits`, do bit alto para o baixo, em AA8D. */
void mg_c3_elements(uint8_t *w, uint8_t bits){
    unsigned i;
    build_at(0xaa8d);
    for(i = 0; i < 8; i++) if(bits & 0x80 >> i) put(w, (uint8_t)i);
    w[0xe0] = 8;
    put(w, 0xff);
}
/* Um simbolo de quatro blocos seguidos. */
void mg_c3_element_icon(uint8_t *w){
    unsigned to = rd16(w + 0xeb), tile = rd16(w + 0xe0);
    wr16(w + to, tile);
    wr16(w + to + 0x40, tile + 1);
    wr16(w + to + 2, tile + 2);
    wr16(w + to + 0x42, tile + 3);
    wr16(w + 0xe0, tile + 3);
}
void mg_c3_element_icons(uint8_t *w, const uint8_t *rom, uint16_t at){
    unsigned i;
    wr16(w + 0xeb, at);
    w[0xed] = 0x7e;
    for(i = 0; i < 6 && !(w[0xaa8d + i] & 0x80); i++){
        memcpy(w + 0xe0, rom + C3(0x8927) + 2u * w[0xaa8d + i], 2);
        mg_c3_element_icon(w);
        add16(w + 0xeb, 4);
    }
}
static void element_line(uint8_t *w, const uint8_t *rom, uint8_t bits, uint16_t at){ mg_c3_elements(w, bits); mg_c3_element_icons(w, rom, at); }
void mg_c3_detail_attack_elements(uint8_t *w, const uint8_t *rom, uint8_t item){ element_line(w, rom, item_data(rom, item)[0x0f], 0x7bcd); }
void mg_c3_detail_armor_elements(uint8_t *w, const uint8_t *rom, uint8_t item){
    const uint8_t *d = item_data(rom, item);
    element_line(w, rom, d[0x16], 0x7be9);
    element_line(w, rom, d[0x17], 0x7ccd);
    element_line(w, rom, d[0x18], 0x7ce9);
}
/* Forca da arma; as de efeito secreto mostram "???". */
void mg_c3_detail_power(uint8_t *w, const uint8_t *rom){
    uint8_t item = w[0x1869 + w[0x4b]];
    if(item == 0x1c || item == 0x16 || item == 0x51 || item == 0x52){ mg_c3_text(w, rom, 0x8d71); return; }
    mg_c3_number3(w, rom, item_data(rom, item)[0x14]);
    mg_c3_put_digits(w, 0x8643, 0, 3);
}
/* Magia que o equipamento ensina e a velocidade: texto em 9E89 com $E0 vezes e magia $E1. */
void mg_c3_teach_text(uint8_t *w, const uint8_t *rom){
    names_from(w, 7, 0xe6, 0xf567);
    if(w[0xe1] == 0xff){ blank(w, rom, 15); return; }
    mg_c3_list_name(w, rom, w[0xe1]);
    build_at(0x9e92);
    put(w, 0xc1); put_n(w, 0xff, 2); put(w, 0xd7);
    mg_c3_number3(w, rom, w[0xe0]);
    put(w, w[0xf8]); put(w, w[0xf9]);
    done(w, rom);
}
void mg_c3_detail_teach(uint8_t *w, const uint8_t *rom, uint8_t item){
    const uint8_t *d = item_data(rom, item);
    w[0x29] = LIT;
    if(!d[3]) return;
    w[0xe0] = d[3];
    w[0xe1] = d[4];
    text_at(w, 0x832f);
    mg_c3_teach_text(w, rom);
}
void mg_c3_detail_draw(uint8_t *w, const uint8_t *rom){
    uint8_t item = w[0x1869 + w[0x4b]];
    const uint8_t *d = item_data(rom, item);
    unsigned i;
    mg_c3_map_clear(w, 0x4800);
    texts(w, rom, GREEN, 0x8d45, 0x1c);
    texts(w, rom, GREEN, 0x8d61, 8);
    w[0x29] = LIT;
    w[0x9e8d] = w[0x9e8e] = 0;
    for(i = 0; i < 4; i++){                                                /* Vigor, Speed, Stamina, Mag.Pwr */
        uint8_t v = d[0x10 + (i >> 1)];
        text_at(w, 0x8445 + 0x80 * i);
        mg_c3_detail_bonus(w, rom, (uint8_t)((i & 1 ? v >> 4 : v & 15) << 1));
    }
    if((d[0] & 7) != 1){
        mg_c3_number3(w, rom, d[0x14]);
        mg_c3_put_digits(w, 0x86c3, 0, 3);
        mg_c3_number3(w, rom, d[0x15]);
        mg_c3_put_digits(w, 0x87c3, 0, 3);
        mg_c3_detail_dodges(w, rom, d[0x1a]);
        mg_c3_detail_attack_elements(w, rom, item);
        mg_c3_detail_armor_elements(w, rom, item);
        texts(w, rom, GREEN, 0x8d69, 8);
        mg_c3_detail_teach(w, rom, item);
        return;
    }
    mg_c3_detail_power(w, rom);
    mg_c3_detail_dodges(w, rom, d[0x1a]);
    text(w, rom, GREEN, 0x8e1d);
    mg_c3_detail_attack_elements(w, rom, item);
    w[0x29] = LIT;
    for(i = 0; i < 3; i++){                                                /* SwdTech, Runic, 2-hand */
        static const uint8_t bit[3] = {0x80, 0x40, 0x02};
        static const uint16_t words[3] = {0x8e30, 0x8e38, 0x8e26};
        if(d[0x13] & bit[i]) mg_c3_text(w, rom, words[i]);
    }
}
/* Botao A sobre um item ja escolhido: usa, abre o grupo ou mostra o detalhe. */
void mg_c3_item_choose(uint8_t *w, const uint8_t *rom){
    uint8_t item, use = 0;
    const uint8_t *d;
    unsigned i;
    w[0x28] = w[0x4b];
    item = mg_c3_item_held(w);
    d = item_data(rom, item);
    if(item == 0xff || item == 0xef) goto nothing;
    if((d[0] & 7) != 6){
        build_at(0x9d89);
        if(!(d[0] & 7)) goto nothing;
        for(i = 0; i < 14; i++) if(rd16(d + 1) >> i & 1) put(w, (uint8_t)i);
        w[0xe0] = 14;
        put(w, 0xff);
        wr16(w + 0x9a10, 0xe0);
        text_at(w, 0x7d8d);
        w[0x45] &= 0xfb;
        mg_c3_detail_start(w);
        mg_c3_detail_arrow_add(w);
        mg_c3_item_name(w, rom, w[0x4b]);
        mg_c3_detail_title(w, rom);
        w[0x29] = GREEN;
        mg_c3_text_ready(w, rom);
        w[0x29] = LIT;
        mg_c3_detail_people(w, rom);
        mg_c3_detail_draw(w, rom);
        mg_c3_queue_main(w, 0x4000, 0x7849, 0x1000);
        mg_c3_queue_second_none(w);
        w[0x26] = 0x64;
        return;
    }
    if(!(d[0] & 0x40)) goto nothing;
    if(item == 0xf7 || item == 0xf6 || item == 0xfd) w[0xe6] = item;
    if(item == 0xf7){ if(!(w[0x201] & 0x80)) goto nothing; use = 2; }
    if(item == 0xfd){ if(!(w[0x201] & 2)) goto nothing; use = 3; }
    if(item == 0xf6 && !(w[0x201] & 0x80)) goto nothing;
    if(use){                                                               /* Tent e Warp Stone fecham o menu */
        w[0x205] = use;
        mg_c3_item_spend(w, item);
        leave_to(w, 0xff);
        return;
    }
    memcpy(w + 0x8e, w + 0x4f, 2);
    w[0x90] = w[0x4a];
    leave_to(w, 0x6f);
    return;
nothing:
    w[0x26] = 8;
}
/* Tira um do inventario. */
void mg_c3_item_spend(uint8_t *w, uint8_t item){
    unsigned i;
    w[0xe0] = item;
    for(i = 0; i < 256 && w[0x1869 + i] != item; i++){}
    if(i == 256) return;
    if(w[0x1969 + i] == 1){ w[0x1969 + i] = 0; w[0x1869 + i] = 0xff; }
    else w[0x1969 + i]--;
}

/* ---- item usado em alguem ---- */
void mg_c3_item_target_count(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    mg_c3_number3(w, rom, w[0x1969 + w[0x28]]);
    mg_c3_put_digits(w, 0x7a93, 1, 3);
    mg_c3_text_ready(w, rom);
}
void mg_c3_item_target_text(uint8_t *w, const uint8_t *rom){
    text(w, rom, LIT, 0x8e41);
    text_at(w, 0x790b);
    mg_c3_item_name(w, rom, w[0x4b]);
    w[0x9e98] = 0;
    mg_c3_text_ready(w, rom);
    mg_c3_item_target_count(w, rom);
}
static void target_windows(uint8_t *w, const uint8_t *rom, uint16_t first){
    unsigned i;
    mg_c3_map_clear(w, 0x2000);
    for(i = 0; i < 3; i++) mg_c3_window(w, rom, (uint16_t)(first + 4 * i));
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0x0800);
    wr16(w + 0x35, 0xffc0);
    w[0x45] |= 2;
    mg_c3_member_boxes_clean(w, rom);
}
void mg_c3_item_target_draw(uint8_t *w, const uint8_t *rom){ target_windows(w, rom, 0x8a3b); mg_c3_item_target_text(w, rom); mg_c3_main_send(); }
/* O item escolhido faria efeito nesta ficha? */
unsigned mg_c3_item_helps(uint8_t *w, uint16_t sheet){
    uint8_t s = w[sheet + 0x14], item = mg_c3_item_held(w);
    if(s & 0x80) return item == 0xf0;                                      /* Fenix Down */
    switch(item){
    case 0xfe: case 0xe8: case 0xe9: case 0xea: return !(s & 0xc2) && !mg_c3_clamp_hp(w, sheet);
    case 0xeb: case 0xec: case 0xed: return !(s & 0xc2) && !mg_c3_clamp_mp(w, sheet);
    case 0xee: return !(s & 0xc2) && (!mg_c3_clamp_hp(w, sheet) || !mg_c3_clamp_mp(w, sheet));
    case 0xf1: return (s & 0x02) != 0;
    case 0xf2: return (s & 0x04) != 0;
    case 0xf3: return (s & 0x01) != 0;
    case 0xf4: return (s & 0x40) != 0;
    case 0xf5: return (s & 0x65) != 0;
    case 0xf6: return (s & 0xf7) || (w[sheet + 0x15] & 0x80) || !mg_c3_clamp_hp(w, sheet) || !mg_c3_clamp_mp(w, sheet);
    case 0xf8: return (s & 0x20) != 0;
    default: return 0;
    }
}
/* $B2 dezesseis avos do maximo que esta em $F3. */
void mg_c3_item_share(uint8_t *w){
    uint32_t v = (uint32_t)((int16_t)rd16(w + 0xf3) * (int8_t)w[0xb2]) & 0xffffffu;
    wr16(w + 0xe9, v >> 4);
    wr16(w + 0xeb, v >> 20);
}
static void item_points(uint8_t *w, unsigned now, unsigned most, unsigned part, void (*cap)(uint8_t *)){
    unsigned add = rd16(w + 0xb2);
    if(part){
        memcpy(w + 0xf3, w + most, 2);
        mg_c3_points_bonus(w);
        cap(w);
        mg_c3_item_share(w);
        add = rd16(w + 0xe9);
    }
    add16(w + now, add);
}
/* Cura de PV e PM do item: valor fixo ou parte do maximo. */
void mg_c3_item_heal(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    uint8_t item = mg_c3_item_held(w);
    const uint8_t *d = item_data(rom, item);
    unsigned part = d[0x13] & 0x80;
    wr16(w + 0xb0, 30u * item);
    wr16(w + 0xb2, d[0x14]);
    if(d[0x13] & 8){ item_points(w, sheet + 9u, sheet + 0x0bu, part, mg_c3_cap_hp); mg_c3_clamp_hp(w, sheet); }
    if(d[0x13] & 16){ item_points(w, sheet + 13u, sheet + 0x0fu, part, mg_c3_cap_mp); mg_c3_clamp_mp(w, sheet); }
}
void mg_c3_item_apply(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    w[0xf8] = w[sheet + 0x14];
    w[0xfb] = w[sheet + 0x15];
    mg_c2_menu_effect(w, rom, 2, mg_c3_item_held(w));
    w[sheet + 0x14] = w[0xfc];
    w[sheet + 0x15] = w[0xff];
    mg_c3_item_heal(w, rom, sheet);
}
static void item_target_leave(uint8_t *w){ w[0x45] &= 0xbd; leave_to(w, 0x77); }
void mg_c3_item_use(uint8_t *w, const uint8_t *rom){
    uint16_t sheet = mg_c3_target_sheet(w);
    if(!mg_c3_item_helps(w, sheet)){ refuse(w); return; }
    mg_c3_sound_play(w, 0xc5);
    mg_c3_item_apply(w, rom, sheet);
    mg_c3_item_spend(w, mg_c3_item_held(w));
    mg_c3_item_target_count(w, rom);
    mg_c3_party_refresh(w, rom);
    if(!w[0x1969 + w[0x28]]) item_target_leave(w);
}

/* ---- tela Skills ---- */
/* Nome, estados, numeros e comandos de quem abriu a tela. */
void mg_c3_skill_member(uint8_t *w, const uint8_t *rom){
    sheet_first(w);
    mg_c3_status_icons(w, rom, 0x42dd, 0x4f50);
    mg_c3_text(w, rom, 0x5cd1);
    mg_c3_text(w, rom, 0x5cd5);
    mg_c3_member_numbers(w, rom, 0x4f12);
    mg_c3_esper_name_lit(w, rom);
}
void mg_c3_skill_labels(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x0800);
    texts(w, rom, BLUE, 0x5c81, 6);
    mg_c3_skill_member(w, rom);
}
void mg_c3_skill_screen(uint8_t *w, const uint8_t *rom){
    static const uint16_t window[9] = {0x4da4, 0x4da0, 0x4da8, 0x4d9c, 0x4d98, 0x4db0, 0x4dac, 0x4db8, 0x4db4};
    static const uint16_t words[7] = {0x5c48, 0x5c51, 0x5c59, 0x5c63, 0x5c6b, 0x5c72, 0x5c79};
    unsigned i;
    w[0x9e] = 0;
    mg_c3_queue_second_none(w);
    mg_hw_out(0x2107, 1);
    mg_c3_map_clear(w, 0x2000);
    mg_c3_map_clear(w, 0x2800);
    for(i = 0; i < 9; i++) mg_c3_window(w, rom, window[i]);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_skill_labels(w, rom);
    mg_c3_screen_send(0, 0x3849);
    for(i = 0; i < 3; i++) mg_c3_map_clear(w, (uint16_t)(0x4000 + 0x800 * i));
    mg_c3_description_tiles(w, 0x8049, 0x84);
    mg_c3_skills_known(w, rom);
    for(i = 0; i < 7; i++) text(w, rom, w[0x79 + i], words[i]);
    mg_c3_screen_send(0x4000, 0x7849);
}
void mg_c3_skill_cursor_place(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_place(w, rom, 0x4b74); memcpy(w + 0x236 + 2 * w[0x28], w + 0x4d, 2); }
void mg_c3_skill_cursor_move(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_buttons(w); mg_c3_skill_cursor_place(w, rom); }
void mg_c3_magic_cursor_place(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_place_scroll(w, rom, 0x4bae);
    memcpy(w + 0x23e + 2 * w[0x28], w + 0x4f, 2);
    w[0x246 + w[0x28]] = w[0x4a];
}
void mg_c3_magic_cursor_move(uint8_t *w, const uint8_t *rom){ mg_c3_list_buttons(w, rom); mg_c3_magic_cursor_place(w, rom); }

/* Magias aprendidas: 54 bytes por pessoa; FF = sabe, 1 a 99 = quanto ja aprendeu. */
static uint8_t knows(const uint8_t *w, uint8_t who, unsigned at){ return w[0x1a6e + 54u * who + at]; }
uint8_t mg_c3_spell_known(uint8_t *w, uint8_t spell){
    uint8_t who = w[mg_c3_caster_sheet(w)], i;
    w[0xe0] = spell;
    if(who != 12) return knows(w, who, spell + (who > 12));                /* acima de 12 o original erra uma casa */
    for(i = 0; i < 4; i++){                                                /* Gogo usa o que os outros tres sabem */
        unsigned sheet = slot_sheet(w, i);
        w[0xe1] = i;
        if(i != w[0x28] && sheet && w[sheet] < 12 && knows(w, w[sheet], spell) == 0xff) return 0xff;
    }
    w[0xe1] = 4;
    return 0;
}
uint8_t mg_c3_spell_here(const uint8_t *w){ return w[0x9d89 + w[0xe5]]; }
/* Cor da linha e, em 9E09, se da para usar a magia agora. */
void mg_c3_spell_dim(uint8_t *w){ w[0x29] = w[0x9e09 + w[0xe5]] = DIM; }
void mg_c3_spell_payable(uint8_t *w, uint16_t cost){
    unsigned sheet = mg_c3_caster_sheet(w);
    wr16(w + 0xe2, cost);
    if(!(w[sheet + 0x14] & 0x20) || mg_c3_spell_here(w) == 0x23){          /* imp so usa Imp */
        memcpy(w + 0xe0, w + sheet + 13, 2);
        if(cost <= rd16(w + 0xe0)){ w[0x29] = w[0x9e09 + w[0xe5]] = LIT; return; }
    }
    mg_c3_spell_dim(w);
}
void mg_c3_spell_color(uint8_t *w, const uint8_t *rom, uint8_t spell){
    unsigned bit = spell == 0x2a ? 2 : spell == 0x12 ? 1 : 0;              /* Warp e Quick dependem do lugar */
    if(bit) w[0xe3] = spell;
    if((bit && !(w[0x201] & bit)) || !(rom[SPELL_DATA + 14u * spell + 3] & 1)){ mg_c3_spell_dim(w); return; }
    mg_c3_spell_payable(w, mg_c3_spell_cost(w, rom, mg_c3_spell_here(w)));
}
/* Ordem dos tres grupos de magias pedida em Config. */
static uint8_t magic_block(uint8_t *w, uint8_t first, uint8_t to){
    uint8_t n = first == 0 ? 0x18 : first == 0x2d ? 9 : 0x15;
    wr16(w + 0xe0, 0);
    while(n--) w[0x9d89 + to++] = first++;
    return to;
}
uint16_t mg_c3_magic_block(uint8_t *w, uint8_t first, uint16_t to){ return magic_block(w, first, (uint8_t)to); }
void mg_c3_magic_list(uint8_t *w, const uint8_t *rom){
    unsigned x = (w[0x1d54] & 7u) << 2;
    uint8_t to = 0;
    build_at(0x9d89);
    put_n(w, 0xff, 54);
    for(; rom[C3(0x4f49) + x] != 0xff; x++) to = magic_block(w, rom[C3(0x4f49) + x], to);
}
void mg_c3_magic_names_from(uint8_t *w){ names_from(w, 7, 0xe6, 0xf567); }
static void two_digits(uint8_t *w){ put(w, w[0xf8]); put(w, w[0xf9]); }
/* Uma magia: nome e quanto falta aprender, ou o custo se $9E pede. */
void mg_c3_magic_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    uint8_t spell, known;
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), col));
    spell = mg_c3_spell_here(w);
    if(w[0x9e]){
        mg_c3_spell_color(w, rom, spell);
        if(spell == 0xff || mg_c3_spell_known(w, spell) != 0xff) goto empty;
        mg_c3_list_name(w, rom, spell);
        build_at(0x9e92);
        put(w, 0xff);
        mg_c3_number3(w, rom, mg_c3_spell_cost(w, rom, spell));
        two_digits(w);
        put(w, 0xff);
        done(w, rom);
        return;
    }
    if(spell == 0xff || !mg_c3_spell_known(w, spell)) goto empty;
    mg_c3_list_name(w, rom, spell);
    build_at(0x9e92);
    known = mg_c3_spell_known(w, spell);
    if(known == 0xff){
        w[0x29] = BLUE;
        mg_c3_spell_color(w, rom, spell);
        put_n(w, 0xff, 4);
    } else {
        mg_c3_spell_dim(w);
        w[0x29] = GREEN;
        put(w, 0xc7);
        mg_c3_number3(w, rom, known);
        two_digits(w);
        put(w, 0xcd);
    }
    done(w, rom);
    return;
empty:
    w[0x9d89 + w[0xe5]] = 0xff;
    mg_c3_spell_dim(w);
    blank(w, rom, 11);
}
void mg_c3_magic_row(uint8_t *w, const uint8_t *rom){
    mg_c3_magic_names_from(w); mg_c3_magic_cell(w, rom, 3); w[0xe5]++;
    mg_c3_magic_names_from(w); mg_c3_magic_cell(w, rom, 0x10); w[0xe5]++;
}
/* `rows` linhas da lista, cada uma `step` linhas do mapa abaixo da outra. */
static void rows(uint8_t *w, const uint8_t *rom, unsigned n, unsigned step, void (*row)(uint8_t *, const uint8_t *)){ while(n--){ row(w, rom); row_next(w, step); } }
static void fixed_rows(uint8_t *w, const uint8_t *rom, void (*row)(uint8_t *, const uint8_t *)){
    mg_c3_list_top(w);
    w[0xe6]++;
    w[0xe5] = 0;
    rows(w, rom, 4, 4, row);
}
void mg_c3_magic_rows(uint8_t *w, const uint8_t *rom){ mg_c3_list_top(w); rows(w, rom, 8, 2, mg_c3_magic_row); }
/* Custo em PM da magia escolhida, no alto. */
void mg_c3_magic_cost_draw(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    text_at(w, 0x81bf);
    build_at(0x9e8b);
    mg_c3_number3(w, rom, mg_c3_spell_cost(w, rom, w[0x9d89 + w[0x4b]]));
    two_digits(w);
    done(w, rom);
}
/* Cada lista de Skills: linhas, titulo, retrato e o envio do mapa. */
static void list_end(uint8_t *w, const uint8_t *rom, uint16_t title){
    text(w, rom, GREEN, title);
    mg_c3_member_portrait_add(w, rom);
    mg_c3_queue_main(w, 0x4400, 0x8049, 0x800);
}
void mg_c3_magic_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_magic_list(w, rom); mg_c3_magic_rows(w, rom); list_end(w, rom, 0x5c87); }

void mg_c3_lore_list(uint8_t *w){ build_at(0x9d89); bits_list(w, w + 0x1d29, 3); }
void mg_c3_lore_names_from(uint8_t *w){ names_from(w, 10, 0xe6, 0xf9fd); }
void mg_c3_lore_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), col));
    if(mg_c3_spell_here(w) == 0xff){ blank(w, rom, 14); return; }
    mg_c3_list_name(w, rom, w[0xe5]);
    build_at(0x9e95);
    put(w, 0xc7);
    mg_c3_number3(w, rom, mg_c3_spell_cost(w, rom, (uint8_t)(w[0xe5] + 0x8b)));
    put(w, w[0xf7]);
    two_digits(w);
    done(w, rom);
}
void mg_c3_lore_row(uint8_t *w, const uint8_t *rom){ w[0x29] = LIT; mg_c3_lore_names_from(w); mg_c3_lore_cell(w, rom, 3); w[0xe5]++; }
void mg_c3_lore_rows(uint8_t *w, const uint8_t *rom){ mg_c3_lore_list(w); mg_c3_list_top(w); rows(w, rom, 8, 2, mg_c3_lore_row); }
void mg_c3_lore_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_lore_rows(w, rom); list_end(w, rom, 0x5c91); }

/* Nome de 12 letras (tecnicas e dancas) ou espacos. */
void mg_c3_move_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    text_at(w, mg_c3_list_place(w, w[0xe6], col));
    if(mg_c3_spell_here(w) == 0xff){ blank(w, rom, 12); return; }
    mg_c3_list_name(w, rom, mg_c3_spell_here(w));
    mg_c3_text_ready(w, rom);
}
void mg_c3_bushido_list(uint8_t *w){ build_at(0x9d89); bits_list(w, w + 0x1cf7, 1); }
void mg_c3_bushido_names_from(uint8_t *w){ names_from(w, 12, 0xcf, 0x3c40); }
void mg_c3_bushido_row(uint8_t *w, const uint8_t *rom){
    mg_c3_bushido_names_from(w); mg_c3_move_cell(w, rom, 3); w[0xe5]++;
    mg_c3_bushido_names_from(w); mg_c3_move_cell(w, rom, 0x11); w[0xe5]++;
}
void mg_c3_bushido_rows(uint8_t *w, const uint8_t *rom){ fixed_rows(w, rom, mg_c3_bushido_row); }
void mg_c3_bushido_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_bushido_list(w); w[0x29] = LIT; mg_c3_bushido_rows(w, rom); list_end(w, rom, 0x5cb8); }

void mg_c3_rage_list(uint8_t *w){ build_at(0x9d89); bits_list(w, w + 0x1d2c, 32); }
void mg_c3_rage_names_from(uint8_t *w){ names_from(w, 10, 0xcf, 0xc050); }
void mg_c3_rage_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), col));
    if(mg_c3_spell_here(w) == 0xff){ blank(w, rom, 10); return; }
    mg_c3_list_name(w, rom, w[0xe5]);
    mg_c3_text_ready(w, rom);
}
void mg_c3_rage_row(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    mg_c3_rage_names_from(w); mg_c3_rage_cell(w, rom, 5); w[0xe5]++;
    mg_c3_rage_names_from(w); mg_c3_rage_cell(w, rom, 0x13); w[0xe5]++;
}
void mg_c3_rage_rows(uint8_t *w, const uint8_t *rom){ mg_c3_rage_list(w); mg_c3_list_top(w); rows(w, rom, 9, 2, mg_c3_rage_row); }
void mg_c3_rage_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_rage_rows(w, rom); list_end(w, rom, 0x5c98); }

/* Espers em jogo, na ordem da tabela em D1:F9B5. */
void mg_c3_esper_list(uint8_t *w, const uint8_t *rom){
    unsigned i;
    build_at(0x9ded);
    bits_list(w, w + 0x1a69, 4);
    build_at(0x9d89);
    put_n(w, 0xff, 0x1d);
    build_at(0x9ded);
    for(i = 0; i < 27; i++){
        uint32_t at = mg_hw_wram_tell();
        uint8_t v = w[at];
        mg_hw_wram_seek(at + 1);
        if(!(v & 0x80)) w[0x9d89 + (uint8_t)(rom[0x11f9b5u + v] - 1)] = v;
    }
}
void mg_c3_esper_names_from(uint8_t *w){ names_from(w, 8, 0xe6, 0xf6e1); }
/* Cor do esper: apagado se alguem ja o usa. Devolve a ficha de quem usa (ou 0x250). */
uint16_t mg_c3_esper_color(uint8_t *w, uint8_t esper){
    unsigned x, i;
    w[0xe0] = esper;
    for(i = 0, x = 0; i < 16; i++, x += 0x25) if(w[0x161e + x] == esper){ w[0x29] = DIM; return (uint16_t)x; }
    w[0x29] = LIT;
    return (uint16_t)x;
}
void mg_c3_esper_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    uint8_t esper;
    text_at(w, mg_c3_list_place(w, (uint8_t)(w[0xe6] + 1), col));
    esper = mg_c3_spell_here(w);
    if(esper == 0xff){ blank(w, rom, 12); return; }
    mg_c3_esper_color(w, esper);
    mg_c3_list_name(w, rom, esper);
    esper = mg_c3_spell_cost(w, rom, (uint8_t)(mg_c3_spell_here(w) + 0x36));
    build_at(0x9e93);
    put(w, 0xc7);
    mg_c3_number3(w, rom, esper);
    put(w, w[0xf7]);
    two_digits(w);
    done(w, rom);
}
void mg_c3_esper_row(uint8_t *w, const uint8_t *rom){
    mg_c3_esper_names_from(w); mg_c3_esper_cell(w, rom, 3); w[0xe5]++;
    mg_c3_esper_names_from(w); mg_c3_esper_cell(w, rom, 0x11); w[0xe5]++;
}
void mg_c3_esper_rows(uint8_t *w, const uint8_t *rom){ mg_c3_esper_list(w, rom); mg_c3_list_top(w); rows(w, rom, 8, 2, mg_c3_esper_row); }
void mg_c3_esper_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); w[0x29] = LIT; mg_c3_esper_rows(w, rom); list_end(w, rom, 0x5ca7); }
/* "Fulano ja usa este": nome de quem tem o esper e o aviso. */
void mg_c3_esper_taken(uint8_t *w, const uint8_t *rom, uint16_t who){
    const uint8_t *p = rom + C3(0x5cd9);
    unsigned i;
    w[0x29] = LIT;
    text_at(w, 0x40cd);
    build_at(0x9e8b);
    for(i = 0; i < 6 && w[0x1602 + who + i] != 0xff; i++) put(w, w[0x1602 + who + i]);
    while(*p) put(w, *p++);
    done(w, rom);
}

/* Golpes de Sabin: a sequencia de botoes em pares de blocos. */
void mg_c3_eight_list(uint8_t *w, uint8_t bits){ uint8_t i; build_at(0x9d89); for(i = 0; i < 8; i++) put(w, bits >> i & 1 ? i : 0xff); }
void mg_c3_blitz_list(uint8_t *w){ mg_c3_eight_list(w, w[0x1d28]); }
void mg_c3_dance_list(uint8_t *w){ mg_c3_eight_list(w, w[0x1d4c]); }
void mg_c3_blitz_inputs(uint8_t *w, const uint8_t *rom, uint8_t move){
    unsigned i, x = (uint8_t)(12 * move);
    w[0xe0] = (uint8_t)(move << 3);
    build_at(0x9e8b);
    for(i = 0; i < 10; i++){
        const uint8_t *tile = rom + C3(0x5c1c) + (uint8_t)(rom[0x47a40u + x + i] << 1);
        put(w, tile[0]);
        put(w, tile[1]);
    }
    put_n(w, 0, 2);
}
/* Como text_pointed, mas os blocos ja vem com a cor. */
void mg_c3_tiles_pointed(uint8_t *w){
    unsigned from = rd16(w + 0xe7), to = rd16(w + from), i;
    wr16(w + 0xeb, to);
    wr16(w + 0xe7, from + 2);
    w[0xed] = 0x7e;
    for(i = 0; rd16(w + from + 2 + i); i += 2) memcpy(w + to + i, w + from + 2 + i, 2);
}
void mg_c3_blitz_cell(uint8_t *w, const uint8_t *rom, uint16_t col){
    text_at(w, mg_c3_list_place(w, w[0xe6], col));
    if(mg_c3_spell_here(w) == 0xff){ blank(w, rom, 8); return; }
    mg_c3_blitz_inputs(w, rom, mg_c3_spell_here(w));
    wr16(w + 0xe7, 0x9e89);
    w[0xe9] = 0x7e;
    mg_c3_tiles_pointed(w);
}
void mg_c3_blitz_row(uint8_t *w, const uint8_t *rom){ mg_c3_blitz_cell(w, rom, 4); w[0xe5]++; mg_c3_blitz_cell(w, rom, 0x12); w[0xe5]++; }
void mg_c3_blitz_rows(uint8_t *w, const uint8_t *rom){ mg_c3_blitz_list(w); fixed_rows(w, rom, mg_c3_blitz_row); }
void mg_c3_blitz_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_blitz_rows(w, rom); list_end(w, rom, 0x5cb0); }
void mg_c3_dance_names_from(uint8_t *w){ names_from(w, 12, 0xe6, 0xff9d); }
void mg_c3_dance_row(uint8_t *w, const uint8_t *rom){
    mg_c3_dance_names_from(w); mg_c3_move_cell(w, rom, 3); w[0xe5]++;
    mg_c3_dance_names_from(w); mg_c3_move_cell(w, rom, 0x11); w[0xe5]++;
}
void mg_c3_dance_rows(uint8_t *w, const uint8_t *rom){ mg_c3_dance_list(w); fixed_rows(w, rom, mg_c3_dance_row); }
void mg_c3_dance_draw(uint8_t *w, const uint8_t *rom){ mg_c3_map_clear(w, 0); mg_c3_dance_rows(w, rom); list_end(w, rom, 0x5c9f); }

/* ---- magia sobre o grupo e detalhes de um esper ---- */
void mg_c3_spell_target_text(uint8_t *w, const uint8_t *rom){
    text(w, rom, LIT, 0x5889);
    mg_c3_text(w, rom, 0x588e);
    w[0xe5] = w[0x4b];
    mg_c3_magic_names_from(w);
    text_at(w, 0x790d);
    mg_c3_list_name(w, rom, mg_c3_spell_here(w));
    mg_c3_text_ready(w, rom);
    mg_c3_number3(w, rom, mg_c3_spell_cost(w, rom, mg_c3_spell_here(w)));
    mg_c3_put_digits(w, 0x7a0f, 1, 3);
    mg_c3_text_ready(w, rom);
}
void mg_c3_spell_target_draw(uint8_t *w, const uint8_t *rom){ target_windows(w, rom, 0x583f); mg_c3_spell_target_text(w, rom); mg_c3_main_send(); }
/* O que o esper ensina, em AB8D: esper, cinco magias e o bonus. */
void mg_c3_esper_lessons(uint8_t *w, const uint8_t *rom){
    const uint8_t *d = rom + 0x186e00u + 11u * w[0x9d89 + w[0x4b]];
    unsigned i;
    w[0xab8d] = w[0x99];
    for(i = 1; i < 6; i++) w[0xab8d + i] = d[2 * i - 1];
    w[0xab93] = d[10];
}
void mg_c3_lesson_from(uint8_t *w){
    if(!w[0x4b]) mg_c3_description_esper_from(w);
    else if(w[0x4b] == 6) mg_c3_description_bonus_from(w);
    else mg_c3_description_magic_from(w);
}
void mg_c3_lesson_describe(uint8_t *w, const uint8_t *rom){
    uint8_t n = w[0xab8d + w[0x4b]];
    build_at(0x9ec9);
    if(n == 0xff){ put(w, 0); return; }
    mg_c3_lesson_from(w);
    mg_c3_description(w, rom, n);
}
/* Posicao na segunda pagina: linha `row`, coluna `col`. */
uint16_t mg_c3_lesson_place(uint8_t *w, uint16_t row, uint16_t col){ wr16(w + 0xe7, (unsigned)row << 6); return (uint16_t)(0x4049 + rd16(w + 0xe7) + 2u * col); }
void mg_c3_lesson_rate(uint8_t *w, const uint8_t *rom, uint16_t row, uint16_t col){ text_at(w, mg_c3_lesson_place(w, row, col)); mg_c3_teach_text(w, rom); }
void mg_c3_lesson_known(uint8_t *w, const uint8_t *rom, uint16_t row, uint16_t col){
    uint8_t known;
    text_at(w, mg_c3_lesson_place(w, row, col));
    build_at(0x9e8b);
    if(w[0xe1] == 0xff) put_n(w, 0xff, 4);
    else {
        known = mg_c3_spell_known(w, w[0xe1]);
        if(known == 0xff){ put(w, 0xb5); put_n(w, 0xb4, 2); }
        else { put(w, 0xff); mg_c3_number3(w, rom, known); two_digits(w); }
        put(w, 0xcd);
    }
    done(w, rom);
}
void mg_c3_esper_detail_draw(uint8_t *w, const uint8_t *rom){
    const uint8_t *d;
    unsigned i;
    text(w, rom, LIT, 0x5cea);
    mg_c3_text(w, rom, 0x5ce2);
    mg_c3_esper_color(w, w[0x99]);
    mg_c3_text_begin(w, 0x4411);
    for(i = 0; i < 8; i++) put(w, rom[0x26f6e1u + (uint8_t)(w[0x99] << 3) + i]);
    done(w, rom);
    d = rom + 0x186e00u + 11u * w[0x9d89 + w[0x4b]];
    w[0x29] = LIT;
    for(i = 0; i < 5; i++, d += 2){
        w[0xe0] = d[0];
        w[0xe1] = d[1];
        wr16(w + 0xf5, 0x11 + 2 * i);
        mg_c3_lesson_rate(w, rom, (uint16_t)(0x11 + 2 * i), 5);
        w[0xe1] = d[1];
        mg_c3_lesson_known(w, rom, (uint16_t)(0x11 + 2 * i), 0x18);
    }
    wr16(w + 0xf5, 0x1b);
    mg_c3_text_begin(w, 0x4713);
    if(*d == 0xff){ blank(w, rom, 23); return; }
    for(i = 0; i < 14; i++) put(w, rom[C3(0x5cf7) + i]);
    for(i = 0; i < 9; i++) put(w, rom[0xffeaeu + 9u * *d + i]);
    done(w, rom);
}

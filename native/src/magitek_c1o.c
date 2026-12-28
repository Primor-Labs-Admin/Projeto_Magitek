/* Batalha na tela (banco C1 e C2:A942-E8CF), decima quinta parte: quem entra e quem sai da
 * luta, as cenas de chefe, os roteiros de dialogo e o laco que executa as acoes de cada vez. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_c2.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

#define HIGH 0x10000                                                         /* banco 7F */

static uint8_t *act(uint8_t *w, unsigned n){ return w + ((rd16(w + 0x76) + n) & 0xffff); }
static uint8_t script(const uint8_t *w, const uint8_t *rom, unsigned n){ return rom[((unsigned)w[0x91] << 16 | ((rd16(w + 0x8f) + n) & 0xffff)) & 0x3fffff]; }
static unsigned script16(const uint8_t *w, const uint8_t *rom, unsigned n){ return script(w, rom, n) | script(w, rom, n + 1) << 8; }
/* Um pedido ao som fora da fila: musica ou silencio. */
void mg_c1_sound_now(uint8_t *w, uint8_t a, uint8_t b, uint8_t c){
    w[0xe9ed]++;
    w[0x1300] = a;
    w[0x1301] = b;
    w[0x1302] = c;
    mg_hw_out(MG_HW_SOUND, a);
    w[0xe9ed] = 0;
}
/* Zera quem age e quem recebe, para uma cena preencher. */
static void part_clear(uint8_t *w){ memset(w + 0x2c6e, 0, 16); }
static void part_of(uint8_t *w, uint8_t flags, unsigned who, uint8_t allies, uint8_t foes){
    w[0x2c6e] = flags;
    w[0x2c6f] = (uint8_t)who;
    w[0x2c70] = w[0x2c72] = w[0x613d] = allies;
    w[0x2c71] = w[0x2c73] = w[0x613e] = foes;
}

/* ---- comeco e fim de uma animacao avulsa ---- */
void mg_c1_show_begin(uint8_t *w){
    mg_c1_blow_ready(w);
    w[0x62b0] = 0;
    mg_c1_colors_save(w);
    mg_c1_foes_colors_keep(w);
    w[0x62d0] = w[0x62d1] = 0;
}
void mg_c1_show_end(uint8_t *w, const uint8_t *rom){
    mg_c1_colors_save(w);
    mg_c1_foes_colors_back(w);
    mg_c1_blow_finish(w, rom);
    w[0x62d0] = w[0x62d1] = 0;
}
/* Sem peca nenhuma, a espera das que a cena vai por. */
void mg_c1_scene_begin(uint8_t *w){
    mg_c1_show_begin(w);
    memset(w + 0xce3f, 0xff, 0xa80);
    memset(w + 0xd8bf, 0xff, 0xa80);
    mg_c1_objects_clear(w);
}
void mg_c1_scene_play(uint8_t *w, const uint8_t *rom){
    mg_c1_blow_play(w, rom);
    w[0x627d] = 0;
    mg_c1_show_end(w, rom);
}
/* Monta o golpe da ficha $1E, sem toca-lo. */
void mg_c1_scene_blow(uint8_t *w, const uint8_t *rom){
    w[0x62c0] = 0;
    mg_c1_blow_load(w, rom, 0);
    mg_c1_blow_build(w, rom);
}
/* Uma peca avulsa para o boneco `who`, no lugar `n`, com o roteiro que comeca em `at` do banco `bank`. */
static void scene_piece(uint8_t *w, const uint8_t *rom, unsigned n, unsigned bank, unsigned at){
    wr16(w + 0x22, 0x101);
    wr16(w + 0x24, at);
    w[0x26] = (uint8_t)bank;
    mg_c1_piece_alone(w, rom, 128 * n & 0xffff);
}

/* ---- inimigos que entram e saem ---- */
void mg_c1_foes_send(uint8_t *w, const uint8_t *rom){ wr16(w + 0x10, 0x2000); mg_c1_video_copy(w, rom, 0x7e, 0xae3f, 0x3000); }
/* As contas de quem sai (E9FB), de quem entra (E9FC) e de quem fica. */
void mg_c1_foes_exchange(uint8_t *w){
    w[0xe9fa] = w[0x201e];
    w[0xe9fb] = *act(w, 2);
    w[0x10] = (uint8_t)~w[0xe9fb];
    w[0xe9fc] = *act(w, 3);
    w[0xe9fd] = (w[0x201e] & w[0x10]) | w[0xe9fc];
    if(w[0xe9fb]) return;
    w[0x10] = (uint8_t)~w[0xe9fa];
    w[0xe9fc] &= w[0x10];
    w[0x6191] = (uint8_t)~w[0xe9fc];
    w[0x201e] = w[0x61ab] = w[0xe9fd];
}
/* Os antigos e os novos piscam, cada vez mais uns e menos outros. */
void mg_c1_foes_flicker(uint8_t *w, const uint8_t *rom){
    w[0xecb3] = 0;
    w[0x6191] = 0xff;
    do{
        w[0x201e] = w[0xe9fa];
        mg_c1_frames(w, rom, rom[C2(0xe84c) + w[0xecb3]]);
        w[0x201e] = w[0xe9fc];
        mg_c1_frames(w, rom, rom[C2(0xe86c) + w[0xecb3]]);
    }while(++w[0xecb3] != 0x20);
    w[0x6191] = 0xff;
    w[0x201e] = w[0x2f2f];
}
/* Um roteiro de entrada ou saida: `first` em E9FB sai, E9FC entra. */
static void exchange_run(uint8_t *w, const uint8_t *rom, unsigned from){
    unsigned op, who;
    wr16(w + 0x8f, from);
    w[0x91] = 0xc2;
    for(; (op = script(w, rom, 0)) < 0xfe; add16(w + 0x8f, 1)) switch(op){
    case 0: mg_c1_scene_begin(w); break;
    case 1: mg_c1_scene_play(w, rom); break;
    case 2:
        who = mg_c1_bit_index(w[0xe9fb]);
        part_of(w, 0xc0, (who + 4) | 0x80, 0, w[0xe9fb]);
        w[0x10] = w[0x613f] = (uint8_t)((who + 4) | 0x80);
        scene_piece(w, rom, who, 0xc2, script16(w, rom, 1));
        add16(w + 0x8f, 2);
        break;
    case 3: case 4: case 5:
        part_clear(w);
        wr16(w + 0x1e, script16(w, rom, 1));
        add16(w + 0x8f, 2);
        if(op == 5) part_of(w, 0, 0, 0x0f, 0);
        else{ who = w[op == 3 ? 0xe9fb : 0xe9fc]; part_of(w, 0xc0, mg_c1_bit_index((uint8_t)who) + 4u, 0, (uint8_t)who); }
        mg_c1_scene_blow(w, rom);
        break;
    }
    if(op == 0xff) w[0x6191] = 0xff;
    w[0x201e] = w[0x2f2f];
}
/* Os inimigos trocam de lugar com outros, do jeito pedido em 1. */
void mg_c1_foes_scene(uint8_t *w, const uint8_t *rom){
    unsigned how;
    how = *act(w, 1);
    mg_c1_foes_exchange(w);
    if(how == 0x0d){ mg_c1_foes_flicker(w, rom); return; }
    if(how == 0x11){
        mg_c1_formation_load(w, rom);
        mg_c1_foes_load(w, rom);
        mg_c1_foes_rise(w, rom);
        w[0x6191] = 0xff;
        w[0x201e] = w[0x2f2f];
        return;
    }
    exchange_run(w, rom, rd16(rom + C2(w[0xe9fb] ? 0xe4eb : 0xe50f) + 2 * how));
}
/* Uma cena ou um som, sem trocar ninguem. */
void mg_c1_act_scene(uint8_t *w, const uint8_t *rom){
    w[0xe9fc] = *act(w, 2);
    if(*act(w, 1) == 9){ w[0x10] = *act(w, 2); mg_c1_sound_ask(w, *act(w, 3)); }
    else exchange_run(w, rom, rd16(rom + C2(0xe5d3) + 2 * *act(w, 1)));
}
/* Refaz os aliados e as janelas deles. */
void mg_c1_allies_reset(uint8_t *w, const uint8_t *rom){
    mg_c1_battle_clear(w, rom);
    mg_c1_allies_clear(w);
    w[0xe9ef] = 0;
    mg_c1_allies_status(w);
    w[0xe9ef]++;
    mg_c1_allies_status_keep(w);
    mg_c1_allies_order(w, rom);
    mg_c1_texts_setup(w, rom);
    mg_c1_allies_load(w, rom);
    mg_c1_cursor_colors(w, rom);
    mg_c1_menu_map_blank(w);
    mg_c1_texts_setup(w, rom);
    mg_c1_frames_open(w, rom);
    w[0x7bbb]++;
    mg_c1_allies_float(w, rom);
    mg_c1_order_sort(w);
    mg_c1_memory_load(w);
}
/* A queda para o cenario seguinte: o fundo corre para cima. */
void mg_c1_ground_fall(uint8_t *w, const uint8_t *rom){
    uint8_t ground;
    w[0x7b80] = 0;
    w[0xecb8]++;
    w[0x8972] = 0x62;
    w[0x201d] = w[0x201e] = 0;
    ground = w[0xecb8];
    mg_c1_ground_change_under(w, rom, ground);
    mg_c1_frame(w, rom);
    wr16(w + 0x64b2, 0);
    w[0x97]++;
    do{
        mg_c1_frames(w, rom, 8);
        if(w[0xecb8] == 0x36 && rd16(w + 0x64b2) == 0xffe0) mg_c1_sound_now(w, 0x10, 0x52, 0xff);
        add16(w + 0x64b2, 0xffff);
    }while(rd16(w + 0x64b2) != 0xff68);
    w[0x64b0] = 0;
    w[0xe9df] = ground;
    mg_c1_ground_change_half(w, rom, ground);
    mg_c1_frame(w, rom);
    wr16(w + 0x64b2, 0);
    mg_c1_frame(w, rom);
    mg_c1_ground_change(w, rom, ground);
    w[0x8972] = 0x61;
    mg_c1_allies_reset(w, rom);
    mg_c1_lines_shift_two(w);
    mg_c1_allies_priority(w, 0);
    mg_c1_figures_fade_in(w, rom);
    w[0x8991] = w[0x898d] = 0x17;
    w[0xec0f] = w[0x629a] = w[0x6285] = w[0xe9ef] = 0;
    if(w[0xecb8] == 0x36){ w[0xe9e6] = (uint8_t)~w[0x2f44]; w[0x6282] = 0; }
}
/* Acao 12: a luta continua com outra formacao. */
void mg_c1_act_formation(uint8_t *w, const uint8_t *rom){
    uint8_t enter;
    if(*act(w, 1) & 0x80){ *act(w, 1) &= 0x7f; mg_c1_ground_fall(w, rom); }
    *act(w, 2) = w[0x201e];
    enter = *act(w, 3);
    *act(w, 3) = 0;
    mg_c1_foes_scene(w, rom);
    memset(w + 0x62c2, 0, 6);
    memset(w + 0x618b, 0, 6);
    w[0x201e] = w[0x61ab] = w[0x2f2f] = 0;
    w[0x6191] = 0xff;
    mg_c1_formation_load(w, rom);
    mg_c1_foes_load(w, rom);
    mg_c1_foes_colors(w, rom);
    mg_c1_foe_pieces_build(w, rom);
    mg_c1_places_setup(w, rom);
    mg_c1_foes_send(w, rom);
    *act(w, 2) = 0;
    *act(w, 3) = w[0x2f2f] = w[0x61ab] = enter;
    *act(w, 1) = w[0x2f48] & 0x0f;
    mg_c1_foes_scene(w, rom);
    w[0x201e] = enter;
}
/* Acao 13: entram os inimigos de 3 ou saem os de 2. */
void mg_c1_act_foes(uint8_t *w, const uint8_t *rom){
    unsigned i, enter = *act(w, 3);
    if(enter){
        for(i = 0; i < 6; i++) if(enter >> i & 1) w[0x62c2 + i] = w[0x618b + i] = 0;
        w[0x10] = (uint8_t)(enter >> 6);
        if(*act(w, 1) != 0x0e && !w[0x64ba]){ mg_c1_foes_load(w, rom); mg_c1_foes_send(w, rom); }
        mg_c1_foes_scene(w, rom);
    }else if(w[0x201e] & w[0x61ab] & *act(w, 2)) mg_c1_foes_scene(w, rom);
}
/* A cada quadro: quem as regras da luta derrubaram (2F2F) escurece e some; quem apareceu, aparece. */
void mg_c1_foes_change(uint8_t *w, const uint8_t *rom){
    unsigned i;
    uint8_t gone;
    w[0xe9e6] = w[0x6282] ? 0 : (uint8_t)~w[0x2f44];
    gone = (uint8_t)(~w[0x2f2f] & w[0x201e] & w[0x61ab]);
    if(gone){
        w[0x7b67] = 0;
        mg_c1_frame(w, rom);
        mg_c1_foe_map_empty(w, rom);
        mg_c1_foe_map_blank(w);
        mg_c1_foe_map_send_other(w, rom);
        mg_c1_foes_colors_keep(w);
        memcpy(w + 0x7f60, rom + C2(0xb05d), 0x20);
        if(w[0x628a]){ wr16(w + 0x18, 0x160); wr16(w + 0x1a, 0x180); mg_c1_colors_faded(w); }
        wr16(w + 0x10, 0x202);
        mg_c1_lines_shift_all(w, 0x10);
        w[0x10] = gone;
        for(i = 0; i < 6; i++) if(gone >> i & 1){
            w[0x80db + 2 * i] = (w[0x80db + 2 * i] & 0xc1) | 6;
            w[0x80dc + 2 * i] = 1;
            w[0x14] = w[0x80c3 + 2 * i];
        }
        w[0x12] = gone >> 6;
        w[0x10] = w[0x14];
        mg_c1_sound_ask(w, 0x2d);
        for(i = 0; i < 0x20; i++){ mg_c1_frame(w, rom); mg_c1_foes_dark_step(w); }
        w[0x201e] = w[0x2f2f];
        wr16(w + 0x10, 0);
        mg_c1_lines_shift_all(w, 0);
        mg_c1_foes_colors_back(w);
        mg_c1_names_update(w, rom);
    }
    if(w[0x201e] != w[0x2f2f]) w[0x201e] |= w[0x2f2f];
    w[0x10] = w[0x2f54];
    for(i = 0; i < 12; i += 2){ w[0x80dc + i] = 0x21; w[0x617e + i] = w[0x10] & 1; w[0x10] >>= 1; }
}
/* Um quadro da luta que tambem ve quem caiu e quem levantou. */
void mg_c1_fight_frame(uint8_t *w, const uint8_t *rom){
    mg_c1_frame_wait(w, rom);
    mg_c1_allies_status(w);
    mg_c1_window_frame(w, rom);
    mg_c1_ally_check(w, rom);
    mg_c1_turn_next(w, rom);
    mg_c1_status_step(w, rom);
    mg_c1_doom_step(w, rom);
    mg_c1_foes_change(w, rom);
    mg_c1_facing_pack(w);
    if(!w[0xe9ef]) mg_c2_clock(w, rom);
}

/* ---- o chefe que se ergue ---- */
/* O que ja esta no video desce uma linha e a nova entra por cima. */
static void rise_roll(uint8_t *w){
    unsigned col, row, at, from;
    int y;
    uint8_t *h = w + HIGH;
    for(col = 0; col < 0x200; col += 0x20)
        for(row = 0; row < 16; row++){
            at = 0xe200 + col - 0x200 * row;
            from = 0xe00e + col - 0x200 * row;
            wr16(w + 0x12, at + 2);
            for(y = 0x1c; y >= 0; y -= 2) memmove(h + at + 2 + y, h + at + y, 2);
            memmove(h + at, h + from, 2);
            memmove(h + at + 0x10, h + from + 0x10, 2);
        }
    wr16(w + 0x10, 0xc200 + 0x1e0);
    wr16(w + 0x14, 0xc00e + 0x1e0);
    wr16(w + 0x16, 0);
    wr16(w + 0x18, 0x200);
}
/* Passa para o video os pontos da mascara ECDC e guarda os outros para depois. */
static void rise_take(uint8_t *w){
    unsigned y, v, mask = 0, from = rd16(w + 0x10), to = rd16(w + 0x12);
    uint8_t *p;
    for(y = 0; y < 0x200; y += 2){
        mask = rd16(w + 0xecdc + (y & 0xf));
        v = rd16(w + from + y);
        p = w + HIGH + to + y;
        wr16(p, rd16(p) | (v & ~mask));
        wr16(w + from + y, v & mask);
    }
    wr16(w + 0x1a, ~mask);
}
static void rise_shift(uint8_t *w){
    if(rd16(w + 0xecec) < 0x0c) return;
    if(!--w[0xecee]){ w[0xecee] = 4; return; }
    add16(w + 0x64b6, 0xffff);
    add16(w + 0x80cf, 1);
}
void mg_c1_foes_rise(uint8_t *w, const uint8_t *rom){
    unsigned i, row;
    w[0x9a]++;
    w[0x628b]++;
    memset(w + 0x4001, 0xff, 4);
    w[0xecee] = 1;
    w[0x7b0c]++;
    w[0x898d] = 0x16;
    memcpy(w + 0x7e60, w + 0x7f00, 0x20);
    memset(w + HIGH + 0xc400, 0, 0x1000);
    for(row = 0; row < 16; row++) for(i = 0; i < 16; i++) wr16(w + HIGH + 0xc400 + 0x40 * row + 2 * i, 0x2c00 + 16 * row + i);
    wr16(w + 0x12, 0x2d00);
    wr16(w + 0x64b4, 0xfff0);
    wr16(w + 0x7b16, 0xfff0);
    wr16(w + 0x64b6, 0xfff0);
    wr16(w + 0x7b18, 0xfff0);
    wr16(w + 0x7b1d, 0);
    wr16(w + 0x7b1f, 0);
    wr16(w + 0x10, 0x1000);
    mg_c1_video_copy(w, rom, 0x7f, 0xc400, 0x4800);
    w[0x896f] &= 0xaf;
    w[0x8971] = 0x4a;
    wr16(w + 0xecec, 0);
    memset(w + HIGH + 0xc400, 0, 0x2000);
    for(i = 0; i < 16; i++){ w[0xecbc + i] = (uint8_t)(4 * i); w[0xeccc + i] = 0; }
    mg_c1_frames(w, rom, 8);
    w[0x898d] = 0x17;
    do{
        for(i = 0; i < 4; i++){
            mg_c1_frame(w, rom);
            if(!(i & 1)) rise_shift(w);
            rise_roll(w);
        }
        wr16(w + 0x10, 0xcc3f);
        wr16(w + 0x12, 0xe200);
        w[0x14] = 0x7f;
        for(i = 0; i < 16; i++){
            if(w[0xecbc + i]) w[0xecbc + i]--;
            else if(w[0xeccc + i] < 0x18){
                memcpy(w + 0xecdc, rom + C2(0xa8d2) + 2 * w[0xeccc + i], 16);
                rise_take(w);
                w[0xeccc + i]++;
            }
            add16(w + 0x10, 0u - 0x200);
            add16(w + 0x12, 0u - 0x200);
        }
        add16(w + 0xecec, 1);
        if(rd16(w + 0xecec) == 0x4a) mg_c1_sound_now(w, 0x82, 0xc0, 0);
    }while(rd16(w + 0xecec) != 0x5a);
    mg_c1_frames(w, rom, 0x80);
    if(w[0xe9f9]) do mg_c1_frames(w, rom, 0x10); while(--w[0xe9f9]);
}

/* ---- roteiros de dialogo no meio da luta (acao 0F) ---- */
/* O lugar no grupo do personagem `n`; 4 = nao esta. */
static unsigned party_place(const uint8_t *w, unsigned n){ unsigned i; for(i = 0; i < 4 && w[0x2ec6 + 32 * i] != n; i++); return i; }
static void talk_text(uint8_t *w, const uint8_t *rom){
    w[0x88d9] = 0xd0;
    memcpy(w + 0x88d7, rom + 0x10d000 + 2 * script(w, rom, 1), 2);
    add16(w + 0x8f, 1);
}
static void talk_notice(uint8_t *w, const uint8_t *rom){
    mg_c1_banner_open_line(w, rom);
    talk_text(w, rom);
    w[0x62ac] = 0;
    mg_c1_balloon_text(w, rom);
    mg_c1_banner_wait(w, rom);
    mg_c1_banner_close(w, rom);
}
static void talk_speech(uint8_t *w, const uint8_t *rom){
    unsigned x, k;
    mg_c1_balloon_setup(w, rom);
    mg_c1_scroll_reset(w);
    mg_c1_balloon_start(w);
    talk_text(w, rom);
    mg_c1_balloon_text(w, rom);
    mg_c1_balloon_setup(w, rom);
    mg_c1_scroll_reset(w);
    for(x = 0; x < 0xc0; x += 0x10) for(k = 0; k < 16; k += 4) memcpy(w + 0x4d83 + x + k, w + 0x102 + x + k, 2);
    mg_c1_frame(w, rom);
}
static void talk_close(uint8_t *w, const uint8_t *rom){
    mg_c1_balloon_letters_back(w, rom);
    w[0x7bc3] = 0x3c;
    w[0x7bc2] = 2;
    mg_c1_frame(w, rom);
    w[0x64d5] = 0;
}
/* Um personagem ou inimigo, com o seu roteiro. */
static void talk_piece(uint8_t *w, const uint8_t *rom, unsigned n, unsigned who){
    w[0x613f] = who < 4 ? (uint8_t)who : (uint8_t)(who | 0x80);
    w[0x10] = w[0x613f];
    w[0x2c6f] = (uint8_t)who;
    w[0x2c6e] = who < 4 ? 0 : 0xc0;
    scene_piece(w, rom, n, 0xd0, script16(w, rom, 2));
    add16(w + 0x8f, 3);
}
static void talk_person(uint8_t *w, const uint8_t *rom, unsigned n){
    unsigned place = party_place(w, script(w, rom, 1));
    if(place < 4){ talk_piece(w, rom, n, place); return; }
    w[0x10] = script(w, rom, 1);
    add16(w + 0x8f, 3);
}
static void talk_blow(uint8_t *w, const uint8_t *rom){
    unsigned who, to;
    part_clear(w);
    memcpy(w + 0x1e, rom + C1(0xfdf9) + 2 * script(w, rom, 1), 2);
    w[0x10] = script(w, rom, 2);
    who = party_place(w, w[0x10]);
    w[0x12] = (uint8_t)who;
    who &= 3;
    to = script(w, rom, 3);
    if(to & 0x80){
        part_of(w, 0, who, mg_c1_bit(rom, (uint8_t)who), 0);
        if(to == 0xff){ w[0x2c6e] = 0x80; w[0x2c6f] = 4; }
    }else part_of(w, 0x40, who, 0, (uint8_t)to);
    add16(w + 0x8f, 3);
    mg_c1_scene_blow(w, rom);
}
/* Todos os aliados presentes, cada um com o roteiro da sua pose. */
static void talk_allies(uint8_t *w, const uint8_t *rom){
    unsigned i, y, k;
    for(i = 0; i < 4; i++){
        y = 32 * i;
        if(!(w[0x6192] & mg_c1_bit(rom, (uint8_t)i)) || w[0x2eae + y] == 0xff) continue;
        if(!w[0x628d] && w[0x64ba]) k = 0x16;
        else if(w[0x2ec7 + y] || w[0x2ebd + y] & 0xc0) k = 0x17;
        else k = w[0x2eae + y] & 0x1f;
        w[0x10] = w[0x613f] = w[0x2c6f] = (uint8_t)i;
        w[0x2c6e] = 0;
        scene_piece(w, rom, i, 0xd0, script16(w, rom, 1 + 2 * k));
    }
    add16(w + 0x8f, 0x30);
}
static unsigned party_find(uint8_t *w, const uint8_t *rom){
    w[0x10] = script(w, rom, 1) & 0x7f;
    w[0x12] = (uint8_t)party_place(w, w[0x10]);
    return w[0x12];
}
/* As regras da luta ficam sabendo quem saiu ou voltou. */
void mg_c1_talk_absent(uint8_t *w, const uint8_t *rom){
    unsigned i = party_find(w, rom);
    if(i < 4){
        w[0x12] = mg_c1_bit(rom, (uint8_t)i);
        if(script(w, rom, 1) & 0x80){ w[0x2f4c] |= w[0x12]; w[0x4001 + i] = 0xff; }
        else w[0x2f4e] |= w[0x12];
    }
    add16(w + 0x8f, 1);
}
/* O personagem entra na lista de nomes, no lugar dele, ou sai dela. */
void mg_c1_talk_names(uint8_t *w, const uint8_t *rom){
    unsigned i = party_find(w, rom), x, y;
    uint8_t *list = w + 0x64d6;
    if(i < 4){
        for(x = 0; x < 4 && list[x] != i; x++);
        if(script(w, rom, 1) & 0x80){
            memcpy(w + 0x14, list, 4);
            if(x < 4) w[0x14 + x] = 0xff;
        }else if(x == 4){
            memset(w + 0x14, 0xff, 4);
            for(y = 0; y < 4; y++) if(!(list[y] & 0x80)) w[0x14 + list[y]] = list[y];
            w[0x14 + i] = (uint8_t)i;
        }
        if((x < 4) == (script(w, rom, 1) >> 7)){
            memset(list, 0xff, 4);
            for(x = y = 0; y < 4; y++) if(!(w[0x14 + y] & 0x80)) list[x++] = w[0x14 + y];
        }
    }
    add16(w + 0x8f, 1);
    for(x = 0; x < 0x70; x += 2) wr16(w + 0x5b95 + x, 0x21ff);
}
static void talk_op(uint8_t *w, const uint8_t *rom, unsigned op){
    switch(op){
    case 0x00: talk_notice(w, rom); break;
    case 0x01: talk_speech(w, rom); break;
    case 0x03: case 0x04: case 0x05: case 0x06: talk_person(w, rom, op - 3); break;
    case 0x07: case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: talk_piece(w, rom, op - 3, script(w, rom, 1) + 4u); break;
    case 0x0d: talk_blow(w, rom); break;
    case 0x0e: mg_c1_scene_begin(w); break;
    case 0x0f: mg_c1_scene_play(w, rom); break;
    case 0x10: talk_close(w, rom); break;
    case 0x11: mg_c1_balloon_open(w, rom); break;
    case 0x12: talk_allies(w, rom); break;
    case 0x13: mg_c1_talk_absent(w, rom); break;
    case 0x14: mg_c1_talk_names(w, rom); mg_c1_text_show(w, rom, 1); mg_c1_names_show(w, rom); break;
    }
}
static void fight_frames(uint8_t *w, const uint8_t *rom){ unsigned i; for(i = 0; i < 4; i++) mg_c1_fight_frame(w, rom); }
void mg_c1_act_talk(uint8_t *w, const uint8_t *rom){
    unsigned op, which = *act(w, 1);
    if(which != 0x1b && which != 0x1f) w[0xe9ef]++;
    if(!w[0x628c]){ mg_c1_allies_status(w); fight_frames(w, rom); }
    w[0xe9ef]++;
    memcpy(w + 0x8f, rom + 0x109800 + 2 * *act(w, 1), 2);
    w[0x91] = 0xd0;
    for(; (op = script(w, rom, 0)) != 0xff; add16(w + 0x8f, 1)) talk_op(w, rom, op);
    w[0xe9ef] = 0;
}

/* ---- as acoes de uma vez ---- */
static void act_nothing(uint8_t *w, const uint8_t *rom){ (void)w; (void)rom; }
static void act_skip(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_act_skip_part(w); }
static void act_stand(uint8_t *w, const uint8_t *rom){ (void)rom; mg_c1_act_stand(w); }
static void (*const ACTION[0x18])(uint8_t *, const uint8_t *) = {
    act_nothing, mg_c1_act_name, mg_c1_act_notice, mg_c1_act_damage, act_nothing, act_nothing, mg_c1_act_command, act_skip, act_nothing, mg_c1_act_crowd, mg_c1_act_speech, mg_c1_act_number,
    mg_c1_act_pose, mg_c1_allies_return, act_stand, mg_c1_act_talk, mg_c1_act_notice_slow, mg_c1_act_foe_name, mg_c1_act_formation, mg_c1_act_foes, mg_c1_act_scene, mg_c1_act_volley,
    act_stand, act_stand
};
/* Mostra tudo o que a vez de alguem fez: a lista de acoes em 2D6E, ate FF. */
void mg_c1_acts_show(uint8_t *w, const uint8_t *rom){
    unsigned what;
    mg_c1_colors_save(w);
    wr16(w + 0x76, 0x2d6e);
    wr16(w + 0x78, 0x2c6e);
    w[0x60ae] = w[0x62a4] = 0;
    w[0x898d] = 0x17;
    w[0x7b3d] = w[0x62d0] = w[0x62d1] = 0;
    for(;;){
        memset(w + 0x62a5, 0, 4);
        what = *act(w, 0);
        if(what == 0xff) break;
        if(what < 0x18) ACTION[what](w, rom);
        add16(w + 0x76, 4);
    }
    if(!w[0x628c]) fight_frames(w, rom);
}

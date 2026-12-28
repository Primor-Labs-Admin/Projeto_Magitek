/* Batalha na tela (banco C1), decima sexta parte: o comeco e o fim da luta, e os pedidos
 * que as regras da luta (banco C2) fazem a tela. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_c0.h"
#include "magitek_c3.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

#define HIGH 0x10000                                                         /* banco 7F */
#define EMPTY 0xff

/* ---- comeco ---- */
/* Tela apagada, registradores no ponto de partida e memoria da luta zerada. */
void mg_c1_console_setup(uint8_t *w){
    static const uint16_t ZERO[] = {0x2113, 0x2113, 0x2114, 0x2114, 0x212e, 0x212f, 0x420b, 0x420c, 0x2131, 0x2133, 0x2130, 0x2128, 0x2129};
    unsigned i;
    mg_hw_out(0x4200, 0);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out(0x2101, 0x61);
    mg_hw_out(0x2115, 0x80);
    for(i = 0; i < sizeof ZERO / sizeof *ZERO; i++) mg_hw_out(ZERO[i], 0);
    memcpy(w + 0x1500, "\x5c\xa7\x0b\xc1\x5c\x4a\x0d\xc1", 8);              /* onde o console entra a cada quadro */
    mg_hw_out(0x420d, 1);
    mg_hw_out(0x2123, 0x33);
    mg_hw_out(0x2124, 0x33);
    mg_hw_out(0x2125, 0x33);
    memset(w, 0, 0x9c);
    memset(w + 0x6178, 0, 0x8d13 - 0x6178);
    memset(w + 0x7e00, 0, 0x200);
}
/* Valores fixos dos registradores que cada linha da tela recebe. */
static void lines_first(uint8_t *w){
    static const uint8_t PORTS[][2] = {
        {0x6f, 0x09}, {0x73, 0x09}, {0x77, 0x02}, {0x70, 0x00}, {0x74, 0x00}, {0x78, 0x00}, {0x71, 0x0c}, {0x72, 0x61}, {0x7b, 0x54}, {0x7c, 0x54}, {0x75, 0x69}, {0x79, 0x6c},
        {0x76, 0x71}, {0x7a, 0x71}, {0x7f, 0x79}, {0x80, 0x79}, {0x84, 0x79}, {0x83, 0x40}, {0x7d, 0x10}, {0x7e, 0x55}, {0x8d, 0x17}, {0x91, 0x17}, {0x89, 0x00}, {0x8a, 0x00},
        {0x8e, 0x00}, {0x92, 0x00}, {0x81, 0x22}, {0x85, 0x22}, {0x82, 0x55}, {0x86, 0x55}
    };
    unsigned i, x, shade, row;
    for(i = 0; i < sizeof PORTS / sizeof *PORTS; i++) w[0x8900 + PORTS[i][0]] = PORTS[i][1];
    w[0x607d] = 0x10;
    for(x = 0; x < 0x1c0; x += 2) wr16(w + 0xea32 + x, 0xff97);
    w[0xe9f9] = 0x80;
    for(x = 0; x < 0x400; x += 4){ w[0x9a1f + x] = x < 0x25c ? 8 : 0; w[0x9a20 + x] = 0xf7; w[0x9a21 + x] = 0; w[0x9a22 + x] = 0xf7; }
    memcpy(w + 0x9f1f, w + 0x9a1f, 0x260);
    for(x = 0; x < 0x25c; x += 4) w[0x8996 + x] = 0xe0;
    shade = 0xe0;                                                          /* o azul das janelas, mais claro a cada tres linhas */
    for(x = row = 0; x < 0x120; x += 4){
        w[0x8bf0 + x] = 2;
        w[0x8bf1 + x] = 0x82;
        w[0x8bf2 + x] = (uint8_t)shade;
        if(++row == 3){ row = 0; if(shade != 0xff) shade++; }
    }
    w[0x10] = (uint8_t)shade;
    w[0x1a] = (uint8_t)row;
    for(x = 0; x < 0x48; x++){ w[0xeb63 + 2 * x] = w[0x8bf6 + 4 * x]; w[0xeb62 + 2 * x] = 0x82; }
}
/* Tudo o que a tela da luta precisa, e a entrada dos inimigos. */
void mg_c1_battle_open(uint8_t *w, const uint8_t *rom){
    unsigned i, formation;
    uint8_t foes, there, swap[4];
    mg_c0_timers(w);
    memset(w + 0x300, 0xe0, 0x200);
    memset(w + 0x500, 0, 0x20);
    mg_c1_video_clear(0x4000, 0x2000);
    mg_c1_video_clear(0x2c00, 0x400);
    memset(w + HIGH + 0xa000, 0, 0x400);
    memcpy(w + 0xecb8, w + 0x11e2, 2);
    w[0x46] = 0xff;
    w[0xe9ef] = 0;
    mg_c1_battle_clear(w, rom);
    w[0xe9e6] = (uint8_t)~w[0x2f44];
    mg_c1_allies_clear(w);
    mg_c1_allies_status(w);
    mg_c1_allies_status_keep(w);
    mg_c1_allies_order(w, rom);
    w[0x60ab] = w[0x55] = 0xff;
    w[0x57] = 0x51;
    w[0x59] = 0x52;
    for(i = 0; i < 0x24; i += 4){ w[0x4cc + i] = 0xc8; w[0x4cd + i] = 0x97; w[0x4ce + i] = w[0x4cf + i] = 0; }
    w[0x51c] = 0x80;
    w[0x51d] = w[0x51e] = 0xaa;
    w[0x51f] = 0;
    mg_c1_video_fill(w, 0x6800, 0x800, 0);
    mg_c1_video_fill(w, 0x7000, 0x800, 0);
    mg_c1_video_fill(w, 0x0c00, 0x400, 1);
    mg_c1_video_blank(0x5400, 0x400);
    mg_c1_video_blank(0x7800, 0x800);
    mg_c1_sums_build(w, rom);
    memcpy(w + 0xe9d2, rom + C2(0xbf43), 8);
    mg_c1_ground_load(w, rom);
    mg_c1_foes_load(w, rom);
    mg_c1_foes_colors(w, rom);
    mg_c1_foe_pieces_build(w, rom);
    mg_c1_places_setup(w, rom);
    mg_c1_canvas_send(w);
    mg_c1_menu_art_send(w, rom);
    mg_c1_frames_setup(w, rom);
    mg_c1_scroll_setup(w);
    mg_c1_lines_setup(w, rom);
    mg_c1_turns_clear(w);
    mg_c1_menu_maps_setup(w, rom);
    mg_c1_menu_map_blank(w);
    mg_c1_texts_setup(w, rom);
    mg_c1_frames_open(w, rom);
    w[0x7bbb]++;
    mg_c1_allies_setup(w, rom);
    mg_c1_cursor_colors(w, rom);
    mg_c1_cursors_setup(w);
    memcpy(w + 0xf3, "\x00\xe0\xd2\x00\xa4\x7f", 6);
    mg_c0_unpack(w, rom);                                                  /* algarismos dos numeros de dano */
    wr16(w + 0x36, 0x400);
    mg_c1_video_send(w, 0x7f, 0xb800, 0x2e00);
    wr16(w + 0x36, 0x80);
    mg_c1_video_send(w, 0x7e, 0x5fad, 0x4000);
    memcpy(w + 0x7a47, w + 0x7a1f, 0x28);
    lines_first(w);
    memset(w + 0x4001, EMPTY, 4);
    memset(w + 0x602d, EMPTY, 0x40);
    w[0x7bad] = EMPTY;
    memset(w + 0x2bae, EMPTY, 0x20);
    memset(w + 0x2f30, 0, 4);
    mg_c1_waves_build(w, rom);
    mg_c1_foe_map_clear(w);
    wr16(w + 0x36, 0x4c0);
    mg_c1_video_send(w, 0x7e, 0xa97f, 0x0c00);
    w[0xe9f7] = 0x4c;
    w[0xe9f8] = 0;
    w[0xe9f6] = 1;
    for(i = 0; i < 10; i += 2) wr16(w + 0x6290 + i, 0x21ff);
    mg_c1_allies_float(w, rom);
    mg_c1_order_sort(w);
    mg_c1_places_update(w);
    mg_c1_memory_load(w);
    formation = rd16(w + 0x11e0);
    if(formation == 0x1d7){ w[0x6282]++; w[0xe9e6] = w[0x201e] = 0; }       /* a queda pelos quatro cenarios */
    else if(formation == 0x1e5){                                            /* a luta em tons de cinza */
        wr16(w + 0x18, 0);
        wr16(w + 0x1a, 0x200);
        mg_c1_colors_faded(w);
        w[0x628a]++;
        memcpy(w + 0x81ad, w + 0x7f80, 0x80);
    }
    w[0x7b0d] = w[0x7b0e] = w[0x7b0f] = 1;
    w[0x7b67] = w[0x7b6b] = 0;
    mg_hw_out(0x212c, 0x17);
    mg_hw_out(0x212e, 0x17);
    w[0x46] = 0;
    w[0x6197]++;
    mg_c1_show_begin(w);
    mg_c1_ground_animate(w, rom);
    foes = w[0x201e];
    w[0x201e] = 0;
    mg_hw_out(0x4200, 0x81);
    w[0x628c]++;
    w[0xe9ef]++;
    memcpy(w + 0x2d6e, rom + C1(0x1431), 9);
    w[0x2d71] = foes;
    there = w[0x61ab];
    w[0x61ab] = 0;
    w[0x2d6f] = w[0x2f48] & 0x0f;
    if(rom[C1(0x1420) + w[0x2d6f]]){                                        /* em algumas entradas a fala vem antes */
        memcpy(swap, w + 0x2d6e, 4);
        memcpy(w + 0x2d6e, w + 0x2d72, 4);
        memcpy(w + 0x2d72, swap, 4);
    }
    mg_c1_acts_show(w, rom);
    w[0x61ab] = there;
    do mg_c1_frame(w, rom); while(w[0xe9f6]);
    wr16(w + 0x10, 0);
    mg_c1_lines_shift_all(w, 0);
    w[0x7b96]++;
    w[0xe9ef] = w[0x628c] = w[0xec0f] = 0;
}

/* ---- pedidos das regras da luta ---- */
void mg_c1_ask_open(uint8_t *w, const uint8_t *rom){
    mg_c1_console_setup(w);
    mg_c1_battle_open(w, rom);
    mg_c1_fight_frame(w, rom);
    mg_c1_order_sort(w);
}
/* O aliado de $10 ganhou a vez: entra na fila do menu. */
void mg_c1_ask_turn(uint8_t *w){
    unsigned who = w[0x10] & 3;
    if(w[0x628b]) return;
    w[0x12] = w[0x10] >> 7;
    w[0x62cc + who] = w[0x12];
    if(w[0x4001 + who] != EMPTY) return;
    w[0x4000] = (uint8_t)who;
    mg_c1_ready_pack(w);
    w[0x4001 + w[0x4000]] = 3;
}
void mg_c1_ask_turn_drop(uint8_t *w){ w[0x4001 + (w[0x10] & 3)] = EMPTY; }
/* Um premio para a lista de itens, posto em 2E72. */
void mg_c1_ask_prize(uint8_t *w){
    unsigned n = w[0x64da] & 0x0f;
    w[0x10] = (uint8_t)n;
    memcpy(w + 0x602d + 5 * n, w + 0x2e72, 5);
    w[0x64da]++;
}
/* Os comandos do aliado $10 mudaram com o menu dele aberto. */
void mg_c1_ask_commands(uint8_t *w, const uint8_t *rom){
    if(!w[0x7bca] || w[0x10] != w[0x62ca]) return;
    mg_c1_frames_open(w, rom);
    mg_c1_commands_draw(w, rom);
    w[0x7bbb]++;
}
/* Espera o menu fechar, sem deixar outro abrir. */
void mg_c1_menu_wait(uint8_t *w, const uint8_t *rom){
    do{
        memset(w + 0x4001, EMPTY, 4);
        mg_c1_frame(w, rom);
    }while(w[0x7bca]);
}
/* A vitoria: musica e a danca de quem ficou de pe. */
void mg_c1_ask_win(uint8_t *w, const uint8_t *rom){
    w[0xec0f]++;
    w[0x629a]++;
    mg_c1_menu_wait(w, rom);
    mg_c1_names_update(w, rom);
    if(w[0x2f49] & 2) return;
    memcpy(w + 0x2d6e, rom + C1(0x016b), 5);
    mg_c1_frame(w, rom);
    mg_c1_frame(w, rom);
    if(!(w[0x11e4] & 8)){ w[0x6284]++; mg_c1_sound_now(w, 0x10, 0x2f, 0xff); }
    w[0x628d]++;
    mg_c1_acts_show(w, rom);
}
/* O fim: a musica some, a tela escurece e o console para de chamar a luta. */
void mg_c1_ask_close(uint8_t *w, const uint8_t *rom){
    if((!(w[0x2f4b] & 0x80) && !(w[0x11e4] & 8)) || w[0x6284]) mg_c1_sound_now(w, 0x81, 0x10, 0);
    while(w[0xe9f9]){ mg_c1_frame(w, rom); w[0xe9f9]--; }
    mg_c1_memory_save(w);
    mg_hw_out(0x4200, 0);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x2100, 0x80);
    w[0x1500] = w[0x1504] = 0x6b;
}
/* Todos os bonecos se apagam, para a formacao seguinte. */
void mg_c1_ask_fade(uint8_t *w, const uint8_t *rom){
    w[0xe9ef]++;
    w[0xec0f]++;
    w[0x629a]++;
    mg_c1_menu_wait(w, rom);
    mg_c1_memory_save(w);
    mg_c1_lines_shift_two(w);
    mg_c1_allies_priority(w, 0);
    mg_c1_figures_fade_out(w, rom);
    memset(w + 0x6178, 0, 0xbe);
}
/* A mudanca de formacao: no ultimo cenario a musica abaixa antes. */
void mg_c1_ask_change(uint8_t *w, const uint8_t *rom){
    if(w[0xecb8] == 0x35) mg_c1_sound_now(w, 0x81, 0x80, 0);
    w[0x6285] = 0x80;
    mg_c1_ask_fade(w, rom);
}
/* A porta de entrada unica: `what` diz o que a luta quer da tela. */
unsigned mg_c1_ask(uint8_t *w, const uint8_t *rom, uint8_t what){
    switch(what & 0x7f){
    case 0x00: mg_c1_ask_open(w, rom); break;
    case 0x01: mg_c1_fight_frame(w, rom); break;
    case 0x02: mg_c1_ask_turn(w); break;
    case 0x03: mg_c1_ask_turn_drop(w); break;
    case 0x04: mg_c1_acts_show(w, rom); break;
    case 0x05: mg_c1_ask_prize(w); break;
    case 0x06: mg_c1_names_update(w, rom); break;
    case 0x08: mg_c1_ask_win(w, rom); break;
    case 0x09: mg_c1_ask_close(w, rom); break;
    case 0x0a: mg_c1_prizes_take(w); break;
    case 0x0b: mg_c1_ask_commands(w, rom); break;
    case 0x0c: mg_c1_ask_change(w, rom); break;
    case 0x0d: return mg_c1_ready_first(w);
    }
    return 0;
}
/* O pedido como as regras o fazem (C2:6411): a lista de vezes nao abre durante um golpe que interrompe. */
void mg_c1_ask_from_rules(uint8_t *w, const uint8_t *rom, uint8_t what){
    if(what == 2 && (w[0xb1] & 0x80)) return;
    mg_c1_ask(w, rom, what);
}
/* O programa guardado compactado em C2:686C (a tela do titulo e a do fim) vai para 7E:5000 antes de rodar. */
void mg_c1_extra_load(uint8_t *w, const uint8_t *rom){
    wr16(w, 0);
    wr16(w + 0xf3, 0x686c); w[0xf5] = 0xc2;
    wr16(w + 0xf6, 0x5000); w[0xf8] = 0x7e;
    mg_c2_unpack(w, rom);
}

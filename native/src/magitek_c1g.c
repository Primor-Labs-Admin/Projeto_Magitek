/* Batalha na tela (banco C1), setima parte: o quadro.
 * A cada quadro a rotina principal (mg_c1_frame) da um passo na janela, nos
 * textos e na luta, e a interrupcao de video (mg_c1_video_interrupt) manda
 * tudo para a tela, anda com o menu e le o controle. As caixas de fala, que
 * esperam quadros, tambem estao aqui. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_c1.h"
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define EMPTY 0xff
#define BALLOON 0xe33f                                                     /* onde a fala e desenhada */
static unsigned who(const uint8_t *w){ return rd16(w + 0x62ca); }

/* ---- a interrupcao de video ---- */
void mg_c1_video_interrupt(uint8_t *w, const uint8_t *rom){
    unsigned i, state;
    if(w[0x46]) return;                                                    /* o quadro anterior ainda nao acabou */
    w[0x46]++;
    mg_c1_frame_send(w, rom);
    mg_c1_window_send(w, rom);
    mg_c1_menu_send(w, rom);
    mg_c1_status_update(w);
    mg_c1_effect_layers_send(w, rom);
    mg_c1_tiles_send(w);
    mg_c1_video_queue(w);
    mg_c1_ground_send(w, rom);
    if(w[0xecef] & 0x40){                                                  /* o relogio dos eventos */
        mg_hw_out16(0x2116, 0x78e4);
        for(i = 0; i < 10; i += 2) mg_hw_out16(0x2118, rd16(w + 0x6290 + i));
    }
    mg_c1_lines_window(w, rom);
    mg_c1_lines_light(w, rom);
    mg_c1_lines_color(w, rom);
    mg_c1_lines_choose(w, rom);
    for(i = 0; i < 6; i++) mg_hw_out_twice((uint16_t)(0x211b + i), rd16(w + 0xe9c4 + 2 * i));
    mg_hw_out16(0x2126, 0xf708);
    mg_hw_out16(0x2128, 0x00ff);
    i = w[0xe9f9];
    if(w[0x62ab]) i >>= 1;                                                 /* luz a meia forca */
    mg_hw_out(0x2100, (uint8_t)(i ? i : 0x80));
    mg_c1_lines_scroll(w);
    if(!mg_c1_sound_pause(w)){
        if(w[0x7bca] && w[0x4001 + who(w)] == EMPTY) w[0x7bcb] = 1;
        mg_c1_sprites_front_clear(w);
        w[0x71] = 8;
        mg_c1_roulette(w, rom);
        mg_c1_scene_draw(w, rom);
        mg_c1_places_update(w);
        mg_c1_cursors_draw(w, rom);
        mg_c1_poses_update(w, rom);
        mg_c1_count_draw(w, rom);
        if(!w[0x62bf]) mg_c1_ally_colors(w, rom);
        for(i = w[0x7b85] ? 3 : 1; i; i--){ mg_c1_window_open(w); mg_c1_window_close(w); }
        mg_c1_menu_step(w, rom);
        mg_c1_sound_step(w);
        mg_c1_clocks_step(w);
        mg_c3_clock_tick(w);
    }
    state = w[0x6285];                                                     /* a cor do relogio pisca */
    if(state){
        i = w[0x0e] & 0x0f;
        if(state != 0x80) wr16(w + 0x64b2, 0xff00u | rom[C1(0x0d4c) + i]);
        wr16(w + 0x64b0, 0xff00u | rom[C1(0x0d4b) + i]);
    }
    mg_c1_ground_animate(w, rom);
    mg_c1_pad_read(w, rom);
    w[0x98]++;
    w[0x46] = 0;
}
/* Espera a interrupcao passar. */
void mg_c1_frame_wait(uint8_t *w, const uint8_t *rom){
    w[0x47]++;
    while(w[0x47]){
        mg_hw_wait();
        mg_c1_video_interrupt(w, rom);
    }
}

/* ---- a vez de quem joga ---- */
/* Os itens ganhos na luta entram na lista. */
void mg_c1_prizes_take(uint8_t *w){
    for(;;){
        unsigned n = w[0x64db] & 0x0f, y = 5 * n, x;
        w[0x10] = (uint8_t)n;
        wr16(w + 0x12, y);
        if(w[0x602d + y] == EMPTY) return;
        for(x = 0; x < 0x500 && w[0x2686 + x] != w[0x602d + y]; x += 5){}
        if(x < 0x500){
            n = (w[0x6030 + y] + w[0x2689 + x]) & 0xff;
            w[0x2689 + x] = (uint8_t)(n < 100 ? n : 99);
        }else{
            for(x = 0; x < 0x500 && w[0x2686 + x] != EMPTY; x += 5){}
            if(x == 0x500) return;
            w[0x10] = 0;
            memcpy(w + 0x2686 + x, w + 0x602d + y, 5);
        }
        w[0x602d + y] = EMPTY;
        w[0x64db]++;
    }
}
void mg_c1_turn_open(uint8_t *w, const uint8_t *rom){
    w[0x7b98] = 1;
    mg_c1_prizes_take(w);
    mg_c1_frames_open(w, rom);
    w[0x7bc3] = 4;
    w[0x7bc2] = 1;
    w[0x7bbb]++;
    w[0x7bca]++;
}
/* Se ha alguem pronto e o menu esta livre, abre o menu dele. */
void mg_c1_turn_next(uint8_t *w, const uint8_t *rom){
    unsigned x;
    mg_c1_ready_pack(w);
    for(x = 0; x < 4 && w[0x4001 + x]; x++){}
    if(x == 4 || w[0xe9f1] | w[0x7bf0] | w[0x628b] | w[0x7bca] | w[0x7bbb] | w[0x7bcc]) return;
    w[0x7bcb] = 0;
    wr16(w + 0x62ca, x);
    mg_c1_turn_open(w, rom);
}
/* Os nomes dos inimigos, escritos de novo quando algum entra ou sai. */
void mg_c1_names_show(uint8_t *w, const uint8_t *rom){
    mg_c1_text_show(w, rom, 0);
    mg_c1_frames_open(w, rom);
    w[0x7bbb]++;
    mg_c1_frame(w, rom);
    mg_c1_colors_keep(w);
}
void mg_c1_names_update(uint8_t *w, const uint8_t *rom){ if(memcmp(w + 0x200d, w + 0xebff, 16) && !w[0x7bca]) mg_c1_names_show(w, rom); }
/* Fecha a vez: 1 = o proximo da fila, 2 = quem joga vai para o fim dela. */
void mg_c1_turn_close(uint8_t *w, const uint8_t *rom){
    unsigned x = who(w), v = EMPTY, i;
    if(w[0x7bcc] == 2){
        for(i = 0; i < 4; i++) if(w[0x4001 + i] != EMPTY) w[0x4001 + i]++;
        w[0x10] = 0;
        wr16(w + 0x12, 0);
        for(i = 0; i < 4; i++) if(w[0x4001 + i] != EMPTY && w[0x4001 + i] >= w[0x10]){ w[0x10] = w[0x4001 + i]; wr16(w + 0x12, i); }
        x = rd16(w + 0x12);
        v = 0;
    }else if(w[0x7bcc]) v = 4;
    w[0x14] = (uint8_t)v;
    if(w[0x4001 + x] != EMPTY) w[0x4001 + x] = (uint8_t)v;
    w[0x2f41] = w[0x7bca] = w[0x7bcc] = 0;
    mg_c1_window_next(w);
    mg_c1_names_update(w, rom);
}

/* ---- janelas e o que se escreve nelas ---- */
/* Pede a copia `which` do que foi escrito, depois que a anterior terminar. */
void mg_c1_text_queue(uint8_t *w, const uint8_t *rom, uint8_t which, unsigned from){
    while(w[0x7bbb]) mg_c1_frame_wait(w, rom);
    memcpy(w + 0x7bbc, rom + C1(0x4749) + (4 * which & 0xff), 4);
    wr16(w + 0x7bc0, from);
}
static void parts(uint8_t *w, const uint8_t *rom, unsigned first, unsigned count){ while(count--) mg_c1_window_part(w, rom, (uint8_t)first++); }
void mg_c1_frames_open(uint8_t *w, const uint8_t *rom){
    parts(w, rom, 0, 4);
    mg_c1_text_queue(w, rom, 0, 0x5855);
}
/* A cor de uma das quatro linhas de nomes. */
void mg_c1_row_paint(uint8_t *w, const uint8_t *rom, unsigned row, uint8_t color){
    unsigned x = rom[C1(0x476d) + (row & 3)], i;
    for(i = 0; i < 14; i++) w[0x5b96 + x + 2 * i] = color;
    w[0x12] = 0;
}
void mg_c1_rows_paint(uint8_t *w, const uint8_t *rom, unsigned row, uint8_t color){
    unsigned i;
    for(i = 0; i < 4; i++) mg_c1_row_paint(w, rom, i, 0x21);
    mg_c1_row_paint(w, rom, row, color);
}
void mg_c1_commands_draw(uint8_t *w, const uint8_t *rom){
    unsigned armor = w[0x62cc + who(w)] != 0, brief = !armor && w[0x2f2e], i, y = 0, at = armor ? 0x205e : 0x202e, to = armor ? 0x56d9 : 0x56da;
    if(!brief){
        mg_c1_rows_paint(w, rom, mg_c1_ally_row(w), 0x29);
        mg_c1_window_part(w, rom, 1);
    }
    mg_c1_text_load(w, rom, armor ? 0x20 : brief ? 0x1f : 4);
    at += rom[C1(0x4b5b) + who(w)];
    for(i = 0; i < 4; i++, at += 3, y += brief ? 9 : 8){
        w[to + y] = w[at];
        w[to - 2 + y] |= (uint8_t)mg_c1_dim(w[at + 1]);
    }
    mg_c1_text(w, rom);
    mg_c1_text_queue(w, rom, 1, 0x5855);
}
void mg_c1_gauge_open(uint8_t *w, const uint8_t *rom){
    unsigned i, x = (uint8_t)(7 - w[0x2020]);
    for(i = 0; i < 8; i++) w[0x5dda + 2 * i] = rom[C2(0xa860) + x + i];
    parts(w, rom, 0x0c, 3);
    mg_c1_text_queue(w, rom, 2, 0x8d53);
}
/* A janelinha ao lado do comando: defender (0) ou mudar de fileira (1). */
void mg_c1_side_open(uint8_t *w, const uint8_t *rom, uint8_t row){
    parts(w, rom, 0x0c, 2);
    mg_c1_window_part(w, rom, (uint8_t)(w[0x2f2e] ? (row ? 0x0f : 0x10) : w[0x890f + who(w)] + (row ? 4 : 8)));
    mg_c1_text_queue(w, rom, 2, 0x8d53);
}
/* As janelas que copiam texto e as que esperam (as outras: mg_c1_window_step). */
void mg_c1_window_state(uint8_t *w, const uint8_t *rom, uint8_t state){
    unsigned v;
    switch(state){
    case 0x01: mg_c1_window_opened(w); break;
    case 0x02: mg_c1_window_closed(w); break;
    case 0x03:
        v = !w[0x62cc + who(w)] && w[0x2f2e] ? 0x16 : 1;
        mg_c1_window_start(w, rom, (uint8_t)v);
        mg_c1_window_text_start(w, rom, 0);
        mg_c1_commands_draw(w, rom);
        mg_c1_window_opening_wait(w);
        w[0x7bbb]++;
        w[0x7bf0] = w[0x7b85] = 1;
        w[0x7bdd]++;
        w[0x7bd1]++;
        w[0x93]++;
        break;
    case 0x05:
        w[0x10]++;
        mg_c1_window_start(w, rom, 0);
        mg_c1_rows_paint(w, rom, mg_c1_ally_row(w), 0x21);
        mg_c1_window_text_start(w, rom, 0);
        w[0x7bee]++;
        w[0x7bf0] = 2;
        w[0x7b85] = 0;
        w[0x7bdd]++;
        w[0x7bd1]++;
        break;
    case 0x10: mg_c1_window_next(w); break;
    case 0x11: mg_c1_window_step(w, rom, 0x0b); break;
    case 0x0c: case 0x12: case 0x14: case 0x16: case 0x1c: case 0x1e: case 0x21: mg_c1_window_step(w, rom, 0x08); break;
    case 0x13: case 0x15: case 0x1b: case 0x1d: case 0x20: mg_c1_window_step(w, rom, 0x07); break;
    case 0x17:
        mg_c1_lines_shade(w, 0x83);
        mg_c1_window_command(w, rom);
        mg_c1_side_open(w, rom, 1);
        w[0x7bdb]++;
        mg_c1_window_opening_wait(w);
        break;
    case 0x18: case 0x1a:
        w[0x10]++;
        mg_c1_window_text_start(w, rom, 1);
        v = w[0x2f2e] ? 0 : w[0x890f + who(w)];
        mg_c1_window_start(w, rom, (uint8_t)(w[0x2f2e] ? 0x18 : v + 0x0e));
        mg_c1_window_text_start(w, rom, (uint8_t)(v + 5));
        w[0x7bdb]++;
        mg_c1_window_closing(w);
        mg_c1_menu_map_double(w);
        break;
    case 0x19:
        mg_c1_lines_shade(w, 0x83);
        mg_c1_window_command(w, rom);
        mg_c1_side_open(w, rom, 0);
        wr16(w + 0x10, w[0x2f2e] ? 0x60 : 0x30);
        wr16(w + 0x7bd2, rd16(w + 0x7bd2) - rd16(w + 0x10));
        w[0x7bdb]++;
        mg_c1_window_opening_wait(w);
        break;
    case 0x1f:
        mg_c1_menu_map_double(w);
        mg_c1_window_next(w);
        break;
    case 0x22: mg_c1_turn_close(w, rom); break;
    case 0x25:
        mg_c1_lines_shade(w, 0x83);
        mg_c1_window_start(w, rom, 0x12);
        mg_c1_window_text_start(w, rom, 9);
        w[0x7bdb]++;
        mg_c1_gauge_open(w, rom);
        mg_c1_window_opening_wait(w);
        break;
    case 0x26:
        w[0x10]++;
        mg_c1_window_start(w, rom, 0x13);
        w[0x7bdb]++;
        mg_c1_window_text_start(w, rom, 9);
        mg_c1_window_closing(w);
        mg_c1_menu_map_double(w);
        break;
    case 0x27:
        memcpy(w + 0x52d5, w + 0x4d61, 0x100);
        mg_c1_scroll_reset(w);
        mg_c1_window_start(w, rom, 0x14);
        mg_c1_window_text_start(w, rom, 2);
        mg_c1_window_opening(w);
        break;
    case 0x28:
        w[0x10]++;
        mg_c1_window_start(w, rom, 0x15);
        memmove(w + 0x51d5, w + 0x52d5, 0x100);
        mg_c1_window_text_start(w, rom, 2);
        w[0x7bee]++;
        mg_c1_window_closing(w);
        break;
    case 0x29:
        w[0x64b8] = w[0x62cc + who(w)] ? 3 : w[0x2f2e] ? 1 : 2;
        mg_c1_window_next(w);
        break;
    case 0x2a:
        w[0x64b8] = 2;
        mg_c1_window_next(w);
        break;
    case 0x2b:
        mg_c1_text_show(w, rom, 0x22);
        mg_c1_status_names_show(w, rom);
        parts(w, rom, 0x11, 2);
        parts(w, rom, 2, 2);
        mg_c1_text_queue(w, rom, 2, 0x8d53);
        w[0x7b85] = 1;
        w[0x10] = 0;
        mg_c1_window_start(w, rom, 0x19);
        mg_c1_window_text_start(w, rom, 0x0a);
        mg_c1_window_opening_wait(w);
        break;
    case 0x2c:
        w[0x10]++;
        mg_c1_window_start(w, rom, (uint8_t)(0x1a + w[0xecba]));
        mg_c1_window_text_start(w, rom, 0x0a);
        mg_c1_window_closing(w);
        mg_c1_menu_map_double(w);
        break;
    default: mg_c1_window_step(w, rom, state); break;
    }
}
void mg_c1_window_frame(uint8_t *w, const uint8_t *rom){
    if(w[0x7bbb]) return;
    memmove(w + 0x10, w, 2);
    mg_c1_window_state(w, rom, w[0x7bf0] & 0x7f);
}
/* Os nomes, os estados e as barras, um pedaco por quadro. */
void mg_c1_status_step(uint8_t *w, const uint8_t *rom){
    if(!(w[0x7b98] | w[0x7b9c])){
        unsigned step = w[0x7b99];
        if(!(step & 1)) mg_c1_status_row_show(w, rom, step >> 1);
        else{
            if(step == 7) mg_c1_ally_row_show(w, rom);
            w[0x7b9c]++;
        }
        w[0x7b99] = (w[0x7b99] + 1) & 7;
    }
    w[0x7b9a] = (w[0x7b9a] + 1) & 3;
    mg_c1_gauges_show(w, rom, w[0x7b9a]);
}
/* O numero da condenacao de um aliado de cada vez. */
void mg_c1_doom_step(uint8_t *w, const uint8_t *rom){
    if(!(w[0xe9db] & 3)){
        unsigned n = w[0xe9db] >> 2 & 3, at = rd16(rom + C2(0xbf43) + 2 * n);
        if(w[0x202a + n]) mg_c1_doom_number(w, rom, (uint8_t)n);
        else{ memset(w + 0x10000 + at, 0, 0x40); memset(w + 0x10100 + at, 0, 0x40); }
    }
    w[0xe9db]++;
}
/* Para as regras da luta: de que lado cada um esta virado. */
void mg_c1_facing_pack(uint8_t *w){
    int x;
    wr16(w + 0x2f50, 0);
    for(x = 3; x >= 0; x--) w[0x2f50] = (uint8_t)(w[0x2f50] << 1 | (w[0x7b10 + x] & 1));
    for(x = 10; x >= 0; x -= 2) w[0x2f51] = (uint8_t)(w[0x2f51] << 1 | ((w[0x80f3 + x] ^ w[0x617e + x] ^ 1) & 1));
}

/* ---- um quadro ---- */
void mg_c1_frame(uint8_t *w, const uint8_t *rom){
    mg_c1_frame_wait(w, rom);
    mg_c1_window_frame(w, rom);
    mg_c1_turn_next(w, rom);
    mg_c1_status_step(w, rom);
    mg_c1_doom_step(w, rom);
    mg_c1_facing_pack(w);
    if(!w[0xe9ef]) mg_c2_clock(w, rom);
}
void mg_c1_frames(uint8_t *w, const uint8_t *rom, uint8_t count){ while(count--) mg_c1_frame(w, rom); }

/* Copia para o video, aos pedacos de 1 KiB, um por quadro. Tamanho em $10. */
void mg_c1_video_copy(uint8_t *w, const uint8_t *rom, unsigned bank, unsigned from, unsigned to){
    unsigned size = rd16(w + 0x10);
    while(w[0x8000]) mg_c1_frame(w, rom);
    wr16(w + 0x8008, size);
    w[0x8003] = (uint8_t)bank;
    wr16(w + 0x8004, to);
    wr16(w + 0x8001, from);
    w[0x800a] = 0;
    do{
        size = rd16(w + 0x8008);
        wr16(w + 0x8006, size > 0x400 ? 0x400 : size);
        if(size <= 0x400) wr16(w + 0x800a, rd16(w + 0x800a) + 1);
        w[0x8000]++;
        do mg_c1_frame(w, rom); while(w[0x8000]);
        wr16(w + 0x8001, rd16(w + 0x8001) + 0x400);
        wr16(w + 0x8004, rd16(w + 0x8004) + 0x200);
        wr16(w + 0x8008, rd16(w + 0x8008) - 0x400);
    }while(!w[0x800a]);
}
void mg_c1_wallpaper_send(uint8_t *w, const uint8_t *rom){
    unsigned from = mg_c1_wallpaper_find(w, rom);
    mg_c1_video_copy(w, rom, w[0x12], from, 0x0a00);
}

/* ---- a caixa de fala ---- */
void mg_c1_balloon_clear(uint8_t *w){ memset(w + BALLOON, 0, 0x400); }
void mg_c1_balloon_copy(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x10, 0x400);
    mg_c1_video_copy(w, rom, 0x7e, BALLOON, rd16(w + 0xe9bf));
}
/* A espera guarda onde a leitura estava ($48 a $4B e $7A). */
static void balloon_rest(uint8_t *w, const uint8_t *rom, unsigned frames, unsigned copy){
    uint8_t keep[4], column = w[0x7a];
    memcpy(keep, w + 0x48, 4);
    mg_c1_frames(w, rom, (uint8_t)frames);
    if(copy) mg_c1_balloon_copy(w, rom);
    memcpy(w + 0x48, keep, 4);
    w[0x7a] = column;
}
void mg_c1_balloon_send(uint8_t *w, const uint8_t *rom){ balloon_rest(w, rom, 0, 1); }
void mg_c1_balloon_frame(uint8_t *w, const uint8_t *rom){ balloon_rest(w, rom, 1, 0); }
void mg_c1_balloon_hold(uint8_t *w, const uint8_t *rom, uint8_t frames){ w[0x22] = frames; balloon_rest(w, rom, frames, 1); }

static void put_or(uint8_t *w, unsigned at, unsigned v){ w[at] |= (uint8_t)v; }
static void put_shadow(uint8_t *w, unsigned at, unsigned keep){ w[at] = (uint8_t)((~(w[at + 1] & w[at]) | keep) & w[at]); }
/* Uma letra de largura variavel, 11 linhas, na coluna $7A; com $4B ligado,
 * a outra cor. Cada letra aparece assim que escrita, salvo com $62AC. */
void mg_c1_balloon_letter(uint8_t *w, const uint8_t *rom, uint8_t letter){
    unsigned x, y, other = w[0x4b] != 0, right, v, low, i, half;
    w[0xecf0] = letter;
    w[0x22] = (uint8_t)(letter - 0x80);
    w[0x24] = 0x16;
    mg_c1_multiply(w);
    x = rd16(w + 0x26);
    y = (w[0x7a] & 0xf8u) << 2;
    right = w[0x7a] & 4;
    if(other) w[0x28] = rom[C1(0x624e) + (w[0x7a] & 7)];
    wr16(w + 0x1c, 11);
    wr16(w + 0x1a, right ? w[0x7a] & 3u : rd16(rom + C1(0x6109) + 2 * (w[0x7a] & 3)));
    for(; rd16(w + 0x1c); wr16(w + 0x1c, rd16(w + 0x1c) - 1), x += 2, y += 2){
        v = rd16(rom + 0x490c0 + x);
        low = 0;
        wr16(w + 0x18, 0);
        i = rd16(w + 0x1a);
        if(right) while(i--){ low = low >> 1 | (v & 1) << 15; v >>= 1; }
        else while(i--) v = v << 1 & 0xffff;
        put_or(w, 0xe368 + y, v);
        if(other) put_shadow(w, 0xe367 + y, 0); else put_or(w, 0xe367 + y, v);
        put_or(w, 0xe348 + y, v >> 8);
        if(other) put_shadow(w, 0xe347 + y, w[0x28]); else put_or(w, 0xe347 + y, v >> 8);
        if(right){
            put_or(w, 0xe388 + y, low >> 8);
            if(other) put_shadow(w, 0xe387 + y, 0); else put_or(w, 0xe387 + y, low >> 8);
        }
        half = v & 1;
        v >>= 1;
        low = low >> 1 | half << 15;
        wr16(w + 0x22, v);
        wr16(w + 0x12, low);
        put_or(w, 0xe369 + y, v);
        put_or(w, 0xe349 + y, v >> 8);
        put_or(w, 0xe389 + y, right || other ? low >> 8 : low);
    }
    w[0x7a] += rom[0x48fc0 + (uint8_t)(letter - 0x60)];
    if(!w[0x62ac]) mg_c1_balloon_send(w, rom);
}
static void letters(uint8_t *w, const uint8_t *rom, const uint8_t *from, unsigned count){
    w[0x616d] = (uint8_t)count;
    while(w[0x616d] && *from != EMPTY){ mg_c1_balloon_letter(w, rom, *from++); w[0x616d]--; }
}
static void balloon_spaces(uint8_t *w, const uint8_t *rom, unsigned count){ while(count--) mg_c1_balloon_letter(w, rom, EMPTY); }
static void balloon_attack(uint8_t *w, const uint8_t *rom, unsigned which){
    if(which == EMPTY) return;
    if(which >= 0x51){ w[0x10] = 10; letters(w, rom, rom + 0x26f7b9 + 10 * (which - 0x51), 10); }
    else if(which >= 0x36){ w[0x10] = 8; letters(w, rom, rom + 0x26f6e1 + 8 * (which - 0x36), 8); }
    else{ w[0x10] = 7; letters(w, rom, rom + 0x26f568 + 7 * which, 6); }  /* sem a bolinha da cor */
}
static void balloon_item(uint8_t *w, const uint8_t *rom, unsigned which){
    if(which == EMPTY){ balloon_spaces(w, rom, 13); return; }
    w[0x10] = 13;
    letters(w, rom, rom + 0x12b301 + 13 * which, 12);
}
static void balloon_command(uint8_t *w, const uint8_t *rom, unsigned which){ if(which != EMPTY) letters(w, rom, rom + 0x18cea0 + 7 * which, 7); }
static void balloon_number(uint8_t *w, const uint8_t *rom, unsigned at){
    unsigned i;
    memcpy(w + 0x10, w + at, 3);
    w[0x68] = 0xb4;
    mg_c1_digits_8(w, rom);
    for(i = 0; i < 7 && w[0x69 + i] == 0xb4; i++){}
    for(; i < 8; i++) mg_c1_balloon_letter(w, rom, w[0x69 + i]);
}
/* Passa para a linha de baixo; cheia, a caixa rola. */
static void balloon_line(uint8_t *w, const uint8_t *rom){
    unsigned pass, i, x;
    w[0x7a] = 0;
    if(w[0xe9c3] & 0x80){
        mg_c1_balloon_clear(w);
        if(w[0xe9c1] == 4) w[0xe9c1] = 0;
        memcpy(w + 0xe9bf, rom + C1(0x6082) + 2 * (w[0xe9c1] & 3), 2);
        w[0xe9c1]++;
        mg_c1_balloon_send(w, rom);
        if(w[0xe9c2] != 2){ w[0xe9c2]++; return; }
        w[0x7ba8] = 4;
        w[0x7bc2] = 0x3e;
        while(w[0x7bc2]) mg_c1_balloon_frame(w, rom);
        return;
    }
    for(pass = 0; pass < 16; pass++){
        for(x = 0, i = 0; i < 32; i++, x += 32){
            memmove(w + BALLOON + x, w + BALLOON + 2 + x, 30);
            wr16(w + BALLOON + 30 + x, 0);
        }
        wr16(w + 0x22, 0);
        wr16(w + 0x24, 0);
        mg_c1_balloon_send(w, rom);
    }
}
static unsigned peek(const uint8_t *w, const uint8_t *rom){
    unsigned at = rd16(w + 0x48), bank = w[0x4a];
    if(bank >= 0xc0) return rom[(bank - 0xc0) << 16 | at];
    return bank == 0x7f ? w[0x10000 + at] : w[at];
}
static void step(uint8_t *w){ wr16(w + 0x48, rd16(w + 0x48) + 1); }
static unsigned next(uint8_t *w, const uint8_t *rom){ step(w); return peek(w, rom); }
void mg_c1_balloon_code(uint8_t *w, const uint8_t *rom, uint8_t code){
    unsigned v, x;
    switch(code){
    case 0x01: balloon_line(w, rom); break;
    case 0x02:                                                             /* nome de quem esta no grupo */
        v = next(w, rom);
        w[0x22] = (uint8_t)v;
        for(x = 0; x < 0x250; x += 0x25) if(w[0x1600 + x] == v){ letters(w, rom, w + 0x1602 + x, 6); break; }
        break;
    case 0x04: w[0x4b] ^= 1; break;
    case 0x05: mg_c1_balloon_hold(w, rom, 60); break;
    case 0x06: mg_c1_balloon_hold(w, rom, (uint8_t)next(w, rom)); break;
    case 0x07:                                                             /* espera o botao */
        do{ w[0xe9f5]++; mg_c1_balloon_send(w, rom); }while(!(w[0x04] & 0x80));
        break;
    case 0x0c: balloon_command(w, rom, next(w, rom)); break;
    case 0x0e: balloon_item(w, rom, next(w, rom)); break;
    case 0x0f: balloon_attack(w, rom, next(w, rom)); break;
    case 0x10: balloon_number(w, rom, 0x2f35); break;
    case 0x11: balloon_number(w, rom, 0x2f38); break;
    case 0x12:
        switch(next(w, rom)){
        case 0: letters(w, rom, w + 1 + rd16(rom + C1(0x5ef8) + 2 * w[0x2f38]), 6); break;
        case 1: balloon_item(w, rom, w[0x2f35]); break;
        case 2: balloon_attack(w, rom, w[0x2f35]); break;
        default: balloon_command(w, rom, w[0x2f35]); break;
        }
        break;
    case 0x13: balloon_number(w, rom, 0x2f3b); break;
    case 0x14: balloon_number(w, rom, 0x2f3e); break;
    case 0x1c: case 0x1d: case 0x1e: case 0x1f: mg_c1_balloon_letter(w, rom, (uint8_t)(2 * code)); break;
    default: break;
    }
}
/* Escreve a fala apontada por $88D7. */
void mg_c1_balloon_text(uint8_t *w, const uint8_t *rom){
    unsigned v;
    w[0xe9f5] = w[0x7a] = 0;
    memcpy(w + 0x48, w + 0x88d7, 3);
    w[0x4b] = 0;
    while((v = peek(w, rom)) != 0){
        if(v >= 0x20) mg_c1_balloon_letter(w, rom, (uint8_t)v);
        else mg_c1_balloon_code(w, rom, (uint8_t)v);
        step(w);
    }
    mg_c1_balloon_send(w, rom);
}

/* As linhas da caixa, no mapa da tela. */
void mg_c1_balloon_map_clear(uint8_t *w){
    unsigned i;
    for(i = 0; i < 0x80; i += 2) wr16(w + 0xe73f + i, 0x1ff);
}
void mg_c1_balloon_map_send(uint8_t *w, const uint8_t *rom, unsigned to){
    wr16(w + 0x10, 0x80);
    mg_c1_video_copy(w, rom, 0x7e, 0xe73f, to);
}
void mg_c1_balloon_map_row(uint8_t *w, const uint8_t *rom, unsigned tile, unsigned to){
    unsigned i;
    for(i = 0; i < 0x34; i += 2){ wr16(w + 0xe745 + i, tile++); wr16(w + 0xe785 + i, tile++); }
    mg_c1_balloon_map_send(w, rom, to);
}
void mg_c1_balloon_map_blank(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c1_balloon_map_clear(w);
    for(i = 0; i < 5; i++) mg_c1_balloon_map_send(w, rom, 0x7c00 + 0x40 * i);
}
void mg_c1_balloon_map(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c1_balloon_map_clear(w);
    for(i = 0; i < 4; i++) mg_c1_balloon_map_row(w, rom, 0x3100 + 0x40 * i, 0x7c00 + 0x40 * i);
}
/* As cores de um trecho viram uma so, entre o cinza e o amarelo. */
void mg_c1_colors_faded(uint8_t *w){
    unsigned x, v, b;
    for(x = rd16(w + 0x18); ; ){
        v = rd16(w + 0x7e00 + x);
        b = v >> 10 & 31;
        wr16(w + 0x12, v >> 5);
        wr16(w + 0x14, (v & 31) + b);
        v = ((v & 31) + b + (v >> 5 & 31)) / 3;
        wr16(w + 0x10, v);
        wr16(w + 0x7e00 + x, v << 5 | v);
        x += 2;
        if(x == rd16(w + 0x1a)) break;
    }
}
void mg_c1_balloon_colors(uint8_t *w){
    wr16(w + 0x7e22, 0);
    wr16(w + 0x7e24, 0x1f);
    memcpy(w + 0x7e26, w + 0x1d55, 2);
    if(!w[0x628a]) return;
    wr16(w + 0x18, 0x20);
    wr16(w + 0x1a, 0x28);
    mg_c1_colors_faded(w);
}
void mg_c1_balloon_setup(uint8_t *w, const uint8_t *rom){
    unsigned at;
    mg_c1_balloon_clear(w);
    for(at = 0x5800; at < 0x6000; at += 0x200){ wr16(w + 0xe9bf, at); mg_c1_balloon_copy(w, rom); }
    mg_c1_balloon_map(w, rom);
    mg_c1_balloon_colors(w);
}
/* Fecha o menu e abre a caixa. */
void mg_c1_balloon_open(uint8_t *w, const uint8_t *rom){
    for(;;){
        memset(w + 0x4001, 0xff, 4);
        if(!w[0x7bca]) break;
        mg_c1_frame(w, rom);
    }
    if(w[0x64d5]) return;
    mg_c1_balloon_map_blank(w, rom);
    w[0x64d5]++;
    w[0x7bc3] = 0x3b;
    w[0x7bc2] = 1;
    while(w[0x7bf0] | w[0x7bc2]) mg_c1_frame(w, rom);
    mg_c1_balloon_setup(w, rom);
}
void mg_c1_balloon_letters_back(uint8_t *w, const uint8_t *rom){
    mg_c1_balloon_map_blank(w, rom);
    wr16(w + 0x10, 0x1000);
    mg_c1_video_copy(w, rom, 0xc4, 0x7fc0, 0x5800);                        /* as letras do menu voltam ao lugar */
}
void mg_c1_balloon_close(uint8_t *w, const uint8_t *rom){
    if(!w[0x64d5]) return;
    mg_c1_balloon_letters_back(w, rom);
    w[0x7bc3] = 0x3c;
    w[0x7bc2] = 2;
    w[0x64d5] = 0;
}

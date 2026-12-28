/* Batalha na tela (banco C1), nona parte: o que cada acao da luta usa.
 * A caixa do alto da tela (nome do golpe e avisos), as falas chamadas pelo
 * roteiro da luta, o escurecer das cores, os numeros de dano e a carga dos
 * desenhos de um golpe. $76 aponta para a acao e $78 para quem faz e quem recebe. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C1(a) (0x10000u + (a))
#define C2(a) (0x20000u + (a))
#define HIGH 0x10000u
#define NONE 0xff
#define FOE 0x80                                                           /* em quem age ou recebe: 80 + lugar + 4 */
static unsigned act(const uint8_t *w, unsigned n){ return w[(rd16(w + 0x76) + n) & 0xffff]; }
static unsigned part(const uint8_t *w, unsigned n){ return w[(rd16(w + 0x78) + n) & 0xffff]; }

/* ---- cores ---- */
/* Quanto tirar de vermelho, verde e azul: $14, $16 e $18, ja no lugar de cada um. */
void mg_c1_dark_setup(uint8_t *w){
    wr16(w + 0x22, w[0x14] & 0x1f);
    wr16(w + 0x24, (w[0x16] & 0x1f) << 5);
    wr16(w + 0x26, (w[0x18] & 0x1f) << 10);
}
static unsigned dark_part(uint8_t *w, unsigned color, unsigned mask, unsigned take){
    unsigned rest = 0x7fff & ~mask, v = ((color & mask) - rd16(w + take)) & 0xffff;
    wr16(w + 0x28, v);
    return v & (mask == 0x7c00 ? 0x83ffu : rest) ? color & rest : (color & rest) | v;
}
unsigned mg_c1_dark_color(uint8_t *w, unsigned color){
    color = dark_part(w, color & 0x7fff, 0x1f, 0x22);
    color = dark_part(w, color, 0x3e0, 0x24);
    color = dark_part(w, color, 0x7c00, 0x26);
    wr16(w + 0x2a, color);
    return color;
}
/* $12 cores a partir de $10: das guardadas em $7C00 para as da tela em $7E00. */
void mg_c1_colors_dark(uint8_t *w){
    unsigned x = rd16(w + 0x10), n;
    w[0x13] = w[0x15] = 0;
    mg_c1_dark_setup(w);
    n = rd16(w + 0x12);
    do{ wr16(w + 0x7e00 + x, mg_c1_dark_color(w, rd16(w + 0x7c00 + x))); x += 2; }while(--n);
    wr16(w + 0x12, 0);
}
void mg_c1_colors_save(uint8_t *w){ memcpy(w + 0x7c00, w + 0x7e00, 0x200); }
/* As cores dos inimigos que somem, um grau por vez. */
void mg_c1_foes_dark_step(uint8_t *w){
    unsigned i;
    for(i = 0; i < 3; i++) wr16(w + 0x14 + 2 * i, 0xe1);
    mg_c1_dark_setup(w);
    for(i = 0; i < 0x20; i += 2) wr16(w + 0x7f60 + i, mg_c1_dark_color(w, rd16(w + 0x7f60 + i)));
}
void mg_c1_foes_colors_keep(uint8_t *w){ memcpy(w + 0x810b, w + 0x80db, 12); }
void mg_c1_foes_colors_back(uint8_t *w){ memcpy(w + 0x80db, w + 0x810b, 12); }
void mg_c1_allies_priority(uint8_t *w, uint8_t bits){ unsigned i; for(i = 0; i < 4; i++) w[0x61bd + 32 * i] = bits; }
/* O mesmo deslocamento em todas as linhas da tela. */
void mg_c1_lines_shift_all(uint8_t *w, uint8_t kind){
    unsigned v = rd16(w + 0x10), x;
    for(x = 0; x <= 0x258; x += 4) wr16(w + 0x8994 + x, v);
    w[0x898e] = kind;
}
void mg_c1_lines_shift_two(uint8_t *w){ wr16(w + 0x10, 0x0202); mg_c1_lines_shift_all(w, 0x10); }
static void dark_all(uint8_t *w, const uint8_t *rom, unsigned grade){
    mg_c1_frames(w, rom, 4);
    w[0x14] = w[0x16] = w[0x18] = (uint8_t)(grade | 0xe0);
    wr16(w + 0x10, 0x180);
    w[0x12] = 0x40;
    mg_c1_colors_dark(w);
}
void mg_c1_figures_fade_out(uint8_t *w, const uint8_t *rom){
    unsigned grade;
    w[0x62bf]++;
    mg_c1_colors_save(w);
    for(grade = 0; grade < 0x20; grade++) dark_all(w, rom, grade);
    w[0x62bf] = 0;
    wr16(w + 0x10, 0);
    mg_c1_lines_shift_all(w, 0);
}
void mg_c1_figures_fade_in(uint8_t *w, const uint8_t *rom){
    unsigned grade;
    w[0x62bf]++;
    mg_c1_colors_save(w);
    memset(w + 0x7f80, 0, 0x80);
    mg_c1_frame(w, rom);
    w[0x61ac] = 0x0f;
    for(grade = 0x1f; grade; grade--) dark_all(w, rom, grade);
    mg_c1_allies_priority(w, 0x30);
    mg_c1_frames(w, rom, 4);
    w[0x62bf] = 0;
    wr16(w + 0x10, 0);
    mg_c1_lines_shift_all(w, 0);
}
/* Trechos da paleta de um golpe, tirados do banco D2. */
static void faded_if(uint8_t *w, unsigned from, unsigned to){
    if(!w[0x628a]) return;
    wr16(w + 0x18, from);
    wr16(w + 0x1a, to);
    mg_c1_colors_faded(w);
}
static void colors_put(uint8_t *w, const uint8_t *rom, unsigned which, unsigned at, unsigned size){
    memcpy(w + 0x7e00 + at, rom + 0x126000 + (16 * which & 0xffff), size);
    memcpy(w + 0x7c00 + at, rom + 0x126000 + (16 * which & 0xffff), size);
}
void mg_c1_blow_colors(uint8_t *w, const uint8_t *rom, uint8_t which){
    colors_put(w, rom, which, 0x160, 16);
    colors_put(w, rom, which, 0x170, 16);
    faded_if(w, 0x160, 0x180);
}
void mg_c1_blow_colors_menu(uint8_t *w, const uint8_t *rom, uint8_t which){ colors_put(w, rom, which, 0x20, 8); faded_if(w, 0x20, 0x28); }
void mg_c1_blow_colors_ground(uint8_t *w, const uint8_t *rom, uint8_t which){
    unsigned i;
    for(i = 0x60; i < 0xa0; i += 0x10) colors_put(w, rom, which, i, 16);
    faded_if(w, 0x60, 0x80);
}
void mg_c1_blow_colors_own(uint8_t *w, const uint8_t *rom, uint8_t which){ memcpy(w + 0x7f70, rom + C2(0xb07d) + (16 * which & 0xff), 16); }

/* ---- a caixa do alto ---- */
void mg_c1_foe_map_send(uint8_t *w, const uint8_t *rom){ wr16(w + 0x10, 0x4c0); mg_c1_video_copy(w, rom, 0x7e, 0xa97f, 0x0c00); }
void mg_c1_foe_map_empty(uint8_t *w, const uint8_t *rom){ mg_c1_foe_map_clear(w); mg_c1_foe_map_send(w, rom); }
void mg_c1_foe_map_send_other(uint8_t *w, const uint8_t *rom){ wr16(w + 0x10, 0x400); mg_c1_video_copy(w, rom, 0x7e, 0xa97f, 0x5400); }
/* A sombra atras da caixa: um grau mais clara a cada duas linhas. */
void mg_c1_banner_shade(uint8_t *w){
    unsigned x;
    w[0x10] = 0xe0;
    w[0x1a] = 0;
    for(x = 0; x < 0x80; x += 4){
        w[0x89b4 + x] = 0x02;
        w[0x89b5 + x] = 0x81;
        w[0x89b6 + x] = w[0x10];
        if(++w[0x1a] != 2) continue;
        w[0x1a] = 0;
        if(w[0x10] != 0xff) w[0x10]++;
    }
    mg_c1_figures_behind(w);
}
void mg_c1_figures_behind(uint8_t *w){
    unsigned x;
    mg_c1_allies_priority(w, 0x20);
    for(x = 0; x < 12; x += 2) w[0x80dc + x] = 0x21;
}
void mg_c1_figures_front(uint8_t *w){
    unsigned x;
    mg_c1_allies_priority(w, 0x30);
    for(x = 0; x < 12; x += 2) w[0x80dc + x] = 0x31;
}
void mg_c1_banner_shade_off(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0xa0; x += 4) w[0x8996 + x] = 0xe0;
    mg_c1_figures_front(w);
}
static void banner_letters(uint8_t *w, const uint8_t *rom){
    mg_c1_balloon_clear(w);
    wr16(w + 0xe9bf, 0x5000);
    mg_c1_balloon_copy(w, rom);
}
void mg_c1_banner_open(uint8_t *w, const uint8_t *rom, uint8_t frame){
    w[0x629e]++;
    w[0x7b67] = 0;
    w[0xe9c3] = 1;
    wr16(w + 0xe9bf, 0x5000);
    mg_c1_frame(w, rom);
    mg_c1_foe_map_empty(w, rom);
    mg_c1_frame(w, rom);
    mg_c1_wallpaper_send(w, rom);
    w[0x607d] = w[0x897d];
    mg_c1_banner_shade(w);
    mg_c1_frame(w, rom);
    banner_letters(w, rom);
    mg_c1_frame_other(w, rom, frame);
}
void mg_c1_banner_map_send(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x10, 0x80);
    mg_c1_video_copy(w, rom, 0x7e, 0xe73f, 0x5440);
    wr16(w + 0x7e22, 0);
    wr16(w + 0x7e24, 0x001f);
    memmove(w + 0x7e26, w + 0x1d55, 2);
    faded_if(w, 0x20, 0x28);
}
static void banner_map(uint8_t *w, const uint8_t *rom, unsigned from, unsigned size){
    unsigned x, tile = 0x3000;
    mg_c1_balloon_map_clear(w);
    for(x = from; x < from + size; x += 2){ wr16(w + 0xe73f + x, tile++); wr16(w + 0xe77f + x, tile++); }
    mg_c1_banner_map_send(w, rom);
}
void mg_c1_banner_map_name(uint8_t *w, const uint8_t *rom){ banner_map(w, rom, 0x12, 0x2c); }
void mg_c1_banner_map_line(uint8_t *w, const uint8_t *rom){ banner_map(w, rom, 0x04, 0x38); }
void mg_c1_banner_close(uint8_t *w, const uint8_t *rom){
    uint8_t keep = w[0x898d];
    if(!w[0x629e]) return;
    w[0x898d] = 0x12;
    mg_c1_balloon_map_clear(w);
    mg_c1_banner_map_send(w, rom);
    banner_letters(w, rom);
    mg_c1_foe_map_empty(w, rom);
    mg_c1_frame(w, rom);
    mg_c1_banner_shade_off(w);
    w[0x897d] = w[0x607d];
    w[0x898d] = keep;
}
void mg_c1_banner_open_line(uint8_t *w, const uint8_t *rom){
    mg_c1_banner_open(w, rom, 0x0b);
    mg_c1_foe_map_send(w, rom);
    mg_c1_banner_map_line(w, rom);
}
/* O texto fica no meio da caixa. */
void mg_c1_banner_center(uint8_t *w){
    unsigned v = (((0x68u - w[0x7a]) & 0xffff) >> 1) + 2;
    wr16(w + 0x10, v);
    wr16(w + 0x4af5, rd16(w + 0x4af5) - v);
}
/* Quanto a caixa fica na tela depende da velocidade das mensagens. */
void mg_c1_banner_wait(uint8_t *w, const uint8_t *rom){
    uint8_t n;
    if(w[0xe9f5]) return;
    n = rom[C1(0x9872) + (w[0x1d4d] >> 4 & 7)];
    do mg_c1_frame(w, rom); while(--n);
}
static void text_from(uint8_t *w, unsigned bank, unsigned at){ wr16(w + 0x88d7, at); w[0x88d9] = (uint8_t)bank; }
static unsigned act16(const uint8_t *w){ return act(w, 1) | act(w, 2) << 8; }
void mg_c1_battle_text_find(uint8_t *w, const uint8_t *rom){ text_from(w, 0xd1, rd16(rom + 0x11f7a0 + 2 * act(w, 1))); }
/* Um nome da ROM em $57D5, terminado em zero. */
static void name_take(uint8_t *w, const uint8_t *from, unsigned size){
    unsigned i;
    for(i = 0; i < size && from[i] != NONE; i++) w[0x57d5 + i] = from[i];
    w[0x57d5 + i] = 0;
}
void mg_c1_name_esper_blow(uint8_t *w, const uint8_t *rom){
    w[0x22] = (uint8_t)act(w, 2);
    w[0x24] = 0x0a;
    mg_c1_multiply(w);
    name_take(w, rom + 0x26fe8f + rd16(w + 0x26), 10);
}
void mg_c1_name_dance(uint8_t *w, const uint8_t *rom){
    w[0x22] = (uint8_t)act(w, 2);
    w[0x24] = 0x0c;
    mg_c1_multiply(w);
    name_take(w, rom + 0x0f3c40 + rd16(w + 0x26), 12);
}
/* Acao 01: o nome do que vai ser usado. */
void mg_c1_act_name(uint8_t *w, const uint8_t *rom){
    uint8_t code = rom[C1(0x97a1) + act(w, 1)], arg = (uint8_t)act(w, 2);
    w[0x898d] = 0x12;
    mg_c1_banner_open(w, rom, 0x0c);
    mg_c1_banner_map_name(w, rom);
    text_from(w, 0x7e, 0x57d5);
    w[0x57d5] = code;
    w[0x57d6] = arg;
    w[0x57d7] = 0;
    if(code & 0x80){ if(code & 0x0f) mg_c1_name_dance(w, rom); else mg_c1_name_esper_blow(w, rom); }
    w[0x62ac] = 1;
    mg_c1_balloon_text(w, rom);
    mg_c1_banner_center(w);
    mg_c1_foe_map_send(w, rom);
    w[0x898d] = 0x17;
    mg_c1_banner_wait(w, rom);
    w[0x898d] = 0x12;
    mg_c1_banner_close(w, rom);
    mg_c1_frame(w, rom);
    w[0x898d] = 0x17;
    wr16(w + 0x4af5, 0);
}
/* Acao 02: um aviso da luta. */
void mg_c1_act_notice(uint8_t *w, const uint8_t *rom){
    uint8_t keep = w[0x898d];
    w[0x898d] = 0x12;
    mg_c1_banner_open_line(w, rom);
    mg_c1_battle_text_find(w, rom);
    w[0x62ac] = 1;
    w[0x898d] = keep;
    mg_c1_balloon_text(w, rom);
    mg_c1_banner_wait(w, rom);
    mg_c1_banner_close(w, rom);
}
/* Acao 0A: uma fala na caixa grande. */
void mg_c1_balloon_start(uint8_t *w){
    w[0xe9c3] = 0x81;
    wr16(w + 0xe9bf, 0x5800);
    w[0xe9c1] = w[0xe9c2] = w[0x62ac] = 0;
}
void mg_c1_act_speech(uint8_t *w, const uint8_t *rom){
    mg_c1_balloon_open(w, rom);
    mg_c1_balloon_start(w);
    mg_c1_battle_text_find(w, rom);
    mg_c1_balloon_text(w, rom);
    mg_c1_balloon_close(w, rom);
}
/* Acao 10: um aviso escrito letra a letra. */
void mg_c1_act_notice_slow(uint8_t *w, const uint8_t *rom){
    mg_c1_banner_open_line(w, rom);
    text_from(w, 0xcf, rd16(rom + 0x0fdfe0 + (2 * act16(w) & 0xffff)));
    w[0x62ac] = 0;
    mg_c1_balloon_text(w, rom);
    mg_c1_banner_wait(w, rom);
    mg_c1_banner_close(w, rom);
}
/* Acao 11: o nome do golpe especial do inimigo. */
void mg_c1_act_foe_name(uint8_t *w, const uint8_t *rom){
    unsigned from;
    uint8_t keep;
    mg_c1_banner_open(w, rom, 0x0c);
    mg_c1_banner_map_name(w, rom);
    text_from(w, 0x7e, 0x57d5);
    w[0x12] = 0xcf;
    from = (10 * act16(w) + 0xd0d0) & 0xffff;
    wr16(w + 0x10, from);
    name_take(w, rom + 0x0f0000 + from, 10);
    w[0x62ac] = 1;
    keep = w[0x898d];
    w[0x898d] = 0x12;
    mg_c1_balloon_text(w, rom);
    mg_c1_banner_center(w);
    mg_c1_foe_map_send(w, rom);
    w[0x898d] = keep;
    mg_c1_frames(w, rom, 0x20);
    w[0x898d] = 0x12;
    mg_c1_banner_close(w, rom);
    mg_c1_frame(w, rom);
    w[0x898d] = 0x17;
    wr16(w + 0x4af5, 0);
}

/* ---- numeros de dano ---- */
void mg_c1_damage_clear(uint8_t *w){
    memset(w + HIGH + 0xe400, 0, 0x1400);
    memset(w + HIGH + 0x7b3f, 0, 0x28);                                    /* no banco 7F: o original esquece de voltar ao 7E */
}
/* Um algarismo: 32 bytes, a partir de 7F:`to`. */
static unsigned damage_digit(uint8_t *w, const uint8_t *rom, unsigned digit, unsigned to){
    memcpy(w + HIGH + to, w + HIGH + rd16(rom + C1(0xa735) + 2 * digit), 0x20);
    wr16(w + 0x12, 0);
    return to + 0x20;
}
/* Desenha os dez numeros da rodada `$7B3D` e marca quem mostra o seu. */
void mg_c1_damage_load(uint8_t *w, const uint8_t *rom){
    unsigned i, at, to, first, n, up;
    mg_c1_damage_clear(w);
    w[0x7b3e] = 0;
    at = 0x2bce + 20 * w[0x7b3d]++;
    w[0x10] = 10;
    w[0x16] = w[0x20] = 0;
    for(i = 0; i < 10; i++, at += 2){
        w[0x14] = 0;
        w[0x1e] = w[at + 1];
        if(w[0x1e] != NONE){
            to = rd16(rom + C1(0xa749) + 2 * i);
            if(w[0x1e] & 0x40) memcpy(w + HIGH + to + 0x20, w + HIGH + 0xbc00, 0x40);   /* errou */
            else{
                n = rd16(w + at) & 0x3fff;
                w[0x68] = 0;
                mg_c1_digits_4(w, n);
                for(first = 0; first < 3 && !w[0x69 + first]; first++){}
                wr16(w + 0x14, 0x10 - 4 * first);
                for(; first < 4; first++) to = damage_digit(w, rom, w[0x69 + first], to);
            }
            up = i < 4 ? w[0x201d] & w[0x61ac] & w[0x61ad] : w[0x201e] & w[0x61ab];
            if(rom[C1(i < 4 ? 0x1a01 : 0x19fd) + i] & up) w[0x7b3f + i] = (w[0x1e] & 0x80) | 1;
        }
        w[0x7b53 + i] = w[0x14];
        w[0x7b5d + i] = 0;
        w[0x20]++;
        w[0x10]--;
    }
    wr16(w + 0x10, 0xc00);
    mg_c1_video_copy(w, rom, 0x7f, 0xe400, 0x2600);
    w[0x7b3e]++;
}
/* Acao 03: mostra os numeros e espera todos cairem. */
void mg_c1_act_damage(uint8_t *w, const uint8_t *rom){
    unsigned i, any;
    mg_c1_damage_load(w, rom);
    do{
        mg_c1_frame(w, rom);
        for(i = any = 0; i < 10; i++) any |= w[0x7b3f + i];
        for(i = 0; i < 4; i++) any |= w[0x631a + i];
    }while(any);
}

/* ---- quem faz e quem recebe ---- */
void mg_c1_targets_take(uint8_t *w){ w[0x613d] = (uint8_t)part(w, 2); w[0x613e] = (uint8_t)part(w, 3); }
/* O dono da parte atual do golpe: aliado 0 a 3, inimigo 84 a 89. */
uint8_t mg_c1_part_owner(uint8_t *w){
    if(part(w, 14)) return mg_c1_bit_index((uint8_t)part(w, 14));
    return (uint8_t)((mg_c1_bit_index((uint8_t)part(w, 15)) + 4) | FOE);
}
void mg_c1_actor_find(uint8_t *w){
    w[0x10] = w[0x62d0] ? mg_c1_part_owner(w) : (uint8_t)((w[0x2c6e] & 0x80) | w[0x2c6f]);
    w[0x11] = 0;
}
void mg_c1_target_find(uint8_t *w){
    w[0x12] = w[0x613e] ? (uint8_t)((mg_c1_bit_index(w[0x613e]) + 4) | FOE) : mg_c1_bit_index(w[0x613d]);
}
/* $28/$29 = 10/40 quando o desenho do golpe sai espelhado para `who`. */
static void mirror_for(uint8_t *w, uint8_t who){
    unsigned on, x;
    if(who & FOE){
        x = 2 * ((who & 0x7f) - 4u) & 0xff;
        on = !((w[0x80f3 + x] ^ w[0x617e + x]) & 1);
    }else on = w[0x7b10 + who] != 0;
    w[0x28] = on ? 0x10 : 0;
    w[0x29] = on ? 0x40 : 0;
}
void mg_c1_mirror_actor(uint8_t *w){ mg_c1_actor_find(w); mirror_for(w, w[0x10]); }
void mg_c1_mirror_target(uint8_t *w){ mg_c1_actor_find(w); mg_c1_target_find(w); mirror_for(w, w[0x12]); }
/* Os quatro campos 0A a 0D da parte viram um bit por aliado. */
void mg_c1_allies_marked(uint8_t *w){
    unsigned y;
    w[0x10] = 0;
    if(!w[0x62c0]) for(y = 10; y < 14; y++){
        if(part(w, y)) w[0x10] |= 0x10;
        w[0x10] >>= 1;
    }
    w[0x6082] = w[0x10];
    w[0x6083] = 0;
}

/* ---- desenhos de um golpe ---- */
/* A ficha de um desenho: quantos quadros, onde estao as pecas, primeiro quadro, largura e altura. */
void mg_c1_sheet_find(uint8_t *w, const uint8_t *rom, unsigned which){ memcpy(w + 0x7aea, rom + 0x14d000 + (6 * (which & 0x7fff) & 0xffff), 6); }
/* Espelha cada byte. */
static unsigned tile_word(uint8_t *w, unsigned v){
    unsigned i, r = 0;
    if(!rd16(w + 0x14)) return v;
    wr16(w + 0x18, 0);
    for(i = 0; i < 8; i++) r |= (v >> i & 0x0101) << (7 - i);
    return r;
}
/* $16 pecas para $1A no video. Tipos: 0 = tres planos (banco D3), 1 = dois planos abertos em quatro (D8), 2 = dois planos. */
static void tiles_load(uint8_t *w, const uint8_t *rom, unsigned sheet, unsigned kind){
    unsigned list = (sheet >> 8) << 6 | (sheet & 0x40) << 8, count = rd16(w + 0x16), n, i, v, y, to = 0xe400, step = kind == 2 ? 0x10 : 0x20;
    uint32_t from = 0;
    if(kind) list = (list + 0xc000) & 0xffff;
    w[0x12] = 0xd2;
    w[0x28] = 0x7f;
    if(kind) w[0x24] = 0xd8;
    for(n = count; n; n--, to += step, list += 2){
        v = rd16(rom + 0x120000 + list);
        from = kind ? 0x180000 + ((16 * (v & 0x3fff) + 0x7000) & 0xffff) : 0x130000 + 3 * (8 * (v & 0x3fff) & 0xffff);
        wr16(w + 0x14, v & 0x4000);
        for(i = 0; i < 8; i++, from += 2){
            y = v & 0x8000 ? 14 - 2 * i : 2 * i;
            wr16(w + HIGH + to + y, tile_word(w, rd16(rom + from)));
        }
        if(kind == 1){
            memset(w + HIGH + to + 16, 0, 16);
            if(v & 0x8000) from += 8;
        }
        if(!kind) for(i = 0; i < 8; i++, from++){
            y = v & 0x8000 ? 30 - 2 * i : 16 + 2 * i;
            wr16(w + HIGH + to + y, tile_word(w, rd16(rom + from)) & 0xff);
        }
    }
    wr16(w + 0x22, from & 0xffff);
    if(!kind) wr16(w + 0x24, 0xc0 + (from >> 16));
    wr16(w + 0x26, to);
    wr16(w + 0x10, step * count);
    wr16(w + 0x16, 0);
    mg_c1_video_copy(w, rom, 0x7f, 0xe400, rd16(w + 0x1a));
}
static void tiles_start(uint8_t *w, unsigned count, unsigned to){ wr16(w + 0x16, count); wr16(w + 0x1a, to); }
void mg_c1_sheet_tiles_sprites(uint8_t *w, const uint8_t *rom, unsigned sheet){ tiles_start(w, 0x80, 0x2400); tiles_load(w, rom, sheet, sheet >> 7 & 1); }
/* O desenho de uma arma. */
void mg_c1_sheet_tiles_weapon(uint8_t *w, const uint8_t *rom, unsigned sheet){ tiles_start(w, 0x60, 0x2600); tiles_load(w, rom, sheet, sheet >> 7 & 1); }
void mg_c1_sheet_tiles_back(uint8_t *w, const uint8_t *rom, unsigned sheet){ tiles_start(w, 0xa0, 0x0000); tiles_load(w, rom, sheet, sheet >> 7 & 1); }
void mg_c1_sheet_tiles_front(uint8_t *w, const uint8_t *rom, unsigned sheet){ tiles_start(w, 0x80, 0x5000); tiles_load(w, rom, sheet, 2); }
/* O proximo quadro da ficha: comeco em $10, fim em $1A. */
static void frame_find(uint8_t *w, const uint8_t *rom){
    unsigned x = 2 * rd16(w + 0x7aec) & 0xffff;
    memcpy(w + 0x10, rom + 0x14df3c + x, 2);
    memcpy(w + 0x1a, rom + 0x14df3e + x, 2);
}
static unsigned frame_ended(const uint8_t *w, const uint8_t *rom){
    unsigned at = rd16(w + 0x10);
    return at == rd16(w + 0x1a) || (rom[0x110000 + at] == NONE && rom[0x110001 + at] == NONE);
}
/* Quadros feitos de bonecos: quatro bytes por peca, um lado em $14 e o espelhado em $1C. */
void mg_c1_sheet_sprites(uint8_t *w, const uint8_t *rom){
    unsigned y, a, b, x, t, tile;
    w[0x7aea] &= 0x3f;
    w[0x18] = (uint8_t)(w[0x7aee] << 3);
    w[0x19] = (uint8_t)(w[0x7aef] << 3);
    do{
        frame_find(w, rom);
        a = rd16(w + 0x14);
        b = rd16(w + 0x1c);
        for(y = 0; !frame_ended(w, rom); y += 4){
            x = rom[0x110000 + rd16(w + 0x10)];
            t = rom[0x110001 + rd16(w + 0x10)];
            w[0x22] = x & 0xf0;
            w[0x16] = (uint8_t)((t & 7) << 1);
            tile = (t & 0x38) << 2 | (t & 7) << 1;
            w[a + y] = (uint8_t)((x & 0xf0) - w[0x18]);
            w[b + y] = (uint8_t)(0u - (x & 0xf0) - 0x10 + w[0x18]);
            w[a + y + 1] = w[b + y + 1] = (uint8_t)((x << 4) - w[0x19]);
            w[a + y + 2] = w[b + y + 2] = (uint8_t)tile;
            w[a + y + 3] = t & 0xc0;
            w[b + y + 3] = (uint8_t)((t & 0xc0) ^ 0x40);
            wr16(w + 0x10, rd16(w + 0x10) + 2);
        }
        w[a + y] = w[b + y] = NONE;
        wr16(w + 0x14, a + 0x54);
        wr16(w + 0x1c, b + 0x54);
        wr16(w + 0x7aec, rd16(w + 0x7aec) + 1);
    }while(--w[0x7aea]);
}
void mg_c1_blow_sprites(uint8_t *w, const uint8_t *rom){
    memset(w + 0xce3f, 0xff, 0xa80);
    memset(w + 0xd8bf, 0xff, 0xa80);
    w[0x12] = 0xd1;
    wr16(w + 0x14, 0xce3f);
    wr16(w + 0x1c, 0xd8bf);
    mg_c1_sheet_sprites(w, rom);
}
/* Os desenhos que todo golpe pode usar (clarao, poeira). */
void mg_c1_common_sprites(uint8_t *w, const uint8_t *rom, uint8_t which){
    const uint8_t *p = rom + C1(0xa056) + (6 * which & 0xff);
    w[0x12] = (uint8_t)(2 * which);
    memcpy(w + 0x14, p + 2, 2);
    memcpy(w + 0x1c, p + 4, 2);
    mg_c1_sheet_find(w, rom, rd16(p));
    w[0x12] = 0xd1;
    mg_c1_sheet_sprites(w, rom);
}
void mg_c1_common_sprites_both(uint8_t *w, const uint8_t *rom){ mg_c1_common_sprites(w, rom, 0); mg_c1_common_sprites(w, rom, 6); }
/* Quadros feitos de mapa: 16 por 16 pecas cada, em 7F. */
void mg_c1_map_back_clear(uint8_t *w){ unsigned x; for(x = 0; x < 0x2000; x += 2) wr16(w + HIGH + 0xc400 + x, 0x2ee); }
void mg_c1_map_front_clear(uint8_t *w){ unsigned x; for(x = 0; x < 0x1400; x += 2) wr16(w + HIGH + 0xe400 + x, 0x1ee); }
static void sheet_maps(uint8_t *w, const uint8_t *rom, uint8_t bits, unsigned to){
    unsigned x, t, y;
    w[0x12] = 0xd1;
    w[0x16] = 0x7f;
    w[0x2a] = bits;
    wr16(w + 0x14, to);
    w[0x7aea] &= 0x3f;
    do{
        frame_find(w, rom);
        while(!frame_ended(w, rom)){
            x = rom[0x110000 + rd16(w + 0x10)];
            t = rom[0x110001 + rd16(w + 0x10)];
            wr16(w + 0x22, rom[C1(0xa013) + (((x >> 4) + w[0x28]) & 0xff)]);
            w[0x24] = (uint8_t)((t & 7) << 1);
            y = rd16(w + 0x14) + ((x & 0x0f) << 5) + w[0x22];
            w[HIGH + y] = (uint8_t)((t & 0x38) << 2 | (t & 7) << 1);
            w[HIGH + y + 1] = (uint8_t)(((t & 0xc0) ^ w[0x29]) | w[0x2a]);
            wr16(w + 0x10, rd16(w + 0x10) + 2);
        }
        wr16(w + 0x14, rd16(w + 0x14) + 0x200);
        wr16(w + 0x7aec, rd16(w + 0x7aec) + 1);
    }while(--w[0x7aea]);
}
void mg_c1_blow_maps_back(uint8_t *w, const uint8_t *rom, uint8_t bits){ mg_c1_map_back_clear(w); sheet_maps(w, rom, bits, 0xc400); }
void mg_c1_blow_maps_front(uint8_t *w, const uint8_t *rom){
    mg_c1_mirror_actor(w);
    mg_c1_map_front_clear(w);
    sheet_maps(w, rom, 0x30, 0xe400);
}
/* O meio do desenho, contado do lado para onde ele olha. */
static void middle(uint8_t *w, unsigned size, unsigned to){
    unsigned x = 8 * w[size];
    wr16(w + to, w[0x28] ? 0x100 - x : x);
    wr16(w + to + 2, 8 * w[size + 1]);
}
void mg_c1_blow_middle_back(uint8_t *w){ middle(w, 0x7b31, 0x7b16); }
void mg_c1_blow_middle_front(uint8_t *w){ middle(w, 0x7b33, 0x7b22); }
void mg_c1_objects_clear(uint8_t *w){ memset(w + 0x64de, 0, 0x550); memset(w + 0x6a2e, 0, 0x550); memset(w + 0x6f7e, 0, 0x550); memset(w + 0x74ce, 0, 0x550); }
static unsigned sheet(uint8_t *w, const uint8_t *rom, unsigned which, unsigned size){
    mg_c1_sheet_find(w, rom, which);
    memmove(w + size, w + 0x7aee, 2);
    return !w[0x60ae];                                                     /* as pecas ja estao no video? */
}
/* Tudo de que o golpe `which` precisa, pela ficha de 14 bytes em $1E. */
void mg_c1_blow_load(uint8_t *w, const uint8_t *rom, uint8_t which){
    unsigned n;
    w[0x626a] = which;
    memcpy(w + 0x6273, rom + 0x107fb2 + ((14 * which + rd16(w + 0x1e)) & 0xffff), 14);
    w[0xe9e7] = w[0x627c];
    mg_c1_objects_clear(w);
    n = rd16(w + 0x6273);
    if(n != 0xffff){
        if(sheet(w, rom, n, 0x7b35)) mg_c1_sheet_tiles_sprites(w, rom, rd16(w + 0x7aea));
        mg_c1_blow_sprites(w, rom);
    }
    mg_c1_banner_close(w, rom);
    n = rd16(w + 0x6275);
    if(n != 0xffff){
        if(sheet(w, rom, n, 0x7b31)) mg_c1_sheet_tiles_back(w, rom, rd16(w + 0x7aea));
        if(n == 0x225 || n == 0x3c || n == 0x216 || n == 0x3b){ mg_c1_mirror_target(w); mg_c1_blow_maps_back(w, rom, 0x2e); }
        else{ mg_c1_mirror_actor(w); mg_c1_blow_maps_back(w, rom, 0x2c); }
        mg_c1_blow_middle_back(w);
    }
    n = rd16(w + 0x6277);
    if(n != 0xffff){
        if(sheet(w, rom, n, 0x7b33)) mg_c1_sheet_tiles_front(w, rom, rd16(w + 0x7aea));
        mg_c1_blow_maps_front(w, rom);
        mg_c1_blow_middle_front(w);
    }
    n = rd16(w + 0x627e);
    if(n != 0xffff) sheet(w, rom, n, 0x7b37);
    mg_c1_common_sprites_both(w, rom);
    mg_c1_blow_colors(w, rom, w[0x6279]);
    w[0x6167] = w[0x627a];
    mg_c1_blow_colors_menu(w, rom, w[0x627b]);
    mg_c1_allies_marked(w);
}

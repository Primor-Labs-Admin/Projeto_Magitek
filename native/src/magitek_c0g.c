/* Laco do campo (banco C0): jogo novo, relogios das cenas, entradas, encontros
 * com inimigos e o botao do menu. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define TIMERS 4u
#define SCENES 0xca                                                        /* banco onde os roteiros comecam */
#define ENTRIES 0x40000u
#define DANGER 0x1f6eu                                                     /* sobe a cada passo; o byte alto e a chance em 256 */

static unsigned in_scene(const uint8_t *w){ return rd16(w + 0xe5) || w[0xe7] != SCENES; }
static unsigned lead_of(const uint8_t *w){ return rd16(w + 0x803); }
static unsigned centered(const uint8_t *w, unsigned o){ return !(w[0x86a + o] & 15) && !(w[0x86d + o] & 15); }
static unsigned aligned(const uint8_t *w, unsigned o){ return centered(w, o) && !w[0x869 + o] && !w[0x86c + o]; }
static void scene_at(uint8_t *w, unsigned at, uint8_t bank){
    wr16(w + 0xe5, at);
    wr16(w + 0x5f4, at);
    w[0xe7] = w[0x5f6] = bank;
    wr16(w + 0x594, 0);
    w[0x596] = SCENES;
    w[0x5c7] = 1;
    wr16(w + 0xe8, 3);
}
static void held(uint8_t *w, unsigned o){ w[0x87d + o] = w[0x87c + o]; w[0x87c + o] = 4; }

/* ---- jogo novo ---- */
void mg_c0_scene_none(uint8_t *w){
    wr16(w + 0xe3, 0);
    wr16(w + 0xe8, 0);
    wr16(w + 0xe5, 0);
    w[0xe7] = w[0x596] = SCENES;
    wr16(w + 0x594, 0);
    w[0x5c4] = 1;
    w[0xe2] = 0x80;
    w[0xe1] = 0;
}
void mg_c0_new_game(uint8_t *w, const uint8_t *rom){
    unsigned i;
    memset(w + 0x1600, 0, 0x260);                                          /* fichas e grupos */
    for(i = 0; i < 16; i++) w[0x1600 + 37 * i] = w[0x161e + 37 * i] = 0xff;
    memset(w + 0x1869, w[2], 0x100);                                       /* inventario vazio */
    memset(w + 0x1969, 0, 0x100);
    memset(w + 0x1a69, 0, 4);
    memset(w + 0x1a6e, 0, 0x2df);                                          /* espers, magias e golpes */
    memcpy(w + 0x1cf8, rom + 0xf3c40, 0x30);
    memset(w + 0x1dc9, 0, 0x54);
    memcpy(w + 0x1d2c, rom + 0x47aa0, 0x20);
    memcpy(w + 0x1d29, rom + 0x26f564, 3);
    w[0x565] = 0;
    wr16(w + 0x1d55, 0x7fff);                                              /* cor da letra e das janelas */
    memcpy(w + 0x1d57, rom + 0x2d1c02, 14);
    memset(w + 0x1ff3, 1, 4);
    for(i = 0; i < TIMERS; i++) memset(w + 0x1189 + 6 * i, 0, 5);
    mg_c0_object_table(w);
    w[0x11f1] = 0;
    mg_c0_scene_none(w);
    w[0x58] = w[0x559] = 0;
    mg_c0_flags_clear(w);
    mg_c0_flags_initial(w, rom);
    mg_c0_chests_clear(w, rom);
    scene_at(w, 3, SCENES);
    w[0x87d] = 2;
    w[0x47] = 0;
}

/* ---- cenas que comecam sozinhas ---- */
void mg_c0_timers_step(uint8_t *w){
    unsigned i;
    for(i = 0; i < TIMERS; i++){
        uint8_t *t = w + 0x1189 + 6 * i;
        if(rd16(t)) wr16(t, rd16(t) - 1);
    }
}
/* Um relogio que chegou a zero chama a cena dele. */
void mg_c0_timer_scene(uint8_t *w){
    unsigned i;
    for(i = 0; i < TIMERS; i++){
        uint8_t *t = w + 0x1189 + 6 * i;
        if(rd16(t) || (!rd16(t + 2) && !t[4]) || in_scene(w) || !centered(w, lead_of(w))) continue;
        scene_at(w, rd16(t + 2), (uint8_t)(t[4] + SCENES));
        held(w, rd16(w + 0xda));
        memset(t + 2, 0, 3);
        mg_c0_title_close(w);
        return;
    }
}
/* Casas do mapa que comecam uma cena quando o grupo pisa nelas. */
void mg_c0_step_scene(uint8_t *w, const uint8_t *rom){
    unsigned o = lead_of(w), at, end;
    if(w[0x84] || w[0x59] || !aligned(w, o) || in_scene(w) || (w[0x87c + o] & 15) != 2) return;
    at = ENTRIES + ((rd16(w + 0x82) * 2) & 0xffff);
    end = rd16(rom + at + 2);
    wr16(w + 0x1e, end);
    for(at = rd16(rom + at); at != end; at = (at + 5) & 0xffff){
        const uint8_t *e = rom + ENTRIES + at;
        if(rd16(e) != rd16(w + 0xaf)) continue;
        wr16(w + 0x871 + o, 0);
        wr16(w + 0x873 + o, 0);
        w[0x87e + o] = 0;
        w[0x78e] = 1;
        scene_at(w, rd16(e + 2), (uint8_t)(e[4] + SCENES));
        held(w, o);
        mg_c0_camera_follow(w, (uint16_t)o);
        mg_c0_title_close(w);
        return;
    }
}

/* ---- encontros ---- */
/* O perigo sobe conforme o lugar e as reliquias; devolve 1 quando a luta sai. */
static unsigned ambush(uint8_t *w, const uint8_t *rom, unsigned table){
    unsigned rate = rd16(rom + table + 2 * ((w[0x11df] & 3) << 2 | w[0x1a])), danger;
    if(!rate) return 0;
    danger = rd16(w + DANGER) + rate;
    wr16(w + DANGER, danger > 0xffff ? 0xff00 : danger);
    if(mg_c0_rand_battle(w, rom) >= w[DANGER + 1]) return 0;
    wr16(w + DANGER, 0);
    return 1;
}
static void pick_formation(uint8_t *w, const uint8_t *rom, unsigned zone){ /* tres de 5/16 e uma de 1/16 */
    uint8_t r = mg_c0_rand_formation(w, rom);
    memcpy(w + 0x11e0, rom + 0xf4800 + 8 * zone + 2 * ((r >= 0x50) + (r >= 0xa0) + (r >= 0xf0)), 2);
}
/* Na Veldt aparece quem o grupo ja enfrentou, na ordem dos numeros. */
static void veldt(uint8_t *w, const uint8_t *rom){
    unsigned group, r;
    w[0x1fa5]++;
    for(group = w[0x1fa5] & 0x3f; !w[0x1ddd + group]; group = (group + 1) & 0x3f);
    w[0x1a] = w[0x1ddd + group];
    w[0x1fa5] = (uint8_t)group;
    wr16(w + 0x1e, group * 8);
    for(r = mg_c0_rand_formation(w, rom) & 7; !(w[0x1a] & rom[0xbafc + r]); r = (r + 1) & 7);
    wr16(w + 0x11e0, group * 8 + r);
}
static unsigned world_ambush(uint8_t *w, const uint8_t *rom){
    uint8_t ground = (uint8_t)(w[0x1f64] * 8 | (w[0x11f9] & 7));
    unsigned at;
    wr16(w + 0x11e2, rom[0xc27f + ground]);
    ground &= 7;
    wr16(w + 0x22, rom[0xc28f + ground]);
    wr16(w + 0x20, rom[0xc297 + ground]);
    at = w[0x1f64] << 8 | (w[0x1f61] & 0xe0) | (w[0x1f60] >> 3 & 0x1c);    /* quadrado de 32 x 32 casas */
    wr16(w + 0x1e, at);
    w[0x24] = rom[0xf5400 + (at | w[0x20])];
    if(w[0x24] == 0xff) w[0x11e4] = 0x0f;
    ground = rom[0xf5800 + (at >> 2)] >> (2 * w[0x22]) & 3;
    if(ground == 3) return 0;
    w[0x1a] = ground;
    if(!ambush(w, rom, 0xc29f)) return 0;
    if(w[0x24] == 0xff) veldt(w, rom);
    else{
        pick_formation(w, rom, w[0x24]);
        w[0x11e4] = (w[0x1ed7] & 0x10) >> 1;
    }
    return 1;
}
unsigned mg_c0_world_encounter(uint8_t *w, const uint8_t *rom){
    unsigned found;
    mg_c0_page_restore(w);
    found = world_ambush(w, rom);
    mg_c0_page_keep(w);
    return found;
}
void mg_c0_encounter(uint8_t *w, const uint8_t *rom){
    unsigned o = lead_of(w), map = rd16(w + 0x82);
    if(w[0x84] || w[0x78e] || w[0x1eb9] & 0x20 || in_scene(w) || !(w[0x525] & 0x80) || !aligned(w, o) || !w[0x57]) return;
    w[0x57] = 0;
    wr16(w + 0x78c, rd16(w + 0x78c) + 1);
    w[0x1a] = rom[0xf5880 + (map >> 2)] >> (2 * (map & 3)) & 3;
    if(!ambush(w, rom, 0xc2bf)) return;
    pick_formation(w, rom, rom[0xf5600 + map]);
    wr16(w + 0x11e2, w[0x522] & 0x7f);
    memmove(w + 0x1f66, w + 0x541, 2);
    memmove(w + 0x1fc0, w + 0xaf, 2);
    w[0x11e4] = (w[0x1ed7] & 0x10) >> 1;
    w[0x78b]++;
    wr16(w + 0x871, 0);                                                    /* o original para o objeto 0, nao o da frente */
    wr16(w + 0x873, 0);
    memset(w + 0x73, 0, 12);
    scene_at(w, 0x18, SCENES);
    held(w, o);
    w[0x11fa] = 0x80;
}

/* ---- menu ---- */
/* X abre o menu: marca o pedido e escurece a tela. */
void mg_c0_menu_button(uint8_t *w){
    unsigned o = lead_of(w);
    if(w[0x59] || !(w[6] & 0x40) || w[0x56] || w[0x84] || w[0x4a] || w[0x55e] || in_scene(w)) return;
    if(w[0x87e + o] || !aligned(w, o) || w[0x1eb8] & 4) return;
    w[0x59] = 1;
    mg_c0_fade_out(w);
}

/* ---- nomes na janela ---- */
/* As letras que o mapa usa no titulo, da fonte pequena para o video. */
void mg_c0_map_letters_load(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xf3, rd16(rom + 0xf4a0 + (uint8_t)(w[0x531] * 2)) + 0xf500);
    w[0xf5] = 0xc0;
    wr16(w + 0xf6, 0x633);
    w[0xf8] = 0;
    mg_c0_unpack(w, rom);
}
void mg_c0_map_letters_send(uint8_t *w, const uint8_t *rom){
    unsigned i, j, row, to = 0xc800;
    mg_hw_out(0x2115, 0x80);
    w[0x2c] = w[0x2f] = 0xc0;
    for(i = 0; i < 16; i++){
        unsigned from = w[0x633 + i] * 8 + 0xeea0;
        wr16(w + 0x2a, from);
        for(j = 0; j < 8; j += 2, to += 2){
            const uint8_t *shape = rom + 0xe2a0 + rd16(rom + from + j);
            mg_hw_out16(0x2116, rd16(rom + to));
            for(row = 0; row < 16; row++) mg_hw_out16(0x2118, row < 8 ? shape[row] : 0);
        }
    }
    wr16(w + 0x2d, to);
}
void mg_c0_map_letters(uint8_t *w, const uint8_t *rom){
    mg_c0_map_letters_load(w, rom);
    mg_c0_map_letters_send(w, rom);
}

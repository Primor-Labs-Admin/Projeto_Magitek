/* Primeiro grupo de rotinas do banco C0, o campo: objetos do mapa, grupo,
 * fichas dos personagens, cores, portas e a ponte com os outros modulos.
 * O motor das cenas fica em magitek_c0b.c. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c0.h"
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
/* Os objetos do mapa ficam em $0867, 41 bytes cada; `at` e o deslocamento. */
#define OBJECT 41u
#define NOBODY 0x7d9u                                                      /* objeto vazio, o 49o */
#define CAMERA 0x7b0u
#define PEOPLE 0x290u                                                      /* os 16 personagens vem primeiro */
#define SHEET 37u                                                          /* fichas em $1600 */

/* ---- sorteios e bits ---- */
uint8_t mg_c0_rand(uint8_t *w, const uint8_t *rom){ return rom[0xfd00 + ++w[0x1f6d]]; }
uint8_t mg_c0_rand_battle(uint8_t *w, const uint8_t *rom){
    if(!++w[0x1fa1]) w[0x1fa4] = (uint8_t)(w[0x1fa4] + 0x11);
    return (uint8_t)(rom[0xfd00 + w[0x1fa1]] + w[0x1fa4]);
}
uint8_t mg_c0_rand_formation(uint8_t *w, const uint8_t *rom){
    if(!++w[0x1fa2]) w[0x1fa3] = (uint8_t)(w[0x1fa3] + 0x17);
    return (uint8_t)(rom[0xfd00 + w[0x1fa2]] + w[0x1fa3]);
}
/* Bit `n` de um conjunto da memoria: $1E80 marcas das cenas, $1E40 baus, $1DC9 variaveis da batalha. */
uint8_t mg_c0_bit(const uint8_t *w, uint16_t set, uint16_t n){ return w[set + (n >> 3)] & (uint8_t)(1u << (n & 7)); }
uint8_t mg_c0_flag(const uint8_t *w, uint16_t n){ return mg_c0_bit(w, 0x1e80, n); }
uint8_t mg_c0_flag_1ea0(const uint8_t *w, uint8_t n){ return mg_c0_bit(w, 0x1ea0, n); }
uint8_t mg_c0_flag_1ee0(const uint8_t *w, uint8_t n){ return mg_c0_bit(w, 0x1ee0, n); }
uint8_t mg_c0_flag_1f00(const uint8_t *w, uint8_t n){ return mg_c0_bit(w, 0x1f00, n); }
uint8_t mg_c0_flag_1f20(const uint8_t *w, uint8_t n){ return mg_c0_bit(w, 0x1f20, n); }
uint8_t mg_c0_flag_1f40(const uint8_t *w, uint8_t n){ return mg_c0_bit(w, 0x1f40, n); }
void mg_c0_flags_clear(uint8_t *w){ memset(w + 0x1e80, 0, 0x60); }
void mg_c0_chests_clear(uint8_t *w, const uint8_t *rom){ memset(w + 0x1e40, 0, mg_mod_espers(rom) ? 0x40 : 0x30); }
void mg_c0_flags_initial(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x1ee0, rom + 0xe0a0, 0x80); }
/* $1EB6: para onde o personagem da frente olha (bits 0 a 3) e se A esta apertado (bit 4). */
void mg_c0_facing_flags(uint8_t *w, const uint8_t *rom){
    unsigned at = rd16(w + 0x803);
    w[0x1eb6] = (uint8_t)((w[0x1eb6] & 0xe0) | rom[0xbafc + w[0x87f + at]]);
    w[0x1eb6] = (uint8_t)((w[0x1eb6] & 0xef) | (w[6] & 0x80 ? 0x10 : 0));
}

/* ---- ligacao com os outros modulos ---- */
void mg_c0_page_keep(uint8_t *w){ memmove(w + 0x1200, w, 0x100); }
void mg_c0_page_restore(uint8_t *w){ memmove(w, w + 0x1200, 0x100); }
void mg_c0_screen_off(void){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x2100, 0x80);
    mg_hw_out(0x4200, 0);
}
void mg_c0_screen_on(void){ mg_hw_out(0x4200, 0x81); mg_hw_out(0x2100, 0); }
/* Enderecos das interrupcoes do campo, em $1500. */
void mg_c0_vectors(uint8_t *w){
    static const uint8_t jumps[8] = {0x5c, 0x82, 0x01, 0xc0, 0x5c, 0x62, 0x02, 0xc0};
    memcpy(w + 0x1500, jumps, 8);
}
void mg_c0_sound(uint8_t *w, uint8_t command, uint8_t a, uint8_t b){
    w[0x1300] = command;
    w[0x1301] = a;
    w[0x1302] = b;
    mg_hw_out(MG_HW_SOUND, command);
}
void mg_c0_sound_effect(uint8_t *w, uint8_t effect){ mg_c0_sound(w, 0x18, effect, 0x80); }
/* Abre a tela de menu pedida em $0200. */
void mg_c0_menu(uint8_t *w, const uint8_t *rom){
    unsigned lead;
    mg_c0_screen_off();
    mg_c0_party_order_keep(w);
    mg_c0_party_palettes_keep(w);
    mg_c0_party_places_keep(w);
    mg_c0_page_keep(w);
    memmove(w + 0x1f66, w + 0x541, 2);
    memmove(w + 0x1fc0, w + 0xaf, 2);
    lead = rd16(w + 0x803);
    wr16(w + 0x1fa6, lead);
    w[0x1f68] = w[0x87f + lead];
    w[0x744] = w[0xb2];
    mg_c3_menu(w, rom);
    mg_c0_screen_off();
    mg_c0_page_restore(w);
    mg_c0_party_order_restore(w);
    mg_c0_party_maps_restore(w);
    w[0x565] = w[0x1d4e] & 7;
    w[0x58] = 1;
    w[0x11fa] = 0x80;
    mg_c0_vectors(w);
    w[0x4c] = 0;
}
/* Tira o equipamento conforme a historia pede (C3:0015). */
void mg_c0_menu_gear(uint8_t *w, const uint8_t *rom){
    mg_c0_party_order_keep(w);
    mg_c0_page_keep(w);
    mg_c3_gear_event(w, rom);
    mg_c0_page_restore(w);
    mg_c0_party_order_restore(w);
}

/* ---- grupo ---- */
void mg_c0_party_order_restore(uint8_t *w){ unsigned i; for(i = 0; i < 16; i++) w[0x867 + OBJECT * i] = w[0x1850 + i]; }
void mg_c0_party_order_keep(uint8_t *w){
    unsigned i;
    for(i = 0; i < 16; i++){
        w[0x1a] = w[0x867 + OBJECT * i] & 0xe7;
        w[0x1850 + i] = (uint8_t)((w[0x1850 + i] & 0x18) | w[0x1a]);
    }
}
void mg_c0_party_places_keep(uint8_t *w){                                  /* mapa e casa de cada um */
    unsigned i;
    for(i = 0; i < 16; i++){
        const uint8_t *o = w + OBJECT * i;
        memmove(w + 0x1f81 + 2 * i, o + 0x88d, 2);
        w[0x1fd3 + 2 * i] = (uint8_t)(rd16(o + 0x86a) >> 4);
        w[0x1fd4 + 2 * i] = (uint8_t)(rd16(o + 0x86d) >> 4);
    }
}
void mg_c0_party_maps_restore(uint8_t *w){ unsigned i; for(i = 0; i < 16; i++) memmove(w + 0x88d + OBJECT * i, w + 0x1f81 + 2 * i, 2); }
void mg_c0_party_places_restore(uint8_t *w){
    unsigned i;
    for(i = 0; i < 16; i++){
        uint8_t *o = w + OBJECT * i;
        o[0x869] = o[0x86c] = 0;
        o[0x880] |= 0x20;
        o[0x881] |= 0x20;
        wr16(o + 0x86a, w[0x1fd3 + 2 * i] * 16u);
        wr16(o + 0x86d, w[0x1fd4 + 2 * i] * 16u);
    }
}
void mg_c0_party_palettes_keep(uint8_t *w){ unsigned i; for(i = 0; i < 16; i++) w[0x1f70 + i] = w[0x880 + OBJECT * i] & 0x0e; }
void mg_c0_party_palettes_restore(uint8_t *w){
    unsigned i, k;
    for(i = 0; i < 16; i++) for(k = 0x880; k < 0x882; k++) w[k + OBJECT * i] = (uint8_t)((w[k + OBJECT * i] & 0xf1) | w[0x1f70 + i]);
}
void mg_c0_party_layer_reset(uint8_t *w){ unsigned i; for(i = 0; i < 16; i++) w[0x868 + OBJECT * i] = (uint8_t)((w[0x868 + OBJECT * i] & 0xf8) | 1); }
/* Tabela com o deslocamento de cada objeto. */
void mg_c0_object_table(uint8_t *w){ unsigned i; for(i = 0; i < 49; i++) wr16(w + 0x799 + 2 * i, OBJECT * i); }
void mg_c0_party_map_set(uint8_t *w){
    unsigned y;
    for(y = 0; y < PEOPLE; y += OBJECT) if((w[0x867 + y] & 0x40) && (w[0x867 + y] & 7) == w[0x1a6d]) memmove(w + 0x88d + y, w + 0x82, 2);
}
/* Recalcula os numeros dos membros do grupo atual. */
void mg_c0_party_equip(uint8_t *w, const uint8_t *rom){
    unsigned y;
    w[0x11df] = w[0x1b] = 0;
    for(y = 0; y < PEOPLE; y += OBJECT){
        if((w[0x867 + y] & 0x40) && (w[0x867 + y] & 7) == w[0x1a6d]) mg_c2_equip_update(w, rom, w[0x1b]);
        w[0x1b]++;
    }
}
/* Primeira posicao vaga no grupo `party` (0, 8, $10 ou $18). */
uint8_t mg_c0_party_slot(uint8_t *w, uint8_t party){
    uint8_t slot;
    unsigned y;
    w[0x1a] = party;
    if(!party) return 0;
    for(slot = 0; slot < 0x18; slot = (uint8_t)(slot + 8)){
        for(y = 0; y < PEOPLE; y += OBJECT) if((w[0x867 + y] & 0x40) && (w[0x867 + y] & 7) == party && (w[0x867 + y] & 0x18) == slot) break;
        if(y == PEOPLE) return slot;
    }
    return slot;
}
static void nobody_from(uint8_t *w, unsigned at){ for(; at <= 0x801; at += 2) wr16(w + at, NOBODY); }
/* Um objeto saiu: a fila de quem anda ($07FB) perde ele e os que vinham atras. */
void mg_c0_party_line_cut(uint8_t *w, uint16_t object){
    unsigned at;
    for(at = 0x7fb; at <= 0x801; at += 2) if(rd16(w + at) == object){ nobody_from(w, at); return; }
}
/* Lista de tudo que anda no mapa, em $0803: quem o jogador move, o resto do grupo, os outros. */
void mg_c0_object_order(uint8_t *w){
    unsigned at, x, y;
    mg_hw_wram_seek(0x803);
    w[0x1b] = 0;
    for(at = 0x7fb; at <= 0x801; at += 2){
        y = rd16(w + at);
        if(y == NOBODY) continue;
        if(!(w[0x867 + y] & 0x40)){ nobody_from(w, at); break; }
        if((w[0x867 + y] & 7) != w[0x1a6d]) continue;
        memmove(w + 0x88d + y, w + 0x82, 2);
        mg_hw_wram_put(w, w[at]);
        mg_hw_wram_put(w, w[at + 1]);
        w[0x1b]++;
    }
    for(x = 0; x < 0x20; x += 2){
        y = rd16(w + 0x799 + x);
        if(y == rd16(w + 0x7fb) || y == rd16(w + 0x7fd) || y == rd16(w + 0x7ff) || y == rd16(w + 0x801)) continue;
        if(!(w[0x867 + y] & 0x40) || (w[0x867 + y] & 7) != w[0x1a6d]) continue;
        memmove(w + 0x88d + y, w + 0x82, 2);
        mg_hw_wram_put(w, w[0x1c] = w[0x799 + x]);
        mg_hw_wram_put(w, w[0x1d] = w[0x79a + x]);
        w[0x1b]++;
    }
    mg_hw_wram_put(w, CAMERA & 0xff);
    mg_hw_wram_put(w, CAMERA >> 8);
    w[0x1b]++;
    for(x = 0; x < 0x60; x += 2){
        uint8_t party;
        y = rd16(w + 0x799 + x);
        party = w[0x867 + y] & 7;
        if(!(w[0x867 + y] & 0x40)) continue;
        if(x < 0x20 && party && (party == w[0x1a6d] || rd16(w + 0x88d + y) != rd16(w + 0x82))) continue;
        mg_hw_wram_put(w, w[0x799 + x]);
        mg_hw_wram_put(w, w[0x79a + x]);
        w[0x1b]++;
    }
    w[0xdd] = (uint8_t)(w[0x1b] * 2);
    w[0x798] = 0;
}
/* Depois de mudar o grupo: todos na casa do lider, e o novo primeiro da fila assume. */
void mg_c0_party_leader(uint8_t *w){
    unsigned old = rd16(w + 0x803), x, i;
    wr16(w + 0x1e, old);
    memcpy(w + 0x26, w + 0x86a + old, 2);
    memcpy(w + 0x28, w + 0x86d + old, 2);
    w[0x1a] = 0x20;
    for(i = 0; i < 16; i++){
        uint8_t who = w[0x1850 + i];
        x = OBJECT * i;
        if((who & 7) != w[0x1a6d]) continue;
        memcpy(w + 0x86a + x, w + 0x26, 2);
        memcpy(w + 0x86d + x, w + 0x28, 2);
        memcpy(w + 0x20, w + 0x87a + x, 2);
        w[0x869 + x] = w[0x86c + x] = 0;
        w[0x2000 + rd16(w + 0x20)] = 0xff;
        if((who & 0x18) < w[0x1a]){ w[0x1a] = who & 0x18; wr16(w + 0x7fb, x); }
    }
    x = rd16(w + 0x7fb);
    w[0x867 + x] |= 0x80;
    if(x != old){
        uint8_t *n = w + x, *o = w + old;
        memcpy(n + 0x87a, o + 0x87a, 2);
        w[0x1a] = o[0x880] & 0x30;
        n[0x880] = (uint8_t)((n[0x880] & 0xcf) | w[0x1a]);
        w[0x1a] = o[0x881] & 0x30;
        n[0x881] = (uint8_t)((n[0x881] & 0xcf) | w[0x1a]);
        n[0x868] = o[0x868];
        n[0x87e] = o[0x87e];
        n[0x87f] = o[0x87f];
        n[0x877] = o[0x877];
        n[0x87c] = n[0x87d] = o[0x87c];
        o[0x87c] = o[0x87d] = 0;
        o[0x867] &= 0x7f;
        w[0x1850 + old / OBJECT] = o[0x867];
        n[0x867] |= 0x80;
        w[0x1850 + x / OBJECT] = n[0x867];
    }
    nobody_from(w, 0x7fd);
    w[0x798] = 1;
}
/* Troca para o proximo grupo (partes do jogo com varios grupos). */
void mg_c0_party_next(uint8_t *w){
    unsigned y, lead;
    w[0x1ff3 + w[0x1a6d]] = w[0xb2];
    do {
        w[0x1a6d] = w[0x1a6d] + 1u == 4 ? 1 : (uint8_t)(w[0x1a6d] + 1);
        w[0x1a] = 0x20;
        wr16(w + 0x7fb, NOBODY);
        for(y = 0; y < PEOPLE; y += OBJECT){
            uint8_t who = w[0x867 + y];
            if((who & 0x40) && (who & 7) == w[0x1a6d] && (who & 0x18) < w[0x1a]){ w[0x1a] = who & 0x18; wr16(w + 0x7fb, y); }
        }
        y = rd16(w + 0x7fb);
        if(y == NOBODY) w[0x1ff3 + w[0x1a6d]] = w[0xb2];
    } while(y == NOBODY);
    lead = rd16(w + 0x803);
    if(y == lead) return;
    nobody_from(w, 0x7fd);
    w[0x87c + y] = w[0x87d + y] = w[0x87c + lead];
    w[0x87c + lead] = w[0x87d + lead] = 0;
    w[0x1a] = (uint8_t)(w[0x87f + lead] << 3);
    w[0x868 + lead] = (uint8_t)((w[0x868 + lead] & 0xe7) | w[0x1a]);
    if(rd16(w + 0x88d + y) == rd16(w + 0x82)){                             /* no mesmo mapa: so a camera muda */
        w[0x58] = 1;
        w[0x11fa] = 0x80;
        w[0x1fc0] = w[0x1f66] = w[0x87a + y];
        w[0x1fc1] = w[0x1f67] = w[0x87b + y];
    } else {
        w[0x11fa] = 0x80;
        memcpy(w + 0x1f64, w + 0x88d + y, 2);
        w[0x1fc0] = (uint8_t)(rd16(w + 0x86a + y) >> 4);
        w[0x1fc1] = (uint8_t)(rd16(w + 0x86d + y) >> 4);
        w[0x743] = 0x80;
    }
    mg_c0_fade_out(w);
    w[0x84] = 1;
    mg_c0_party_places_keep(w);
    w[0x744] = w[0x1ff3 + w[0x1a6d]] & 3;
}
/* Botao que troca de grupo, quando a historia permite. */
void mg_c0_party_next_button(uint8_t *w){
    unsigned lead;
    if(!(w[0x1eb9] & 0x40) || w[0x84] || w[0x55e] || rd16(w + 0xe5) || w[0xe7] != 0xca) return;
    lead = rd16(w + 0x803);
    if(w[0x869 + lead] || (w[0x86a + lead] & 15) || w[0x86c + lead] || (w[0x86d + lead] & 15)) return;
    if(!(w[7] & 0x40)) w[0x762] = 1;
    else if(w[0x762]){ w[0x762] = 0; mg_c0_party_next(w); }
}
/* Volta de uma tela ou outro modulo ao mapa, com o grupo salvo. */
void mg_c0_party_load(uint8_t *w){
    unsigned lead, i;
    w[0x58] = 0;
    w[0x868 + rd16(w + 0x803)] = 1;
    mg_c0_party_order_restore(w);
    for(i = 0; i < 16; i++){
        uint8_t *o = w + OBJECT * i;
        o[0x878] = w[0x1600 + SHEET * i];
        o[0x879] = w[0x1601 + SHEET * i];
        o[0x87c] = o[0x87d] = 0;
        o[0x868] = 1;
    }
    lead = rd16(w + 0x1fa6);
    wr16(w + 0x7fb, lead);
    w[0x87c + lead] = 2;
    w[0x743] = w[0x1f68];
    mg_c0_party_palettes_restore(w);
    nobody_from(w, 0x7fd);
    mg_c0_object_order(w);
    mg_c0_party_layer_reset(w);
    w[0x11fa] = 0x80;
    w[0x84] = 1;
}

/* ---- objetos ---- */
/* Lugar de desenho para um objeto novo: a primeira vaga de $10F7. */
void mg_c0_sprite_take(uint8_t *w, uint16_t object){
    unsigned x;
    for(x = 0; x < 0x2e && rd16(w + 0x10f7 + x) != CAMERA; x += 2){}
    wr16(w + 0x10f7 + x, object);
    w[0x88f + object] = (uint8_t)x;
}
void mg_c0_sprite_free(uint8_t *w, uint16_t object){ wr16(w + 0x10f7 + w[0x88f + object], CAMERA); }

/* ---- fichas ---- */
/* Nivel medio de quem ja entrou no grupo, no maximo 99. */
uint8_t mg_c0_level_mean(uint8_t *w){
    unsigned i, met = rd16(w + 0x1ede), sum = 0, mean;
    w[0x1b] = 0;
    for(i = 0; i < 14; i++) if(met >> i & 1){ sum += w[0x1608 + SHEET * i]; w[0x1b]++; }
    wr16(w + 0x20, met >> 14);
    wr16(w + 0x1e, sum);
    mean = w[0x1b] ? (sum / w[0x1b]) & 0xff : 3;
    return (uint8_t)(mean < 99 ? mean : 99);
}
/* O que Terra, Celes, Cyan e Sabin ja sabem no nivel em que entram. */
void mg_c0_skills_natural(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    uint8_t who = w[0x1600 + sheet], level = w[0x1608 + sheet];
    unsigned x;
    if(who == 0 || who == 6){
        unsigned list = who ? 0x2ce3e0u : 0x2ce3c0u, known = who ? 0x1bb2 : 0x1a6e;
        for(x = 0; x < 0x20 && rom[list + x + 1] <= level; x += 2) w[known + rom[list + x]] = 0xff;
    } else if(who == 2 || who == 5){
        unsigned list = who == 2 ? 0x26f490u : 0x26f498u;
        for(x = 0; x < 8 && rom[list + x] <= level; x++){}
        w[0x1b] = (uint8_t)x;
        w[who == 2 ? 0x1cf7 : 0x1d28] |= rom[0xa22c + x];
    }
}
/* Experiencia que corresponde ao nivel da ficha. */
void mg_c0_exp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    uint32_t sum = 0;
    unsigned x = 0;
    w[0x1b] = w[0x1608 + sheet];
    while(--w[0x1b]){ sum += rd16(rom + 0x2d8220 + x); x += 2; }
    sum <<= 3;
    w[0x1611 + sheet] = w[0x2a] = (uint8_t)sum;
    w[0x1612 + sheet] = w[0x2b] = (uint8_t)(sum >> 8);
    w[0x1613 + sheet] = w[0x2c] = (uint8_t)(sum >> 16);
}
static void points_from_level(uint8_t *w, const uint8_t *rom, unsigned sheet, unsigned base, unsigned gains, unsigned to){
    unsigned x = 0, sum = rom[base + w[0x1600 + sheet] * 0x16u];
    w[0x1b] = w[0x1608 + sheet];
    while(--w[0x1b]) sum += rom[gains + x++];
    wr16(w + 0x1e, sum);
    wr16(w + to + sheet, sum);
}
void mg_c0_hp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet){ points_from_level(w, rom, sheet, 0x2d7ca0, 0x26f4a0, 0x160b); }
void mg_c0_mp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet){ points_from_level(w, rom, sheet, 0x2d7ca1, 0x26f502, 0x160f); }
/* Soma os ganhos dos niveis entre $20 e $22. */
static void points_grow(uint8_t *w, const uint8_t *rom, unsigned gains, unsigned at, unsigned max){
    unsigned v = rd16(w + at) & 0x3fff, x;
    for(x = rd16(w + 0x20); x != rd16(w + 0x22); x = (x + 1) & 0xffff) v = (v + rom[gains + x]) & 0xffff;
    if(v > max) v = max;
    wr16(w + 0x1e, v);
    wr16(w + at, v);
}
void mg_c0_hp_grow(uint8_t *w, const uint8_t *rom, uint16_t sheet){ points_grow(w, rom, 0x26f4a0, 0x160bu + sheet, 9999); }
void mg_c0_mp_grow(uint8_t *w, const uint8_t *rom, uint16_t sheet){ points_grow(w, rom, 0x26f502, 0x160fu + sheet, 999); }
/* Maximo com o bonus das reliquias (bits 14 e 15: +1/4, +1/2, +1/8), em $1E. */
static unsigned points_max(uint8_t *w, unsigned at, unsigned max){
    unsigned v = rd16(w + at) & 0x3fff, sum = v;
    wr16(w + 0x20, v >> 1);
    wr16(w + 0x22, v >> 2);
    wr16(w + 0x24, v >> 3);
    switch(w[at + 1] & 0xc0){
        case 0x40: sum += v >> 2; break;
        case 0x80: sum += v >> 1; break;
        case 0xc0: sum += v >> 3; break;
    }
    wr16(w + 0x1e, sum > max ? max : sum);
    return sum;
}
unsigned mg_c0_hp_max(uint8_t *w, uint16_t sheet){ return points_max(w, 0x160bu + sheet, 9999); }
unsigned mg_c0_mp_max(uint8_t *w, uint16_t sheet){ return points_max(w, 0x160fu + sheet, 999); }
/* Poe um item no inventario (o numero em $1A). */
void mg_c0_item_add(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0x100; x++) if(w[0x1869 + x] == w[0x1a]){ if(w[0x1969 + x] != 99) w[0x1969 + x]++; return; }
    for(x = 0; w[0x1869 + x] != 0xff; x++){}
    w[0x1869 + x] = w[0x1a];
    w[0x1969 + x] = 1;
}

/* ---- cores ---- */
/* Cor pedida por um comando de cena: vermelho em $1A, azul em $1B, verde em $20. Devolve a operacao. */
uint8_t mg_c0_tint_color(uint8_t *w, const uint8_t *rom, uint8_t what){
    unsigned x = (what & 3u) * 2, green = 0;
    w[0x1a] = what & 0x10 ? rom[0xa76c + x] : 0;
    w[0x1b] = what & 4 ? rom[0xa774 + x] : 0;
    if(what & 8) green = rd16(rom + 0xa77c + x);
    if(what & 0x80){
        w[0x1a] = ~w[0x1a] & 0x1f;
        w[0x1b] = ~w[0x1b] & 0x7c;
        green = ~green & 0x3e0;
    }
    wr16(w + 0x20, green);
    return what >> 5;
}
/* Aplica `how` a cada cor entre $DF e $E0 da paleta em `to`; `from` e a paleta original. */
static void tint(uint8_t *w, unsigned to, unsigned from, uint8_t how){
    uint8_t y = w[0xdf], end = w[0xe0];
    do {
        uint8_t *p = w + to + y;
        const uint8_t *q = w + from + y;
        unsigned c = rd16(p), g = c & 0x3e0, limit;
        uint8_t r = c & 0x1f, b = p[1] & 0x7c, hold = 0;
        switch(how){
            case 1:                                                        /* sobe ate a cor */
                if(r < w[0x1a]) r++;
                if(b < w[0x1b]) b = (uint8_t)(b + 4);
                if(g < rd16(w + 0x20)) g += 0x20;
                break;
            case 4:                                                        /* desce ate a cor */
                if(r > w[0x1a]) r--;
                if(b > w[0x1b]) b = (uint8_t)(b - 4);
                if(g > rd16(w + 0x20)) g -= 0x20;
                break;
            case 3: case 6:                                                /* volta ao original, um passo por vez */
                w[0x1a] = q[0] & 0x1f;
                w[0x1b] = q[1] & 0x7c;
                limit = rd16(q) & 0x3e0;
                hold = r >= w[0x1a];
                if(r != w[0x1a]) r = (uint8_t)(how == 3 ? r - 1 : r + 1);
                hold = b >= w[0x1b];
                if(b != w[0x1b]) b = (uint8_t)(how == 3 ? b - 4 - !hold : b + 4 + hold);
                wr16(w + 0x20, limit);
                hold = g >= limit;
                if(g != limit) g = how == 3 ? g - 0x20 - !hold : g + 0x20 + hold;
                break;
            case 2:                                                        /* soma */
                r = (uint8_t)(r + w[0x1a]); if(r > 0x1f) r = 0x1f;
                b = (uint8_t)(b + w[0x1b]); if(b > 0x7c) b = 0x7c;
                g = (g + rd16(w + 0x20)) & 0xffff; if(g > 0x3e0) g = 0x3e0;
                break;
            default:                                                       /* tira */
                r = (uint8_t)(r - w[0x1a]); if(r & 0x80) r = 0;
                b = (uint8_t)(b - w[0x1b]); if(b & 0x80) b = 0;
                g = (g - rd16(w + 0x20)) & 0xffff; if(g & 0x8000) g = 0;
        }
        w[0x1e] = r;
        w[0x1f] = b;
        wr16(p, (g & 0xffff) | r | (unsigned)b << 8);
        y = (uint8_t)(y + 2);
    } while(y != end);
}
/* Uma volta da mudanca de cor na paleta do mapa (`objects` 0) ou dos objetos (1). */
void mg_c0_tint(uint8_t *w, uint8_t how, uint8_t objects){
    unsigned to = 0x7400 + 0x100u * objects, from = 0x7200 + 0x100u * objects;
    if(how == 2){ w[0x1a] = 0x1f; w[0x1b] = 0x7c; wr16(w + 0x20, 0x3e0); }
    if(how == 5){
        w[0x1a] = (uint8_t)(w[0x1a] + 4);
        w[0x1b] = (uint8_t)(w[0x1b] + 0x10);
        wr16(w + 0x20, rd16(w + 0x20) + 0x80);
    }
    if(how && how < 7) tint(w, to, from, how);
    else memcpy(w + to, w + from, 0x100);
}
void mg_c0_fade_out(uint8_t *w){ w[0x4a] = 0x90; w[0x4c] = 0xf0; }
/* Cor fixa por cima da tela: `what` traz cor, forca e velocidade. */
void mg_c0_flash_set(uint8_t *w, const uint8_t *rom, uint8_t what){
    w[0x1a] = what & 0xe0;
    w[0x54] = (uint8_t)((((what & 7) << 2) + 3) | w[0x1a]);
    w[0x4b] = rom[0x1143 + ((what & 0x18) >> 3)];
}
static void flash(uint8_t *w, const uint8_t *rom, uint8_t what, uint8_t math){
    w[0x4f] = w[0x4e];
    w[0x53] = w[0x52];
    w[0x52] = 0;
    w[0x4e] = math;
    mg_c0_flash_set(w, rom, what);
    w[0x4d] = 0;
}
void mg_c0_flash_add(uint8_t *w, const uint8_t *rom, uint8_t what){ flash(w, rom, what, 7); }
void mg_c0_flash_sub(uint8_t *w, const uint8_t *rom, uint8_t what){ flash(w, rom, what, 0x87); }
/* Anda um quadro com a cor fixa e grava as listas que o video le por linha. */
void mg_c0_flash_step(uint8_t *w){
    uint8_t light;
    unsigned i;
    if(w[0x4b] & 0x80){
        uint8_t limit = (uint8_t)((w[0x54] & 0x1f) << 3);
        w[0x4d] = (uint8_t)(w[0x4d] + (w[0x4b] & 0x7f));
        if(limit < w[0x4d]) w[0x4d] &= 0xf8;
    } else if(w[0x4d]) w[0x4d] = (uint8_t)(w[0x4d] - w[0x4b]);
    else { w[0x4e] = w[0x4f]; w[0x52] = w[0x53]; w[0x4b] = 0; }
    w[0x0e] = w[0x4d] >> 3;
    light = w[0x0e] && (w[0x54] & 0xe0) ? (uint8_t)((w[0x54] & 0xe0) | w[0x0e]) : 0xe0;
    for(i = 0; i < 16; i += 2){
        w[0x8753 + i] = light;
        w[0x8c64 + i] = w[0x4e];
        w[0x8c63 + i] = w[0x50];
        w[0x8164 + i] = w[0x52];
    }
}
/* Faixas brancas do efeito de tela, alternadas a cada volta. */
void mg_c0_lines_reset(uint8_t *w){
    unsigned i;
    mg_hw_wram_seek(++w[0x566] & 1 ? 0x8e53 : 0x8cb3);
    for(i = 0; i < 0xd0; i++){ mg_hw_wram_put(w, 0xff); mg_hw_wram_put(w, 0); }
}

/* ---- mapa ---- */
/* Transparencias do mapa: a linha $0540 da tabela. */
void mg_c0_map_blend(uint8_t *w, const uint8_t *rom){
    const uint8_t *line = rom + 0xfe00 + (uint8_t)(w[0x540] * 3);
    w[0x4f] = line[0];
    w[0x50] = 0x22;
    if(!w[0x4b]) w[0x4e] = w[0x4f];
    w[0x51] = line[1] | 1;
    w[0x53] = line[2];
    mg_hw_out(0x212d, w[0x53]);
    if(!w[0x4b]) w[0x52] = w[0x53];
}
/* Velocidade de camada: valor com sinal, em 1/16 de ponto por quadro. */
static unsigned speed(uint8_t v){ return v & 0x80 ? 0u - (uint8_t)-v * 16u : v * 16u; }
void mg_c0_map_scroll(uint8_t *w, const uint8_t *rom){
    const uint8_t *line = rom + 0xfe40 + (uint8_t)(w[0x536] << 3);
    unsigned i;
    for(i = 0; i < 4; i++) wr16(w + 0x54b + 2 * i, speed(line[i]));
    memcpy(w + 0x553, line + 4, 4);
}
void mg_c0_map_sizes(uint8_t *w, const uint8_t *rom){
    const uint8_t *mask = rom + 0x177a;
    uint8_t a = w[0x537], b = w[0x538];
    w[0x89] = mask[a & 3];
    w[0x88] = mask[a >> 2 & 3];
    w[0x87] = mask[a >> 4 & 3];
    w[0x86] = mask[a >> 6];
    w[0x8b] = mask[b >> 4 & 3];
    w[0x8a] = mask[b >> 6];
    w[0x591] = b & 1;
    w[0x592] = w[0x593] = b >> 1 & 1;                                      /* o original le o mesmo bit duas vezes */
}
/* A camera comeca no personagem, sem passar da borda do mapa. */
void mg_c0_map_camera(uint8_t *w){
    unsigned i;
    memmove(w + 0x1f66, w + 0x1fc0, 2);
    if(!rd16(w + 0x53e)){ w[0x62c] = w[0x62e] = 0; w[0x62d] = w[0x62f] = 0xff; }
    else {
        w[0x62c] = 8;
        w[0x62d] = (uint8_t)(w[0x53e] - 7);
        w[0x62e] = 7;
        w[0x62f] = (uint8_t)(w[0x53f] - 7);
    }
    for(i = 0; i < 2; i++){
        uint8_t low = w[0x62c + 2 * i], high = w[0x62d + 2 * i], *at = w + 0x1f66 + i;
        if(low >= *at) *at = low;
        else if(high < *at) *at = high;
    }
}
void mg_c0_map_scroll_reset(uint8_t *w, const uint8_t *rom){
    memset(w + 0x5b, 0, 0x24);
    memset(w + 0x547, 0, 12);
    memset(w + 0x585, 0, 6);
    mg_c0_map_sizes(w, rom);
    mg_c0_map_camera(w);
}
/* Posicao das camadas a partir da camera, em pontos ($5C, $60, $64, $68, $6C, $70). */
void mg_c0_map_place(uint8_t *w){
    static const uint8_t mask[4] = {0x88, 0x89, 0x8a, 0x8b};
    unsigned i, at, v;
    wr16(w + 0x5c, (w[0x541] - 7u) * 16);
    wr16(w + 0x60, (w[0x542] - 7u) * 16);
    for(i = 0; i < 4; i++){
        at = w[0x532 + i] * 16u + w[0x553 + i] * (unsigned)w[0x541 + (i & 1)];
        v = w[mask[i]] * 16u | 15;
        wr16(w + 0x1e, v);
        wr16(w + 0x20, at);
        w[0x543 + i] = (uint8_t)((at & 0xffff) >> 4) & w[mask[i]];
        wr16(w + 0x64 + 4 * i, (at - 0x70) & v);
    }
}
/* Baus que ja foram abertos aparecem abertos. */
void mg_c0_chests_draw(uint8_t *w, const uint8_t *rom){
    unsigned map = (rd16(w + 0x82) * 2) & 0xffff, x = rd16(rom + 0x2d82f4 + map), end = rd16(rom + 0x2d82f6 + map);
    wr16(w + 0x1e, end);
    for(; x != end; x = (x + 5) & 0xffff){
        const uint8_t *chest = rom + 0x2d8634 + x;
        uint8_t *tile = w + 0x10000 + rd16(chest);
        w[0x2a] = chest[0]; w[0x2b] = chest[1]; w[0x2c] = chest[2];
        if(mg_c0_bit(w, 0x1e40, rd16(chest + 2) & 0x1ff) && *tile == 0x13) *tile = 0x12;
    }
}
/* Remendo de blocos no mapa: largura, altura e blocos em ($8C), para $8F/$90 mais a camada em $2B. */
void mg_c0_map_patch(uint8_t *w, const uint8_t *rom){
    unsigned from = rd16(w + 0x8c) | (unsigned)w[0x8e] << 16, x, wide;
    w[0x2f] = 0x7f;
    w[0x2a] = w[0x8f];
    w[0x2b] = w[0x2e] = (uint8_t)(w[0x90] + w[0x2b]);
    wide = mg_c0_peek(w, rom, from++);
    wr16(w + 0x26, wide);
    w[0x28] = w[0x29] = mg_c0_peek(w, rom, from++);
    do {
        w[0x2d] = w[0x2a];
        x = wide;
        do { w[0x10000u + rd16(w + 0x2d)] = mg_c0_peek(w, rom, from++); w[0x2d]++; } while((x = (x - 1) & 0xffff) != 0);
        w[0x2e]++;
    } while(--w[0x29]);
    w[0x2b] &= 0x3f;
}
uint8_t mg_c0_peek(const uint8_t *w, const uint8_t *rom, uint32_t at){
    at &= 0xffffffu;
    if((at >> 17) == 0x3f) return w[at & 0x1ffffu];
    if(at >= 0xc00000u && at < 0xf00000u) return rom[at - 0xc00000u];
    return (at & 0x7fffffu) < 0x400000u && (at & 0xffffu) < 0x2000u ? w[at & 0xffffu] : 0;
}

/* ---- portas ---- */
/* Guarda o mapa e a casa de agora como caminho de volta. */
void mg_c0_return_keep(uint8_t *w){
    wr16(w + 0x1f69, rd16(w + 0x82) & 0x1ff);
    memmove(w + 0x1f6b, w + 0xaf, 2);
    w[0x1fd2] = w[0x87e + rd16(w + 0x803)];
}
/* Caminho de volta: sai um passo adiante da porta, virado para fora. */
void mg_c0_return_step(uint8_t *w, const uint8_t *rom){
    uint8_t side = (w[0x1fd2] & 3) ^ 2;
    w[0x1f68] = side ^ 0x80;
    w[0x1f6b] = (uint8_t)(w[0x1f6b] + rom[0x1a6f + side]);
    w[0x1f6c] = (uint8_t)(w[0x1f6c] + rom[0x1a73 + side]);
}
static void leave(uint8_t *w){ w[0x84] = 1; mg_c0_party_places_keep(w); mg_c0_fade_out(w); }
/* Usa a saida cujo destino comeca em `to`: mapa e opcoes, depois a casa. */
static void door_take(uint8_t *w, const uint8_t *rom, const uint8_t *base, const uint8_t *to, unsigned area){
    unsigned map = rd16(to);
    if(map & 0x200) mg_c0_return_keep(w);
    if((map & 0x1ff) == 0x1ff){                                            /* volta por onde entrou */
        mg_c0_return_step(w, rom);
        wr16(w + 0x1f64, (map & 0xfe00) | rd16(w + 0x1f69));
        if(rd16(w + 0x1f69) < 3){ memmove(w + 0x1f60, w + 0x1f6b, 2); w[0x84] = 1; if(area) mg_c0_party_places_keep(w); mg_c0_fade_out(w); return; }
        w[0x743] = w[0x1f68];
        w[0x745] = base[rd16(w + 0x1f69) + (area ? 4 : 3)] & 8;            /* o original troca o indice: le de outra saida */
        mg_c0_fade_out(w);
        w[0x11fa] = 0x80;
        if(!area){ memmove(w + 0x1f66, w + 0x1f6b, 2); leave(w); }
        return;
    }
    wr16(w + 0x1f64, map);
    if((map & 0x1ff) < 3){ memcpy(w + 0x1f60, to + 2, 2); leave(w); return; }  /* mapa-mundi */
    memcpy(w + 0x1fc0, to + 2, 2);
    w[0x743] = to[1] >> 4 & 3;
    w[0x745] = to[1] & 8;
    w[0x744] = to[1] & 4 ? 2 : 1;
    leave(w);
    w[0x11fa] = 0x80;
}
/* Saidas compridas (uma fila de casas). */
void mg_c0_doors_long(uint8_t *w, const uint8_t *rom){
    const uint8_t *base = rom + 0x2df480;
    unsigned map = (rd16(w + 0x82) * 2) & 0xffff, x = rd16(base + map), end = rd16(base + map + 2);
    uint8_t px = w[0xaf], py = w[0xb0];
    wr16(w + 0x1e, end);
    for(; x != end; x = (x + 7) & 0xffff){
        const uint8_t *door = base + x;
        unsigned down = door[2] >> 7, from = door[down], here = down ? py : px;
        w[0x26] = w[0x28] = 0;
        w[0x1a] = door[2] & 0x7f;
        if(door[!down] != (down ? px : py) || here < from) continue;
        w[down ? 0x28 : 0x26] = (uint8_t)(here - from);
        if((uint8_t)(from + w[0x1a]) < here) continue;
        w[0x78e] = 1;
        door_take(w, rom, base, door + 3, 1);
        return;
    }
}
void mg_c0_doors_short(uint8_t *w, const uint8_t *rom){
    const uint8_t *base = rom + 0x1fbb00;
    unsigned map = (rd16(w + 0x82) * 2) & 0xffff, x = rd16(base + map), end = rd16(base + map + 2);
    wr16(w + 0x1e, end);
    for(; x != end; x = (x + 6) & 0xffff) if(rd16(base + x) == rd16(w + 0xaf)){
        wr16(w + 0x78e, 1);
        door_take(w, rom, base, base + x + 2, 0);
        return;
    }
}
/* A cada passo inteiro, fora de cena: o personagem esta em uma saida? */
void mg_c0_doors_check(uint8_t *w, const uint8_t *rom){
    unsigned lead = rd16(w + 0x803);
    if(w[0x84] || w[0x59] || w[0x85] || w[0x56] || (w[0x86a + lead] & 15) || (w[0x86d + lead] & 15) || rd16(w + 0xe5) || w[0xe7] != 0xca) return;
    if((w[0xb8] & 4) && w[0xb2] != 1) return;                              /* em cima de uma ponte */
    mg_c0_doors_long(w, rom);
    mg_c0_doors_short(w, rom);
}

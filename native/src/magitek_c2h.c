/* Oitavo grupo de rotinas do banco C2: o comeco e o fim da batalha. Monta o
 * grupo, as magias, os menus e o inventario; no fim reparte experiencia,
 * magias, itens e dinheiro e devolve tudo a ficha dos personagens. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c2.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void add16(uint8_t *p, unsigned v){ wr16(p, rd16(p) + v); }
/* Apaga os bits v e diz se algum estava aceso. */
static unsigned take(uint8_t *p, unsigned v){ unsigned had = *p & v; *p = (uint8_t)(*p & ~v); return had; }
/* Acende os bits v e diz se algum ja estava aceso. */
static unsigned give(uint8_t *p, unsigned v){ unsigned had = *p & v; *p = (uint8_t)(*p | v); return had; }
/* Lista de magias aprendidas do personagem em $1A6E (54 bytes cada). */
static unsigned magic_list(uint8_t id){ return 0x1a6eu + id * 54u; }

/* ---- comeco da batalha ---- */
/* Magia ou item usado no menu de fora da batalha; x = 0 magia, 2 item. */
void mg_c2_menu_effect(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t a){
    if(x) { mg_c2_item_effect(w, rom, a, x, 0); w[0x11a2] |= 1; }
    else mg_c2_menu_magic(w, rom, a);
    mg_c2_status_plan(w);
    mg_c2_status_merge(w);
}
/* Listas de magia dos quatro menus, na ordem escolhida em Config. */
void mg_c2_magic_lists(uint8_t *w, const uint8_t *rom){
    uint8_t v;
    int i, n = 0, who, kind = w[0x1d54] & 7;
    memset(w + 0x30ba, 0, 0x1b);
    memset(w + 0x11a0, 0xff, 0x36);
    for(i = 23; i >= 0; i--) if(w[0x1d29 + i / 8] & (1u << (i % 8))){
        w[0x3a87]++;
        w[0x310f + i] = (uint8_t)(i + 0x37);
        w[0x306a + i] = (uint8_t)(i + 0x8b);
    }
    for(who = 6; who >= 0; who -= 2){
        uint8_t id = w[0x3ed8 + who];
        unsigned known = magic_list(id);
        if(id >= 12) continue;
        wr16(w + 0xf0, known);
        for(i = 53; i >= 0; i--) if(w[known + (unsigned)i] == 0xff) w[0x3034 + i] = (uint8_t)i;
    }
    for(i = 53; i >= 0; i--){
        v = w[0x3034 + i];
        if(v >= 0x36) continue;
        v = (uint8_t)(v + rom[(v < 0x18 ? 0x2574bu : v < 0x2d ? 0x25751u : 0x25757u) + (unsigned)kind]);
        w[0x11a0 + v] = (uint8_t)i;
    }
    memset(w + 0x3034, 0xff, 0x36);
    for(i = 0; i < 0x36; i += 3){                                          /* so as linhas de tres com alguma magia */
        const uint8_t *row = w + 0x11a0 + i;
        if((row[0] & row[1] & row[2]) == 0xff) continue;
        memcpy(w + 0x3034 + n, row, 3);
        n += 3;
    }
    for(i = 53; i >= 0; i--) if((v = w[0x3034 + i]) != 0xff) w[0x3084 + v] = (uint8_t)(i + 1);
    for(i = 0x4d; i >= 0; i--){
        unsigned at, cost;
        uint8_t high;
        v = w[0x3034 + i];
        if(v == 0xff) continue;
        at = 0x208eu + 4u * w[0x3084 + v];
        cost = mg_c2_magic_target_cost(rom, v);
        high = (uint8_t)(cost >> 8);
        if(i == 0x44) high = (uint8_t)(w[0x1863] << 1 | (w[0x1864] >= 0x1e));  /* GP Rain */
        for(who = 0; who < 4; who++, at += 0x13c){
            w[at] = v >= 0x8b ? (uint8_t)(v - 0x8b) : v;
            w[at + 2] = (uint8_t)cost;
            w[at + 3] = high;
        }
    }
}
/* Tira da lista do personagem o que ele nao sabe e poe o esper e os custos. */
void mg_c2_magic_own(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned list = rd16(w + 0x302c + x), cost;
    uint8_t id = w[0x3ed8 + x], esper;
    int i;
    w[0xf8] = w[0x3c45 + x];
    w[0xf6] = 0;
    wr16(w + 0xf2, list);
    wr16(w + 0xf4, list + 3);
    w[0xf7] = esper = w[0x161e + rd16(w + 0x3010 + x)];
    if(!(esper & 0x80)){
        w[0x3344 + x] = esper;
        w[list] = esper;
        cost = mg_c2_magic_target_cost(rom, (uint8_t)(esper + 0x36));
        w[list + 2] = w[0x3345 + x] = (uint8_t)cost;
        w[list + 3] = mg_c2_mp_cost_relics(w, (uint8_t)(cost >> 8));
    }
    if(id < 12) wr16(w + 0xf0, magic_list(id));
    for(i = 0x138; i; i -= 4){
        uint8_t *p = w + list + i, spell = *p, keep;
        if(spell == 0xff) keep = 0;
        else if(id == 12) keep = 1;                                        /* Gogo ve tudo que o grupo sabe */
        else if(id > 12) keep = 0;
        else keep = i >= 0xdc || w[(rd16(w + 0xf0) + spell) & 0xffffu] == 0xff;
        if(keep){
            if(i < 0xdc) w[0xf6]++;
            p[3] = mg_c2_mp_cost_relics(w, p[3]);
        } else { p[3] = 0; p[0] = 0xff; }
    }
    w[0x3cf8 + x] = w[0xf6];
}
/* Comando que precisa de alguma coisa para aparecer; 0xFF = some do menu. */
static uint8_t command_allowed(uint8_t *w, uint8_t x, uint8_t c){
    switch(c){
    case 0x03:                                                             /* Morph */
        if(w[0x3ebc] & 4){
            if(!(w[0x3ebb] & 4)) return c;
            w[0x3de9 + x] |= 8;
            w[0x1cf6] = 0xff;
        }
        return 0xff;
    case 0x11: return w[0x11e4] & 2 ? c : 0xff;                            /* Leap */
    case 0x13: return w[0x1d4c] ? c : 0xff;                                /* Dance */
    case 0x02: case 0x17:                                                  /* Magic e X-Magic */
        if(!w[0xf6] && w[0xf7] == 0xff) return 0xff;
        break;
    case 0x0c: break;                                                      /* Lore */
    default: return c;
    }
    w[0xf8] |= 1;                                                          /* usa pontos de magia */
    return c;
}
/* Os quatro comandos do menu, com armadura Magitek e reliquias. */
void mg_c2_menu_build(uint8_t *w, const uint8_t *rom, uint8_t x){
    unsigned sheet = rd16(w + 0x3010 + x), to = rd16(rom + 0x2544a + x);
    uint8_t cost_shown = w[0x3ebb] & 1;
    int i, j;
    memcpy(w + 0xfc, w + 0x1616 + sheet, 4);
    if((w[0x1614 + sheet] & 8) || cost_shown) for(i = 3; i >= 0; i--){
        uint8_t c = w[0xfc + i];
        if(c == 1 || c == 0x12) continue;
        if(w[0x3ed8 + x] == 0x0b && c == 0x10) c = 0;
        c = c == 0 ? 0x1d : c == 2 ? 2 : 0xff;
        if(cost_shown) c = c == 0x1d ? 2 : 0xff;
        w[0xfc + i] = c;
    }
    w[0xf8] = 0;
    for(i = 0; i < 4; i++){
        uint8_t c = w[0xfc + i];
        for(j = 4; j >= 0; j--)
            if(rom[0x25452 + j] == c && (w[0x11d6] & (4u << (4 - j)))) c = rom[0x25457 + j];
        w[0xee] = 0x80;
        c = command_allowed(w, x, c);
        w[to++] = c;
        w[to++] = c;
        w[to++] = c & 0x80 ? 0 : rom[0xffe01 + 2u * c];
    }
    if(w[0xf8] & 1){ w[0xf8] >>= 1; return; }
    w[0xf8] >>= 1;
    wr16(w + 0x3c08 + x, 0);
    wr16(w + 0x3c30 + x, 0);
}
/* Fichas de batalha dos 256 itens e do que cada um tem nas maos. */
void mg_c2_inventory_load(uint8_t *w, const uint8_t *rom){
    unsigned to = 0x2ba9;
    int i;
    wr16(w + 0x2e75, 1);
    for(i = 0; i < 264; i++, to -= 5){
        uint8_t item;
        if(i < 8) item = w[(i < 4 ? 0x1620u : 0x161fu) + rd16(w + 0x3010 + 6 - 2 * (i & 3))];
        else { wr16(w + 0x2e75, rd16(w + 0x1969 + 263 - i)); item = w[0x1869 + 263 - i]; }
        mg_c2_item_entry(w, rom, item);
        memcpy(w + to, w + 0x2e72, 5);
    }
    for(i = 0; i < 256; i++){                                              /* ferramentas de Edgar */
        unsigned tool = w[0x1869 + i] - 0xa3u;
        if(tool < 8) w[0x3a9b] |= (uint8_t)(1u << tool);
    }
}
/* SwdTech, Blitz, dancas e furias aprendidas. */
void mg_c2_skills_load(uint8_t *w){
    unsigned i, to = 0x257e;
    w[0x2020] = (uint8_t)(mg_c2_count_bits(w[0x1cf7]) - 1);
    w[0x3a80] = mg_c2_count_bits(w[0x1d28]);
    for(i = 0; i < 8; i++) w[0x267e + i] = w[0x1d4c] & (1u << i) ? (uint8_t)i : 0xff;
    for(i = 0; i < 255; i++) if(w[0x1d2c + i / 8] & (1u << (i % 8))){ w[0x3a9a]++; w[to++] = (uint8_t)i; }
    w[0xee] = w[0x1d4b] >> 7;
}
void mg_c2_party_load(uint8_t *w, const uint8_t *rom){
    int i;
    mg_c2_magic_lists(w, rom);
    for(i = 6; i >= 0; i -= 2){
        uint8_t x = (uint8_t)i, id = w[0x3ed8 + x];
        if(id & 0x80) continue;
        if(id < 16) w[0x3000 + id] = x;
        w[0x3a8d] |= w[0x3018 + x];
        mg_c2_equip_update(w, rom, w[0x3ed9 + x]);
        mg_c2_equip_to_battle(w, x);
        mg_c2_character_load(w, x);
        mg_c2_magic_own(w, rom, x);
        mg_c2_menu_build(w, rom, x);
    }
}
/* Ultima batalha: os quatro primeiros da fila escolhida pelo jogador. */
static void party_final(uint8_t *w){
    unsigned x, i;
    for(x = 0; x < 8; x += 2){
        w[0x3ed9 + x] = 0xff;
        if(w[0x3ed8 + x] != 0xff) continue;
        for(i = 0; i < 12; i++) if(w[0x0205 + i] != 0xff){
            w[0x3ed8 + x] = w[0x1600 + 37u * w[0x0205 + i]];
            w[0x0205 + i] = 0xff;
            break;
        }
    }
}
/* Grupo atual; decide tambem se Gau pode voltar nesta luta. */
static void party_field(uint8_t *w){
    int slot;
    for(slot = 15; slot >= 0; slot--){
        uint8_t v = w[0x1850 + slot];
        w[0xfe] = v;
        if((v & 7) != w[0x1a6d]) continue;
        w[0xfc]++;
        w[0x3ed8 + ((v & 0x18) >> 2)] = mg_c2_character_id(w, (uint8_t)slot);
    }
    if((w[0x1edf] & 8) || w[0x3f4b] != 0xff || w[0xfc] >= 4) w[0x11e4] &= 0xfe;
    if(w[0x11e4] & 1){ w[0x2f4a] = 0x0a; w[0x2f49] |= 0x80; }
}
/* Convidados e trocas que a formacao traz (tabela D0:FD00). */
static void party_guests(uint8_t *w, const uint8_t *rom){
    const uint8_t *p = rom + 0x10fd00 + 24u * w[0x2f4a];
    int i, y;
    if(p[0] & 0x80) for(y = 6; y >= 0; y -= 2) w[0x3ed8 + y] = 0xff;
    for(i = 0; i < 4; i++, p += 5){
        if(p[4] == 0xff) continue;
        for(y = 6; y >= 0; y -= 2) if(w[0x3ed8 + y] == (p[4] & 0x3f)) break;
        if(y < 0) for(y = 0; y < 8; y += 2) if(w[0x3ed8 + y] == 0xff) break;
        if(y > 6) continue;
        w[0xb8] |= w[0x3018 + y];
        w[0x3ed8 + y] = p[4];
        w[0x3ed9 + y] = p[5];
        if(p[6] != 0xff) mg_c2_monster_script(w, rom, (uint16_t)(0x100 | p[6]), (uint8_t)y);
    }
}
/* Quem luta, em que lugar, com que nome e desenho. */
void mg_c2_party_setup(uint8_t *w, const uint8_t *rom){
    int i, slot;
    w[0xfc] = w[0xb8] = 0;
    if(!w[0x3ee0]) party_final(w);
    else if(rd16(w + 0x3ed4) >= 0x23e){ w[0x3ed8] = w[0x0208]; w[0xb8] |= 1; w[0x3a97]--; }   /* coliseu */
    else party_field(w);
    if(w[0x2f49] & 0x80) party_guests(w, rom);
    for(i = 6; i >= 0; i -= 2){
        uint8_t v = w[0x3ed8 + i], id = v & 0x3f;
        if(v == 0xff) continue;
        if(!(v & 0x80)) w[0x3aa0 + i]++;
        if(v & 0x40) w[0x3a40] |= w[0x3018 + i];
        w[0x3ed8 + i] = id;
        for(slot = 15; slot >= 0; slot--){
            unsigned sheet = (unsigned)slot * 37u;
            uint8_t *panel = w + 0x2eae + 16 * i, look;
            w[0xfe] = w[0x1850 + slot] & 0x20;
            if(w[0x1600 + sheet] != id) continue;
            w[0x3aa1 + i] = w[0xfe];
            look = w[0x3ed9 + i];
            w[0x3ed9 + i] = (uint8_t)slot;
            panel[0] = look == 0xff ? w[0x1601 + sheet] : look;
            panel[0x18] = id;
            memcpy(panel + 1, w + 0x1602 + sheet, 6);
            wr16(w + 0x3a20 + i, id < 14 ? 1u << id : rd16(w + 0x1606 + sheet));
            wr16(w + 0x3010 + i, sheet);
        }
    }
}
/* Da WRAM do campo a batalha pronta para o primeiro quadro. */
void mg_c2_battle_setup(uint8_t *w, const uint8_t *rom){
    uint8_t x, v;
    int i;
    memset(w + 0x3a20, 0, 0x4b4);
    memset(w + 0x2000, 0xff, 0x1420);
    for(i = 0; i < 4; i++) wr16(w + (i == 0 ? 0x2f44 : i == 1 ? 0x2f4c : i == 2 ? 0x2f4e : 0x2f53), 0);
    memset(w + 0xb0, 0, 4);
    memcpy(w + 0x3018, rom + 0x22602, 0x1c);
    if(rd16(w + 0x11e0) == 0x1d7) w[0x3ee0] = 0;                           /* comeco da ultima batalha */
    memcpy(w + 0x3eb4, w + 0x1dc9, 20);
    w[0xbe] = (uint8_t)(w[0x021e] << 2);
    mg_c2_formation_load(w, rom);
    mg_c2_party_setup(w, rom);
    w[0x3ebb] &= 0x7f;
    w[0x3ebc] &= 0x6e;
    for(i = 0x12; i >= 0; i -= 2){
        w[0x3af0 + i] = mg_c2_rand(w, rom);
        w[0x3204 + i] = i == w[0x3ee2] ? 0xbe : 0xbc;
    }
    mg_c2_party_load(w, rom);
    v = w[0x1d4d];
    if(!(v & 0x80)) w[0x2f2e] = 0;
    if(v & 8) w[0x3a8f]++;                                                 /* modo de espera */
    w[0xee] = (uint8_t)((v & 7) << 3);
    w[0x3a90] = (uint8_t)~((v & 7) * 24u);                                 /* velocidade da batalha */
    if(w[0x1d4e] & 0x80) w[0x2021] = 0;
    w[0x2f41] = 0;
    mg_c2_inventory_load(w, rom);
    mg_c2_skills_load(w);
    mg_c2_monsters_load(w, rom);
    mg_c2_status_update_all(w);
    mg_c2_after_action(w, rom);
    w[0x11af] = 0x14;
    mg_c2_pending_updates(w, rom);
    mg_c2_living_update(w);
    mg_c2_formation_pick(w, rom);
    mg_c2_immunity_update_all(w);
    mg_c2_formation_apply(w, rom);
    mg_c2_gauges_init(w, rom);
    x = 0;                                                                 /* aviso de emboscada, pinca ou vantagem */
    if(!(w[0x2f4b] & 4)){
        v = w[0x201f];
        if(v == 1) x = 0x23;
        else if(v == 2) x = 0x25;
        else {
            if(v == 3) x = 0x24;
            if(w[0xb0] & 0x40) x = 0x22;
        }
    }
    if(x) mg_c2_action_immediate(w, rom, 0x25, x);
    mg_c2_enemy_list(w);
    mg_c2_gauges_copy(w);
    wr16(w + 0xb8, 0);
    for(i = 6; i >= 0; i -= 2) if(w[0x3018 + i] & w[0x3f2c]){              /* quem comeca no alto de um pulo */
        w[0x3aa0 + i] |= 0x28;
        w[0x3219 + i] = 0;
        mg_c2_queue_execute(w, (uint8_t)i);
        w[0x3a7a] = 0x16;
        mg_c2_action_normal(w, rom, (uint8_t)i);
    }
    if(w[0x3ee1] == 0xff){ mg_c2_gfx_call(w, 0); return; }
    w[0x2d6f] = w[0x3ee1];
    w[0x2d6e] = 0x12;
    w[0x2d71] = w[0x3a75];
    w[0x2d70] = w[0x2d72] = 0xff;
    mg_c2_gfx_call(w, 4);
}
void mg_c2_battle_start(uint8_t *w, const uint8_t *rom){
    mg_c2_actors_clear(w);
    mg_c2_battle_setup(w, rom);
}

/* ---- fim da batalha ---- */
/* Mensagem de uma linha no alto da tela. */
void mg_c2_dialog(uint8_t *w, uint8_t n){
    if(n == 0xff) return;
    w[0x2d6f] = n;
    w[0x2d6e] = 2;
    w[0x2d72] = 0xff;
    mg_c2_gfx_call(w, 4);
}
/* Encerra a acao na tela. */
static void scene_end(uint8_t *w){
    w[0x2d6e] = 0x0d;
    w[0x2d72] = 0xff;
    mg_c2_gfx_call(w, 4);
}
/* Fecha os menus, espera 32 quadros e devolve os itens nao usados. */
void mg_c2_battle_close(uint8_t *w, const uint8_t *rom){
    int i;
    mg_c2_morph_save(w);
    for(i = 6; i >= 0; i -= 2){
        w[0x3b04 + i] = 0;
        w[0x10] = (uint8_t)(i >> 1);
        mg_c2_gfx_call(w, 3);
    }
    w[0xb1] |= 0x80;
    for(i = 0; i < 32; i++) mg_c2_gfx_call(w, 1);
    w[0x3a8c] |= 0x0f;
    mg_c2_items_return(w, rom);
    mg_c2_gfx_call(w, 0x0a);
    mg_c2_equip_changed(w, rom);
}
/* Grupo derrotado: fecha a luta e da a mensagem. */
void mg_c2_battle_lost(uint8_t *w, const uint8_t *rom, uint8_t message){
    w[0x3ebc] |= 1;
    mg_c2_battle_close(w, rom);
    mg_c2_dialog(w, message);
}
/* Vida, magia, estados, inventario e registros voltam para a ficha do campo. */
void mg_c2_results_save(uint8_t *w){
    int i;
    unsigned formation;
    for(i = 6; i >= 0; i -= 2){
        uint8_t id = w[0x3ed8 + i];
        unsigned sheet = rd16(w + 0x3010 + i);
        if(id & 0x80) continue;
        if(((id == 0x10 || id == 0x11) && (w[0x3ee4 + i] & 0xc2)) || (w[0x3018 + i] & w[0x3a88])) mg_c2_clear_party_slot(w, (uint8_t)i);
        w[0x1614 + sheet] = w[0x3ee4 + i];
        w[0x1615 + sheet] = w[0x3ef9 + i] & 0xc0;
        wr16(w + 0x1609 + sheet, rd16(w + 0x3bf4 + i));
        if(rd16(w + 0x3c30 + i)) wr16(w + 0x160d + sheet, rd16(w + 0x3c08 + i));
    }
    for(i = 255; i >= 0; i--){
        w[0x1869 + i] = w[0x2686 + 5 * i];
        w[0x1969 + i] = w[0x1869 + i] == 0xff ? 0 : w[0x2689 + 5 * i];
    }
    if(w[0x3a97] && w[0x0205] != 0xff){                                    /* o item apostado no coliseu */
        uint8_t bet = w[0x0205];
        for(i = 255; i >= 0; i--){
            if(w[0x1869 + i] != bet) continue;
            w[0x1969 + i]--;
            if(w[0x1969 + i] && !(w[0x1969 + i] & 0x80)) continue;
            bet = 0xff;
            w[0x1869 + i] = 0xff;
            w[0x1969 + i] = 0;
        }
    }
    if(!(w[0x33fa] & 0x80)) wr16(w + 0x3ebe, rd16(w + 0x3bf4 + w[0x33fa]));
    memcpy(w + 0x1dc9, w + 0x3eb4, 20);
    if(w[0x2f4b] & 2) return;
    formation = rd16(w + 0x3ed4);
    for(i = 10; i >= 0; i -= 2) if(!w[0x2002 + i]){                        /* formacao vista: aparece no Veldt */
        uint8_t at, bit;
        if(formation >= 0x200) return;
        bit = mg_c2_bit_position((uint8_t)formation, formation >> 8, &at);
        w[0x1ddd + at] |= bit;
        return;
    }
}
/* Gau volta com as furias dos inimigos desta luta. */
void mg_c2_rages_learn(uint8_t *w){
    int i;
    for(i = 10; i >= 0; i -= 2) if(!w[0x2002 + i]){
        uint8_t at, bit = mg_c2_bit_position(w[0x2001 + i], 0, &at);
        w[0x1d2c + at] |= bit;
    }
}
/* Prepara o grupo para a parte seguinte da ultima batalha. */
void mg_c2_next_stage(uint8_t *w, const uint8_t *rom){
    int i;
    scene_end(w);
    mg_c2_battle_close(w, rom);
    mg_c2_results_save(w);
    for(i = 0x12; i >= 0; i -= 2){
        if(i < 8){
            if((w[0x3aa0 + i] & 1) && !(w[0x3ee4 + i] & 0xc2) && (w[0x3205 + i] & 4)){
                wr16(w + 0x3ef8 + i, rd16(w + 0x3ef8 + i) & 0xeefeu);
                continue;
            }
            w[0x3ed8 + i] = 0xff;
            take(w + 0x3f2c, w[0x3018 + i]);
            take(w + 0x3f2e, w[0x3018 + i]);
            take(w + 0x3f2f, w[0x3018 + i]);
        }
        wr16(w + 0x3ee4 + i, 0);
        wr16(w + 0x3ef8 + i, 0);
    }
    mg_c2_gfx_call(w, 0x0c);
}

/* ---- recompensas ---- */
/* Pontos de magia da luta ($FB) vezes a taxa, na lista em $F4; $80 = aprendeu agora. */
void mg_c2_spell_teach(uint8_t *w, uint8_t spell, uint8_t rate){
    unsigned at, v;
    if(!rate) return;
    w[0xee] = (uint8_t)(w[0xfb] * rate);
    at = (rd16(w + 0xf4) + spell) & 0xffffu;
    if(w[at] == 0xff) return;
    v = w[at] + w[0xee];
    w[at] = v >= 100 ? 0x80 : (uint8_t)v;
    w[0xf0] |= w[0xf1];
}
/* Itens que ensinam, e o escudo amaldicoado que se purifica em 256 lutas. */
void mg_c2_equip_teach(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    unsigned i;
    for(i = 0; i < 6; i++){
        uint8_t *slot = w + 0x161f + sheet + i, item = *slot;
        if(item == 0xff) continue;
        if(item == 0x66 && !++w[0x3ec0]){ w[0xf0] |= 1; *slot = item = 0x67; }
        mg_c2_spell_teach(w, rom[0x185004 + 30u * item], rom[0x185003 + 30u * item]);
    }
}
void mg_c2_esper_teach(uint8_t *w, const uint8_t *rom, uint8_t esper){
    const uint8_t *p = rom + 0x186e00 + 11u * esper;
    int i;
    for(i = 0; i < 5; i++, p += 2) if(p[1] != 0xff) mg_c2_spell_teach(w, p[1], p[0]);
}
/* Soma $2F35-$2F37 a experiencia, com o teto da ROM. */
void mg_c2_exp_add(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    const uint8_t *cap = rom + 0x26276;
    unsigned v = (w[0x2f35] | (unsigned)w[0x2f36] << 8 | (unsigned)w[0x2f37] << 16)
               + (w[0x1611 + sheet] | (unsigned)w[0x1612 + sheet] << 8 | (unsigned)w[0x1613 + sheet] << 16);
    unsigned top = cap[0] | (unsigned)cap[1] << 8 | (unsigned)cap[2] << 16;
    v &= 0xffffff;
    if(v > top) v = top;
    w[0xf6] = w[0x1611 + sheet] = (uint8_t)v;
    w[0xf7] = w[0x1612 + sheet] = (uint8_t)(v >> 8);
    w[0xf8] = w[0x1613 + sheet] = (uint8_t)(v >> 16);
}
/* O que Terra, Celes, Cyan e Sabin aprendem ao chegar ao nivel. */
void mg_c2_natural_learn(uint8_t *w, const uint8_t *rom, uint8_t id, uint8_t level){
    unsigned i, from = id == 0 ? 0 : 0x20;
    if(id == 0 || id == 6){
        for(i = 0; i < 16; i++, from += 2) if(rom[0x2ce3c1 + from] == level){
            uint8_t *p = w + ((rd16(w + 0xf4) + rom[0x2ce3c0 + from]) & 0xffffu);
            if(*p != 0xff) *p = 0x80;
        }
        return;
    }
    if(id != 2 && id != 5) return;
    from = id == 2 ? 0 : 8;
    for(i = 0; i < 8 && rom[0x26f490 + from + i] != level; i++);
    w[0xee] = (uint8_t)(i < 8 ? 1u << i : 0);
    if(i == 8 || give(w + (id == 2 ? 0x1cf7 : 0x1d28), 1u << i)) return;
    if(give(w + 0xf0, id == 2 ? 0x40 : 0x80)) return;                      /* o aviso sai uma vez por luta */
    mg_c2_dialog(w, id == 2 ? 0x42 : 0x33);
}
/* Bonus do esper ao subir de nivel (0-16): vida, magia ou um atributo. */
void mg_c2_esper_bonus(uint8_t *w, uint8_t bonus, uint16_t sheet){
    static const uint8_t part[6] = {0x1a, 0x4e, 0x80, 0x1a, 0x4e, 0x80};
    unsigned v, at;
    if(bonus < 7){
        at = bonus < 3 || bonus == 6 ? 0xfcu : 0xfeu;
        v = w[at];
        if(bonus < 6){ v = (v * part[bonus]) >> 8; if(!v) v = 1; }
        v += w[at];
        w[at] = (uint8_t)v;
        if(v > 255) w[at + 1]++;
    } else if(bonus > 8){
        uint8_t *p = w + 0x161a + sheet + (bonus < 11 ? 0 : bonus < 13 ? 1 : bonus < 15 ? 2 : 3);
        v = (*p + (bonus & 1 ? 1u : 2u)) & 255u;
        *p = v >= 0x81 ? 0x80 : (uint8_t)v;
    }
}
/* Valor de 14 bits com teto; os dois bits de cima sao da ficha e ficam. */
static void raise_max(uint8_t *w, uint8_t *p, unsigned add, unsigned top){
    unsigned v = (rd16(p) & 0x3fff) + add;
    wr16(w + 0xee, rd16(p) & 0xc000);
    v &= 0xffff;
    if(v > top) v = top;
    wr16(p, v | rd16(w + 0xee));
}
void mg_c2_level_raise(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    uint8_t level = ++w[0x1608 + sheet], esper = w[0x161e + sheet];
    wr16(w + 0xfc, rom[0x26f49e + level]);
    wr16(w + 0xfe, rom[0x26f500 + level]);
    if(!(esper & 0x80)){
        uint8_t bonus = rom[0x186e0a + 11u * esper];
        if(!(bonus & 0x80)) mg_c2_esper_bonus(w, bonus, sheet);
    }
    raise_max(w, w + 0x160b + sheet, rd16(w + 0xfc), 9999);
    raise_max(w, w + 0x160f + sheet, rd16(w + 0xfe), 999);
}
/* Sobe de nivel enquanto a experiencia der. $F2 = aviso ainda nao dado. */
void mg_c2_levels_check(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    for(;;){
        uint8_t level = w[0x1608 + sheet];
        unsigned need = 0, i, high, have = w[0x1611 + sheet] | (unsigned)w[0x1612 + sheet] << 8 | (unsigned)w[0x1613 + sheet] << 16;
        w[0xf8] = 0;
        if(level >= 99) return;
        for(i = level; i; i--) need += rd16(rom + 0x2d821e + 2u * i);
        high = ((rd16(w + 0xf8) + (need >> 16)) << 3) | ((need & 0xffff) >> 13);
        wr16(w + 0xf8, high);
        wr16(w + 0xf6, need << 3);
        if(have < (((high & 255) << 16) | ((need << 3) & 0xffff))) return;
        if(w[0xf2]){ uint8_t message = w[0xf2]; w[0xf2] = 0; mg_c2_dialog(w, message); }
        mg_c2_level_raise(w, rom, sheet);
        mg_c2_natural_learn(w, rom, w[0x1600 + sheet], w[0x1608 + sheet]);
    }
}
/* Anuncia as magias que chegaram a 100%. */
void mg_c2_magic_learned(uint8_t *w){
    unsigned list = rd16(w + 0xf4);
    int i;
    for(i = 53; i >= 0; i--) if(w[(list + (unsigned)i) & 0xffffu] == 0x80){
        w[(list + (unsigned)i) & 0xffffu] = 0xff;
        wr16(w + 0x2f35, (unsigned)i);
        mg_c2_dialog(w, 0x32);
    }
}
/* Item ganho vai para o inventario do painel. */
static void item_won(uint8_t *w, const uint8_t *rom, uint8_t item){
    w[0x2f35] = item;
    mg_c2_item_entry(w, rom, item);
}
static void item_store(uint8_t *w){ mg_c2_gfx_call(w, 5); mg_c2_gfx_call(w, 0x0a); }
/* Soma o que os inimigos vencidos valem e divide a experiencia. */
static void rewards_sum(uint8_t *w, const uint8_t *rom){
    unsigned formation = rd16(w + 0x3ed4), v, low;
    uint8_t rest, n = w[0x3a76];
    int i;
    w[0xfb] = formation < 0x200 ? rom[0x1fb400 + formation] : 0;
    w[0xf0] = 0;
    w[0xf1] = w[0x3ebc] & 8;
    for(i = 10; i >= 0; i -= 2){
        if(!(rd16(w + 0x3eec + i) & 0xc2)) continue;
        if(!(w[0x11e4] & 2)){                                              /* no Veldt nao ha experiencia */
            v = rd16(w + 0x3d8c + i) + rd16(w + 0x2f35);
            wr16(w + 0x2f35, v);
            if(v > 0xffff) add16(w + 0x2f37, 1);
        }
        v = rd16(w + 0x3da0 + i) + rd16(w + 0x2f3e);
        wr16(w + 0x2f3e, v);
        if(v > 0xffff) add16(w + 0x2f40, 1);
    }
    for(i = (int)mg_mod_rewards(rom); i > 0; i--){                         /* experiencia e dinheiro, 32 bits cada */
        unsigned at;
        for(at = 0x2f35; at <= 0x2f3e; at += 9){
            unsigned t = (w[at] | (unsigned)w[at + 1] << 8 | (unsigned)w[at + 2] << 16 | (unsigned)w[at + 3] << 24) << 1;
            w[at] = (uint8_t)t; w[at + 1] = (uint8_t)(t >> 8); w[at + 2] = (uint8_t)(t >> 16); w[at + 3] = (uint8_t)(t >> 24);
        }
    }
    wr16(w + 0xe8, rd16(w + 0x2f35));
    v = mg_c2_div((uint16_t)rd16(w + 0x2f36), n, &rest);
    wr16(w + 0xec, v);
    wr16(w + 0xe9, rest);
    low = mg_c2_div((uint16_t)rd16(w + 0xe8), n, NULL);
    wr16(w + 0x2f35, low);
    wr16(w + 0x2f36, v);
    if(v | rd16(w + 0x2f35)) mg_c2_dialog(w, 0x27);
}
static void rewards_share(uint8_t *w, const uint8_t *rom, uint8_t y){
    unsigned sheet = rd16(w + 0x3010 + y);
    uint8_t id = w[0x3ed8 + y], relic = w[0x3c59 + y];
    if((relic & 0x10) && !give(w + 0xf0, 0x10)){                           /* Cat Hood: dinheiro em dobro, uma vez */
        unsigned gil = (w[0x2f3e] | (unsigned)w[0x2f3f] << 8 | (unsigned)w[0x2f40] << 16) << 1;
        w[0x2f3e] = (uint8_t)gil; w[0x2f3f] = (uint8_t)(gil >> 8); w[0x2f40] = (uint8_t)(gil >> 16);
    }
    if(id == 0 && w[0xf1]){                                                /* Morph de Terra recarrega */
        unsigned v = (w[0xfb] << 1 & 255u) + (w[0xfb] >> 7) + w[0x1cf6];
        w[0xf0] |= w[0xf1];
        w[0x1cf6] = v > 255 ? 255 : (uint8_t)v;
    }
    mg_c2_exp_add(w, rom, (uint16_t)sheet);
    if(relic & 8) mg_c2_exp_add(w, rom, (uint16_t)sheet);
    if(id >= 12) return;
    wr16(w + 0xf4, magic_list(id));
    mg_c2_equip_teach(w, rom, (uint16_t)sheet);
    if(w[0x161e + sheet] & 0x80) return;
    if(mg_mod_espers(rom)) mg_mod_esper_points(w, w[0x161e + sheet], w[0xfb]);
    mg_c2_esper_teach(w, rom, w[0x161e + sheet]);
}
/* Lores vistos na luta e a danca do cenario. */
static void rewards_skills(uint8_t *w, const uint8_t *rom){
    uint8_t dance, at, bit;
    int i;
    for(i = 23; i >= 0; i--) if(w[0x3a84 + i / 8] & (1u << (i % 8))){
        w[0x1d29 + i / 8] |= (uint8_t)(1u << (i % 8));
        w[0x2f35] = (uint8_t)(i + 0x8b);
        mg_c2_dialog(w, 0x2d);
    }
    if(!(w[0x300a] & 0x80) && !((dance = rom[0x2d8e5b + w[0x11e2]]) & 0x80)){
        bit = mg_c2_bit_position(dance, 0, &at);
        if(!give(w + 0x1d4c, bit)) mg_c2_dialog(w, 0x40);
    }
    if(w[0xf0] & 1) mg_c2_dialog(w, 0x2a);
}
static void rewards_items(uint8_t *w, const uint8_t *rom){
    int i, j;
    memset(w + 0xf0, 0xff, 6);
    memset(w + 0xf6, 0, 6);
    for(i = 10; i >= 0; i -= 2){
        unsigned v;
        uint8_t item;
        if(!(w[0x3eec + i] & 0xc2)) continue;
        v = mg_c2_rand(w, rom) >= 0x20 ? 0x8000u : 0;                      /* 1/8: o item raro */
        v = (v + rd16(w + 0x2001 + i)) & 0xffff;
        item = rom[0xf3002 + ((v << 2 | v >> 15) & 0xffff)];
        if(item == 0xff) continue;
        for(j = 5; j >= 0; j--){
            if(w[0xf0 + j] == 0xff) w[0xf0 + j] = item;
            if(w[0xf0 + j] == item){ w[0xf6 + j]++; break; }
        }
    }
    for(j = 5; j >= 0; j--) if(w[0xf0 + j] != 0xff){
        item_won(w, rom, w[0xf0 + j]);
        w[0x2f38] = w[0x2e75] = w[0xf6 + j];
        item_store(w);
        mg_c2_dialog(w, --w[0xf6 + j] ? 0x21 : 0x20);
    }
}
static void rewards_gil(uint8_t *w, const uint8_t *rom){
    const uint8_t *cap = rom + 0x25fc7;
    unsigned gil = w[0x2f3e] | (unsigned)w[0x2f3f] << 8 | (unsigned)w[0x2f40] << 16, top = cap[0] | (unsigned)cap[1] << 8 | (unsigned)cap[2] << 16;
    if(!gil) return;
    memcpy(w + 0x2f38, w + 0x2f3e, 3);
    mg_c2_dialog(w, 0x26);
    gil = (gil + (w[0x1860] | (unsigned)w[0x1861] << 8 | (unsigned)w[0x1862] << 16)) & 0xffffff;
    if(gil > top) gil = top;
    w[0x1860] = (uint8_t)gil; w[0x1861] = (uint8_t)(gil >> 8); w[0x1862] = (uint8_t)(gil >> 16);
}
/* Vitoria. No coliseu so ha o premio da aposta. */
void mg_c2_rewards(uint8_t *w, const uint8_t *rom){
    int i;
    scene_end(w);
    for(i = 6; i >= 0; i -= 2) w[0x2e99 + i] = 0;
    memset(w + 0x2f35, 0, 12);
    mg_c2_gfx_call(w, 8);
    mg_c2_battle_close(w, rom);
    if(w[0x3a97]){
        w[0x2e75] = 1;
        item_won(w, rom, w[0x0207]);
        item_store(w);
        mg_c2_dialog(w, 0x20);
        return;
    }
    rewards_sum(w, rom);
    for(i = 6; i >= 0; i -= 2) if(w[0x3018 + i] & w[0x3a74]) rewards_share(w, rom, (uint8_t)i);
    if((w[0xf1] & w[0xf0]) && w[0xfb]){
        w[0x2f35] = w[0xfb];
        w[0x2f36] = w[0x2f37] = 0;
        mg_c2_dialog(w, 0x35);
    }
    for(i = 6; i >= 0; i -= 2) if(w[0x3018 + i] & w[0x3a74]){
        wr16(w + 0xf4, magic_list(w[0x3ed8 + i]));
        w[0x2f38] = (uint8_t)(i >> 1);
        w[0xf2] = 0x2e;
        mg_c2_levels_check(w, rom, (uint16_t)rd16(w + 0x3010 + i));
        if(w[0x3ed8 + i] < 12) mg_c2_magic_learned(w);
    }
    rewards_skills(w, rom);
    rewards_items(w, rom);
    rewards_gil(w, rom);
}

/* ---- decisao ---- */
/* Uma cena entra na fila e a luta continua. */
static unsigned scene_queue(uint8_t *w, const uint8_t *rom, uint8_t scene){
    mg_c2_action_immediate(w, rom, 0x23, scene);
    return MG_C2_END_SCENE;
}
static unsigned end_saved(uint8_t *w){ mg_c2_results_save(w); mg_c2_gfx_call(w, 9); return MG_C2_END_OVER; }
static unsigned end_quiet(uint8_t *w, const uint8_t *rom){ mg_c2_battle_close(w, rom); return end_saved(w); }
/* Fim pedido por um roteiro ($3A6E). */
static unsigned end_forced(uint8_t *w, const uint8_t *rom){
    switch(w[0x3a6e]){
    case 0x02: w[0x0205] = 0xff; w[0x3ebc] |= 0x10; return end_quiet(w, rom); /* fuga */
    case 0x04: mg_c2_clear_party_slot(w, w[0x300b]); w[0x1edf] &= 0xf7;    /* Gau saltou: */  /* fall through */
    case 0x0a: mg_c2_rages_learn(w); return end_saved(w);
    case 0x06: mg_c2_battle_lost(w, rom, 0x36); return end_saved(w);
    case 0x08: return end_quiet(w, rom);
    default: mg_c2_next_stage(w, rom); return MG_C2_END_NEXT;
    }
}
static unsigned end_victory(uint8_t *w, const uint8_t *rom){
    uint8_t gau = w[0x300b], shadow = w[0x3003];
    int i;
    if(!w[0x3ee0]) for(i = 4; i >= 0; i -= 2) if(rd16(rom + 0x24aab + i) == rd16(w + 0x11e0)){
        wr16(w + 0x11e0, rd16(rom + 0x24aad + i));                         /* ultima batalha: proxima parte */
        w[0x3ee1] = rom[0x24ab3 + i];
        mg_c2_next_stage(w, rom);
        return MG_C2_END_NEXT;
    }
    if(!(gau & 0x80) && take(w + 0x11e4, 1) && mg_c2_rand(w, rom) < 0xa0 && ((w[0x3ebd] & 2) || w[0x3a76] >= 2)){
        uint8_t m = w[0x3018 + gau];
        w[0x2f4e] |= m;
        w[0x3a40] |= m;
        w[0x3a46] |= 4;
        return scene_queue(w, rom, 0x1b);                                  /* Gau aparece */
    }
    if(!(shadow & 0x80) && mg_c2_rand(w, rom) < 0x10 && !w[0x201f] && w[0x3a76] >= 2 &&
       !(w[0x3ee4 + shadow] & 0xc2) && !(w[0x3ebd] & 8) && take(w + 0x1ede, 8)){
        mg_c2_clear_party_slot(w, shadow);
        w[0x161e + rd16(w + 0x3010 + shadow)] = 0xff;
        mg_c2_flag0_clear(w, shadow, 0xfe);
        w[0x2f49] |= 2;
        return scene_queue(w, rom, 0x0b);                                  /* Shadow vai embora */
    }
    mg_c2_rewards(w, rom);
    return end_saved(w);
}
/* Fim de volta do laco: a luta acabou? Devolve MG_C2_END_*. */
unsigned mg_c2_battle_end(uint8_t *w, const uint8_t *rom){
    if(w[0x3ee0] && w[0x3a6e]) return end_forced(w, rom);
    if(w[0x1dd1] & 0x20){ w[0x3ebc] |= 0x20; return end_quiet(w, rom); }
    if(w[0x3a95]) return MG_C2_END_NO;
    if(w[0x3a74]) return w[0x3a77] ? MG_C2_END_NO : end_victory(w, rom);
    if(w[0x3a8a] && w[0x3a8a] == w[0x3a8d]){ w[0x3ebc] |= 0x80; return end_quiet(w, rom); }
    if(w[0x3a39]){ w[0x0205] = 0xff; w[0x3ebc] |= 0x10; return end_quiet(w, rom); }
    mg_c2_battle_lost(w, rom, w[0x3a97] ? w[0x3a97] : 0x29);
    return end_saved(w);
}

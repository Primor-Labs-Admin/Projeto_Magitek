/* Segundo grupo do banco C3: o grupo de personagens no menu, a tela principal,
 * a lista de saves, a tela Config e a carga de desenhos e cores. */
#include <stddef.h>
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c3.h"
#include "magitek_c2.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define C3(a) (0x30000u + (a))
#define DIM 0x28                                                           /* cor das letras */
#define LIT 0x20
#define BLUE 0x24
#define GREEN 0x2c

static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static void texts(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t list, uint16_t bytes){ w[0x29] = color; mg_c3_text_list(w, rom, list, bytes); }
/* Texto montado em 7E:9E89. */
static void text_built(uint8_t *w, const uint8_t *rom){ wr16(w + 0xe7, 0x9e89); w[0xe9] = 0x7e; mg_c3_text_pointed(w, rom); }
static void build_at(unsigned at){ mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | at); }
static void build(uint8_t *w, const uint8_t *from, unsigned n){ while(n--) mg_hw_wram_put(w, *from++); }
static unsigned slot_sheet(const uint8_t *w, unsigned slot){ return rd16(w + 0x6d + 2 * slot); }

/* ---- fichas ---- */
void mg_c3_text_ready(uint8_t *w, const uint8_t *rom){ text_built(w, rom); }
/* Prepara um texto com a posicao `at`; quem chama acrescenta as letras. */
void mg_c3_text_begin(uint8_t *w, uint16_t at){
    build_at(0x9e89);
    mg_hw_wram_put(w, (uint8_t)at);
    mg_hw_wram_put(w, (uint8_t)(at >> 8));
}
void mg_c3_name_letters(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    build(w, w + sheet + 2, 6);
    mg_hw_wram_put(w, 0);
    text_built(w, rom);
}
void mg_c3_name(uint8_t *w, const uint8_t *rom, uint16_t at){
    mg_c3_text_begin(w, at);
    mg_c3_name_letters(w, rom, (uint16_t)rd16(w + 0x67));
}
/* Nome do esper equipado, ou espacos. */
void mg_c3_esper_name(uint8_t *w, const uint8_t *rom, uint16_t at){
    uint8_t esper = w[rd16(w + 0x67) + 0x1e];
    unsigned i;
    mg_c3_text_begin(w, at);
    for(i = 0; i < 8; i++) mg_hw_wram_put(w, esper == 0xff ? 0xff : rom[0x26f6e1u + (uint8_t)(esper << 3) + i]);
    mg_hw_wram_put(w, 0);
    text_built(w, rom);
}
void mg_c3_esper_name_lit(uint8_t *w, const uint8_t *rom){ w[0x29] = LIT; mg_c3_esper_name(w, rom, 0x421d); }
/* Equipa o esper escolhido ($E0) no personagem da tela. */
void mg_c3_esper_set(uint8_t *w, const uint8_t *rom){
    w[slot_sheet(w, w[0x28]) + 0x1e] = w[0xe0];
    if(mg_mod_espers(rom)) mg_c3_caster_equip(w, rom);                     /* PV e PM maximos mudam na hora */
    mg_c3_esper_name_lit(w, rom);
}
/* Maximo de PV ou PM em $F3 com o bonus das reliquias (bits 14 e 15). */
void mg_c3_points_bonus(uint8_t *w){
    static const uint8_t shift[4] = {16, 2, 1, 3};
    unsigned v = rd16(w + 0xf3), base = v & 0x3fff;
    wr16(w + 0xe7, base);
    wr16(w + 0xf3, base + (base >> shift[v >> 14]));
}
void mg_c3_cap_hp(uint8_t *w){ if(rd16(w + 0xf3) >= 10000) wr16(w + 0xf3, 9999); }
void mg_c3_cap_mp(uint8_t *w){ if(rd16(w + 0xf3) >= 1000) wr16(w + 0xf3, 999); }
static void max_points(uint8_t *w, unsigned sheet, unsigned field, void (*cap)(uint8_t *)){
    memcpy(w + 0xf3, w + sheet + field, 2);
    mg_c3_points_bonus(w);
    cap(w);
}
/* Corta os pontos atuais no maximo; 1 = ja estavam cheios. */
static unsigned clamp_points(uint8_t *w, unsigned now){
    if(rd16(w + now) < rd16(w + 0xf3)) return 0;
    memcpy(w + now, w + 0xf3, 2);
    return 1;
}
unsigned mg_c3_clamp_hp(uint8_t *w, uint16_t sheet){ max_points(w, sheet, 0x0b, mg_c3_cap_hp); return clamp_points(w, sheet + 9u); }
unsigned mg_c3_clamp_mp(uint8_t *w, uint16_t sheet){ max_points(w, sheet, 0x0f, mg_c3_cap_mp); return clamp_points(w, sheet + 13u); }
/* Alguem que usa magia: tem esper em jogo ou sabe ao menos uma. */
unsigned mg_c3_shows_mp(uint8_t *w){
    uint8_t id;
    if(w[0x1a69] | w[0x1a6a] | w[0x1a6b] | w[0x1a6c]) return 1;
    id = w[rd16(w + 0x67)];
    if(id >= 12) return id == 12;
    return memchr(w + 0x1a6e + 54u * id, 0xff, 54) != NULL;
}
/* Cinco algarismos de $F3 na posicao guardada na tabela em $EF. */
void mg_c3_number_at(uint8_t *w, const uint8_t *rom, uint8_t entry){ mg_c3_put_digits(w, (uint16_t)rd16(rom + C3(rd16(w + 0xef)) + entry), 1, 5); }
/* Nivel, PV e PM do personagem em $67, nas posicoes da tabela. */
void mg_c3_member_numbers(uint8_t *w, const uint8_t *rom, uint16_t table){
    unsigned sheet = rd16(w + 0x67), i;
    wr16(w + 0xef, table);
    w[0xf1] = 0xc3;
    mg_c3_number3(w, rom, w[sheet + 8]);
    mg_c3_put_digits(w, (uint16_t)rd16(rom + C3(table)), 1, 3);
    max_points(w, sheet, 0x0b, mg_c3_cap_hp);
    mg_c3_number5(w, rom);
    mg_c3_number_at(w, rom, 4);
    mg_c3_clamp_hp(w, (uint16_t)sheet);
    memcpy(w + 0xf3, w + sheet + 9, 2);
    mg_c3_number5(w, rom);
    mg_c3_number_at(w, rom, 2);
    if(mg_c3_shows_mp(w)){
        max_points(w, sheet, 0x0f, mg_c3_cap_mp);
        mg_c3_number5(w, rom);
        mg_c3_number_at(w, rom, 8);
        mg_c3_clamp_mp(w, (uint16_t)sheet);
        memcpy(w + 0xf3, w + sheet + 13, 2);
        mg_c3_number5(w, rom);
        mg_c3_number_at(w, rom, 6);
        return;
    }
    build_at(0x9e8b);                                                      /* apaga a linha dos PM */
    wr16(w + 0x9e89, rd16(rom + C3(table) + 6) - 6);
    for(i = 0; i < 12; i++) mg_hw_wram_put(w, 0xff);
    mg_hw_wram_put(w, 0);
    text_built(w, rom);
}
/* Icones dos estados, ou a palavra de quem caiu. */
void mg_c3_status_icons(uint8_t *w, const uint8_t *rom, uint16_t at, uint16_t point){
    unsigned sheet = rd16(w + 0x67), i;
    uint8_t s = w[sheet + 0x14], bits;
    wr16(w + 0xe7, point);
    mg_c3_text_begin(w, at);
    if(s & 0x80){
        build_at(0x9e8b);
        build(w, rom + C3(0x371b), 8);
        mg_hw_wram_put(w, 0);
        w[0x29] = DIM;
        text_built(w, rom);
        return;
    }
    w[0xe2] = (uint8_t)((s & 7) << 1);
    w[0xe1] = bits = (uint8_t)((w[sheet + 0x15] & 0x80) | (s & 0x70) | w[0xe2]);
    if(bits){
        wr16(w + 0xf1, 0);
        for(i = 0; i < 7; i++, bits = (uint8_t)(bits << 1)){
            if(bits & 0x80){
                uint8_t x = mg_c3_task_add(w, 3, 0x7b42);
                w[0x364a + x] = 1;
                w[0x3649 + x] = w[0x48];
                memcpy(w + 0x32c9 + x, rom + 0x18ec25u + 2 * i, 2);
                wr16(w + 0x33ca + x, w[0xe7]);
                wr16(w + 0x344a + x, w[0xe8]);
                w[0x35ca + x] = 0xd8;
                w[0xe7] = (uint8_t)(w[0xe7] + 10);
            }
            w[0xf1] = (uint8_t)(w[0xf1] + 2);
        }
    }
    w[0x29] = LIT;
}

/* ---- grupo ---- */
/* Acha os membros do grupo atual e a ficha de cada um. */
void mg_c3_party_find(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_d4_party_clear(w);
    for(i = 0; i < 16; i++){
        uint8_t v = w[0x1850 + i];
        if(!(v & 0x40) || (v & 7) != w[0x1a6d]) continue;
        w[0xe0] = v & 0x18;
        w[0x75 + (w[0xe0] >> 3)] = v;
        w[0x69 + (w[0xe0] >> 3)] = (uint8_t)i;
    }
    for(i = 0; i < 4; i++) if(w[0x69 + i] != 0xff) memcpy(w + 0x6d + 2 * i, rom + C3(0x6969) + (uint8_t)(w[0x69 + i] << 1), 2);
}
/* Grava a ordem e a fila de volta em $1850. */
void mg_c3_party_store(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++){
        uint8_t who = w[0x69 + i];
        if(who & 0x80) continue;
        w[0xe0] = w[0x75 + i] & 0xe7;
        w[0x1850 + who] = (uint8_t)(w[0xe0] + (i << 3));
    }
}
void mg_c3_party_keep(uint8_t *w){ memcpy(w + 0xaa89, w + 0x69, 4); }
void mg_c3_party_equip(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0x11df] = 0;
    for(i = 0; i < 4; i++) if(!(w[0x69 + i] & 0x80)) mg_c2_equip_update(w, rom, w[0x69 + i]);
}
/* Troca de lugar os membros $28 e $4B. */
void mg_c3_party_swap(uint8_t *w){
    unsigned a = w[0x28], b = w[0x4b], v;
    w[0xe0] = w[0x75 + a]; w[0x75 + a] = w[0x75 + b]; w[0x75 + b] = w[0xe0];
    w[0xe0] = w[0x69 + a]; w[0x69 + a] = w[0x69 + b]; w[0x69 + b] = w[0xe0];
    a = (uint8_t)(a << 1); b = (uint8_t)(b << 1);
    v = rd16(w + 0x6d + a);
    wr16(w + 0xe7, v);
    wr16(w + 0x6d + a, rd16(w + 0x6d + b));
    wr16(w + 0x6d + b, v);
}
/* A mesma troca na escolha de quem usa o segundo controle. */
void mg_c3_pads_swap(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) w[0xe0 + i] = (w[0x1d4f] >> i) & 1;
    w[0xe5] = w[0xe0 + w[0x4b]];
    w[0xe6] = w[0xe0 + w[0x28]];
    w[0xe0 + w[0x28]] = w[0xe5];
    w[0xe0 + w[0x4b]] = w[0xe6];
    w[0x1d4f] = (uint8_t)(w[0xe0] | w[0xe1] << 1 | w[0xe2] << 2 | w[0xe3] << 3);
}
/* Frente ou tras: vira a fila e faz o retrato andar. */
void mg_c3_row_change(uint8_t *w){
    unsigned who = w[0x28];
    uint8_t back = w[0x75 + who] & 0x20;
    w[0xe0] = w[0x75 + who] ^ 0x20;
    w[0x3649 + w[0x60 + who]] = back ? 3 : 2;
    w[0x75 + who] = w[0xe0];
}
void mg_c3_portraits_remove(uint8_t *w){
    unsigned i;
    for(i = 0; i < 4; i++) w[0x35c9 + w[0x60 + i]] = 0xff;
}
void mg_c3_portrait_remove_first(uint8_t *w){ w[0x35c9 + w[0x60]] = 0xff; }
/* Grade do cursor com os quatro lugares; os vazios ficam sem posicao. */
void mg_c3_party_grid(uint8_t *w, const uint8_t *rom){ memcpy(w + 0x80, rom + C3(0x3042), 13); }
void mg_c3_party_cursor(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_party_grid(w, rom);
    for(i = 0; i < 4; i++) if(w[0x69 + i] & 0x80) w[0x85 + 2 * i] = 0;
}
void mg_c3_party_cursor_first(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_grid(w, rom, 0x80);
    w[0xed] = 0;
    mg_c3_cursor_grid_from(w, rom, 0x80);
    mg_c3_cursor_skip_empty(w);
}
void mg_c3_party_cursor_place(uint8_t *w, const uint8_t *rom){
    wr16(w + 0xe7, 0x85);
    w[0xe9] = 0;
    mg_c3_cursor_place_pointed(w, rom);
}
/* Dedo que escolhe um membro do grupo. */
unsigned mg_c3_task_party_finger(uint8_t *w, const uint8_t *rom, uint8_t step){
    unsigned tries;
    if(!step){
        w[0x46] |= 0x14;
        w[0x3649 + w[0x2d]]++;
        mg_c3_party_cursor_first(w, rom);
        if(!(w[0x45] & 0x40) && (w[0x1d4e] & 0x40)) memcpy(w + 0x4d, w + 0x22d, 2);
        mg_c3_party_cursor_place(w, rom);
        if(!w[0x55]){ mg_c3_party_cursor_first(w, rom); mg_c3_party_cursor_place(w, rom); }
        return 1;
    }
    if(!(w[0x45] & 0x40)) memcpy(w + 0x22d, w + 0x4d, 2);
    if(!(w[0x46] & 4)) return 0;
    if(!(w[0x46] & 0x10)) return 1;
    for(tries = 0; tries < 256; tries++){                                  /* passa por cima dos lugares vazios */
        mg_c3_cursor_buttons(w);
        mg_c3_party_cursor_place(w, rom);
        if(w[0x55]) break;
    }
    return 1;
}
/* Dedo da coluna de comandos do menu principal. */
unsigned mg_c3_task_member_finger(uint8_t *w, const uint8_t *rom, uint8_t step){
    if(!step){
        w[0x46] |= 2;
        w[0x3649 + w[0x2d]]++;
        mg_c3_cursor_grid(w, rom, 0x2f85);
        if(w[0x1d4e] & 0x40) memcpy(w + 0x4d, w + 0x22b, 2);
        mg_c3_cursor_place(w, rom, 0x2f8a);
    }
    if(!(w[0x46] & 2)) return 0;
    mg_c3_cursor_move(w, rom, 0x2f8a);
    memcpy(w + 0x22b, w + 0x4d, 2);
    return 1;
}
void mg_c3_finger_all_add(uint8_t *w){ uint8_t x = mg_c3_task_add(w, 2, 0x08d1); wr16(w + 0x33ca + x, 0x38); wr16(w + 0x344a + x, 0x36); }
void mg_c3_finger_member_hold(uint8_t *w){
    uint8_t x = mg_c3_task_add(w, 2, 0x07ff);
    wr16(w + 0x33ca + x, rd16(w + 0x55) + 2);
    wr16(w + 0x344a + x, rd16(w + 0x57));
}
uint8_t mg_c3_finger_item_hold(uint8_t *w){
    uint8_t x = mg_c3_task_add(w, 1, 0x07ff);
    wr16(w + 0x33ca + x, rd16(w + 0x55) + 4);
    wr16(w + 0x344a + x, rd16(w + 0x57) - 4);
    return x;
}
void mg_c3_scroll_add_skills(uint8_t *w){
    uint8_t x;
    w[0x4a] = 0;
    x = mg_c3_scroll_add(w);
    wr16(w + 0x354a + x, 0x50d);
    wr16(w + 0x34ca + x, 0x68);
}

/* ---- menu principal ---- */
static void party_pick_start(uint8_t *w, const uint8_t *rom){ mg_c3_party_cursor(w, rom); mg_c3_task_add(w, 0, 0x2fc0); }
/* A tela que pede um personagem pode ser aberta por este membro? 1 = nao. */
unsigned mg_c3_member_refused(uint8_t *w, const uint8_t *rom){
    unsigned sheet = slot_sheet(w, w[0x28]), i;
    switch(w[0x25]){
    case 1:                                                                /* Skills */
        mg_c3_skills_known(w, rom);
        for(i = 0; i < 7 && w[0x79 + i] == BLUE; i++){}
        if(i == 7) return 1;
        break;
    case 2: if(w[sheet] >= 13) return 1; break;                            /* Relic */
    case 3: if(w[sheet] >= 14) return 1; break;                            /* Equip */
    default: return 0;
    }
    return (w[sheet + 0x14] & 0xc2) != 0;
}
/* Quais das sete listas de Skills o personagem tem (cor de cada linha). */
void mg_c3_skills_known(uint8_t *w, const uint8_t *rom){
    unsigned sheet = slot_sheet(w, w[0x28]), i, j;
    memset(w + 0x79, BLUE, 7);
    for(i = 0; i < 4; i++) for(j = 0; j < 7; j++) if(w[sheet + 0x16 + i] == rom[C3(0x4d78) + j]) w[0x79 + j] = LIT;
    if(w[sheet] == 12) w[0x79] = BLUE;
}
static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void leave_to(uint8_t *w, uint8_t next){ w[0x26] = 0; w[0x27] = next; }
void mg_c3_member_confirm(uint8_t *w, const uint8_t *rom){
    if(mg_c3_member_refused(w, rom)){ refuse(w); return; }
    leave_to(w, rom[C3(0x1e49) + w[0x25]]);
    mg_c3_sound_confirm();
}
void mg_c3_open_items(uint8_t *w){ mg_c3_sound_confirm(); leave_to(w, 7); }
void mg_c3_open_config(uint8_t *w){ mg_c3_sound_confirm(); w[0x5f] = 0; leave_to(w, 13); }
void mg_c3_open_member(uint8_t *w, const uint8_t *rom){
    mg_c3_sound_confirm();
    w[0x46] &= 0xfd;
    party_pick_start(w, rom);
    mg_c3_finger_member_hold(w);
    w[0x26] = 6;
}
void mg_c3_open_save(uint8_t *w){
    if(!(w[0x201] & 0x80)){ refuse(w); return; }
    mg_c3_sound_confirm();
    leave_to(w, 0x13);
    w[0x9e] = 0x13;
    w[0x9f] = 4;
}
/* Item, Skills, Equip, Relic, Status, Config ou Save. */
void mg_c3_main_choose(uint8_t *w, const uint8_t *rom){
    w[0x25] = w[0x4b];
    switch(w[0x4b]){
    case 0: mg_c3_open_items(w); break;
    case 1: case 2: case 3: case 4: mg_c3_open_member(w, rom); break;
    case 5: mg_c3_open_config(w); break;
    case 6: mg_c3_open_save(w); break;
    default: break;
    }
}
/* Passa do menu para a escolha da ordem do grupo. */
void mg_c3_order_start(uint8_t *w, const uint8_t *rom){
    w[0x46] &= 0xfd;
    party_pick_start(w, rom);
    w[0x20] = 6;
    wr16(w + 0x9c, 0xfff4);
    w[0x46] &= 0xfa;
    w[0x27] = 0x0f;
    w[0x26] = 0x65;
}
void mg_c3_target_one(uint8_t *w, const uint8_t *rom){
    mg_c3_party_cursor(w, rom);
    mg_c3_finger_add(w);
    mg_c3_task_add(w, 0, 0x2fc0);
    mg_c3_tasks_run(w, rom);
    w[0x4e] = w[0x5f];
    w[0x46] &= 0xf7;
}
/* Casa `slot` do menu: nome, estados, numeros e retrato. */
void mg_c3_member_box(uint8_t *w, const uint8_t *rom, uint8_t slot){
    if(w[0x69 + slot] & 0x80){                                             /* casa vazia: retrato fora da tela */
        mg_c3_portrait_add(w, rom, slot);
        wr16(w + 0x344a + w[0x60 + slot], 0xd8);
        return;
    }
    memcpy(w + 0x67, w + 0x6d + 2 * slot, 2);
    texts(w, rom, BLUE, (uint16_t)(0x3741 + 6 * slot), 6);
    w[0x48] = 0;
    mg_c3_status_icons(w, rom, (uint16_t)(0x3927 + 0x180 * slot), (uint16_t)(0x1578 + 0x3000 * slot));
    mg_c3_text_list(w, rom, (uint16_t)(0x3731 + 4 * slot), 4);
    mg_c3_name(w, rom, (uint16_t)(0x3919 + 0x180 * slot));
    mg_c3_member_numbers(w, rom, (uint16_t)(0x332d + 0x4c * slot));
    mg_c3_portrait_add(w, rom, slot);
}
void mg_c3_member_boxes(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    for(i = 0; i < 4; i++) mg_c3_member_box(w, rom, i);
}
void mg_c3_member_boxes_clean(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x5000);
    mg_c3_member_boxes(w, rom);
}
void mg_c3_gold_cap(uint8_t *w){ if((rd16(w + 0x1860) | (uint32_t)w[0x1862] << 16) > 9999999u){ wr16(w + 0x1860, 0x967f); w[0x1862] = 0x98; } }
/* Coluna da direita: titulos, passos e dinheiro. */
void mg_c3_main_totals(uint8_t *w, const uint8_t *rom){
    text(w, rom, LIT, 0x380b);
    texts(w, rom, GREEN, 0x3723, 6);
    mg_c3_text(w, rom, 0x3817);
    mg_c3_gold_cap(w);
    w[0x29] = LIT;
    memcpy(w + 0xf1, w + 0x1866, 3);
    w[0xf4] = 0;
    mg_c3_number8(w, rom);
    mg_c3_put_digits(w, 0x7df7, 1, 8);
    memcpy(w + 0xf1, w + 0x1860, 3);
    mg_c3_number8(w, rom);
    mg_c3_put_digits(w, 0x7eb7, 1, 8);
}
void mg_c3_time_text(uint8_t *w, const uint8_t *rom){
    w[0x29] = LIT;
    mg_c3_number3(w, rom, w[0x1863]);
    mg_c3_put_digits(w, 0x7cfb, 1, 3);
    mg_c3_digits3(w, rom, w[0x1864]);
    mg_c3_put_digits(w, 0x7d01, 1, 3);
}
/* Tempo de jogo, ou o relogio regressivo do evento em minutos e segundos. */
void mg_c3_time_update(uint8_t *w, const uint8_t *rom){
    if(w[0x1188] & 0x10){
        unsigned seconds = rd16(w + 0x1189) / 60;
        wr16(w + 0xe7, seconds / 60);
        w[0x1863] = (uint8_t)(seconds / 60);
        w[0x1864] = (uint8_t)(seconds % 60);
    } else memcpy(w + 0x1863, w + 0x21b, 3);
    mg_c3_time_text(w, rom);
}
void mg_c3_main_frame(uint8_t *w, const uint8_t *rom){ mg_c3_queue_main(w, 0x4000, 0x7849, 0x800); mg_c3_time_update(w, rom); }
/* Comandos do menu; Save apagado onde nao se pode salvar. */
void mg_c3_main_commands(uint8_t *w, const uint8_t *rom){
    texts(w, rom, LIT, 0x3729, 8);
    texts(w, rom, LIT, 0x3759, 4);
    text(w, rom, w[0x201] & 0x80 ? LIT : BLUE, 0x37fd);
}
void mg_c3_load_question(uint8_t *w, const uint8_t *rom){ texts(w, rom, LIT, 0x3765, 10); }
void mg_c3_save_question(uint8_t *w, const uint8_t *rom){ texts(w, rom, LIT, 0x375d, 8); }
void mg_c3_main_body(uint8_t *w, const uint8_t *rom){
    mg_d4_gradient(w, rom, 0);
    mg_c3_window(w, rom, 0x31bf);
    mg_c3_window(w, rom, 0x31c3);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_member_boxes_clean(w, rom);
    mg_c3_main_totals(w, rom);
}
void mg_c3_main_send(void){
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_screen_send(0x4800, 0x8849);
}
void mg_c3_main_draw(uint8_t *w, const uint8_t *rom){
    mg_c3_font_color(w);
    mg_c3_map_clear(w, 0x2000);
    mg_c3_map_clear(w, 0x2800);
    mg_c3_map_clear(w, 0x0800);
    mg_c3_map_clear(w, 0x4800);
    mg_c3_window(w, rom, 0x31cf);
    mg_c3_window(w, rom, 0x31d3);
    mg_c3_window(w, rom, 0x31c7);
    mg_c3_window(w, rom, 0x31bb);
    mg_c3_main_body(w, rom);
    mg_c3_time_update(w, rom);
    mg_c3_main_commands(w, rom);
    mg_c3_main_send();
}
/* Previa de um save com a pergunta; `saving` 0 carregar, 1 salvar por cima. */
void mg_c3_file_draw(uint8_t *w, const uint8_t *rom, uint8_t saving){
    mg_c3_font_color(w);
    mg_c3_portraits_load(w, rom);
    mg_c3_portrait_palettes(w, rom);
    mg_c3_file_background(w, rom, w[0x66]);
    mg_c3_window(w, rom, 0x31c7);
    mg_c3_window(w, rom, 0x31cb);
    mg_c3_main_body(w, rom);
    mg_c3_time_text(w, rom);
    if(saving) mg_c3_save_question(w, rom); else mg_c3_load_question(w, rom);
    mg_c3_main_send();
}
void mg_c3_main_open(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    w[0x45] |= 1;
    w[0x43] |= 4;
    mg_c3_queue_second_none(w);
    mg_c3_scroll_clear(w);
    mg_c3_party_load(w, rom);
    mg_hw_out(0x2107, 3);
    w[0x43] &= 0x3f;
    wr16(w + 0x37, 2);
    party_pick_start(w, rom);
}
void mg_c3_party_load(uint8_t *w, const uint8_t *rom){
    mg_c3_party_find(w, rom);
    mg_c3_portraits_load(w, rom);
    mg_c3_portrait_palettes(w, rom);
    w[0x45] |= 5;
    mg_c3_send_palettes(w);
}

/* ---- magia usada fora da batalha ---- */
uint16_t mg_c3_caster_sheet(const uint8_t *w){ return (uint16_t)slot_sheet(w, w[0x28]); }
uint16_t mg_c3_target_sheet(const uint8_t *w){ return (uint16_t)slot_sheet(w, w[0x4b]); }
uint8_t mg_c3_spell_chosen(const uint8_t *w){ return w[0x9d89 + w[0x99]]; }
void mg_c3_caster_equip(uint8_t *w, const uint8_t *rom){ mg_c2_equip_update(w, rom, w[0x69 + w[0x28]]); }
void mg_c3_caster_power(uint8_t *w, const uint8_t *rom){
    mg_c3_caster_equip(w, rom);
    w[0x11ae] = w[0x11a0];
    w[0x11af] = w[mg_c3_caster_sheet(w) + 8u];
}
/* Custo em PM com reliquias; Step Mine custa conforme o tempo de jogo. */
uint8_t mg_c3_spell_cost(uint8_t *w, const uint8_t *rom, uint8_t spell){
    uint8_t cost = rom[0x46ac5u + 14u * spell];
    if(spell == 0x99) cost = (uint8_t)((w[0x21b] << 1) + (w[0x21c] >= 30));
    w[0xe0] = cost;
    if(w[0x11d7] & 0x40) return 1;
    return w[0x11d7] & 0x20 ? (uint8_t)(cost + 1) >> 1 : cost;
}
void mg_c3_spell_pay(uint8_t *w, const uint8_t *rom){
    unsigned cost = mg_c3_spell_cost(w, rom, mg_c3_spell_chosen(w)), mp = mg_c3_caster_sheet(w) + 13u;
    wr16(w + 0xe7, cost);
    wr16(w + mp, rd16(w + mp) - cost);
}
/* A magia faria algum efeito neste personagem? */
unsigned mg_c3_spell_helps(uint8_t *w, uint16_t sheet){
    uint8_t spell = mg_c3_spell_chosen(w), s = w[sheet + 0x14], t = w[sheet + 0x15];
    if(s & 0x80) return spell == 0x30 || spell == 0x31;                /* Life e Life 2 */
    switch(spell){
    case 0x2d: case 0x2e: case 0x2f: return !(s & 0xc2) && !mg_c3_clamp_hp(w, sheet); /* Cure, Cure 2, Cure 3 */
    case 0x32: return (s & 0x04) != 0;                                     /* Antdot */
    case 0x33: return (s & 0x45) != 0;                                     /* Remedy */
    case 0x22: return !(t & 0x80);                                         /* Float */
    case 0x23: return 1;                                                   /* Imp */
    case 0x2c: return (((s & 0x7f) | t) & 0x90) != 0;                      /* Dispel */
    default: return 0;
    }
}
/* Reliquias que mudam estados: imunidade em $14 e flutuar em $15. */
void mg_c3_status_immune(uint8_t *w, uint8_t bits, uint16_t sheet){ w[0xe1] = (uint8_t)~(bits & 0x25); w[sheet + 0x14] &= w[0xe1]; }
void mg_c3_status_float(uint8_t *w, uint8_t bits, uint16_t sheet){ w[sheet + 0x15] |= (uint8_t)((bits & 1) << 7); }
/* Aplica cura e estados num alvo; $9C diz se a cura e repartida. */
void mg_c3_spell_apply(uint8_t *w, const uint8_t *rom, uint16_t sheet){
    unsigned heal, hp = sheet + 9u;
    memcpy(w + 0x11b2, w + sheet + 0x0b, 2);
    mg_c2_menu_effect(w, rom, 0, mg_c3_spell_chosen(w));
    heal = rd16(w + 0x11b0);
    if(w[0x9c]) heal = (heal >> 1) + (heal & 1);
    wr16(w + hp, rd16(w + hp) + heal);
    mg_c3_clamp_hp(w, sheet);
    w[sheet + 0x14] = w[0xfc];
    w[sheet + 0x15] = w[0xff];
    if(w[0x9c]) return;
    mg_c2_equip_update(w, rom, w[0x69 + w[0x4b]]);
    memcpy(w + 0x67, w + 0x6d + (uint8_t)(w[0x4b] << 1), 2);
    mg_c3_status_immune(w, w[0x11d2], (uint16_t)rd16(w + 0x67));
    mg_c3_status_float(w, w[0x11d4], (uint16_t)rd16(w + 0x67));
}
/* Redesenha o grupo sem piscar: os retratos antigos saem antes. */
void mg_c3_portraits_restart(uint8_t *w, const uint8_t *rom){ mg_c3_portraits_remove(w); w[0x47] &= 0xfe; mg_c3_tasks_run(w, rom); }
void mg_c3_party_refresh(uint8_t *w, const uint8_t *rom){
    w[0x9c] = w[0x4b];
    mg_c3_portraits_restart(w, rom);
    mg_c3_map_clear(w, 0);
    mg_c3_member_boxes(w, rom);
    mg_c3_portrait_palettes(w, rom);
    mg_c3_portrait_queue(w, rom);
}
/* Depois da magia: volta a lista se os PM nao dao para outra. */
void mg_c3_spell_after(uint8_t *w, const uint8_t *rom){
    unsigned sheet, cost;
    mg_c3_party_refresh(w, rom);
    mg_c3_caster_equip(w, rom);
    sheet = mg_c3_caster_sheet(w);
    cost = mg_c3_spell_cost(w, rom, mg_c3_spell_chosen(w));
    wr16(w + 0xe7, cost);
    if(rd16(w + sheet + 13) >= cost) return;
    w[0x46] = 2;
    leave_to(w, 0x3c);
}
/* Magia em todos; so gasta se ajudar alguem. */
void mg_c3_spell_all(uint8_t *w, const uint8_t *rom){
    unsigned i;
    w[0xaf] = 0;
    w[0x9c] = 1;
    mg_c3_caster_power(w, rom);
    for(i = 0; i < 4; i++){
        unsigned sheet = slot_sheet(w, i);
        if(!sheet || !mg_c3_spell_helps(w, (uint16_t)sheet)) continue;
        w[0xf8] = w[sheet + 0x14];
        w[0xfb] = w[sheet + 0x15];
        mg_c3_spell_apply(w, rom, (uint16_t)sheet);
        mg_c3_caster_power(w, rom);
        if(!w[0xaf]){ mg_c3_sound_play(w, 0xc5); mg_c3_spell_pay(w, rom); w[0xaf]++; }
    }
    if(!w[0xaf]) refuse(w);
    mg_c3_spell_after(w, rom);
}

/* ---- arrumar itens ---- */
void mg_c3_items_keep(uint8_t *w){
    memcpy(w + 0xaa8d, w + 0x1869, 0x200);
    memset(w + 0x1869, 0xff, 0x100);
    memset(w + 0x1969, 0, 0x100);
}
/* Junta, a partir da casa `to`, os itens do tipo em $E0; devolve a proxima casa. */
uint16_t mg_c3_items_of_type(uint8_t *w, const uint8_t *rom, uint16_t to){
    unsigned i;
    for(i = 0; i < 256; i++){
        uint8_t item = w[0xaa8d + i];
        if(item == 0xff || rom[0x12b300u + 13u * item] != w[0xe0]) continue;
        w[0x1869 + to] = item;
        w[0x1969 + to] = w[0xab8d + i];
        to++;
    }
    return to;
}
void mg_c3_items_arrange(uint8_t *w, const uint8_t *rom){
    unsigned i, to = 0;
    for(i = 0; i < 17; i++){ w[0xe0] = rom[C3(0x26f5) + i]; to = mg_c3_items_of_type(w, rom, (uint16_t)to); }
}

/* ---- telas de save ---- */
static unsigned save_flag(uint8_t file){ return 0x8fu + 2u * file; }        /* $91, $93, $95: soma do arquivo */
void mg_c3_member_first(uint8_t *w, uint8_t slot){ memcpy(w + 0x67, w + 0x6d + (uint8_t)(slot << 1), 2); }
/* Nivel, PV e nome do primeiro membro e as horas do arquivo. */
void mg_c3_file_summary(uint8_t *w, const uint8_t *rom, uint8_t file){
    uint8_t i = 0, k = (uint8_t)(file - 1);
    uint16_t row = (uint16_t)(0x1c0 * k);
    unsigned sheet;
    text(w, rom, LIT, (uint16_t)(0x1a51 + 4 * k));
    mg_c3_number3(w, rom, w[0x1863]);
    mg_c3_put_digits(w, (uint16_t)(0x7b0d + row), 1, 3);
    mg_c3_digits3(w, rom, w[0x1864]);
    mg_c3_put_digits(w, (uint16_t)(0x7b13 + row), 1, 3);
    while(i < 3 && (w[0x69 + i] & 0x80)) i++;
    mg_c3_member_first(w, i);
    text(w, rom, GREEN, (uint16_t)(0x1a5d + 5 * k));
    text(w, rom, LIT, (uint16_t)(0x1a6c + 4 * k));
    sheet = rd16(w + 0x67);
    mg_c3_number3(w, rom, w[sheet + 8]);
    mg_c3_put_digits(w, (uint16_t)(0x7a81 + row), 1, 3);
    mg_c3_clamp_hp(w, (uint16_t)sheet);
    memcpy(w + 0xf3, w + sheet + 9, 2);
    mg_c3_number5(w, rom);
    mg_c3_put_digits(w, (uint16_t)(0x7af3 + row), 1, 5);
    max_points(w, sheet, 0x0b, mg_c3_cap_hp);
    mg_c3_number5(w, rom);
    mg_c3_put_digits(w, (uint16_t)(0x7afd + row), 1, 5);
    mg_c3_name(w, rom, (uint16_t)(0x3a4f + row));
    text(w, rom, GREEN, (uint16_t)(0x1a3c + 7 * k));
}
/* Personagens que aparecem ao lado do arquivo; FF = ninguem. */
void mg_c3_file_faces(uint8_t *w, uint8_t file){
    uint8_t *to = w + 0xaa71 + 4 * (file - 1);
    unsigned i;
    memset(to, 0xff, 4);
    if(!rd16(w + save_flag(file))) return;
    for(i = 0; i < 4; i++) if(!(w[0x69 + i] & 0x80)) to[i] = mg_c3_face_id(w, w[slot_sheet(w, i) + 1]);
}
/* Rosto 14 (soldado) vira o fantasma depois de um evento. */
uint8_t mg_c3_face_id(const uint8_t *w, uint8_t id){ return id != 14 ? id : w[0x1ea0] & 8 ? 0x16 : 14; }
void mg_c3_file_faces_add(uint8_t *w, const uint8_t *rom){
    static const uint16_t row[4] = {0x1997, 0x19a3, 0x19af, 0x19bb};
    unsigned i, place = row[w[0x66] < 3 ? w[0x66] : 3];
    for(i = 0; i < 12; i++){
        uint8_t face = w[0xaa71 + i], x;
        if(face & 0x80) continue;
        x = mg_c3_task_add(w, 3, 0x19c7);
        w[0x3749 + x] = rom[C3(place) + i];
        w[0x35ca + x] = 0xd8;
        wr16(w + 0x33ca + x, rom[C3(0x197f) + i]);
        wr16(w + 0x344a + x, rom[C3(0x198b) + i]);
        memcpy(w + 0x32c9 + x, rom + 0x18e917u + 2u * face, 2);
    }
}
static uint8_t file_window(const uint8_t *w, uint8_t file){ return rd16(w + save_flag(file)) ? mg_hw_sram()[0xa00u * (file - 1) + 0x74eu] : 0; }
/* Desenho e cores da janela que cada save escolheu em Config. */
void mg_c3_file_background(uint8_t *w, const uint8_t *rom, uint8_t file){
    if(file != 1 && file != 2) file = 3;
    wr16(w + 0x14, 0x7800u + 0x200u * file);
    mg_c3_wallpaper_queue(w, file_window(w, file));
    mg_c3_send_main(w);
    mg_c3_window_tiles(w, rom, (uint16_t)(0x1c00 - 0x3e0 * file));
}
void mg_c3_file_palette(uint8_t *w, uint8_t file){ mg_c3_wallpaper_palette(w, file_window(w, file), (uint8_t)(0x60 - 0x20 * file)); mg_c3_send_palettes(w); }
/* As tres previas; o jogo atual fica guardado enquanto isso. */
void mg_c3_files_draw(uint8_t *w, const uint8_t *rom){
    uint8_t file;
    mg_c3_palette_window_load(w, rom);
    w[0x43] &= 0xdf;
    wr16(w + 0x37, 2);
    memcpy(w + 0xe7, w + 0x1d55, 2);
    wr16(w + 0x1d55, 0x7fff);
    mg_c3_font_color(w);
    memcpy(w + 0x1d55, w + 0xe7, 2);
    mg_d4_gradient(w, rom, 1);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x5000);
    mg_c3_game_keep(w);
    for(file = 1; file < 4; file++){
        w[0x66] = file;
        mg_c3_file_read(w, rom, file);
        mg_c3_party_find(w, rom);
        mg_c3_file_sum(w);
        wr16(w + save_flag(file), mg_c3_file_valid(w));
        if(rd16(w + save_flag(file))){
            mg_c3_file_faces(w, file);
            mg_c3_file_summary(w, rom, file);
        } else {
            mg_c3_game_restore(w);
            mg_c3_file_faces(w, file);
            text(w, rom, LIT, (uint16_t)(0x1a24 + 8 * (file - 1)));
        }
        mg_c3_file_palette(w, file);
    }
    mg_c3_game_restore(w);
    for(file = 1; file < 4; file++){
        mg_c3_file_background(w, rom, file);
        mg_c3_window(w, rom, (uint16_t)(0x189c + 4 * file));
    }
    mg_c3_window_tiles(w, rom, 0x1c00);
}
void mg_c3_files_send(void){
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_screen_send(0x4800, 0x8849);
}
void mg_c3_files_save_screen(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0x2000);
    mg_c3_files_draw(w, rom);
    mg_c3_wallpaper(w, rom);
    mg_c3_window(w, rom, 0x189c);
    text(w, rom, LIT, 0x1a78);
    mg_c3_files_send();
}
/* A mesma tela ao ligar o jogo, com as cores de fabrica. */
void mg_c3_files_load_screen(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0x2000);
    w[0x1d4e] = 0;
    mg_c3_window_colors_reset(w, rom);
    mg_c3_wallpaper(w, rom);
    mg_c3_window(w, rom, 0x189c);
    w[0x1d4e] &= 0x70;
    mg_c3_files_draw(w, rom);
    text(w, rom, LIT, 0x1a7f);
    mg_c3_files_send();
}
/* Salva mesmo: refaz a ordem do grupo e conta mais um save. */
void mg_c3_file_commit(uint8_t *w, const uint8_t *rom){
    mg_c3_game_restore(w);
    mg_c3_party_find(w, rom);
    mg_c3_party_store(w);
    wr16(w + 0x1dc7, rd16(w + 0x1dc7) + 1);
    mg_c3_file_save(w, rom, w[0x66]);
}
/* Estado de um jogo novo. */
void mg_c3_new_game(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_memory_reset(w);
    wr16(w + 0x1d55, 0x7fff);
    memcpy(w + 0x1d50, "\x12\x34\x56\x06", 4);
    w[0x1d4d] = 0x2a;
    wr16(w + 0x1dc7, 0);
    w[0x1d54] = w[0x1d4e] = w[0x1d4f] = 0;
    memset(w + 0x1860, 0, 9);
    mg_c3_clock_reset(w);
    mg_c3_window_colors_reset(w, rom);
}
void mg_c3_cursor_memory_clear(uint8_t *w){ memset(w + 0x22b, 0, 0x1f); }
void mg_c3_cursor_memory_reset(uint8_t *w){
    mg_c3_cursor_memory_clear(w);
    w[0x237] = w[0x239] = w[0x23b] = w[0x23d] = 1;
}

/* ---- fundo e cores da janela ---- */
void mg_c3_font_color(uint8_t *w){
    memcpy(w + 0x304f, w + 0x1d55, 2);
    memcpy(w + 0x3073, w + 0x1d55, 2);
    memcpy(w + 0x3077, w + 0x1d55, 2);
}
/* Agenda o desenho do papel de parede `kind` (banco ED). */
void mg_c3_wallpaper_queue(uint8_t *w, uint8_t kind){
    wr16(w + 0xe0, 0);
    wr16(w + 0x16, 0x380u * (kind & 15));
    w[0x18] = 0xed;
    wr16(w + 0x12, 0x400);
}
void mg_c3_wallpaper_palette(uint8_t *w, uint8_t kind, uint8_t to){
    unsigned from = 0x1d57u + 14u * (kind & 15);
    wr16(w + 0xe0, 0);
    w[0xe9] = 0;
    wr16(w + 0xe7, from);
    memcpy(w + 0x30cb + to, w + from, 14);
}
void mg_c3_wallpaper(uint8_t *w, const uint8_t *rom){
    wr16(w + 0x14, 0x7800);
    mg_c3_wallpaper_queue(w, w[0x1d4e]);
    mg_c3_wallpaper_palette(w, w[0x1d4e], 0x60);
    mg_c3_window_tiles(w, rom, 0x1c00);
}
void mg_c3_window_colors_reset(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 8; i++) memcpy(w + 0x1d57 + 14 * i, rom + 0x2d1c02u + 32 * i, 14);
    memset(w + 0xe7, 0, 4);
}
void mg_c3_window_color_reset(uint8_t *w, const uint8_t *rom){
    unsigned kind = w[0x1d4e] & 15, to = 14 * kind;
    wr16(w + 0xeb, to);
    wr16(w + 0xed, 32 * kind);
    w[0xe9] = 0;
    memcpy(w + 0x1d57 + to, rom + 0x2d1c02u + 32 * kind, 14);
    build_at(0x312b);
    build(w, w + 0x1d57 + to, 14);
}
void mg_c3_window_color_show(uint8_t *w, uint16_t from){ memcpy(w + 0x312b, w + 0x1d57 + from, 14); }

/* ---- Config ---- */
/* Uma escolha de duas palavras: a que nao vale fica apagada. */
static void choice(uint8_t *w, const uint8_t *rom, unsigned second, uint16_t a, uint16_t b){
    text(w, rom, second ? DIM : LIT, a);
    text(w, rom, second ? LIT : DIM, b);
}
void mg_c3_config_battle(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d4d] & 0x08, 0x49f1, 0x4918); }
void mg_c3_config_commands(uint8_t *w, const uint8_t *rom){ choice(w, rom, !(w[0x1d4d] & 0x80), 0x492d, 0x49fa); }
void mg_c3_config_gauge(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d4e] & 0x80, 0x4935, 0x493a); }
void mg_c3_config_sound(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d4e] & 0x20, 0x4940, 0x4949); }
void mg_c3_config_cursor(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d4e] & 0x40, 0x4a03, 0x4950); }
void mg_c3_config_reequip(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d4e] & 0x10, 0x4959, 0x4a0b); }
void mg_c3_config_controller(uint8_t *w, const uint8_t *rom){ choice(w, rom, w[0x1d54] & 0x80, 0x4a13, 0x4963); }
/* Escala numerada: tudo apagado e por cima o algarismo escolhido. */
void mg_c3_scale_digit(uint8_t *w, const uint8_t *rom){ wr16(w + 0xe7, 0xf7); w[0xe9] = 0; mg_c3_text_pointed(w, rom); }
static void scale(uint8_t *w, const uint8_t *rom, uint16_t line, uint16_t table, unsigned v){
    text(w, rom, DIM, line);
    w[0x29] = LIT;
    memcpy(w + 0xf7, rom + C3(table) + 2 * v, 2);
    wr16(w + 0xf9, 0xb5 + v);
    mg_c3_scale_digit(w, rom);
}
void mg_c3_config_battle_speed(uint8_t *w, const uint8_t *rom){ scale(w, rom, 0x496e, 0x3be6, w[0x1d4d] & 7); }
void mg_c3_config_message_speed(uint8_t *w, const uint8_t *rom){ scale(w, rom, 0x497c, 0x3c27, (w[0x1d4d] & 0x70) >> 4); }
void mg_c3_config_magic_order(uint8_t *w, const uint8_t *rom){ scale(w, rom, 0x4aa5, 0x402f, w[0x1d54] & 7); mg_c3_config_magic_names(w, rom); }
void mg_c3_config_window(uint8_t *w, const uint8_t *rom){ scale(w, rom, 0x4a93, 0x4123, w[0x1d4e] & 15); }
/* Linha `row` (1 a 3) da ordem de magias: Healing, Attack ou Effect. */
void mg_c3_config_magic_name(uint8_t *w, const uint8_t *rom, uint8_t at, uint8_t row){
    memcpy(w + 0x9e8b, rom + C3(0x4ad3) + rom[C3(0x40d2) + at], 10);
    memcpy(w + 0x9e89, rom + C3(0x40cc) + 2 * (row - 1), 2);
    text_built(w, rom);
}
void mg_c3_config_magic_names(uint8_t *w, const uint8_t *rom){
    uint8_t row, at = (uint8_t)((w[0x1d54] & 7) << 2);
    w[0x9e95] = 0;
    for(row = 3; row; row--) mg_c3_config_magic_name(w, rom, at++, row);
}
/* Font ou Window; na janela, qual das sete cores. */
void mg_c3_config_color(uint8_t *w, const uint8_t *rom){
    unsigned color = (w[0x1d54] & 0x38) >> 2;
    text(w, rom, 0x3c, 0x4ac9);
    mg_c3_text(w, rom, 0x419d);
    if(color) text(w, rom, LIT, (uint16_t)rd16(rom + C3(0x418d) + color));
    text(w, rom, color ? DIM : LIT, 0x4ab3);
    text(w, rom, color ? LIT : DIM, 0x4aba);
}
/* A cor em edicao: componentes em $E0 (azul), $E1 (verde) e $E2 (vermelho). */
void mg_c3_color_split(uint8_t *w){
    unsigned c = rd16(w + 0x9a);
    wr16(w + 0xe7, c);
    w[0xe0] = (c >> 10) & 31;
    w[0xe1] = (c >> 5) & 31;
    w[0xe2] = c & 31;
}
void mg_c3_color_join(uint8_t *w){
    w[0xe8] = (uint8_t)(w[0xe0] << 2);
    w[0xe7] = w[0xe2];
    wr16(w + 0x9a, ((unsigned)w[0xe1] << 5) | rd16(w + 0xe7));
}
static unsigned color_place(const uint8_t *w){                              /* onde a cor escolhida mora em $1D55 */
    unsigned color = (w[0x1d54] & 0x38) >> 2;
    return color ? (uint8_t)(color + 14 * (w[0x1d4e] & 15)) : 0;
}
/* Barra de uma componente: o numero e ate oito blocos. */
void mg_c3_color_bar(uint8_t *w, const uint8_t *rom, uint8_t v, uint16_t at){
    unsigned i;
    mg_c3_number3(w, rom, v);
    w[0x29] = LIT;
    mg_c3_put_digits(w, at, 1, 3);
    build_at(0x9e8b);
    for(i = v >> 2; i; i--) mg_hw_wram_put(w, 0xf8);
    mg_hw_wram_put(w, rom[C3(0x42be) + (v & 3)]);
    mg_hw_wram_put(w, 0);
    w[0x29] = 0x30;
    text_built(w, rom);
}
/* `part` 0 azul, 1 verde, 2 vermelho. */
void mg_c3_color_part(uint8_t *w, const uint8_t *rom, uint8_t part){
    unsigned at = 0x4629u - 0x80u * part;
    wr16(w + 0x9e89, at + 6);
    mg_c3_color_bar(w, rom, w[0xe0 + part], (uint16_t)at);
}
void mg_c3_color_bars(uint8_t *w, const uint8_t *rom){
    uint8_t part;
    mg_c3_config_rgb(w, rom);
    memcpy(w + 0x9a, w + 0x1d55 + color_place(w), 2);
    for(part = 0; part < 3; part++){ mg_c3_color_split(w); mg_c3_color_part(w, rom, part); }
}
void mg_c3_config_rgb(uint8_t *w, const uint8_t *rom){ texts(w, rom, 0x30, 0x4a22, 6); }
/* Grava a cor mexida e mostra o resultado. */
void mg_c3_color_store(uint8_t *w, const uint8_t *rom){
    memcpy(w + 0x1d55 + color_place(w), w + 0x9a, 2);
    if(w[0x1d54] & 0x38) mg_c3_window_color_show(w, (uint16_t)(14 * (w[0x1d4e] & 15)));
    else mg_c3_font_color(w);
    mg_c3_color_bars(w, rom);
}
/* As cores iniciais da janela em edicao, no topo da tela. */
void mg_c3_config_palette(uint8_t *w, const uint8_t *rom){
    unsigned x;
    mg_hw_out(0x2121, 0x40);
    for(x = 0; x < 0x20; x += 2){
        memcpy(w + 0x30c9 + x, rom + 0x18e880u + x, 2);
        mg_hw_out_twice(0x2122, rd16(w + 0x30c9 + x));
    }
}
/* Seta entre as duas paginas. */
unsigned mg_c3_task_config_arrow(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d];
    if(!step){
        wr16(w + 0x32c9 + x, 0x39cb);
        wr16(w + 0x33ca + x, 0x78);
        wr16(w + 0x344a + x, 0x18);
        w[0x35ca + x] = 0xc3;
        w[0x3649 + x]++;
        mg_c3_anim_start(w, rom, x);
    }
    memcpy(w + 0x32c9 + x, rom + C3(0x39c7) + (w[0x4a] ? 2 : 0), 2);
    mg_c3_anim(w, rom);
    return 1;
}
static void config_page(uint8_t *w, const uint8_t *rom, unsigned scroll, uint16_t grid){
    wr16(w + 0x37, scroll);
    mg_c3_cursor_grid(w, rom, grid);
    mg_c3_cursor_place(w, rom, (uint16_t)(grid + 5));
}
void mg_c3_config_page2(uint8_t *w, const uint8_t *rom){ config_page(w, rom, 0x00fb, 0x388d); }
void mg_c3_config_page1(uint8_t *w, const uint8_t *rom){ config_page(w, rom, 0xfffb, 0x3867); }
void mg_c3_config_draw(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x2107, 2);
    wr16(w + 0x3f, 0xfffb);
    mg_c3_map_clear(w, 0x2000);
    mg_c3_window(w, rom, 0x39e2);
    mg_c3_window(w, rom, 0x39e6);
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_config_palette(w, rom);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x0800);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x4800);
    text(w, rom, GREEN, 0x49a1);
    texts(w, rom, BLUE, 0x4993, 14);
    texts(w, rom, BLUE, 0x4903, 4);
    texts(w, rom, LIT, 0x4907, 4);
    mg_c3_config_battle(w, rom);
    mg_c3_config_battle_speed(w, rom);
    mg_c3_config_message_speed(w, rom);
    mg_c3_config_commands(w, rom);
    mg_c3_config_gauge(w, rom);
    mg_c3_config_sound(w, rom);
    mg_c3_config_cursor(w, rom);
    mg_c3_config_reequip(w, rom);
    mg_c3_config_controller(w, rom);
    texts(w, rom, BLUE, 0x4a1c, 6);
    mg_c3_config_rgb(w, rom);
    texts(w, rom, LIT, 0x4a28, 12);
    mg_c3_config_magic_order(w, rom);
    mg_c3_config_window(w, rom);
    mg_c3_config_color(w, rom);
    mg_c3_color_bars(w, rom);
    mg_c3_config_page1(w, rom);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_task_add(w, 1, 0x3980);
}
/* Para cima ou para baixo no fim de uma pagina passa para a outra. */
void mg_c3_config_page_turn(uint8_t *w, const uint8_t *rom){
    if(!(w[0x08] & 0x30)) return;
    mg_c3_sound_cursor(w);
    w[0x5f] = 0;
    w[0x4a] = !w[0x4a];
    if(w[0x4a]) mg_c3_config_page2(w, rom); else mg_c3_config_page1(w, rom);
}
/* Opcao de duas palavras com direita (1) ou esquerda (0). */
static unsigned flip(uint8_t *w, unsigned at, uint8_t bit){
    unsigned right = w[0x0b] & 1;
    w[at] = (uint8_t)(right ? w[at] | bit : w[at] & ~bit);
    return right;
}
/* Mais um ou menos um em uma escala que comeca no bit `shift`; 0 = ja estava na ponta. */
static unsigned slide(uint8_t *w, unsigned at, uint8_t mask, unsigned shift, uint8_t most){
    uint8_t v = (uint8_t)((w[at] & mask) >> shift);
    w[0xe0] = v;
    if(v == (w[0x0b] & 1 ? most : 0)) return 0;
    v = (uint8_t)(w[0x0b] & 1 ? v + 1 : v - 1);
    w[0xe0] = (uint8_t)(v << shift);
    w[at] = (uint8_t)((w[at] & ~mask) | w[0xe0]);
    return 1;
}
static void color_slide(uint8_t *w, const uint8_t *rom, unsigned part){
    uint8_t *v = w + 0xe0 + part;
    mg_c3_color_split(w);
    if(w[0x0b] & 1){ if(*v != 31) ++*v; }
    else if(*v) --*v;
    mg_c3_color_join(w);
    mg_c3_color_store(w, rom);
}
/* Direita ou esquerda na opcao `option`: 0 a 8 na primeira pagina, 9 a 14 na segunda. */
void mg_c3_config_change(uint8_t *w, const uint8_t *rom, uint8_t option){
    if(option < 5 || (option > 5 && option < 9)) mg_c3_sound_cursor(w);
    switch(option){
    case 0: flip(w, 0x1d4d, 0x08); mg_c3_config_battle(w, rom); break;
    case 1: if(slide(w, 0x1d4d, 0x07, 0, 5)) mg_c3_config_battle_speed(w, rom); break;
    case 2: if(slide(w, 0x1d4d, 0x70, 4, 5)) mg_c3_config_message_speed(w, rom); break;
    case 3: flip(w, 0x1d4d, 0x80); mg_c3_config_commands(w, rom); break;
    case 4: flip(w, 0x1d4e, 0x80); mg_c3_config_gauge(w, rom); break;
    case 5:
        mg_c3_sound_mono(w, w[0x0b] & 1 ? 0xff : 0);
        flip(w, 0x1d4e, 0x20);
        mg_c3_sound_cursor(w);
        mg_c3_config_sound(w, rom);
        break;
    case 6:
        if(flip(w, 0x1d4e, 0x40)) mg_c3_cursor_memory_reset(w); else mg_c3_cursor_memory_clear(w);
        mg_c3_config_cursor(w, rom);
        break;
    case 7: flip(w, 0x1d4e, 0x10); mg_c3_config_reequip(w, rom); break;
    case 8: flip(w, 0x1d54, 0x80); mg_c3_config_controller(w, rom); break;
    case 9: if(slide(w, 0x1d54, 0x07, 0, 5)) mg_c3_config_magic_order(w, rom); break;
    case 10: if(slide(w, 0x1d4e, 0x0f, 0, 7)){ mg_c3_config_window(w, rom); mg_c3_wallpaper(w, rom); mg_c3_color_bars(w, rom); } break;
    case 11: if(slide(w, 0x1d54, 0x38, 3, 7)){ mg_c3_config_color(w, rom); mg_c3_color_bars(w, rom); } break;
    case 12: case 13: case 14: color_slide(w, rom, 14u - option); break;
    default: break;
    }
}
void mg_c3_config_input(uint8_t *w, const uint8_t *rom){
    uint8_t row = w[0x4b];
    if(!w[0x4a]){ mg_c3_config_change(w, rom, row); return; }
    mg_c3_sound_cursor(w);
    mg_c3_config_change(w, rom, (uint8_t)(9 + row));
}
/* Botao A em Config: abre as subtelas ou volta as cores iniciais. */
void mg_c3_config_colors_reset(uint8_t *w, const uint8_t *rom){
    mg_c3_sound_confirm();
    if(w[0x1d54] & 0x38){ mg_c3_window_color_reset(w, rom); mg_c3_wallpaper(w, rom); }
    else { wr16(w + 0x1d55, 0x7fff); mg_c3_font_color(w); }
    mg_c3_color_bars(w, rom);
}
void mg_c3_config_open_commands(uint8_t *w){ if(w[0x1d4d] & 0x80){ mg_c3_sound_confirm(); leave_to(w, 0x47); } }
void mg_c3_config_open_controller(uint8_t *w){ if(w[0x1d54] & 0x80){ mg_c3_sound_confirm(); leave_to(w, 0x4b); } }
void mg_c3_config_confirm(uint8_t *w, const uint8_t *rom){
    w[0x5f] = w[0x4e];
    if(w[0x4a]){ if(w[0x4b] >= 2 && w[0x4b] <= 5) mg_c3_config_colors_reset(w, rom); }
    else if(w[0x4b] == 3) mg_c3_config_open_commands(w);
    else if(w[0x4b] == 8) mg_c3_config_open_controller(w);
}

/* ---- tabelas de HDMA e faixas da troca de ordem ---- */
static void hdma(unsigned channel, uint8_t mode, uint8_t reg, unsigned table, uint8_t bank, uint8_t data_bank){
    unsigned at = 0x4300 + 16 * channel;
    mg_hw_out((uint16_t)at, mode);
    mg_hw_out((uint16_t)(at + 1), reg);
    mg_hw_out16((uint16_t)(at + 2), table);
    mg_hw_out((uint16_t)(at + 4), bank);
    mg_hw_out((uint16_t)(at + 7), data_bank);
}
/* Rolagem por faixas do mapa 3: tabela do banco C3 no canal 5. */
void mg_c3_strips(uint8_t *w, uint16_t table){ hdma(5, 2, 0x12, table, 0xc3, 0xc3); w[0x43] |= 0x20; }
void mg_c3_window_split(uint8_t *w){ hdma(5, 1, 0x28, 0x3a7a, 0xc3, 0xc3); w[0x43] |= 0x20; }
void mg_c3_window_split_off(uint8_t *w){ w[0x43] &= 0xdf; mg_hw_out(0x2128, 8); mg_hw_out(0x2129, 0xf7); }
void mg_c3_window_strips(uint8_t *w){ hdma(2, 1, 0x26, 0x69fb, 0xc3, 0xc3); w[0x43] |= 4; }
void mg_c3_window_strips_off(uint8_t *w){ w[0x43] &= 0xfb; mg_hw_out(0x2126, 0); mg_hw_out(0x2127, 0xff); }
void mg_c3_wipe_ready(uint8_t *w){
    memset(w + 0x9a09, 0x17, 0xdf);
    hdma(6, 0x40, 0x2c, 0x357b, 0xc3, 0x7e);
    w[0x43] |= 0x40;
}
uint8_t mg_c3_wipe_down(uint8_t *w, uint8_t x, uint8_t v){ memset(w + 0x9a09 + x, v, 4); return (uint8_t)(x + 4); }
uint8_t mg_c3_wipe_up(uint8_t *w, uint8_t x, uint8_t v){
    unsigned i;
    for(i = 0; i < 4; i++) w[(0x9a09u + ((x - i) & 0xffffu)) & 0x1ffffu] = v;
    return (uint8_t)(x - 4);
}
/* Duas faixas que somem e voltam enquanto os dois membros trocam de lugar. */
void mg_c3_wipe_add(uint8_t *w, const uint8_t *rom){
    unsigned low = w[0x28] < w[0x4b];
    uint8_t a = low ? w[0x28] : w[0x4b], b = low ? w[0x4b] : w[0x28];
    w[0x33ca + mg_c3_task_add(w, 3, 0x35d4)] = rom[C3(0x35d0) + a];
    w[0x33ca + mg_c3_task_add(w, 3, 0x361f)] = rom[C3(0x35d0) + b];
}
unsigned mg_c3_task_wipe_down(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d], *at = w + 0x33ca + x;
    (void)rom;
    if(!step) w[0x3649 + x]++;
    if(step < 4){
        if(w[0x22] != 12){ *at = mg_c3_wipe_down(w, *at, 6); return 1; }
        w[0x3649 + x]++;
        --*at;
    }
    if(!(w[0x45] & 8)) return 1;
    if(!w[0x22]) return 0;
    *at = mg_c3_wipe_up(w, *at, 0x17);
    return 1;
}
unsigned mg_c3_task_wipe_up(uint8_t *w, const uint8_t *rom, uint8_t step){
    uint8_t x = w[0x2d], *at = w + 0x33ca + x;
    (void)rom;
    if(!step){ w[0x3649 + x]++; *at = (uint8_t)(*at + 0x2f); }
    if(step < 4){
        if(w[0x22] != 12){ *at = mg_c3_wipe_up(w, *at, 6); w[0x22]--; return 1; }
        w[0x3649 + x]++;
        ++*at;
    }
    if(!(w[0x45] & 8)) return 1;
    if(!w[0x22]) return 0;
    *at = mg_c3_wipe_down(w, *at, 0x17);
    w[0x22]--;
    return 1;
}

/* ---- desenhos e cores ---- */
void mg_c3_scroll_clear(uint8_t *w){ memset(w + 0x35, 0, 14); }
/* Limpa um mapa de blocos (2 KiB) a partir de 7E:3849. */
void mg_c3_map_clear(uint8_t *w, uint16_t map){ memset(w + 0x3849 + map, 0, 0x800); }
void mg_c3_popup_clear(uint8_t *w){ memset(w + 0xa271, 0, 0x700); }
void mg_c3_variables(uint8_t *w){ mg_d4_variables(w); mg_c3_scroll_clear(w); mg_c3_popup_clear(w); }
static void vram_words(const uint8_t *from, unsigned bytes){
    unsigned i;
    for(i = 0; i < bytes; i += 2) mg_hw_out16(0x2118, rd16(from + i));
}
static void vram_fill(unsigned word, unsigned n){ while(n--) mg_hw_out16(0x2118, word); }
/* Letras pequenas; o resto do espaco repete a ultima palavra. */
void mg_c3_load_font(const uint8_t *rom){
    mg_hw_out16(0x2116, 0x6000);
    vram_words(rom + 0x47fc0u, 0x1000);
    vram_fill(rd16(rom + 0x47fc0u + 0xffe), 0x400);
}
void mg_c3_load_window_font(const uint8_t *rom){
    unsigned x;
    mg_hw_out16(0x2116, 0x5000);
    for(x = 0; x < 0x20; x += 2) vram_fill(rd16(rom + C3(0x6b9c) + x), 8);
    for(x = 0; x < 0xf80; x += 16){ vram_words(rom + 0x48040u + x, 16); vram_fill(0, 8); }
    mg_hw_out16(0x2116, 0x7800);
    vram_words(rom + 0x2d0000u, 0x1000);
}
static void palette(uint8_t *w, const uint8_t *from, unsigned to, uint8_t color, unsigned bytes){
    unsigned x;
    mg_hw_out(0x2121, color);
    memcpy(w + to, from, bytes);
    for(x = 0; x < bytes; x += 2) mg_hw_out_twice(0x2122, rd16(from + x));
}
void mg_c3_palette_base_load(uint8_t *w, const uint8_t *rom){ palette(w, rom + 0x18e800u, 0x3049, 0, 0xa0); }
void mg_c3_palette_window_load(uint8_t *w, const uint8_t *rom){ palette(w, rom + 0x18e8a0u, 0x3169, 0x90, 0x20); }
void mg_c3_palette_cursor_load(uint8_t *w, const uint8_t *rom){
    palette(w, rom + 0x18e8c0u, 0x3221, 0xec, 8);
    palette(w, rom + 0x18e8b8u, 0x3241, 0xfc, 8);
}
void mg_c3_palette_map_load(uint8_t *w, const uint8_t *rom){ palette(w, rom + 0x2d6300u, 0x3189, 0xa0, 0xc0); }
/* Retrato de quem esta na casa: sapo e Imp tem o seu. */
static unsigned portrait_of(const uint8_t *w, unsigned slot){
    unsigned sheet = slot_sheet(w, slot);
    if(w[sheet + 0x14] & 0x20) return 15;
    return w[sheet] == 1 ? 1 : w[sheet + 1];
}
void mg_c3_portrait_palettes(uint8_t *w, const uint8_t *rom){
    unsigned slot, id;
    for(slot = 0; slot < 4; slot++){
        unsigned sheet = slot_sheet(w, slot);
        id = portrait_of(w, slot);
        if(!(w[sheet + 0x14] & 0x20) && w[sheet] != 1) id = rom[C3(0x6f00) + id];
        memcpy(w + 0x3149 + 32 * slot, rom + 0x2d5860u + 32u * id, 32);
    }
    w[0xe3] = 0;
}
void mg_c3_load_portrait(const uint8_t *rom, uint16_t from){ vram_words(rom + 0x2d1d00u + from, 0x320); }
void mg_c3_portraits_load(uint8_t *w, const uint8_t *rom){
    unsigned slot;
    for(slot = 0; slot < 4; slot++){
        mg_hw_out16(0x2116, rd16(rom + C3(0x6f51) + 2 * slot));
        mg_c3_load_portrait(rom, (uint16_t)rd16(rom + C3(0x6f1b) + 2 * portrait_of(w, slot)));
    }
}
/* Agenda o retrato da casa $9C para o proximo quadro. */
void mg_c3_portrait_queue(uint8_t *w, const uint8_t *rom){
    w[0x1f] = 0xed;
    wr16(w + 0x19, 0x320);
    memcpy(w + 0x1b, rom + C3(0x6f51) + (uint8_t)(w[0x9c] << 1), 2);
    wr16(w + 0x1d, rd16(rom + C3(0x6f1b) + 2 * portrait_of(w, w[0x9c])) + 0x1d00);
}
void mg_c3_load_cursor(const uint8_t *rom){ mg_hw_out16(0x2116, 0x2000); vram_words(rom + 0x2d5ac0u, 0x1400); }
/* Bloco de 16x16 em $EF, vindo do endereco base em $E7-$EA. */
static void sprite_tile(uint8_t *w, const uint8_t *rom){
    uint32_t at = rd16(w + 0xef) + rd16(w + 0xe7) + ((uint32_t)rd16(w + 0xe9) << 16);
    wr16(w + 0xeb, at & 0xffffu);
    wr16(w + 0xed, at >> 16);
    mg_hw_out16(0x2116, rd16(w + 0xf3));
    vram_words(rom + (at & 0x3fffffu), 0x40);
}
void mg_c3_sprite_row_clear(uint8_t *w){ mg_hw_out16(0x2116, rd16(w + 0xf3)); wr16(w + 0xe7, 0); vram_fill(0, 32); }
/* Os 22 personagens pequenos da lista de saves e da troca de grupo. */
void mg_c3_load_party_sprites(uint8_t *w, const uint8_t *rom){
    const uint8_t *part = rom + 0xff8dfu;
    unsigned who, i;
    for(who = 0; who < 22; who++){
        memcpy(w + 0xf3, part + 6 + 2 * who, 2);
        memcpy(w + 0xe7, rom + 0xff913u + 4 * who, 2);
        memcpy(w + 0xe9, rom + 0xff911u + 4 * who, 2);
        for(i = 0; i < 3; i++){
            if(i == 2) wr16(w + 0xf3, rd16(w + 0xf3) - 0x1e0);
            memcpy(w + 0xef, part + 2 * i, 2);
            sprite_tile(w, rom);
            wr16(w + 0xf3, rd16(w + 0xf3) + 0x100);
        }
        mg_c3_sprite_row_clear(w);
    }
}
/* Folha dos personagens montados e a pe para as telas de grupo. */
void mg_c3_load_walkers(uint8_t *w, const uint8_t *rom){
    unsigned i;
    uint32_t at;
    mg_hw_out16(0x2116, 0x3000);
    for(w[0xe3] = 0; w[0xe3] < 16; w[0xe3] = (uint8_t)(w[0xe3] + 2)) for(i = 0; i < 32; i++){
        unsigned from = rd16(rom + C3(0x6e27) + 2 * rom[C3(0x6e07) + i]);
        if(from == 0xffff){ wr16(w + 0xe7, 0); vram_fill(0, 16); continue; }
        at = 0xd50000u + from + 0x16a0u * w[0xe3];
        wr16(w + 0xeb, at & 0xffffu);
        w[0xed] = (uint8_t)(at >> 16);
        vram_words(rom + at - 0xc00000u, 32);
    }
}
void mg_c3_unused_clear(uint8_t *w){ build_at(0x9f51); memset(w + 0x9f51, 0, 0x320); build_at(0xa271); }
/* O que cada menu carrega antes de aparecer, pelo tipo em $0200. */
void mg_c3_load_all(uint8_t *w, const uint8_t *rom){
    enum { CLEAR = 1, FONT = 2, WINDOW = 4, BASE = 8, FACES = 16, CURSOR = 32, MAP = 64, HAND = 128, PORTRAITS = 256, SPRITES = 512, WALKERS = 1024, FRAME = 2048 };
    static const uint16_t save = FONT | WINDOW | BASE | CURSOR | PORTRAITS | FACES | SPRITES | HAND | FRAME;
    static const uint16_t party = CLEAR | FONT | WINDOW | BASE | FACES | CURSOR | MAP | HAND | PORTRAITS | SPRITES;
    uint16_t what;
    switch(w[0x200]){
    case 1: what = FONT | WINDOW | BASE | CURSOR | HAND; break;
    case 3: what = FONT | WINDOW | BASE | FACES | CURSOR | MAP | HAND | PORTRAITS | WALKERS; break;
    case 4: case 5: case 8: case 9: what = party; break;
    case 6: what = WINDOW | BASE | CURSOR | HAND; break;
    default: what = save; break;
    }
    if(what & CLEAR) mg_c3_unused_clear(w);
    if(what & FONT) mg_c3_load_font(rom);
    if(what & WINDOW) mg_c3_load_window_font(rom);
    if(what & BASE) mg_c3_palette_base_load(w, rom);
    if(what == save){                                                      /* a ordem muda o que fica por ultimo no video */
        mg_c3_load_cursor(rom);
        mg_c3_portraits_load(w, rom);
        mg_c3_portrait_palettes(w, rom);
        mg_c3_load_party_sprites(w, rom);
        mg_c3_palette_cursor_load(w, rom);
        mg_c3_palette_window_load(w, rom);
        return;
    }
    if(what & FACES) mg_c3_portrait_palettes(w, rom);
    if(what & CURSOR) mg_c3_load_cursor(rom);
    if(what & MAP) mg_c3_palette_map_load(w, rom);
    if(what & HAND) mg_c3_palette_cursor_load(w, rom);
    if(what & PORTRAITS) mg_c3_portraits_load(w, rom);
    if(what & SPRITES) mg_c3_load_party_sprites(w, rom);
    if(what & WALKERS) mg_c3_load_walkers(w, rom);
}

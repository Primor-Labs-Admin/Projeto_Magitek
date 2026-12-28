/* Sexto grupo do banco C3: menu principal, os estados de cada tela e o laco do menu. */
#include <string.h>
#include "magitek_mods.h"
#include "magitek_c2.h"
#include "magitek_c3.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define DIM 0x28
#define LIT 0x20
#define BLUE 0x24
#define GRAY 0x30
#define NONE 0xff
#define BUTTON_A 0x80                                                      /* em $08 */
#define SHOULDERS 0x30
#define BUTTON_B 0x80                                                      /* em $09 */
#define BUTTON_Y 0x40
#define RIGHT 1                                                            /* em $09, e em $0B com repeticao */
#define LEFT 2
#define DOWN 4
#define UP 8
#define REMEMBERS(w) ((w)[0x1d4e] & 0x40)                                  /* Config: Cursor Memory */

/* Grades de cursor no banco C3 (a posicao na tela vem 5 bytes depois). */
#define GRID_CONFIG 0x3867
#define GRID_CONFIG2 0x388d
#define GRID_SAVE 0x15b3
#define GRID_LOAD 0x15c7
#define GRID_YES_NO 0x15e3
#define GRID_BAG 0x7d2b
#define GRID_RARES 0x7d53
#define GRID_ITEM_OPTIONS 0x7d98
#define GRID_SKILLS 0x4b6f
#define GRID_MAGIC 0x4ba9
#define GRID_TECHS 0x4bdf
#define GRID_LORES 0x4c03
#define GRID_ESPERS 0x4c27
#define GRID_RAGES 0x4c5b
#define GRID_LESSONS 0x598c
#define GRID_COMMAND_OWNER 0x45c5
#define GRID_COMMAND 0x464a
#define GRID_CONTROLLERS 0x48e6

static void text(uint8_t *w, const uint8_t *rom, uint8_t color, uint16_t at){ w[0x29] = color; mg_c3_text(w, rom, at); }
static void refuse(uint8_t *w){ mg_c3_sound_menu(0x22); mg_c3_mosaic_add(w); }
static void leave_to(uint8_t *w, uint8_t next){ w[0x26] = 0; w[0x27] = next; }
static void open_then(uint8_t *w, uint8_t next){ w[0x26] = 1; w[0x27] = next; mg_c3_screen_start(w); }
static void grid_place(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_cursor_place(w, rom, (uint16_t)(grid + 5)); }
static void grid_move(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_cursor_move(w, rom, (uint16_t)(grid + 5)); }
static void grid_at(uint8_t *w, const uint8_t *rom, uint16_t grid){ mg_c3_cursor_grid(w, rom, grid); grid_place(w, rom, grid); }
static void queue_top(uint8_t *w){ mg_c3_queue_main(w, 0, 0x3849, 0x800); }
static void queue_middle(uint8_t *w){ mg_c3_queue_main(w, 0x400, 0x4049, 0x800); }
static void queue_front(uint8_t *w){ mg_c3_queue_main(w, 0x4000, 0x7849, 0x800); }
static void hdma(uint8_t *w, uint8_t mode, uint8_t reg, unsigned table){
    mg_hw_out(0x4350, mode);
    mg_hw_out(0x4351, reg);
    mg_hw_out16(0x4352, table);
    mg_hw_out(0x4354, 0xc3);
    mg_hw_out(0x4357, 0xc3);
    w[0x43] |= 0x20;
}
static void bar_add(uint8_t *w, unsigned step, unsigned top){
    uint8_t x = mg_c3_scroll_add(w);
    wr16(w + 0x354a + x, step);
    wr16(w + 0x34ca + x, top);
}
/* Dedo de volta aonde estava antes de abrir outra tela. */
static void finger_back(uint8_t *w){
    w[0x4d] = w[0x8e];
    memcpy(w + 0x4f, w + 0x8e, 2);
    w[0x4a] = w[0xe0] = w[0x90];
    w[0x4e] = (uint8_t)(w[0x50] - w[0xe0]);
}
static void finger_keep(uint8_t *w){ memcpy(w + 0x8e, w + 0x4f, 2); w[0x90] = w[0x4a]; }
static void list_size(uint8_t *w, uint8_t last, uint8_t columns){ w[0x5c] = last; w[0x5a] = 8; w[0x5b] = columns; }
static void slide_right(uint8_t *w){ wr16(w + 0x39, 0x100); wr16(w + 0x3d, 0x100); }
static unsigned any_file(const uint8_t *w){ return rd16(w + 0x91) || rd16(w + 0x93) || rd16(w + 0x95); }
static void party_reload(uint8_t *w, const uint8_t *rom){ mg_c3_party_find(w, rom); mg_c3_party_store(w); }

/* ---- menu principal ---- */
static void fade_state(uint8_t *w, uint8_t next, void (*fade)(uint8_t *)){ fade(w); wr16(w + 0x20, 8); w[0x26] = next; }
static void wait_state(uint8_t *w){ if(!rd16(w + 0x20)) w[0x26] = w[0x27]; }
static void state_main(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_party_load(w, rom);
    mg_c3_window_split_off(w);
    w[0x43] |= 4;
    mg_c3_queue_second_none(w);
    mg_c3_scroll_clear(w);
    mg_hw_out(0x2107, 3);
    mg_hw_out(0x2109, 0x43);
    w[0x43] &= 0x3f;
    w[0x46] = 2;
    mg_c3_main_draw(w, rom);
    mg_c3_task_add(w, 0, 0x2f42);
    mg_c3_finger_add(w);
    mg_c3_wipe_ready(w);
    wr16(w + 0x37, 2);
    mg_c3_strips(w, 0x36c2);
    open_then(w, 5);
}
static void state_main_wait(uint8_t *w, const uint8_t *rom){
    mg_c3_main_frame(w, rom);
    if(w[0x08] & BUTTON_A) mg_c3_main_choose(w, rom);
    else if(w[0x09] & LEFT){ mg_c3_sound_cursor(w); mg_c3_order_start(w, rom); }
    else if(w[0x09] & BUTTON_B){
        w[0x205] = 0;
        mg_c3_sound_select(w);
        mg_c3_party_equip(w, rom);
        leave_to(w, 0xff);
    }
}
/* Escolha de quem vai abrir Skills, Equip, Relic ou Status. */
static void state_member(uint8_t *w, const uint8_t *rom){
    mg_c3_main_frame(w, rom);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); w[0x46] &= 0xfa; w[0x26] = 3; return; }
    if((w[0x09] & LEFT) && (w[0x25] == 2 || w[0x25] == 3)){                /* todos de uma vez */
        mg_c3_sound_cursor(w);
        w[0x46] &= 0xf9;
        w[0x26] = 0x37;
        w[0x5e] = w[0x4e];
        mg_c3_fingers_party(w);
        return;
    }
    if(w[0x08] & BUTTON_A){ w[0x28] = w[0x4b]; mg_c3_member_confirm(w, rom); }
}
static void state_member_all(uint8_t *w, const uint8_t *rom){
    mg_c3_main_frame(w, rom);
    if((w[0x09] & (BUTTON_B | RIGHT))){
        mg_c3_sound_select(w);
        mg_c3_party_cursor(w, rom);
        mg_c3_finger_add(w);
        mg_c3_task_add(w, 0, 0x2fc0);
        mg_c3_tasks_run(w, rom);
        w[0x4e] = w[0x5e];
        w[0x26] = 6;
        w[0x46] &= 0xf7;
    } else if(w[0x08] & BUTTON_A){ mg_c3_sound_confirm(); leave_to(w, 0x38); }
}
static void state_order(uint8_t *w, const uint8_t *rom){
    mg_c3_main_frame(w, rom);
    mg_c3_party_store(w);
    if(w[0x09] & (BUTTON_B | RIGHT)){
        mg_c3_sound_select(w);
        w[0x20] = 6;
        wr16(w + 0x9c, 0x0c);
        w[0x46] &= 0xfa;
        w[0x27] = 3;
        w[0x26] = 0x65;
    } else if(w[0x08] & BUTTON_A){
        mg_c3_sound_confirm();
        w[0x28] = w[0x4b];
        w[0x26] = 0x10;
        mg_c3_finger_item_hold(w);
        mg_c3_party_grid(w, rom);
        w[0x5e] = w[0x4e];
    }
}
/* Segundo personagem: o mesmo troca de fileira, outro troca de lugar. */
static void state_order_second(uint8_t *w, const uint8_t *rom){
    mg_c3_main_frame(w, rom);
    if(w[0x09] & BUTTON_B){
        mg_c3_sound_select(w);
        w[0x46] &= 0xfe;
        w[0x26] = 0x0f;
        mg_c3_party_cursor(w, rom);
        w[0x4e] = w[0x5e];
        return;
    }
    if(!(w[0x08] & BUTTON_A)) return;
    mg_c3_sound_confirm();
    if(w[0x28] == w[0x4b]){
        w[0x46] &= 0xfe;
        w[0x26] = 0x12;
        mg_c3_row_change(w);
        wr16(w + 0x20, 0x0c);
        mg_c3_party_cursor(w, rom);
        return;
    }
    w[0x46] &= 0xef;
    w[0x45] &= 0xf3;
    mg_c3_wipe_add(w, rom);
    w[0x22] = 0x18;
    w[0x46] &= 0xfe;
    w[0x26] = 0x11;
}
static void state_order_swap(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    mg_c3_main_frame(w, rom);
    if(!w[0x22]){ w[0x26] = 0x0f; w[0x46] |= 0x10; w[0x45] |= 4; return; }
    if(w[0x22] != 0x0c) return;
    mg_c3_pads_swap(w);
    mg_c3_party_swap(w);
    mg_c3_portraits_restart(w, rom);
    mg_c3_map_clear(w, 0);
    for(i = 0; i < 4; i++) mg_c3_member_box(w, rom, i);
    mg_c3_cursor_memory_swap(w);
    queue_top(w);
    mg_c3_party_cursor(w, rom);
    mg_c3_tasks_run(w, rom);
    mg_c3_frame_wait(w);
    w[0x45] |= 8;
}

/* ---- Item ---- */
void mg_c3_items_start(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_description_add(w);
    mg_c3_scroll_clear(w);
    w[0x4a] = w[0x49] = 0;
    w[0x5c] = 0xf5;
    w[0x5a] = 10;
    w[0x5b] = 1;
    mg_c3_cursor_grid(w, rom, GRID_BAG);
}
void mg_c3_items_ready(uint8_t *w, const uint8_t *rom){
    mg_c3_item_hdma(w, rom);
    mg_c3_finger_add(w);
    bar_add(w, 0x70, 0x58);
    w[0x26] = 1;
}
static void bag_place(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_place_scroll(w, rom, GRID_BAG + 5); }
static void state_items(uint8_t *w, const uint8_t *rom, unsigned back){
    mg_c3_items_start(w, rom);
    if(back) finger_back(w);
    else if(REMEMBERS(w)) mg_c3_item_cursor_recall(w);
    bag_place(w, rom);
    mg_c3_item_screen(w, rom);
    mg_c3_items_ready(w, rom);
    w[0x27] = 8;
    mg_c3_screen_start(w);
}
static void item_options_shown(uint8_t *w, const uint8_t *rom){
    grid_place(w, rom, GRID_ITEM_OPTIONS);
    w[0x26] = 0x17;
    mg_c3_count_clear(w, rom);
    queue_front(w);
}
static void item_options_back(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_grid(w, rom, GRID_ITEM_OPTIONS);
    if(REMEMBERS(w)) memcpy(w + 0x4d, w + 0x234, 2);
    item_options_shown(w, rom);
}
static void state_item_pick(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    w[0x2a] = 0;
    queue_top(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_item_move(w, rom);
    mg_c3_item_describe(w, rom);
    if(w[0x09] & BUTTON_B){
        mg_c3_sound_select(w);
        memcpy(w + 0x22f, w + 0x4f, 2);
        w[0x231] = w[0x4a];
        item_options_back(w, rom);
    } else if(w[0x08] & BUTTON_A){
        mg_c3_sound_confirm();
        w[0x28] = w[0x4b];
        w[0x26] = 0x19;
        mg_c3_finger_item_hold(w);
    }
}
static void items_open(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_grid(w, rom, GRID_BAG);
    if(REMEMBERS(w)) mg_c3_item_cursor_recall(w);
    else {
        w[0x4a] = w[0x231];
        memcpy(w + 0x4f, w + 0x4d, 2);
        w[0x50] = (uint8_t)(w[0x50] + w[0x4a]);
    }
    bag_place(w, rom);
    mg_c3_items_draw(w, rom);
    mg_c3_item_describe(w, rom);
    queue_front(w);
    mg_c3_frame_wait(w);
    bar_add(w, 0x70, 0x58);
    w[0x26] = 8;
    mg_c3_task_add(w, 0, 0xa80e);
}
static void items_sort(uint8_t *w, const uint8_t *rom){
    mg_c3_map_clear(w, 0);
    mg_c3_items_keep(w);
    mg_c3_items_arrange(w, rom);
    mg_c3_item_rows(w, rom);
    mg_c3_cursor_grid(w, rom, GRID_ITEM_OPTIONS);
    item_options_shown(w, rom);
}
static void rares_open(uint8_t *w, const uint8_t *rom){
    mg_c3_cursor_grid(w, rom, GRID_RARES);
    if(REMEMBERS(w)) memcpy(w + 0x4d, w + 0x232, 2);
    grid_place(w, rom, GRID_RARES);
    mg_c3_rares_draw(w, rom);
    mg_c3_description_add(w);
    mg_c3_rare_describe(w, rom);
    queue_front(w);
    mg_c3_frame_wait(w);
    w[0x46] &= 0x3f;
    w[0x26] = 0x18;
}
/* Use, Arrange, Rare. */
static void state_item_options(uint8_t *w, const uint8_t *rom){
    w[0x46] &= 0x3f;
    w[0x45] |= 0x10;
    queue_top(w);
    mg_c3_item_options_move(w, rom);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); leave_to(w, 4); }
    if(!(w[0x08] & BUTTON_A)) return;
    mg_c3_sound_confirm();
    if(w[0x4b] == 0) items_open(w, rom);
    else if(w[0x4b] == 1) items_sort(w, rom);
    else rares_open(w, rom);
}
static void state_rares(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    queue_top(w);
    grid_move(w, rom, GRID_RARES);
    mg_c3_rare_describe(w, rom);
    if(!(w[0x09] & BUTTON_B)) return;
    mg_c3_sound_select(w);
    memcpy(w + 0x232, w + 0x4d, 2);
    item_options_back(w, rom);
}
/* Segundo item: o mesmo se usa, outro troca de lugar. */
static void state_item_second(uint8_t *w, const uint8_t *rom){
    uint8_t *a, *b;
    queue_top(w);
    mg_c3_item_move(w, rom);
    mg_c3_item_describe(w, rom);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); w[0x46] &= 0xfe; w[0x26] = 8; return; }
    if(!(w[0x08] & BUTTON_A)) return;
    mg_c3_sound_confirm();
    if(w[0x28] == w[0x4b]){ w[0x46] &= 0xfe; mg_c3_item_choose(w, rom); return; }
    w[0x45] |= 0x10;
    w[0x46] &= 0xfe;
    w[0x26] = 8;
    a = w + 0x1869 + w[0x28];
    b = w + 0x1869 + w[0x4b];
    w[0xe0] = a[0];
    w[0xe1] = a[0x100];
    a[0] = b[0];
    a[0x100] = b[0x100];
    b[0] = w[0xe0];
    b[0x100] = w[0xe1];
    mg_c3_item_rows(w, rom);
}
/* Ficha do item: a segunda metade fica ao lado e a tela desliza. */
static void detail_slide(uint8_t *w, uint8_t next, unsigned step){ w[0x20] = 10; wr16(w + 0x9c, step); w[0x27] = next; w[0x26] = 0x65; }
static void state_detail(uint8_t *w){
    unsigned i;
    if((w[0x08] & BUTTON_A) || (w[0x09] & LEFT)){
        mg_c3_sound_confirm();
        w[0x99] = 0xff;
        detail_slide(w, 0x5e, 0xfff4);
        return;
    }
    if(!(w[0x09] & BUTTON_B)) return;
    mg_c3_sound_select(w);
    w[0x99] = 0xff;
    mg_hw_wram_seek((mg_hw_wram_tell() & 0x10000u) | 0x7b49);
    for(i = 0; i < 0x500; i++) mg_hw_wram_put(w, 0);
    w[0x45] |= 4;
    mg_c3_scroll_add(w);
    w[0x45] &= 0xef;
    queue_front(w);
    mg_c3_frame_wait(w);
    w[0x9a10] = 0;
    w[0x26] = 8;
}
static void state_detail_side(uint8_t *w){
    if(!(w[0x09] & (BUTTON_B | RIGHT))) return;
    mg_c3_sound_select(w);
    w[0x46] &= 0xfa;
    detail_slide(w, 0x64, 0x0c);
    mg_c3_detail_arrow_add(w);
}
static void state_item_target(uint8_t *w, const uint8_t *rom){
    mg_c3_main_open(w, rom);
    mg_c3_item_target_draw(w, rom);
    mg_c3_finger_add(w);
    w[0x45] |= 0x40;
    open_then(w, 0x70);
}
#define RENAME_CARD 0xe7
static void state_item_target_pick(uint8_t *w, const uint8_t *rom){
    queue_top(w);
    mg_c3_queue_second(w, 0x4000, 0x7849, 0x800);
    if(w[0x08] & BUTTON_A){
        if(mg_c3_item_held(w) == RENAME_CARD){                             /* fecha o menu e abre a tela de nome */
            uint16_t sheet = mg_c3_target_sheet(w);
            if(w[sheet] >= 14){ refuse(w); return; }
            wr16(w + 0x206, sheet);
            mg_c3_sound_confirm();
            w[0x205] = 0xfe;
            leave_to(w, 0xff);
            mg_c3_item_spend(w, RENAME_CARD);
            return;
        }
        mg_c3_item_use(w, rom);
    }
    if(!(w[0x09] & BUTTON_B)) return;
    mg_c3_sound_select(w);
    w[0x45] &= 0xbd;
    leave_to(w, 0x77);
}

/* ---- Skills ---- */
static void state_skills(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c2_equip_update(w, rom, w[0x69 + w[0x28]]);
    mg_c3_party_load(w, rom);
    mg_c3_window_strips_off(w);
    w[0x4a] = w[0x49] = 0;
    mg_c3_skill_hdma(w, rom);
    mg_c3_skill_screen(w, rom);
    mg_c3_cursor_grid(w, rom, GRID_SKILLS);
    if(REMEMBERS(w)) mg_c3_skill_cursor_first(w);
    mg_c3_skill_cursor_place(w, rom);
    mg_c3_finger_add(w);
    mg_c3_description_add(w);
    open_then(w, 0x0a);
}
static void magic_page(uint8_t *w, const uint8_t *rom){ list_size(w, 0x13, 2); slide_right(w); mg_c3_magic_draw(w, rom); }
static void open_espers(uint8_t *w, const uint8_t *rom){
    bar_add(w, 0x1000, 0x68);
    mg_c3_cursor_grid(w, rom, GRID_ESPERS);
    mg_c3_cursor_place_scroll(w, rom, GRID_ESPERS + 5);
    list_size(w, 6, 2);
    slide_right(w);
    mg_c3_esper_draw(w, rom);
    w[0x26] = 0x1e;
    mg_c3_finger_all_add(w);
}
static void open_magic(uint8_t *w, const uint8_t *rom){
    mg_c3_scroll_add_skills(w);
    mg_c3_cursor_grid(w, rom, GRID_MAGIC);
    if(REMEMBERS(w)) mg_c3_skill_cursor_recall(w);
    mg_c3_magic_cursor_place(w, rom);
    magic_page(w, rom);
    mg_c3_magic_cost_draw(w, rom);
    mg_c3_queue_main(w, 0x4400, 0x8049, 0x800);
    w[0x26] = 0x1a;
}
static void open_techs(uint8_t *w, const uint8_t *rom, void (*draw)(uint8_t *, const uint8_t *), uint8_t state){
    grid_at(w, rom, GRID_TECHS);
    slide_right(w);
    draw(w, rom);
    w[0x26] = state;
}
static void open_lores(uint8_t *w, const uint8_t *rom){
    bar_add(w, 0x600, 0x68);
    mg_c3_cursor_grid(w, rom, GRID_LORES);
    mg_c3_cursor_place_scroll(w, rom, GRID_LORES + 5);
    list_size(w, 0x10, 1);
    slide_right(w);
    mg_c3_lore_draw(w, rom);
    w[0x26] = 0x1b;
}
static void open_rages(uint8_t *w, const uint8_t *rom){
    bar_add(w, 0xcc, 0x68);
    mg_c3_cursor_grid(w, rom, GRID_RAGES);
    mg_c3_cursor_place_scroll(w, rom, GRID_RAGES + 5);
    list_size(w, 0x78, 2);
    slide_right(w);
    mg_c3_rage_draw(w, rom);
    w[0x26] = 0x1d;
}
void mg_c3_skill_choose(uint8_t *w, const uint8_t *rom){
    if(w[0x79 + w[0x4b]] != LIT){ refuse(w); return; }
    mg_c3_sound_confirm();
    w[0x4a] = 0;
    switch(w[0x4b]){
    case 0: open_espers(w, rom); break;
    case 1: open_magic(w, rom); break;
    case 2: open_techs(w, rom, mg_c3_bushido_draw, 0x3e); break;
    case 3: open_techs(w, rom, mg_c3_blitz_draw, 0x33); break;
    case 4: open_lores(w, rom); break;
    case 5: open_rages(w, rom); break;
    default: open_techs(w, rom, mg_c3_dance_draw, 0x1c); break;
    }
}
static void state_skill_pick(uint8_t *w, const uint8_t *rom){
    w[0x45] |= 0x10;
    w[0x46] &= 0x3f;
    mg_c3_skill_cursor_move(w, rom);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); leave_to(w, 4); return; }
    if(w[0x08] & BUTTON_A){ w[0x5e] = w[0x4e]; mg_c3_skill_choose(w, rom); return; }
    mg_c3_member_turn(w, rom, 9);
}
/* Volta para a lista de habilidades. */
void mg_c3_skill_close(uint8_t *w, const uint8_t *rom){
    mg_c3_sound_select(w);
    wr16(w + 0x39, 0);
    wr16(w + 0x3d, 0);
    w[0x26] = 0x0a;
    mg_c3_skill_labels(w, rom);
    mg_c3_cursor_grid(w, rom, GRID_SKILLS);
    w[0x4e] = w[0x5e];
    mg_c3_skill_cursor_place(w, rom);
    mg_c3_portrait_remove_first(w);
}
static void close_on_b(uint8_t *w, const uint8_t *rom){ if(w[0x09] & BUTTON_B) mg_c3_skill_close(w, rom); }
#define SPELL_QUICK_EXIT 0x12                                              /* Warp */
#define SPELL_EXIT 0x2a
static void state_magic(uint8_t *w, const uint8_t *rom){
    uint8_t spell, how;
    w[0x45] &= 0xef;
    w[0x2a] = 1;
    queue_top(w);
    if(w[0x21e] & 1) mg_c3_queue_second(w, 0x4400, 0x8049, 0x800); else mg_c3_description_queue(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_magic_cursor_move(w, rom);
    mg_c3_description_magic(w, rom);
    mg_c3_magic_cost_draw(w, rom);
    if(w[0x09] & BUTTON_Y){                                                /* custo ou porcentagem aprendida */
        mg_c3_sound_confirm();
        w[0x9e] ^= 0xff;
        w[0x45] |= 0x10;
        mg_c3_magic_list(w, rom);
        mg_c3_magic_rows(w, rom);
        return;
    }
    if(!(w[0x08] & BUTTON_A)){
        if(w[0x09] & BUTTON_B){ queue_top(w); mg_c3_skill_close(w, rom); }
        return;
    }
    if(w[0x9e09 + w[0x4b]] != LIT){ refuse(w); return; }
    mg_c3_sound_confirm();
    finger_keep(w);
    w[0x99] = w[0x4b];
    spell = mg_c3_spell_chosen(w);
    if(spell != SPELL_QUICK_EXIT && spell != SPELL_EXIT){ leave_to(w, 0x3a); return; }
    how = spell == SPELL_QUICK_EXIT ? 1 : 2;
    if(!(w[0x201] & how)){ refuse(w); return; }
    w[0x205] = how == 1 ? 4 : 3;
    mg_c3_spell_pay(w, rom);
    leave_to(w, 0xff);
}
static void state_lores(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    w[0x2a] = 2;
    queue_top(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_list_move(w, rom, GRID_LORES + 5);
    mg_c3_description_lore(w, rom);
    close_on_b(w, rom);
}
static void state_rages(uint8_t *w, const uint8_t *rom){
    w[0x2a] = 3;
    queue_top(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_list_move(w, rom, GRID_RAGES + 5);
    close_on_b(w, rom);
}
static void state_dances(uint8_t *w, const uint8_t *rom){ queue_top(w); grid_move(w, rom, GRID_TECHS); close_on_b(w, rom); }
static void state_techs(uint8_t *w, const uint8_t *rom, void (*describe)(uint8_t *, const uint8_t *)){
    w[0x45] &= 0xef;
    queue_top(w);
    grid_move(w, rom, GRID_TECHS);
    describe(w, rom);
    close_on_b(w, rom);
}
/* O que uma esper ensina: abre ao lado da lista. */
static void esper_open(uint8_t *w, const uint8_t *rom){
    finger_keep(w);
    mg_c3_esper_lessons(w, rom);
    mg_c3_esper_detail_draw(w, rom);
    queue_middle(w);
    mg_c3_frame_wait(w);
    queue_top(w);
    wr16(w + 0x9a10, 0x100);
    w[0x5f] = w[0x49];
    w[0x49] = 7;
    mg_c3_skill_slide_table(w, rom);
    w[0x46] &= 0x3f;
    grid_at(w, rom, GRID_LESSONS);
    w[0x26] = 0x4d;
}
static void esper_close(uint8_t *w, const uint8_t *rom){
    w[0x45] |= 0x10;
    w[0x49] = w[0x5f];
    mg_c3_esper_rows(w, rom);
    bar_add(w, 0x1000, 0x60);
    mg_c3_cursor_grid(w, rom, GRID_ESPERS);
    finger_back(w);
    mg_c3_cursor_place_scroll(w, rom, GRID_ESPERS + 5);
    list_size(w, 6, 2);
    queue_top(w);
    mg_c3_frame_wait(w);
    wr16(w + 0x9a10, 0);
    slide_right(w);
    mg_c3_skill_slide_table(w, rom);
    queue_middle(w);
    w[0x26] = 0x1e;
}
static void state_espers(uint8_t *w, const uint8_t *rom){
    w[0x45] &= 0xef;
    w[0x2a] = 4;
    queue_top(w);
    if(mg_c3_list_page(w, rom)) return;
    mg_c3_list_move(w, rom, GRID_ESPERS + 5);
    mg_c3_description_esper(w, rom);
    if(w[0x08] & BUTTON_A){
        uint8_t esper = w[0x9d89 + w[0x4b]];
        mg_c3_sound_confirm();
        if(esper != NONE){ w[0x99] = esper; esper_open(w, rom); return; }
        w[0xe0] = NONE;                                                    /* casa vazia: tira a esper */
        mg_c3_esper_set(w, rom);
        mg_c3_esper_rows(w, rom);
        queue_middle(w);
        mg_c3_frame_wait(w);
        queue_top(w);
    } else if(w[0x09] & BUTTON_B){ w[0x46] &= 0xf7; mg_c3_skill_close(w, rom); }
}
static void state_esper(uint8_t *w, const uint8_t *rom){
    grid_move(w, rom, GRID_LESSONS);
    if(mg_mod_espers(rom) && (w[0x09] & BUTTON_Y) && w[0x4b] && w[0x4b] < 4){ /* troca a casa do nivel 2, 3 ou 4 */
        if(mg_mod_esper_choose(w, rom, w[0x99], w[0x4b])){ mg_c3_sound_confirm(); mg_c3_caster_equip(w, rom); } else mg_c3_sound_menu(0x22);
    }
    mg_c3_lesson_describe(w, rom);
    if((w[0x08] & BUTTON_A) && !w[0x4b]){
        uint16_t who = mg_c3_esper_color(w, w[0x99]);
        w[0xe0] = w[0x99];
        if(w[0x29] == DIM){                                                /* outra pessoa ja usa */
            mg_c3_sound_menu(0x22);
            w[0x45] |= 0x10;
            mg_c3_esper_taken(w, rom, who);
            wr16(w + 0x20, 0x20);
            w[0x26] = 0x34;
            queue_middle(w);
            return;
        }
        mg_c3_sound_confirm();
        mg_c3_esper_set(w, rom);
        esper_close(w, rom);
    } else if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); esper_close(w, rom); }
}
static void state_esper_taken(uint8_t *w, const uint8_t *rom){ if(!rd16(w + 0x20)){ mg_c3_text(w, rom, 0x2948); esper_close(w, rom); } }

/* ---- magia fora da batalha ---- */
static unsigned sideways(const uint8_t *w){ return (w[0x08] & SHOULDERS) || (w[0x09] & (LEFT | RIGHT)); }
static void state_cast(uint8_t *w, const uint8_t *rom){
    w[0x45] |= 0x40;
    mg_c3_main_open(w, rom);
    mg_c3_spell_target_draw(w, rom);
    mg_c3_finger_add(w);
    open_then(w, 0x3b);
}
void mg_c3_spell_one(uint8_t *w, const uint8_t *rom){
    uint16_t sheet;
    w[0x9c] = 0;
    mg_c3_caster_power(w, rom);
    sheet = mg_c3_target_sheet(w);
    if(!mg_c3_spell_helps(w, sheet)){ refuse(w); return; }
    mg_c3_spell_pay(w, rom);
    mg_c3_sound_play(w, 0xc5);
    w[0xf8] = w[sheet + 0x14];
    w[0xfb] = w[sheet + 0x15];
    mg_c3_spell_apply(w, rom, sheet);
    mg_c3_spell_after(w, rom);
}
static void state_cast_one(uint8_t *w, const uint8_t *rom){
    if(sideways(w)){
        mg_c3_sound_cursor(w);
        if(rom[0x46ac0u + 14u * mg_c3_spell_chosen(w)] & 0x20){            /* pode atingir o grupo todo */
            w[0x5f] = w[0x4e];
            w[0x46] &= 0xf9;
            mg_c3_fingers_party(w);
            w[0x26] = 0x3d;
            return;
        }
    }
    if(w[0x08] & BUTTON_A) mg_c3_spell_one(w, rom);
    else if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); leave_to(w, 0x3c); }
}
static void state_cast_all(uint8_t *w, const uint8_t *rom){
    if(sideways(w)){ mg_c3_sound_cursor(w); mg_c3_target_one(w, rom); w[0x26] = 0x3b; }
    else if(w[0x08] & BUTTON_A) mg_c3_spell_all(w, rom);
    else if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); mg_c3_target_one(w, rom); leave_to(w, 0x3c); }
}
static void state_magic_back(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_window_strips_off(w);
    w[0x45] &= 0xbd;
    w[0x4a] = w[0x49] = 0;
    mg_c3_skill_hdma(w, rom);
    mg_c3_skill_screen(w, rom);
    mg_c3_finger_add(w);
    mg_c3_scroll_add_skills(w);
    mg_c3_cursor_grid(w, rom, GRID_MAGIC);
    finger_back(w);
    mg_c3_magic_cursor_place(w, rom);
    magic_page(w, rom);
    mg_c3_magic_cost_draw(w, rom);
    mg_c3_screen_send(0x4000, 0x7849);
    mg_c3_frame_wait(w);
    wr16(w + 0x35, 0);
    mg_c3_description_add(w);
    w[0x45] |= 0x10;
    queue_top(w);
    open_then(w, 0x1a);
}

/* ---- Config ---- */
static void state_config(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    w[0x4a] = 0;
    mg_c3_window_split(w);
    mg_c3_config_draw(w, rom);
    mg_c3_cursor_grid(w, rom, GRID_CONFIG);
    w[0x4e] = w[0x5f];
    grid_place(w, rom, GRID_CONFIG);
    mg_c3_finger_add(w);
    open_then(w, 0x0e);
}
static void state_config_pick(uint8_t *w, const uint8_t *rom){
    mg_c3_queue_main(w, 0, 0x3849, 0x1000);
    if((w[0x0b] & DOWN) && w[0x4e] == 8) w[0x26] = 0x50;
    else if((w[0x0b] & UP) && !w[0x4e] && w[0x4a]) w[0x26] = 0x51;
    else {
        grid_move(w, rom, w[0x4a] ? GRID_CONFIG2 : GRID_CONFIG);
        if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); leave_to(w, 4); }
        else if(w[0x0b] & (LEFT | RIGHT)) mg_c3_config_input(w, rom);
        else if(w[0x08] & BUTTON_A) mg_c3_config_confirm(w, rom);
        else mg_c3_config_page_turn(w, rom);
        return;
    }
    w[0x20] = 0x11;
    mg_c3_sound_cursor(w);
}

/* ---- Config: ordem dos comandos na batalha ---- */
void mg_c3_command_box(uint8_t *w, const uint8_t *rom, uint8_t slot){
    static const uint8_t to[4] = {0, 0x76, 0x8a, 0x00};
    unsigned at = 0x1c0u * slot, i;
    if(w[0x69 + slot] & 0x80) return;
    mg_c2_equip_update(w, rom, w[0x69 + slot]);
    memcpy(w + 0x67, w + 0x6d + 2 * slot, 2);
    w[0x29] = GRAY;
    mg_c3_name(w, rom, (uint16_t)(0x798f + at));
    w[0x29] = LIT;
    for(i = 0; i < 4; i++){                                                /* em cruz: acima, a esquerda, a direita e abaixo */
        mg_c3_text_begin(w, (uint16_t)(0x79ad + at + (i == 3 ? 0x100 : to[i])));
        mg_c3_command_name(w, rom, mg_c3_command_now(w, rom, (uint16_t)(rd16(w + 0x67) + i)));
    }
}
static void command_boxes(uint8_t *w, const uint8_t *rom){ uint8_t i; for(i = 0; i < 4; i++) mg_c3_command_box(w, rom, i); }
void mg_c3_commands_draw(uint8_t *w, const uint8_t *rom){
    unsigned i;
    mg_c3_map_clear(w, 0x2000);
    for(i = 0; i < 9; i++) mg_c3_window(w, rom, (uint16_t)(0x4490 + 4 * i));
    mg_c3_screen_send(0x1000, 0x5849);
    mg_c3_map_clear(w, 0);
    mg_c3_map_clear(w, 0x800);
    mg_c3_map_clear(w, 0x4000);
    mg_c3_map_clear(w, 0x4800);
    text(w, rom, GRAY, 0x4af1);
    command_boxes(w, rom);
    mg_c3_screen_send(0, 0x3849);
    mg_c3_screen_send(0x4000, 0x7849);
}
/* Ordem original dos comandos de um personagem; Gogo escolhe os dele. */
void mg_c3_commands_reset(uint8_t *w, const uint8_t *rom, uint8_t slot){
    unsigned sheet = rd16(w + 0x6d + 2 * slot);
    if(sheet && w[sheet] != 12) memcpy(w + sheet + 0x16, rom + 0x2d7ca2u + 22u * w[sheet], 4);
}
static void state_commands(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_commands_draw(w, rom);
    hdma(w, 2, 0x12, 0x468e);
    grid_at(w, rom, GRID_COMMAND_OWNER);
    mg_c3_finger_add(w);
    open_then(w, 0x48);
}
static void command_place(uint8_t *w, const uint8_t *rom){ mg_c3_cursor_place(w, rom, (uint16_t)(0x464f + 8 * w[0x64])); }
static void state_commands_owner(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    grid_move(w, rom, GRID_COMMAND_OWNER);
    if(w[0x08] & BUTTON_A){
        if(w[0x4b] == 4){                                                  /* Reset */
            mg_c3_sound_confirm();
            queue_front(w);
            for(i = 0; i < 4; i++){ mg_c3_commands_reset(w, rom, i); mg_c3_command_box(w, rom, i); }
            return;
        }
        if(!(w[0x69 + w[0x4b]] & 0x80)){
            mg_c3_sound_confirm();
            w[0x5e] = w[0x4e];
            w[0x64] = w[0x4b];
            mg_c3_cursor_grid(w, rom, GRID_COMMAND);
            command_place(w, rom);
            w[0x26] = 0x62;
            return;
        }
        refuse(w);
    }
    if(w[0x09] & (BUTTON_B | 0x10)){ mg_c3_sound_select(w); leave_to(w, 0x0d); }
}
/* Cada direcao aponta um comando da cruz. */
void mg_c3_command_move(uint8_t *w, const uint8_t *rom){
    static const uint8_t keys[4] = {UP, DOWN, LEFT, RIGHT}, rows[4] = {0, 3, 1, 2};
    unsigned i;
    w[0x4d] = 0;
    for(i = 0; i < 4; i++) if(w[0x0b] & keys[i]){ w[0x4e] = rows[i]; mg_c3_sound_cursor(w); }
    command_place(w, rom);
}
static void state_command_first(uint8_t *w, const uint8_t *rom){
    mg_c3_command_move(w, rom);
    if(w[0x08] & BUTTON_A){
        mg_c3_sound_confirm();
        w[0x28] = w[0x4b];
        mg_c3_finger_member_hold(w);
        w[0x26] = 0x63;
        memcpy(w + 0x67, w + 0x6d + 2 * w[0x64], 2);
    } else if(w[0x09] & BUTTON_B){
        mg_c3_sound_select(w);
        mg_c3_cursor_grid(w, rom, GRID_COMMAND_OWNER);
        w[0x4e] = w[0x5e];
        grid_place(w, rom, GRID_COMMAND_OWNER);
        w[0x5e] = w[0x4e];
        w[0x26] = 0x48;
    }
}
static void state_command_second(uint8_t *w, const uint8_t *rom){
    mg_c3_command_move(w, rom);
    if(w[0x08] & BUTTON_A){
        uint8_t *list = w + rd16(w + 0x67) + 0x16;
        mg_c3_sound_confirm();
        w[0xe0] = list[w[0x4b]];
        w[0xe1] = list[w[0x28]];
        list[w[0x28]] = w[0xe0];
        list[w[0x4b]] = w[0xe1];
        command_boxes(w, rom);
        queue_front(w);
    } else if(w[0x09] & BUTTON_B) mg_c3_sound_select(w);
    else return;
    w[0x46] &= 0xfa;
    w[0x26] = 0x62;
}

/* ---- Config: quem usa o segundo controle ---- */
void mg_c3_controller_line(uint8_t *w, const uint8_t *rom, uint8_t slot){
    unsigned second = w[0x1d4f] & 1u << slot;
    if(w[0x69 + slot] & 0x80) return;
    memcpy(w + 0x67, w + 0x6d + 2 * slot, 2);
    w[0x29] = LIT;
    mg_c3_name(w, rom, (uint16_t)(0x7bcf + 0x80 * slot));
    text(w, rom, second ? BLUE : LIT, (uint16_t)(0x4b08 + 18 * slot));
    text(w, rom, second ? LIT : BLUE, (uint16_t)(0x4b11 + 18 * slot));
}
void mg_c3_controllers_draw(uint8_t *w, const uint8_t *rom){
    uint8_t i;
    mg_c3_window(w, rom, 0x48f3);
    mg_c3_screen_send(0x1000, 0x5849);
    text(w, rom, GRAY, 0x4afb);
    for(i = 0; i < 4; i++) mg_c3_controller_line(w, rom, i);
    mg_c3_screen_send(0x4000, 0x7849);
}
static void state_controllers(uint8_t *w, const uint8_t *rom){
    mg_c3_screen_off(w);
    mg_c3_controllers_draw(w, rom);
    hdma(w, 1, 0x28, 0x48c7);
    grid_at(w, rom, GRID_CONTROLLERS);
    mg_c3_finger_add(w);
    open_then(w, 0x4c);
}
static void state_controllers_pick(uint8_t *w, const uint8_t *rom){
    uint8_t slot, bit;
    queue_front(w);
    grid_move(w, rom, GRID_CONTROLLERS);
    if(w[0x09] & (BUTTON_B | 0x10)){ mg_c3_sound_select(w); leave_to(w, 0x0d); return; }
    slot = w[0x4b];
    if(!(w[0x0b] & (LEFT | RIGHT)) || (w[0x69 + slot] & 0x80)) return;
    mg_c3_sound_cursor(w);
    bit = (uint8_t)(1u << slot);
    if(w[0x0b] & RIGHT) w[0x1d4f] |= bit; else w[0x1d4f] &= (uint8_t)~bit;
    mg_c3_controller_line(w, rom, slot);
}

/* ---- Save e carregar ---- */
static void files_open(uint8_t *w, const uint8_t *rom, unsigned loading){
    uint16_t grid = loading ? GRID_LOAD : GRID_SAVE;
    mg_c3_screen_off(w);
    wr16(w + 0x37, 2);
    mg_c3_strips(w, 0x36c2);
    w[0x43] &= 0x1c;
    if(loading){
        wr16(w + 0x35, 0);
        wr16(w + 0x39, 0);
        wr16(w + 0x3d, 0);
        w[0x46] = 2;
        mg_c3_files_load_screen(w, rom);
    } else mg_c3_files_save_screen(w, rom);
    mg_c3_palette_map_load(w, rom);
    mg_c3_palette_cursor_load(w, rom);
    mg_c3_cursor_grid(w, rom, grid);
    if(any_file(w)) w[0x4e] = loading ? mg_hw_sram()[0x1ff0] : (uint8_t)(w[0x224] - 1);
    mg_c3_cursor_place(w, rom, loading ? GRID_LOAD + 5 : 0x15ce);
    mg_c3_finger_add(w);
    w[0x66] = (uint8_t)(w[0x4b] + !loading);
    w[0x27] = loading ? 0x21 : 0x14;
    w[0x26] = 0x52;
    mg_c3_screen_start(w);
}
static void file_question(uint8_t *w, const uint8_t *rom, uint8_t loading){
    mg_c3_screen_off(w);
    mg_c3_party_find(w, rom);
    mg_c3_file_draw(w, rom, loading);
    grid_at(w, rom, GRID_YES_NO);
    mg_c3_finger_add(w);
    mg_c3_strips(w, 0x18f0);
    open_then(w, loading ? 0x23 : 0x16);
}
/* Guarda o jogo atual e mostra o arquivo $66. */
static void file_peek(uint8_t *w, const uint8_t *rom){ mg_c3_file_read(w, rom, w[0x66]); party_reload(w, rom); }
static void file_write(uint8_t *w, const uint8_t *rom){ w[0x21f] = w[0x66]; mg_c3_sound_menu(0x23); mg_c3_file_commit(w, rom); w[0x27] = w[0x9e]; }
static void state_save_pick(uint8_t *w, const uint8_t *rom){
    w[0x66] = (uint8_t)(w[0x4b] + 1);
    mg_c3_file_faces_add(w, rom);
    mg_c3_cursor_move(w, rom, 0x15ce);
    if(w[0x09] & BUTTON_B){ mg_c3_sound_select(w); w[0x27] = w[0x9f]; }
    else if(!(w[0x08] & BUTTON_A)) return;
    else if(!rd16(w + 0x91 + 2 * w[0x4b])) file_write(w, rom);
    else {
        mg_c3_sound_confirm();
        mg_c3_game_keep(w);
        w[0x66] = (uint8_t)(w[0x4b] + 1);
        file_peek(w, rom);
        w[0x27] = 0x15;
    }
    w[0x26] = 0x53;
}
static void state_save_confirm(uint8_t *w, const uint8_t *rom){
    grid_move(w, rom, GRID_YES_NO);
    if(w[0x09] & BUTTON_B) mg_c3_sound_select(w);
    else if(!(w[0x08] & BUTTON_A)) return;
    else if(!w[0x4b]){ file_write(w, rom); w[0x26] = 0; return; }
    else mg_c3_sound_confirm();
    mg_c3_game_restore(w);
    party_reload(w, rom);
    leave_to(w, 0x13);
    w[0x224] = w[0x66];
}
static void state_load_pick(uint8_t *w, const uint8_t *rom){
    w[0x66] = w[0x4b];
    mg_c3_file_faces_add(w, rom);
    mg_c3_cursor_move(w, rom, GRID_LOAD + 5);
    if(!(w[0x08] & BUTTON_A)) return;
    if(!w[0x4b]){                                                          /* New Game */
        mg_c3_sound_confirm();
        mg_c3_clock_reset(w);
        w[0x224] = 1;
        w[0x21f] = w[0x205] = 0;
        w[0x27] = 0xff;
    } else {
        w[0x66] = w[0x4b];
        if(!rd16(w + 0x8f + 2 * w[0x4b])){ refuse(w); return; }
        mg_c3_game_keep(w);
        mg_c3_sound_confirm();
        w[0x224] = w[0x66];
        file_peek(w, rom);
        mg_c3_timers_load(w);
        w[0x27] = 0x22;
    }
    w[0x26] = 0x53;
}
static void state_load_confirm(uint8_t *w, const uint8_t *rom){
    grid_move(w, rom, GRID_YES_NO);
    if(w[0x09] & BUTTON_B) mg_c3_sound_select(w);
    else if(!(w[0x08] & BUTTON_A)) return;
    else {
        mg_c3_sound_confirm();
        if(!w[0x4b]){
            memcpy(w + 0x21b, w + 0x1863, 3);                              /* o relogio do arquivo */
            w[0x21f] = w[0x66];
            leave_to(w, 0xff);
            return;
        }
    }
    mg_c3_game_restore(w);
    leave_to(w, 0x20);
}

/* ---- laco ---- */
static unsigned state_menu(uint8_t *w, const uint8_t *rom, uint8_t state){
    switch(state){
    case 0x00: fade_state(w, 2, mg_c3_fade_out_add); break;
    case 0x01: fade_state(w, 2, mg_c3_fade_in_add); break;
    case 0x02: wait_state(w); break;
    case 0x03: mg_c3_task_add(w, 0, 0x2f42); mg_c3_finger_add(w); w[0x26] = 5; break;
    case 0x04: state_main(w, rom); break;
    case 0x05: state_main_wait(w, rom); break;
    case 0x06: state_member(w, rom); break;
    case 0x07: state_items(w, rom, 0); break;
    case 0x08: state_item_pick(w, rom); break;
    case 0x09: state_skills(w, rom); break;
    case 0x0a: state_skill_pick(w, rom); break;
    case 0x0d: state_config(w, rom); break;
    case 0x0e: state_config_pick(w, rom); break;
    case 0x0f: state_order(w, rom); break;
    case 0x10: state_order_second(w, rom); break;
    case 0x11: state_order_swap(w, rom); break;
    case 0x12: if(!rd16(w + 0x20)) w[0x26] = 0x0f; break;
    case 0x13: files_open(w, rom, 0); break;
    case 0x14: state_save_pick(w, rom); break;
    case 0x15: file_question(w, rom, 0); break;
    case 0x16: case 0x1f: state_save_confirm(w, rom); break;
    case 0x17: state_item_options(w, rom); break;
    case 0x18: state_rares(w, rom); break;
    case 0x19: state_item_second(w, rom); break;
    case 0x1a: state_magic(w, rom); break;
    case 0x1b: state_lores(w, rom); break;
    case 0x1c: state_dances(w, rom); break;
    case 0x1d: state_rages(w, rom); break;
    case 0x1e: state_espers(w, rom); break;
    case 0x20: files_open(w, rom, 1); break;
    case 0x21: state_load_pick(w, rom); break;
    case 0x22: file_question(w, rom, 1); break;
    case 0x23: state_load_confirm(w, rom); break;
    case 0x33: state_techs(w, rom, mg_c3_description_bushido); break;
    case 0x34: state_esper_taken(w, rom); break;
    case 0x37: state_member_all(w, rom); break;
    case 0x3a: state_cast(w, rom); break;
    case 0x3b: state_cast_one(w, rom); break;
    case 0x3c: state_magic_back(w, rom); break;
    case 0x3d: state_cast_all(w, rom); break;
    case 0x3e: state_techs(w, rom, mg_c3_description_blitz); break;
    case 0x47: state_commands(w, rom); break;
    case 0x48: state_commands_owner(w, rom); break;
    case 0x49: case 0x4a: case 0x4b: state_controllers(w, rom); break;
    case 0x4c: state_controllers_pick(w, rom); break;
    case 0x4d: state_esper(w, rom); break;
    case 0x50: mg_c3_state_config_down(w, rom); break;
    case 0x51: mg_c3_state_config_up(w, rom); break;
    case 0x52: fade_state(w, 0x54, mg_c3_fade_in_add); mg_c3_file_faces_add(w, rom); break;
    case 0x53: fade_state(w, 0x54, mg_c3_fade_out_add); mg_c3_file_faces_add(w, rom); break;
    case 0x54: wait_state(w); mg_c3_file_faces_add(w, rom); break;
    case 0x5e: state_detail_side(w); break;
    case 0x62: state_command_first(w, rom); break;
    case 0x63: state_command_second(w, rom); break;
    case 0x64: state_detail(w); break;
    case 0x65: mg_c3_state_slide(w); break;
    case 0x6f: state_item_target(w, rom); break;
    case 0x70: state_item_target_pick(w, rom); break;
    case 0x77: state_items(w, rom, 1); break;
    default: return 0;
    }
    return 1;
}
/* Um quadro do estado `state` do menu; 0 = estado que o jogo nao usa. */
unsigned mg_c3_state(uint8_t *w, const uint8_t *rom, uint8_t state){
    return state_menu(w, rom, state) || mg_c3_state_gear(w, rom, state) || mg_c3_state_shop(w, rom, state) || mg_c3_state_arena(w, rom, state);
}
/* Roda o menu ate alguem pedir para fechar ($26 = FF). */
void mg_c3_menu_run(uint8_t *w, const uint8_t *rom){
    mg_c3_send_frame(w);
    while(w[0x26] != 0xff){
        mg_c3_state(w, rom, w[0x26]);
        mg_c3_tasks_run(w, rom);
        mg_c3_frame(w, rom);
        mg_c3_timer_exit(w);
    }
    w[0x43] = 0;
}
void mg_c3_menu_setup(uint8_t *w, const uint8_t *rom){
    mg_c3_variables(w);
    mg_c3_party_find(w, rom);
    mg_c3_party_keep(w);
    mg_d4_video_menu();
    mg_c3_pad_reset(w);
    mg_d4_gradient(w, rom, 0);
    mg_c3_window_strips(w);
    mg_c3_tasks_reset(w);
    mg_c3_load_all(w, rom);
    mg_c3_wallpaper(w, rom);
}
/* Tela que o campo pediu em $200. */
void mg_c3_menu_command(uint8_t *w, const uint8_t *rom){
    static const uint8_t first[9] = {0x04, 0x5d, 0x20, 0x24, 0x2c, 0x2f, 0x3f, 0x71, 0x73};
    uint8_t kind = w[0x200];
    if(kind == 2){                                                         /* carregar, ao ligar o jogo */
        mg_hw_sram()[0x1ff1]++;
        mg_c3_pad_reset(w);
        if(mg_c3_sram_check()){
            w[0x1301] = 1;
            w[0x1300] = 0x10;
            w[0x1302] = 0x80;
            mg_hw_out(MG_HW_SOUND, 0x10);
            w[0x205] = 0xff;
            w[0x26] = 0x20;
        } else {                                                           /* nenhum arquivo: comeca o jogo */
            mg_c3_clock_reset(w);
            w[0x224] = 1;
            w[0x21f] = w[0x205] = 0;
            w[0x26] = 0xff;
        }
        mg_c3_menu_run(w, rom);
        return;
    }
    if(kind) mg_c3_font_color(w);
    if(kind == 4 || kind == 5) wr16(w + 0x8e, 0);
    if(kind == 7){ w[0x79] = w[0x7a] = w[0x7b] = 0; w[0x205] = 0xff; }
    if(kind < 9) w[0x26] = first[kind];
    mg_c3_menu_run(w, rom);
}
/* Entrada do modulo (C3:0000): abre o menu e volta com o pedido do jogador em $205. */
void mg_c3_menu(uint8_t *w, const uint8_t *rom){
    for(;;){
        wr16(w, 0);
        mg_hw_wram_seek(mg_hw_wram_tell() & 0xffffu);
        mg_c3_vectors(w);
        if(w[0x200] == 2) mg_c3_new_game(w, rom);
        mg_c3_menu_setup(w, rom);
        mg_c3_menu_command(w, rom);
        mg_c3_pad_reset(w);
        mg_hw_out(0x2100, 0x8f);
        mg_hw_out(0x4200, 0);
        mg_hw_out(0x420b, 0);
        mg_hw_out(0x420c, 0);
        if(w[0x200] == 2 && (w[0x205] & 0x80) && (w[0x1d4e] & 0x20)) mg_c3_sound_mono(w, 0xff);
        if(w[0x200] || !(w[0x205] & 0x80)) return;
        w[0x20f] = w[0x201];
        w[0x201] = w[0x206];
        if(w[0x205] == 0xfe){ w[0x200] = 1; w[0x202] = w[0x207]; }         /* cartao de renomear */
        else w[0x200] = 6;
        mg_c3_menu(w, rom);
        w[0x201] = w[0x20f];
        w[0x200] = 0;
    }
}

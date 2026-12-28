/* O campo inteiro (banco C0): carga de um mapa, o que se manda ao video a cada
 * quadro, e o laco que junta cenas, movimento, encontros e menu. */
#include <string.h>
#include "magitek_c0.h"
#include "magitek_c3.h"
#include "magitek_ee.h"
#include "magitek_hw.h"

static unsigned rd16(const uint8_t *p){ return p[0] | ((unsigned)p[1] << 8); }
static void wr16(uint8_t *p, unsigned v){ p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
#define SCENES 0xca
#define KEEP 0x1f1c0u                                                      /* 7F:F1C0: niveis antes de recarregar o save */

static unsigned in_scene(const uint8_t *w){ return rd16(w + 0xe5) || w[0xe7] != SCENES; }

/* ---- o quadro ---- */
/* Tudo o que vai para o video enquanto a tela esta apagada. */
void mg_c0_vblank(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x4200, 0xa1);
    mg_c0_fade_step(w);
    mg_c0_colors_send();
    mg_c0_sprite_list_send();
    mg_c0_map_redraw_send(w);
    if(w[0x586] == 2){ mg_c0_map_column_send(w, 0); w[0x586] = 0; }
    if(w[0x588] == 2){ mg_c0_map_column_send(w, 1); w[0x588] = 0; }
    else{
        if(w[0x585] == 2){ mg_c0_map_row_send(w, 0); w[0x585] = 0; }
        if(w[0x587] == 2){ mg_c0_map_row_send(w, 1); w[0x587] = 0; }
    }
    if(w[0x58a] == 2){ mg_c0_map_column_send(w, 2); w[0x58a] = 0; }
    else if(w[0x589] == 2){ mg_c0_map_row_send(w, 2); w[0x589] = 0; }
    mg_c0_sprites_send(w, rom);
    mg_c0_cursor_send(w);
    mg_c0_text_send(w);
    mg_c0_text_vram_wipe(w, rom);
    mg_hw_out(0x2132, 0xe0);
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x4300, 0x43);
    mg_hw_out(0x4301, 0x0f);
    mg_hw_out16(0x4302, 0x7c51);
    mg_hw_out(0x4304, 0x7e);
    mg_hw_out(0x4307, 0x7e);
    mg_hw_out(0x420c, (w[0x521] & 8) >> 3 | 0xfe);                         /* a segunda camada so ondula em alguns mapas */
    mg_c0_scroll_lists(w, rom);
    mg_c0_flash_step(w);
    mg_c0_poison_flash(w, rom);
    mg_c0_lists_light(w);
    mg_c0_window_masks(w, rom);
    mg_c3_pad_plain(w, rom);
    mg_c3_clock_tick(w);
    w[0x46]++;
    w[0x45]++;
    w[0x55]++;
}
/* Na linha 215: os pisos animados, metade em cada quadro. */
void mg_c0_late_line(uint8_t *w){
    mg_hw_out(0x4200, 0x81);
    mg_hw_out(0x420c, 0);
    if(w[0x45] & 1) mg_c0_tile_anim_send_top(w); else mg_c0_tile_anim_send(w);
}
/* Mostra o quadro e prepara o proximo. No original a linha 215 so interrompe
 * depois do primeiro quadro; aqui, sempre. */
void mg_c0_frame_wait(uint8_t *w, const uint8_t *rom){
    w[0x55] = 0;
    mg_hw_wait_line();
    mg_c0_late_line(w);
    mg_hw_wait();
    mg_c0_vblank(w, rom);
    w[0x55] = 0;
}

/* ---- carga de um mapa ---- */
/* Alguns mapas tem uma cena propria de entrada: corre antes de clarear a tela. */
static void entry_scene(uint8_t *w, const uint8_t *rom){
    static const uint8_t back[4] = {0xd3, 0xcf, 0xfd, 0xfe};               /* roteiro pequeno: chama a cena e apaga a marca */
    unsigned map = rd16(w + 0x1f64) & 0x1ff, x, o = rd16(w + 0x803);
    const uint8_t *e = rom + 0x11fa00 + 3 * map;
    wr16(w + 0x1e, map);
    w[0x624] = 0xb2;
    memcpy(w + 0x625, e, 3);
    memcpy(w + 0x2a, e, 2);
    w[0x2c] = (uint8_t)(e[2] + SCENES);
    if(mg_c0_peek(w, rom, rd16(e) | (uint32_t)w[0x2c] << 16) == 0xfe) return;
    memcpy(w + 0x628, back, 4);
    w[0x1eb9] |= 0x80;
    x = rd16(w + 0xe8);
    memmove(w + 0x594 + x, w + 0xe5, 3);
    wr16(w + 0xe5, 0x624);
    w[0xe7] = 0;
    memmove(w + 0x5f4 + x, w + 0xe5, 3);
    x += 3;
    wr16(w + 0xe8, x);
    w[0x5c4 + x] = 1;
    w[0x87d + o] = w[0x87c + o];
    for(;;){
        unsigned i;
        mg_c0_event_frame(w, rom);
        if(!(w[0x1eb9] & 0x80)) break;
        mg_c0_objects_step(w, rom);
        mg_c0_objects_move(w, rom);
        for(i = 0; i < 3; i++) mg_c0_map_redraw(w, (uint8_t)i);
        mg_c0_map_redraw_send(w);
    }
    if(mg_c0_peek(w, rom, rd16(w + 0xe5) | (uint32_t)w[0xe7] << 16) != 0xfe) return;
    x = rd16(w + 0xe8) - 3;
    if(!rd16(w + 0x594 + x) && w[0x596 + x] == SCENES) mg_c0_event_frame(w, rom);
}
void mg_c0_map_load(uint8_t *w, const uint8_t *rom){
    unsigned back = w[0x58], i;                                            /* voltando de batalha ou menu: so redesenha */
    mg_c0_screen_off();
    mg_c0_text_widths(w, rom);
    if(!back){
        wr16(w + 0x1f64, rd16(w + 0x1f64) & 0x1ff);
        memmove(w + 0x82, w + 0x1f64, 2);
        mg_c0_map_header(w, rom);
        w[0x47] = w[0x77b] = 0;
        w[0x85] = 1;
        wr16(w + 0x1127, 0);
        mg_c0_object_table(w);
        mg_c0_map_camera(w);
        wr16(w + 0x78c, 0);
        w[0x78b] = 0;
        mg_c0_party_places_restore(w);
    }
    mg_c0_object_order(w);
    mg_c0_lead_place(w);
    if(!(w[0x11fa] & 0x20)) mg_c0_map_scroll_reset(w, rom);
    memmove(w + 0x541, w + 0x1f66, 2);
    mg_c0_map_scroll(w, rom);
    wr16(w + 0x58b, 0x4800);
    wr16(w + 0x58d, 0x5000);
    wr16(w + 0x58f, 0x5800);
    if(!in_scene(w)) mg_c0_party_leader(w);
    w[0x84] = w[0x57] = w[0x56] = w[0x4c] = w[0x55e] = w[0x567] = w[0x5a] = w[0xba] = w[0xbb] = 0;
    memset(w + 0x55a, 0, 3);
    w[0x798] = 1;
    mg_c0_map_blend(w, rom);
    mg_c0_screen_setup();
    mg_c0_map_tiles(w, rom);
    mg_c0_map_tiles_top(w, rom);
    mg_c0_map_colors(w, rom);
    mg_c0_map_grids(w, rom);
    mg_c0_chests_draw(w, rom);
    mg_c0_doors_redraw(w, rom);
    mg_c0_map_cells(w, rom);
    mg_c0_map_floor(w, rom);
    mg_c0_map_place(w);
    mg_c0_map_draw(w);
    mg_c0_dialog_reset(w);
    mg_c0_sprites_start(w);
    mg_c0_map_letters(w, rom);
    mg_c0_window_load(w, rom);
    mg_c0_lists_setup(w, rom);
    mg_c0_lists_special(w);
    mg_c0_sprites_hide(w);
    mg_c0_sprite_palettes(w, rom);
    mg_c0_sprite_bits(w, rom);
    mg_c0_tile_anim_start(w, rom);
    mg_c0_palette_anim_load(w, rom);
    mg_c0_party_equip(w, rom);
    mg_c0_scroll_lists(w, rom);
    mg_c0_timer_font(w, rom);
    w[0x1eb6] |= 0x40;
    if(!back){
        wr16(w + 0x1ebe, 0);
        mg_c0_map_objects(w, rom);
        mg_c0_lead_face(w, rom);
        w[0x1eb6] &= 0xbf;
    }
    mg_c0_sprites_take(w);
    mg_c0_sprites_upload(w, rom);
    mg_c0_portrait(w, rom);
    mg_c0_object_map(w);
    if(w[0x11fa] & 0x80) entry_scene(w, rom);
    if(!(w[0x11fa] & 0x40)) mg_c0_fade_in(w);
    mg_c0_lead_level(w);
    mg_c0_overlay(w, rom);
    mg_c0_map_music(w);
    w[0x11fa] = w[0x58] = 0;
    mg_c0_title(w, rom);
    for(w[0xdc] = 0; w[0xdc] != w[0xdd]; w[0xdc] += 2){
        unsigned o = rd16(w + 0x803 + w[0xdc]);
        mg_c0_object_pose(w, rom, (uint16_t)o);
        w[0x876 + o] = w[0x877 + o];
    }
    w[0x47] = 0;
    for(i = 0; i < 4; i++){                                                /* todos os personagens, seis por vez */
        if(i) w[0x47]++;
        mg_c0_sprites_send(w, rom);
    }
}

/* ---- batalha e fim de jogo ---- */
/* O clarao antes da luta. */
void mg_c0_battle_flash(uint8_t *w, const uint8_t *rom){
    unsigned i;
    if(!(w[0x78a] & 0x40)) mg_c0_sound_effect(w, 0xc1);
    if(w[0x78a] & 0x80) return;
    w[0x46] = 0;
    do{
        mg_c0_frame_wait(w, rom);
        for(i = 0; i < 8; i++) w[0x8233 + 4 * i] = (uint8_t)((w[0x46] & (w[0x46] < 0x10 ? 7 : 15)) << 4 | 15);
    } while(w[0x46] != 0x20);
}
/* Perdeu: volta ao ultimo save, mas quem estava no grupo fica com os niveis
 * ganhos. Devolve 0 quando nao ha save e o jogo recomeca do zero. */
unsigned mg_c0_game_over(uint8_t *w, const uint8_t *rom){
    static const uint8_t field[5] = {0, 8, 0x11, 0x12, 0x13};
    unsigned i, j;
    for(i = 0; i < 16; i++) for(j = 0; j < 5; j++) w[KEEP + 16 * j + i] = w[0x1600 + 37 * i + field[j]];
    mg_c0_page_keep(w);
    mg_c3_file_load(w, rom);
    mg_c0_page_restore(w);
    mg_c0_party_maps_restore(w);
    if(w[0x205]) return 0;
    for(i = 0; i < 16; i++){
        uint8_t *s = w + 0x1600 + 37 * i;
        if(s[0] != w[KEEP + i]) continue;
        wr16(w + 0x20, (uint8_t)(s[8] - 1));
        s[8] = w[KEEP + 16 + i];
        wr16(w + 0x22, (uint8_t)(s[8] - 1));
        mg_c0_hp_grow(w, rom, (uint16_t)(37 * i));
        mg_c0_mp_grow(w, rom, (uint16_t)(37 * i));
        for(j = 2; j < 5; j++) s[field[j]] = w[KEEP + 16 * j + i];
        mg_c0_skills_natural(w, rom, (uint16_t)(37 * i));
    }
    mg_c0_party_equip(w, rom);
    return 1;
}
/* ---- os outros programas ---- */
/* Luta comum: a batalha usa a mesma memoria, por isso a pagina zero e guardada. */
void mg_c0_battle(uint8_t *w, const uint8_t *rom){
    unsigned lead;
    mg_c0_battle_flash(w, rom);
    mg_c0_screen_off();
    mg_c0_page_keep(w);
    mg_c0_party_order_keep(w);
    lead = rd16(w + 0x803);
    wr16(w + 0x1fa6, lead);
    w[0x1f68] = w[0x87f + lead];
    w[0x744] = w[0xb2];
    mg_c0_module(w, 0xc20000);
    mg_c0_screen_off();
    mg_c0_page_restore(w);
    mg_c0_party_order_restore(w);
    w[0x58] = 1;
    mg_c0_vectors(w);
}
static void screen_black(void){
    mg_hw_out(0x420b, 0);
    mg_hw_out(0x420c, 0);
    mg_hw_out(0x2100, 0x8f);
    mg_hw_out(0x4200, 0);
}
/* Mapa-mundi: anda por la ate entrar em um lugar ou comecar uma cena. */
static void world_back(uint8_t *w);
void mg_c0_world(uint8_t *w){
    unsigned lead;
    w[0x205] = 0;
    screen_black();
    if(!in_scene(w)) memset(w + 0x11fd, 0, 3);
    mg_c0_page_keep(w);
    mg_c0_party_order_keep(w);
    mg_c0_party_palettes_keep(w);
    mg_c0_party_places_keep(w);
    lead = rd16(w + 0x803);
    wr16(w + 0x1fa6, lead);
    w[0x11fb] = w[0x879 + lead];
    w[0x11fc] = w[0x1f70 + lead / 41] >> 1;
    mg_c0_module(w, 0xee0000);
    world_back(w);
}
static void world_back(uint8_t *w){
    uint8_t place;
    screen_black();
    mg_c0_vectors(w);
    mg_c0_page_restore(w);
    mg_c0_party_order_restore(w);
    mg_c0_party_maps_restore(w);
    w[0x565] = w[0x1d4e] & 7;
    memmove(w + 0x1e, w + 0x1f64, 2);                                      /* mapa, lado e andar em que se entra */
    wr16(w + 0x1f64, rd16(w + 0x1e) & 0x1ff);
    memmove(w + 0x1fc0, w + 0x1f66, 2);
    place = w[0x1f];
    w[0x743] = (place & 0x30) >> 4;
    w[0x745] = place & 8;
    memmove(w + 0xe5, w + 0x11fd, 3);
    if(in_scene(w)) return;
    wr16(w + 0xe8, 0);
    w[0x11fa] = 0x80;
}
/* Abre o menu quando a tela acabou de escurecer; 1 = o mapa precisa ser recarregado. */
unsigned mg_c0_menu_visit(uint8_t *w, const uint8_t *rom){
    unsigned o;
    if(w[0x4a] || !w[0x59]) return 0;
    w[0x59] = 0;
    w[0x200] = 0;
    w[0x1a] = w[0x1eb7] & 0x80;
    w[0x201] = w[0x1a] | (w[0x521] & 3);                                   /* pode salvar? pode usar barraca ou Warp? */
    mg_c0_menu(w, rom);
    if(w[0x205] != 2 && w[0x205] != 3) return 1;
    wr16(w + 0xe5, w[0x205] == 2 ? 0x34 : 0x39);                           /* barraca; Warp */
    memmove(w + 0x5f4, w + 0xe5, 2);
    w[0xe7] = w[0x5f6] = w[0x596] = SCENES;
    o = rd16(w + 0x803);
    w[0x87c + o] = (w[0x87c + o] & 0xf0) | 4;
    wr16(w + 0x594, 0);
    w[0x5c7] = 1;
    wr16(w + 0xe8, 3);
    o = rd16(w + 0xda);
    w[0x87d + o] = w[0x87c + o];
    w[0x87c + o] = 4;
    w[0x58] = 0;
    return 1;
}

/* ---- o laco ---- */
/* Um quadro do mapa: 0 = segue; 1 = carregar o mapa de novo; 2 = fim de jogo sem save. */
static unsigned field_step(uint8_t *w, const uint8_t *rom){
    unsigned lead, i;
    mg_c0_shake_step(w, rom);
    mg_c0_palette_anim(w, rom);
    lead = rd16(w + 0x803);
    w[0xb0] = (uint8_t)(rd16(w + 0x86d + lead) >> 4);
    w[0xaf] = (uint8_t)(rd16(w + 0x86a + lead) >> 4);
    mg_c0_timer_scene(w);
    mg_c0_step_scene(w, rom);
    mg_c0_timers_step(w);
    mg_c0_event_frame(w, rom);
    if(!w[0x4a] && w[0x84]) return 1;
    mg_c0_doors_check(w, rom);
    if(!w[0x4a] && w[0x84]) return 1;
    mg_c0_encounter(w, rom);
    if(w[0x11f1]){
        w[0x11f1] = 0;
        wr16(w + 0xe5, 0);
        w[0xe7] = SCENES;
        if(!mg_c0_game_over(w, rom)) return 2;
        mg_c0_party_load(w);
        return 1;
    }
    if(w[0x56]){
        w[0x56] = 0;
        mg_c0_battle(w, rom);
        return 1;
    }
    mg_c0_dialog_frame(w, rom);
    mg_c0_window_step(w, rom);
    mg_c0_objects_step(w, rom);
    mg_c0_map_move(w);
    mg_c0_objects_move(w, rom);
    for(i = 0; i < 3; i++) mg_c0_map_redraw(w, (uint8_t)i);
    mg_c0_map_edges(w);
    mg_c0_sprites_draw(w, rom);
    mg_c0_overlay_draw(w);
    mg_c0_party_next_button(w);
    mg_c0_object_meet(w, rom);
    mg_c0_spotlight(w);
    mg_c0_pyramid(w, rom);
    mg_c0_searchlight(w, rom);
    mg_c0_timer_draw(w, rom);
    if(!w[0x46]) w[0x632] = 0;                                             /* o original mede aqui o tempo que sobrou no quadro */
    w[0x630] = w[0x631] = 0;
    mg_c0_menu_button(w);
    return mg_c0_menu_visit(w, rom);
}
unsigned mg_c0_field_frame(uint8_t *w, const uint8_t *rom){
    mg_hw_rest(MG_HW_REST_FIELD);
    mg_c0_frame_wait(w, rom);
    mg_hw_rest(MG_HW_REST_NONE);
    return field_step(w, rom);
}
/* Pede que o mapa seja carregado de novo. */
void mg_c0_map_again(uint8_t *w){ w[0x4a] = 0; w[0x84] = 1; }
/* Joga ate o fim de jogo sem save; a cada quadro chama mg_hw_wait. */
static void field_from(uint8_t *w, const uint8_t *rom, unsigned end){
    while(end != 2){
        if(end) mg_c0_map_again(w);
        if(!w[0x4a] && w[0x84]){
            if((rd16(w + 0x1f64) & 0x3ff) < 3){ mg_c0_world(w); end = 1; continue; }
            mg_c0_map_load(w, rom);
            mg_c0_screen_on();
        }
        end = mg_c0_field_frame(w, rom);
    }
}
void mg_c0_field(uint8_t *w, const uint8_t *rom){ field_from(w, rom, 1); }
/* Continua de um quadro que acabou de ser mostrado no campo. */
void mg_c0_field_resume(uint8_t *w, const uint8_t *rom){
    mg_c0_vblank(w, rom);
    w[0x55] = 0;
    field_from(w, rom, field_step(w, rom));
}
/* O mesmo no mapa-mundi: o que falta dele e do resto do jogo. */
void mg_c0_world_resume(uint8_t *w, const uint8_t *rom){
    mg_ee_world_resume(w, rom);
    world_back(w);
    field_from(w, rom, 1);
}

/* ---- ligar o console ---- */
static void low_memory_clear(uint8_t *w){ memset(w, 0, 0x1200); mg_hw_wram_seek(0x1200); }
/* C0:FF00: do liga ao comeco do laco do campo, com um jogo novo. */
void mg_c0_power_on(uint8_t *w, const uint8_t *rom){
    mg_hw_out(0x420d, 1);
    screen_black();
    low_memory_clear(w);
    wr16(w + 2, 0xffff);
    mg_c0_vectors(w);
    mg_hw_out(MG_HW_SOUND_START, 0);
    mg_c3_pad_reset(w);
    memcpy(w + 0x1fc0, rom + 6, 2);                                        /* mapa e lugar em que tudo comeca */
    memcpy(w + 0x1f64, rom + 4, 2);
    w[0x1159] = w[0x115a] = 0;
    w[0x11fa] = 0x40;
    mg_c0_new_game(w, rom);
}
/* O jogo inteiro: volta a tela inicial cada vez que se perde sem ter gravado. */
void mg_c0_game(uint8_t *w, const uint8_t *rom){
    for(;;){ mg_c0_power_on(w, rom); mg_c0_field(w, rom); }
}

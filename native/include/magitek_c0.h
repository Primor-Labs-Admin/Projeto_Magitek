#ifndef MAGITEK_C0_H
#define MAGITEK_C0_H
/* Rotinas do campo (banco C0) do FF3 USA 1.0, reescritas em C a partir do
 * codigo de maquina da ROM. `w` e a WRAM inteira (128 KiB); `rom` e a ROM de
 * 3 MiB sem cabecalho, de onde saem mapas, cenas e tabelas: nada do jogo fica
 * embutido aqui. Video, som e save saem por magitek_hw.h. Cada funcao e
 * comparada com a original por tests/test_descomp_c2.py; os enderecos estao em
 * tools/descomp/rotinas_campo.py. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void mg_c0_timers(uint8_t *w);
/* Programas que o campo chama e que ainda nao existem em C; `entry` e o endereco original. */
typedef void (*MgC0Module)(void *user, uint8_t *w, uint32_t entry);
void mg_c0_set_module_hook(MgC0Module call, void *user);
/* ---- magitek_c0.c ---- */
uint8_t mg_c0_rand(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_rand_battle(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_rand_formation(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_bit(const uint8_t *w, uint16_t set, uint16_t n);
uint8_t mg_c0_flag(const uint8_t *w, uint16_t n);
uint8_t mg_c0_flag_1ea0(const uint8_t *w, uint8_t n);
uint8_t mg_c0_flag_1ee0(const uint8_t *w, uint8_t n);
uint8_t mg_c0_flag_1f00(const uint8_t *w, uint8_t n);
uint8_t mg_c0_flag_1f20(const uint8_t *w, uint8_t n);
uint8_t mg_c0_flag_1f40(const uint8_t *w, uint8_t n);
void mg_c0_flags_clear(uint8_t *w);
void mg_c0_chests_clear(uint8_t *w, const uint8_t *rom);
void mg_c0_flags_initial(uint8_t *w, const uint8_t *rom);
void mg_c0_facing_flags(uint8_t *w, const uint8_t *rom);
void mg_c0_page_keep(uint8_t *w);
void mg_c0_page_restore(uint8_t *w);
void mg_c0_screen_off(void);
void mg_c0_screen_on(void);
void mg_c0_vectors(uint8_t *w);
void mg_c0_sound(uint8_t *w, uint8_t command, uint8_t a, uint8_t b);
void mg_c0_sound_effect(uint8_t *w, uint8_t effect);
void mg_c0_menu(uint8_t *w, const uint8_t *rom);
void mg_c0_menu_gear(uint8_t *w, const uint8_t *rom);
void mg_c0_party_order_restore(uint8_t *w);
void mg_c0_party_order_keep(uint8_t *w);
void mg_c0_party_places_keep(uint8_t *w);
void mg_c0_party_maps_restore(uint8_t *w);
void mg_c0_party_places_restore(uint8_t *w);
void mg_c0_party_palettes_keep(uint8_t *w);
void mg_c0_party_palettes_restore(uint8_t *w);
void mg_c0_party_layer_reset(uint8_t *w);
void mg_c0_object_table(uint8_t *w);
void mg_c0_party_map_set(uint8_t *w);
void mg_c0_party_equip(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_party_slot(uint8_t *w, uint8_t party);
void mg_c0_party_line_cut(uint8_t *w, uint16_t object);
void mg_c0_object_order(uint8_t *w);
void mg_c0_party_leader(uint8_t *w);
void mg_c0_party_next(uint8_t *w);
void mg_c0_party_next_button(uint8_t *w);
void mg_c0_party_load(uint8_t *w);
void mg_c0_sprite_take(uint8_t *w, uint16_t object);
void mg_c0_sprite_free(uint8_t *w, uint16_t object);
uint8_t mg_c0_level_mean(uint8_t *w);
void mg_c0_skills_natural(uint8_t *w, const uint8_t *rom, uint16_t sheet);
void mg_c0_exp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet);
void mg_c0_hp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet);
void mg_c0_mp_from_level(uint8_t *w, const uint8_t *rom, uint16_t sheet);
void mg_c0_hp_grow(uint8_t *w, const uint8_t *rom, uint16_t sheet);
void mg_c0_mp_grow(uint8_t *w, const uint8_t *rom, uint16_t sheet);
unsigned mg_c0_hp_max(uint8_t *w, uint16_t sheet);
unsigned mg_c0_mp_max(uint8_t *w, uint16_t sheet);
void mg_c0_item_add(uint8_t *w);
uint8_t mg_c0_tint_color(uint8_t *w, const uint8_t *rom, uint8_t what);
void mg_c0_tint(uint8_t *w, uint8_t how, uint8_t objects);
void mg_c0_fade_out(uint8_t *w);
void mg_c0_flash_set(uint8_t *w, const uint8_t *rom, uint8_t what);
void mg_c0_flash_add(uint8_t *w, const uint8_t *rom, uint8_t what);
void mg_c0_flash_sub(uint8_t *w, const uint8_t *rom, uint8_t what);
void mg_c0_flash_step(uint8_t *w);
void mg_c0_lines_reset(uint8_t *w);
void mg_c0_map_blend(uint8_t *w, const uint8_t *rom);
void mg_c0_map_scroll(uint8_t *w, const uint8_t *rom);
void mg_c0_map_sizes(uint8_t *w, const uint8_t *rom);
void mg_c0_map_camera(uint8_t *w);
void mg_c0_map_scroll_reset(uint8_t *w, const uint8_t *rom);
void mg_c0_map_place(uint8_t *w);
void mg_c0_chests_draw(uint8_t *w, const uint8_t *rom);
void mg_c0_map_patch(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_peek(const uint8_t *w, const uint8_t *rom, uint32_t at);
void mg_c0_return_keep(uint8_t *w);
void mg_c0_return_step(uint8_t *w, const uint8_t *rom);
void mg_c0_doors_long(uint8_t *w, const uint8_t *rom);
void mg_c0_doors_short(uint8_t *w, const uint8_t *rom);
void mg_c0_doors_check(uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0b.c ---- */
void mg_c0_module(uint8_t *w, uint32_t entry);
uint16_t mg_c0_event_object(uint8_t *w);
uint16_t mg_c0_event_sheet(uint8_t *w);
void mg_c0_event_battle(uint8_t *w, const uint8_t *rom);
void mg_c0_dialog_find(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_event_command(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_event_magic(uint8_t *w);
void mg_c0_timers_clear(uint8_t *w);
void mg_c0_event_run(uint8_t *w, const uint8_t *rom);
void mg_c0_event_frame(uint8_t *w, const uint8_t *rom);
void mg_c0_event_test(uint8_t *w, const uint8_t *rom, uint8_t op);
/* ---- magitek_c0c.c ---- */
void mg_c0_unpack(uint8_t *w, const uint8_t *rom);
void mg_c0_text_vram_clear(void);
void mg_c0_text_vram_wipe(const uint8_t *w, const uint8_t *rom);
void mg_c0_text_send(uint8_t *w);
void mg_c0_cursor_send(uint8_t *w);
void mg_c0_text_clear(uint8_t *w);
void mg_c0_glyph(uint8_t *w, const uint8_t *rom);
void mg_c0_glyph_merge(uint8_t *w);
void mg_c0_text_pack(uint8_t *w);
void mg_c0_text_shift(uint8_t *w);
void mg_c0_text_page(uint8_t *w, const uint8_t *rom);
void mg_c0_text_line(uint8_t *w, const uint8_t *rom);
void mg_c0_text_char(uint8_t *w, const uint8_t *rom);
void mg_c0_text_widths(uint8_t *w, const uint8_t *rom);
void mg_c0_text_word(uint8_t *w, const uint8_t *rom);
void mg_c0_text_step(uint8_t *w, const uint8_t *rom);
void mg_c0_dialog_reset(uint8_t *w);
void mg_c0_cursor_draw(uint8_t *w, const uint8_t *rom);
void mg_c0_dialog_frame(uint8_t *w, const uint8_t *rom);
void mg_c0_title_open(uint8_t *w);
void mg_c0_title_close(uint8_t *w);
void mg_c0_title(uint8_t *w, const uint8_t *rom);
void mg_c0_window_keep(uint8_t *w);
void mg_c0_window_step(uint8_t *w, const uint8_t *rom);
void mg_c0_palette_anim_load(uint8_t *w, const uint8_t *rom);
void mg_c0_palette_anim(uint8_t *w, const uint8_t *rom);
void mg_c0_tile_anim_load(uint8_t *w, const uint8_t *rom);
void mg_c0_tile_anim_load_top(uint8_t *w, const uint8_t *rom);
void mg_c0_tile_anim_start(uint8_t *w, const uint8_t *rom);
void mg_c0_tile_anim_send(uint8_t *w);
void mg_c0_tile_anim_send_top(uint8_t *w);
/* ---- magitek_c0d.c ---- */
void mg_c0_object_place(uint8_t *w, uint16_t object);
void mg_c0_object_next(uint8_t *w, const uint8_t *rom, uint16_t object, uint8_t side);
void mg_c0_around(uint8_t *w);
void mg_c0_object_map(uint8_t *w);
void mg_c0_object_front(uint8_t *w, uint16_t object);
void mg_c0_object_back(uint8_t *w, uint16_t object, uint8_t tile);
void mg_c0_object_level(uint8_t *w, uint16_t object);
void mg_c0_object_velocity(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_camera_speed(uint8_t *w);
void mg_c0_camera_follow(uint8_t *w, uint16_t object);
void mg_c0_object_pose(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_objects_move(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_object_touch(uint8_t *w, uint16_t object);
void mg_c0_object_meet(uint8_t *w, const uint8_t *rom);
void mg_c0_object_wander(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_object_script(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_objects_step(uint8_t *w, const uint8_t *rom);
void mg_c0_steps_add(uint8_t *w);
void mg_c0_step_health(uint8_t *w);
void mg_c0_step_flags(uint8_t *w);
void mg_c0_bridge_enter(uint8_t *w, const uint8_t *rom);
void mg_c0_lead_front(uint8_t *w);
void mg_c0_lead_back(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_step_try(uint8_t *w, const uint8_t *rom, uint8_t side);
unsigned mg_c0_door_open(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_doors_redraw(uint8_t *w, const uint8_t *rom);
void mg_c0_digits(uint8_t *w, const uint8_t *rom);
void mg_c0_chest_open(uint8_t *w, const uint8_t *rom);
void mg_c0_talk(uint8_t *w, const uint8_t *rom);
void mg_c0_player(uint8_t *w, const uint8_t *rom);
void mg_c0_overlay(uint8_t *w, const uint8_t *rom);
void mg_c0_map_objects(uint8_t *w, const uint8_t *rom);
void mg_c0_sprites_take(uint8_t *w);
void mg_c0_lead_place(uint8_t *w);
void mg_c0_lead_face(uint8_t *w, const uint8_t *rom);
void mg_c0_lead_level(uint8_t *w);
/* ---- magitek_c0e.c ---- */
void mg_c0_sprites_none(uint8_t *w);
void mg_c0_who_clear(uint8_t *w);
void mg_c0_sprite_vram_clear(uint8_t *w);
void mg_c0_sprite_vram_common(void);
void mg_c0_sprites_start(uint8_t *w);
void mg_c0_sprite_bits(uint8_t *w, const uint8_t *rom);
void mg_c0_sprite_palettes(uint8_t *w, const uint8_t *rom);
void mg_c0_portrait(uint8_t *w, const uint8_t *rom);
void mg_c0_sprite_upload(uint8_t *w, const uint8_t *rom, uint16_t object);
void mg_c0_sprites_upload(uint8_t *w, const uint8_t *rom);
void mg_c0_sprites_send(uint8_t *w, const uint8_t *rom);
void mg_c0_sprite_send_one(uint8_t *w, const uint8_t *rom, uint8_t pose, uint16_t vram);
void mg_c0_sprite_outline(uint8_t *w, const uint8_t *rom);
void mg_c0_sprites_lead(uint8_t *w);
void mg_c0_sprites_draw(uint8_t *w, const uint8_t *rom);
void mg_c0_overlay_draw(uint8_t *w);
void mg_c0_timer_draw(uint8_t *w, const uint8_t *rom);
void mg_c0_timer_font(const uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0f.c ---- */
void mg_c0_screen_setup(void);
void mg_c0_page_clear(uint8_t *w);
void mg_c0_sprites_hide(uint8_t *w);
void mg_c0_sprite_list_send(void);
void mg_c0_colors_send(void);
void mg_c0_vram_send(const uint8_t *w);
void mg_c0_window_masks(const uint8_t *w, const uint8_t *rom);
void mg_c0_map_music(uint8_t *w);
void mg_c0_fade_in(uint8_t *w);
void mg_c0_fade_step(uint8_t *w);
void mg_c0_poison_flash(uint8_t *w, const uint8_t *rom);
void mg_c0_shake_step(uint8_t *w, const uint8_t *rom);
void mg_c0_spotlight(uint8_t *w);
uint8_t mg_c0_sine(uint8_t *w, const uint8_t *rom);
uint8_t mg_c0_cosine(uint8_t *w, const uint8_t *rom);
void mg_c0_pyramid(uint8_t *w, const uint8_t *rom);
void mg_c0_searchlight(uint8_t *w, const uint8_t *rom);
void mg_c0_color_waves(uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0g.c ---- */
void mg_c0_scene_none(uint8_t *w);
void mg_c0_new_game(uint8_t *w, const uint8_t *rom);
void mg_c0_timers_step(uint8_t *w);
void mg_c0_timer_scene(uint8_t *w);
void mg_c0_step_scene(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_world_encounter(uint8_t *w, const uint8_t *rom);
void mg_c0_encounter(uint8_t *w, const uint8_t *rom);
void mg_c0_menu_button(uint8_t *w);
void mg_c0_map_letters_load(uint8_t *w, const uint8_t *rom);
void mg_c0_map_letters_send(uint8_t *w, const uint8_t *rom);
void mg_c0_map_letters(uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0h.c ---- */
void mg_c0_map_row(uint8_t *w, uint8_t layer);
void mg_c0_map_row_down(uint8_t *w, uint8_t layer);
void mg_c0_map_column(uint8_t *w, uint8_t layer);
void mg_c0_map_row_send(const uint8_t *w, uint8_t layer);
void mg_c0_map_column_send(const uint8_t *w, uint8_t layer);
void mg_c0_map_edges(uint8_t *w);
void mg_c0_map_redraw(uint8_t *w, uint8_t layer);
void mg_c0_map_flip(uint8_t *w, uint8_t layer);
void mg_c0_map_flip_all(uint8_t *w);
void mg_c0_map_half_send(const uint8_t *w, uint8_t layer, uint8_t second);
void mg_c0_map_redraw_send(uint8_t *w);
void mg_c0_map_draw(uint8_t *w);
void mg_c0_map_move(uint8_t *w);
void mg_c0_map_header(uint8_t *w, const uint8_t *rom);
void mg_c0_map_floor(uint8_t *w, const uint8_t *rom);
void mg_c0_map_colors(uint8_t *w, const uint8_t *rom);
void mg_c0_map_tiles_send(uint8_t *w, const uint8_t *rom, uint16_t vram, uint8_t set);
void mg_c0_map_tiles(uint8_t *w, const uint8_t *rom);
void mg_c0_map_tiles_top(uint8_t *w, const uint8_t *rom);
void mg_c0_map_cells(uint8_t *w, const uint8_t *rom);
void mg_c0_map_grids(uint8_t *w, const uint8_t *rom);
void mg_c0_window_tiles(const uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0i.c ---- */
void mg_c0_window_load(uint8_t *w, const uint8_t *rom);
void mg_c0_lists_screens(uint8_t *w, const uint8_t *rom);
void mg_c0_lists_layers(uint8_t *w);
void mg_c0_lists_layers_fill(uint8_t *w);
void mg_c0_lists_special(uint8_t *w);
void mg_c0_lists_light(uint8_t *w);
void mg_c0_lists_light_fill(uint8_t *w);
void mg_c0_lists_color(uint8_t *w);
void mg_c0_lists_color_fill(uint8_t *w, const uint8_t *rom);
void mg_c0_lists_mixing(uint8_t *w);
void mg_c0_lists_mixing_fill(uint8_t *w);
void mg_c0_lists_mosaic(uint8_t *w);
void mg_c0_lists_noise(uint8_t *w, const uint8_t *rom);
void mg_c0_lists_scroll(uint8_t *w, const uint8_t *rom);
void mg_c0_lists_setup(uint8_t *w, const uint8_t *rom);
void mg_c0_scroll_lists(uint8_t *w, const uint8_t *rom);
/* ---- magitek_c0j.c ---- */
void mg_c0_vblank(uint8_t *w, const uint8_t *rom);
void mg_c0_late_line(uint8_t *w);
void mg_c0_frame_wait(uint8_t *w, const uint8_t *rom);
void mg_c0_map_load(uint8_t *w, const uint8_t *rom);
void mg_c0_battle_flash(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_game_over(uint8_t *w, const uint8_t *rom);
void mg_c0_battle(uint8_t *w, const uint8_t *rom);
void mg_c0_world(uint8_t *w);
unsigned mg_c0_menu_visit(uint8_t *w, const uint8_t *rom);
unsigned mg_c0_field_frame(uint8_t *w, const uint8_t *rom);
void mg_c0_map_again(uint8_t *w);
void mg_c0_field(uint8_t *w, const uint8_t *rom);
void mg_c0_field_resume(uint8_t *w, const uint8_t *rom);                   /* continuam de um quadro ja mostrado: ver mg_game_resume */
void mg_c0_world_resume(uint8_t *w, const uint8_t *rom);
void mg_c0_power_on(uint8_t *w, const uint8_t *rom);
void mg_c0_game(uint8_t *w, const uint8_t *rom);
/* ---- fim ---- */
#ifdef __cplusplus
}
#endif
#endif

#ifndef MAGITEK_C1_H
#define MAGITEK_C1_H
#include <stdint.h>
/* Batalha na tela (banco C1 do FF6). `w` e a WRAM inteira (128 KB) e `rom` a
 * ROM sem cabecalho. As escritas de video e som saem por magitek_hw.h. */
#ifdef __cplusplus
extern "C" {
#endif
/* ---- magitek_c1.c ---- */
void mg_c1_multiply(uint8_t *w);
void mg_c1_multiply_8x16(uint8_t *w);
void mg_c1_multiply_16x16(uint8_t *w);
void mg_c1_multiply_wide(uint8_t *w);
void mg_c1_multiply_turn(uint8_t *w, unsigned carry);
unsigned mg_c1_sine(uint8_t *w, const uint8_t *rom);
unsigned mg_c1_random(uint8_t *w, const uint8_t *rom);
unsigned mg_c1_bit(const uint8_t *rom, unsigned n);
unsigned mg_c1_bit_index(unsigned bits);
void mg_c1_digits_trim(uint8_t *w);
void mg_c1_digit_next(uint8_t *w);
void mg_c1_digits_8(uint8_t *w, const uint8_t *rom);
void mg_c1_digits_4(uint8_t *w, unsigned n);
void mg_c1_video_send(uint8_t *w, unsigned bank, unsigned from, unsigned to);
void mg_c1_video_send_column(uint8_t *w, unsigned bank, unsigned from);
void mg_c1_video_blank(unsigned at, unsigned count);
void mg_c1_video_fill(uint8_t *w, unsigned at, unsigned count, uint8_t kind);
void mg_c1_video_fill_with(uint8_t *w, unsigned at, unsigned count);
void mg_c1_video_clear(unsigned at, unsigned size);
void mg_c1_video_queue(uint8_t *w);
void mg_c1_sound_turn(uint8_t *w);
void mg_c1_sound_no(uint8_t *w);
void mg_c1_sound_move(uint8_t *w);
void mg_c1_sound_ready(uint8_t *w);
void mg_c1_sound_ask(uint8_t *w, uint8_t effect);
void mg_c1_sound_step(uint8_t *w);
unsigned mg_c1_sound_pause(uint8_t *w);
unsigned mg_c1_ready_first(uint8_t *w);
void mg_c1_colors_keep(uint8_t *w);
unsigned mg_c1_ready_rename(uint8_t *w);
void mg_c1_ready_pack(uint8_t *w);
void mg_c1_lines_window(uint8_t *w, const uint8_t *rom);
void mg_c1_lines_color(uint8_t *w, const uint8_t *rom);
void mg_c1_lines_light(uint8_t *w, const uint8_t *rom);
void mg_c1_lines_choose(uint8_t *w, const uint8_t *rom);
void mg_c1_lines_terrain(uint8_t *w);
void mg_c1_lines_setup(uint8_t *w, const uint8_t *rom);
void mg_c1_lines_clear(uint8_t *w);
void mg_c1_window_send(uint8_t *w, const uint8_t *rom);
void mg_c1_menu_send(uint8_t *w, const uint8_t *rom);
void mg_c1_count_draw(uint8_t *w, const uint8_t *rom);
void mg_c1_effect_layers_send(uint8_t *w, const uint8_t *rom);
void mg_c1_tiles_send(uint8_t *w);
void mg_c1_places_update(uint8_t *w);
void mg_c1_sprites_front_clear(uint8_t *w);
void mg_c1_lines_scroll(uint8_t *w);
void mg_c1_ally_send(const uint8_t *rom, uint8_t who);
void mg_c1_frame_send(uint8_t *w, const uint8_t *rom);
void mg_c1_waves_row(uint8_t *w, const uint8_t *rom, unsigned at, uint8_t phase);
void mg_c1_waves_row_all(uint8_t *w, const uint8_t *rom, unsigned at);
void mg_c1_waves_row_sparse(uint8_t *w, const uint8_t *rom, unsigned at, uint8_t phase);
void mg_c1_waves_build(uint8_t *w, const uint8_t *rom);
void mg_c1_allies_status(uint8_t *w);
void mg_c1_allies_status_keep(uint8_t *w);
void mg_c1_formation_load(uint8_t *w, const uint8_t *rom);
void mg_c1_allies_order(uint8_t *w, const uint8_t *rom);
void mg_c1_allies_float(uint8_t *w, const uint8_t *rom);
void mg_c1_allies_clear(uint8_t *w);
void mg_c1_targets_sort(uint8_t *w);
void mg_c1_targets_order(uint8_t *w, const uint8_t *rom);
void mg_c1_places_clear(uint8_t *w);
void mg_c1_cursor_foes_left(uint8_t *w);
void mg_c1_cursor_foes_right(uint8_t *w);
void mg_c1_cursor_allies(uint8_t *w);
void mg_c1_places_normal(uint8_t *w);
void mg_c1_places_back(uint8_t *w);
void mg_c1_places_pincer(uint8_t *w);
void mg_c1_places_side(uint8_t *w);
void mg_c1_places_setup(uint8_t *w, const uint8_t *rom);
/* ---- magitek_c1b.c ---- */
void mg_c1_unpack_target(uint8_t *w);
void mg_c1_foes_hidden(uint8_t *w);
void mg_c1_foes_hidden_keep(uint8_t *w);
void mg_c1_foe_map_blank(uint8_t *w);
void mg_c1_foe_map_clear(uint8_t *w);
void mg_c1_foe_clip(uint8_t *w);
void mg_c1_foe_map_draw(uint8_t *w, unsigned x);
void mg_c1_foes_draw(uint8_t *w, const uint8_t *rom);
void mg_c1_foes_draw_some(uint8_t *w, const uint8_t *rom, uint8_t which);
void mg_c1_foes_draw_only(uint8_t *w, const uint8_t *rom, uint8_t which);
void mg_c1_foes_draw_all(uint8_t *w, const uint8_t *rom);
void mg_c1_canvas_clear(uint8_t *w);
void mg_c1_foe_center(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_art_base(uint8_t *w);
void mg_c1_foe_prepare(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_foe_prepare_alone(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_shape(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_shape_alone(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_size(uint8_t *w, const uint8_t *rom);
unsigned mg_c1_shape_next(uint8_t *w);
unsigned mg_c1_foe_tile(uint8_t *w, const uint8_t *rom, unsigned y);
void mg_c1_foe_unpack(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_unpack_map(uint8_t *w, const uint8_t *rom, unsigned map);
void mg_c1_foes_colors(uint8_t *w, const uint8_t *rom);
void mg_c1_canvas_send(uint8_t *w);
void mg_c1_object_draw(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_objects_back(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_objects_front(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_objects_owned_back(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_objects_owned_front(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_ally_step(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_ally_trail(uint8_t *w, uint8_t who);
unsigned mg_c1_target_place(uint8_t *w, const uint8_t *rom);
void mg_c1_hit_number(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_hit_numbers(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_target_numbers(uint8_t *w, const uint8_t *rom, uint8_t who);
/* ---- magitek_c1c.c ---- */
void mg_c1_tint_prepare(uint8_t *w);
unsigned mg_c1_tint_lighter(uint8_t *w, unsigned color);
unsigned mg_c1_tint_darker(uint8_t *w, unsigned color);
void mg_c1_color_state(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which);
void mg_c1_color_change(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which);
void mg_c1_color_pair(uint8_t *w, const uint8_t *rom, unsigned y, uint8_t which);
void mg_c1_ally_colors(uint8_t *w, const uint8_t *rom);
void mg_c1_cursor_colors(uint8_t *w, const uint8_t *rom);
void mg_c1_ally_notice(uint8_t *w, unsigned x);
void mg_c1_ally_pose(uint8_t *w, unsigned x);
void mg_c1_ally_art_keep(uint8_t *w, const uint8_t *rom);
void mg_c1_ally_art_shadow(uint8_t *w, const uint8_t *rom);
void mg_c1_ally_art_load(uint8_t *w, const uint8_t *rom, uint8_t look, unsigned to);
void mg_c1_ally_art_change(uint8_t *w, const uint8_t *rom, uint8_t look, uint8_t who);
void mg_c1_ally_check(uint8_t *w, const uint8_t *rom);
unsigned mg_c1_pose_part_mixed(uint8_t *w, unsigned to, unsigned from);
void mg_c1_pose_whole(uint8_t *w, const uint8_t *rom);
void mg_c1_pose_mixed(uint8_t *w, const uint8_t *rom, unsigned step);
void mg_c1_pose_load(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_poses_update(uint8_t *w, const uint8_t *rom);
void mg_c1_ally_shadow(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_armor_send(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_armor_sway(uint8_t *w, const uint8_t *rom);
void mg_c1_armor_draw(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_ally_lift(uint8_t *w, const uint8_t *rom, unsigned x);
void mg_c1_ally_notice_draw(uint8_t *w, const uint8_t *rom, uint8_t who);
void mg_c1_ally_draw(uint8_t *w, const uint8_t *rom, uint8_t number);
void mg_c1_foe_sprites(uint8_t *w, const uint8_t *rom);
void mg_c1_foe_pieces_build(uint8_t *w, const uint8_t *rom);
unsigned mg_c1_ally_slant(uint8_t *w);
void mg_c1_allies_slant(uint8_t *w);
unsigned mg_c1_wallpaper_find(uint8_t *w, const uint8_t *rom);
void mg_c1_text_colors(uint8_t *w, const uint8_t *rom);
void mg_c1_text_colors_clear(uint8_t *w);
void mg_c1_menu_art_send(uint8_t *w, const uint8_t *rom);
void mg_c1_text_colors_fade(uint8_t *w, const uint8_t *rom);
/* ---- fim ---- */
#ifdef __cplusplus
}
#endif
#endif

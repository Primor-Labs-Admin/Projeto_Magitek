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
/* ---- fim ---- */
#ifdef __cplusplus
}
#endif
#endif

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
void mg_c0_chests_clear(uint8_t *w);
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
void mg_c0_set_module_hook(MgC0Module call, void *user);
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
/* ---- fim ---- */
#ifdef __cplusplus
}
#endif
#endif

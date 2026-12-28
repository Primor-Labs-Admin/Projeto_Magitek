#ifndef MAGITEK_EE_H
#define MAGITEK_EE_H
/* Mapa-mundi do FF6 (FF3 USA 1.0) em C, a partir das rotinas do banco EE: a nave, o chocobo,
 * o andar a pe, o canal submarino e as cenas vistas do alto. `w` e a memoria de trabalho
 * (128 KiB) e `rom` o cartucho sem cabecalho (3 MiB). Nenhum dado do jogo fica aqui. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ---- magitek_ee.c ---- */
void mg_ee_tilts_build(uint8_t *w);
void mg_ee_sky_colors(void);
void mg_ee_sky_clear(void);
void mg_ee_lines_flying(uint8_t *w);
void mg_ee_lines_walking(uint8_t *w);
void mg_ee_lines_glow(uint8_t *w);
void mg_ee_mosaic_step(uint8_t *w);
void mg_ee_move(uint8_t *w, const uint8_t *rom);
void mg_ee_ground_edges(uint8_t *w);
void mg_ee_ground_edges_small(uint8_t *w);
void mg_ee_ground_all(uint8_t *w);
void mg_ee_ground_all_small(uint8_t *w);
void mg_ee_horizon_lines(uint8_t *w);
void mg_ee_haze(uint8_t *w);
void mg_ee_sky_edge(uint8_t *w);
void mg_ee_view_turned(uint8_t *w, const uint8_t *rom);
void mg_ee_view_straight(uint8_t *w, const uint8_t *rom);
void mg_ee_ground_art(uint8_t *w);
/* ---- magitek_eeb.c ---- */
void mg_ee_haze_start(uint8_t *w);
void mg_ee_pieces_hide(uint8_t *w);
void mg_ee_sizes_flying(uint8_t *w);
void mg_ee_sizes_trench(uint8_t *w);
void mg_ee_sizes_walking(uint8_t *w);
void mg_ee_pieces_hide_rest(uint8_t *w);
void mg_ee_things_clear(uint8_t *w);
void mg_ee_minimap_show(uint8_t *w);
void mg_ee_minimap_hide(uint8_t *w);
void mg_ee_minimap_dot(uint8_t *w);
void mg_ee_minimap_dot_hide(uint8_t *w);
void mg_ee_things_draw(uint8_t *w);
void mg_ee_things_draw_clipped(uint8_t *w);
void mg_ee_shapes_load(uint8_t *w, const uint8_t *rom);
void mg_ee_task_airship(uint8_t *w, const uint8_t *rom);
void mg_ee_task_chocobo(uint8_t *w);
void mg_ee_person_pose(uint8_t *w, const uint8_t *rom);
void mg_ee_person_draw(uint8_t *w, const uint8_t *rom);
void mg_ee_task_walker(uint8_t *w, const uint8_t *rom);
void mg_ee_task_arrow(uint8_t *w);
void mg_ee_task_swimmer(uint8_t *w, const uint8_t *rom);
void mg_ee_task_landing(uint8_t *w);
void mg_ee_task_descend(uint8_t *w);
void mg_ee_task_ascend(uint8_t *w);
void mg_ee_task_takeoff(uint8_t *w);
void mg_ee_task_jump(uint8_t *w, const uint8_t *rom);
void mg_ee_task_nobody(uint8_t *w);
void mg_ee_task_falcon(uint8_t *w);
void mg_ee_task_falcon_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_smoking_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_smoking(uint8_t *w, const uint8_t *rom);
void mg_ee_task_leaving(uint8_t *w, const uint8_t *rom);
void mg_ee_task_storm_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_storm(uint8_t *w, const uint8_t *rom);
void mg_ee_task_esper(uint8_t *w, const uint8_t *rom);
void mg_ee_task_esper_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_fumes_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_fumes(uint8_t *w, const uint8_t *rom);
void mg_ee_task_falling_start(uint8_t *w, const uint8_t *rom);
void mg_ee_task_falling(uint8_t *w, const uint8_t *rom);
void mg_ee_tasks(uint8_t *w, const uint8_t *rom);
/* ---- magitek_eec.c ---- */
void mg_ee_script_start(uint8_t *w, const uint8_t *rom, unsigned at);
void mg_ee_ship_script(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_ground_near(uint8_t *w, const uint8_t *rom, uint16_t dx, uint16_t dy);
void mg_ee_walk_script(uint8_t *w, const uint8_t *rom);
void mg_ee_land(uint8_t *w, const uint8_t *rom);
void mg_ee_ride_controls(uint8_t *w, const uint8_t *rom);
void mg_ee_ride_script_controls(uint8_t *w);
unsigned mg_ee_ground_ahead(uint8_t *w, const uint8_t *rom);
void mg_ee_step_back(uint8_t *w);
void mg_ee_slide(uint8_t *w, const uint8_t *rom);
void mg_ee_ride_frame(uint8_t *w, const uint8_t *rom);
void mg_ee_settle_height(uint8_t *w);
void mg_ee_settle_heading(uint8_t *w);
void mg_ee_count_step(uint8_t *w);
void mg_ee_doors(uint8_t *w, const uint8_t *rom);
void mg_ee_triggers(uint8_t *w, const uint8_t *rom);
void mg_ee_walk_controls(uint8_t *w, const uint8_t *rom);
void mg_ee_walk_frame(uint8_t *w, const uint8_t *rom);
/* ---- magitek_eed.c ---- */
void mg_ee_colors_fetch(const uint8_t *w);
void mg_ee_send_sky(void);
void mg_ee_send_sky_map(void);
void mg_ee_send_pieces(void);
void mg_ee_send_plain(uint8_t *w);
void mg_ee_send_trench_lines(const uint8_t *w);
void mg_ee_water_start(uint8_t *w);
void mg_ee_water(uint8_t *w);
void mg_ee_video_flying(uint8_t *w, const uint8_t *rom);
void mg_ee_video_walking(uint8_t *w, const uint8_t *rom);
void mg_ee_video_opening(uint8_t *w);
void mg_ee_video_trench(uint8_t *w);
void mg_ee_line_flying(void);
void mg_ee_line_riding(uint8_t line);
void mg_ee_line_ending(void);
void mg_ee_line_trench(uint8_t *w);
void mg_ee_wait(uint8_t *w, const uint8_t *rom);
void mg_ee_wait_resume(uint8_t *w, const uint8_t *rom);
void mg_ee_wait_frames(uint8_t *w, const uint8_t *rom, unsigned n);
void mg_ee_wait_trench(uint8_t *w, const uint8_t *rom, unsigned n);
void mg_ee_unpack(uint8_t *w, const uint8_t *rom);
void mg_ee_unpack_to(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to);
void mg_ee_unpack_at(uint8_t *w, const uint8_t *rom, unsigned from, unsigned to);
void mg_ee_trench_art(uint8_t *w, const uint8_t *rom);
void mg_ee_trench_draw(uint8_t *w);
void mg_ee_field_keep(uint8_t *w);
void mg_ee_field_restore(uint8_t *w);
void mg_ee_page_save(uint8_t *w);
void mg_ee_page_restore(uint8_t *w);
void mg_ee_battle(uint8_t *w, const uint8_t *rom);
void mg_ee_console_setup(uint8_t *w);
void mg_ee_sea_colors(uint8_t *w);
void mg_ee_map_changes(uint8_t *w, const uint8_t *rom);
void mg_ee_load_ship(uint8_t *w, const uint8_t *rom);
void mg_ee_load_chocobo(uint8_t *w, const uint8_t *rom);
void mg_ee_load_walking(uint8_t *w, const uint8_t *rom);
void mg_ee_load_trench(uint8_t *w, const uint8_t *rom);
void mg_ee_load_undersea(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_ruined_sky(uint8_t *w, const uint8_t *rom);
void mg_ee_opening(uint8_t *w, const uint8_t *rom);
void mg_ee_load_again(uint8_t *w, const uint8_t *rom);
void mg_ee_load(uint8_t *w, const uint8_t *rom);
/* ---- magitek_eee.c ---- */
void mg_ee_zoom_out(uint8_t *w, const uint8_t *rom);
void mg_ee_board(uint8_t *w, const uint8_t *rom);
void mg_ee_swing_up(uint8_t *w, const uint8_t *rom);
void mg_ee_swing_down(uint8_t *w, const uint8_t *rom);
void mg_ee_set_down(uint8_t *w, const uint8_t *rom);
void mg_ee_dismount(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_leave_ship(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_leave_walk(uint8_t *w);
unsigned mg_ee_leave_trench(uint8_t *w);
unsigned mg_ee_leave_beaten(uint8_t *w);
void mg_ee_ship_start(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_ship_frame(uint8_t *w, const uint8_t *rom);
void mg_ee_walk_start(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_foot_frame(uint8_t *w, const uint8_t *rom);
void mg_ee_trench_stretch(uint8_t *w, const uint8_t *rom);
void mg_ee_trench_next(uint8_t *w, const uint8_t *rom);
void mg_ee_trench_step(uint8_t *w, const uint8_t *rom);
void mg_ee_trench_start(uint8_t *w);
unsigned mg_ee_trench_frame(uint8_t *w, const uint8_t *rom);
void mg_ee_world(uint8_t *w, const uint8_t *rom);
void mg_ee_world_resume(uint8_t *w, const uint8_t *rom);
void mg_ee_trench(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_glide(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_smoking(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_spin(uint8_t *w, const uint8_t *rom);
void mg_ee_ray(uint8_t *w);
void mg_ee_circle_widths(uint8_t *w);
void mg_ee_circle(uint8_t *w);
void mg_ee_light_start(uint8_t *w, const uint8_t *rom);
unsigned mg_ee_light_sweep(uint8_t *w, const uint8_t *rom);
void mg_ee_light_bursts(uint8_t *w, const uint8_t *rom);
void mg_ee_light_frame(uint8_t *w, const uint8_t *rom);
void mg_ee_light_open(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_light(uint8_t *w, const uint8_t *rom);
void mg_ee_shades_split(uint8_t *w);
void mg_ee_shades_scale(uint8_t *w);
void mg_ee_scene_split(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_chase(uint8_t *w, const uint8_t *rom);
void mg_ee_scene_ending(uint8_t *w, const uint8_t *rom);
/* ---- fim ---- */
#ifdef __cplusplus
}
#endif
#endif

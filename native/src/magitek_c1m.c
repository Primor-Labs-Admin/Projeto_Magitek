/* Batalha na tela (banco C1), decima terceira parte: a animacao de um golpe do comeco ao fim.
 * O golpe espalha ate 85 pecas (uma por alvo, mais as de quem ataca e as duas das
 * camadas de fundo), cada uma com seu roteiro; a cada quadro cada peca le o seu, e a
 * animacao acaba quando nenhuma peca sobra. */
#include <string.h>
#include "magitek_c1.h"
#include "magitek_hw.h"
#include "magitek_c1_piece.h"

#define PIECES 0x550                                                         /* 85 pecas de 16 bytes; as 5 ultimas valem para todos os alvos */
#define SHARED 0x500

static void (*const OWN[0x8d])(uint8_t *, const uint8_t *) = {
    mg_c1_own_end_ally, mg_c1_own_ally_home, mg_c1_own_side_keep, mg_c1_own_side_back, mg_c1_own_angles_random, mg_c1_own_orbit_start, mg_c1_own_spiral_start, mg_c1_own_spiral_center,
    mg_c1_own_along, mg_c1_own_behind, mg_c1_own_orbit_eight, mg_c1_own_orbit_open, mg_c1_own_follow_first, mg_c1_own_far_end, mg_c1_own_foe_place, mg_c1_own_aim_side, mg_c1_own_at_end,
    mg_c1_own_angle_random, mg_c1_own_angle_zero, mg_c1_own_target_imp, mg_c1_own_target_status, mg_c1_own_circle_here, mg_c1_own_keep_zero, mg_c1_own_below_target, mg_c1_own_colors_summon,
    mg_c1_own_rise, mg_c1_own_target_mark, mg_c1_own_jump_alone, mg_c1_own_pause_less, mg_c1_own_drift, mg_c1_own_front_lines_up, mg_c1_own_lines_circle, mg_c1_own_front_lines_fold,
    mg_c1_own_hide_back, mg_c1_own_back_lines_fold, mg_c1_own_back_lines_up, mg_c1_own_front_lines_zero, mg_c1_own_back_lines_zero, mg_c1_own_foes_dark_on, mg_c1_own_foes_dark_wait,
    mg_c1_own_allies_priority, mg_c1_own_foes_dark_kind, mg_c1_own_colors_blow, mg_c1_own_colors_ground, mg_c1_own_colors_menu, mg_c1_own_go_side, mg_c1_own_at, mg_c1_own_aim_near,
    mg_c1_own_colors_actor, mg_c1_own_swing, mg_c1_own_go_flip, mg_c1_own_bands_rainbow, mg_c1_own_colors_allies_copy, mg_c1_own_foes_colors_other, mg_c1_own_foes_colors_same,
    mg_c1_own_bands_none, mg_c1_own_screen_front, mg_c1_own_bands_blue, mg_c1_own_bands_level, mg_c1_own_target_colors, mg_c1_own_target_colors_back, mg_c1_own_chase_start,
    mg_c1_own_lines_kind, mg_c1_own_wait_wall, mg_c1_own_screen_mode, mg_c1_own_turn_add, mg_c1_own_port_turn, mg_c1_own_lines_rise, mg_c1_own_copy_last, mg_c1_own_port_window,
    mg_c1_own_window_kind, mg_c1_own_mosaic, mg_c1_own_foe_gone, mg_c1_own_colors_blow_random, mg_c1_own_allies_present, mg_c1_own_bands_rainbow_other, mg_c1_own_triangle_here,
    mg_c1_own_from_triangle, mg_c1_own_art_first, mg_c1_own_at_actor, mg_c1_own_front_noise, mg_c1_own_flash, mg_c1_own_drift_small, mg_c1_own_target_row_step, mg_c1_own_target_row,
    mg_c1_own_lines_fall, mg_c1_own_back_noise, mg_c1_own_port_window_front, mg_c1_own_circle_kind, mg_c1_own_shutter, mg_c1_own_rain_step, mg_c1_own_rain_start, mg_c1_own_rain_clear,
    mg_c1_own_bob, mg_c1_own_turn_shrink, mg_c1_own_bands_middle, mg_c1_own_actor_status, mg_c1_own_ride_y, mg_c1_own_ride_x, mg_c1_own_swing_small, mg_c1_own_screen_small,
    mg_c1_own_colors_foes_random, mg_c1_own_move_zero, mg_c1_own_colors_summon_other, mg_c1_own_summon, mg_c1_own_below_actor, mg_c1_own_foot_down, mg_c1_own_foot_up, mg_c1_own_map_clear,
    mg_c1_own_ground_hold, mg_c1_own_quake_grow, mg_c1_own_art_send, mg_c1_own_front_lines_flat, mg_c1_own_colors_allies_back, mg_c1_own_skip_side, mg_c1_own_art_ally,
    mg_c1_own_skip_present, mg_c1_own_ride_near, mg_c1_own_lines_fan, mg_c1_own_target_catch, mg_c1_own_target_drop, mg_c1_own_allies_left, mg_c1_own_allies_right, mg_c1_own_sides_swap,
    mg_c1_own_swap_ends, mg_c1_own_skip_last, mg_c1_own_target_flip, mg_c1_own_foes_hide, mg_c1_own_sprites_darker, mg_c1_own_sprites_tone_zero, mg_c1_own_foes_shift, mg_c1_own_foe_up,
    mg_c1_own_foe_back, mg_c1_own_colors_ground_flash, mg_c1_own_sound, mg_c1_own_sound_marked, mg_c1_own_at_target, mg_c1_own_ground_still, mg_c1_own_foe_behind, mg_c1_own_sound_hold,
    mg_c1_own_sound_middle
};
static void (*const SCENE[0x12])(uint8_t *, const uint8_t *) = {
    mg_c1_scene_face, mg_c1_scene_settle, mg_c1_scene_place_keep, mg_c1_scene_place_back, mg_c1_scene_end_kept, mg_c1_scene_end_person, mg_c1_scene_place, mg_c1_scene_pose_walk,
    mg_c1_scene_end_shift, mg_c1_scene_pose_ride, mg_c1_scene_ground, mg_c1_scene_music, mg_c1_scene_person_art, mg_c1_scene_colors, mg_c1_scene_ground_still, mg_c1_scene_escape_no,
    mg_c1_scene_person_mark, mg_c1_scene_magitek
};
static void own_order(uint8_t *w, const uint8_t *rom){ unsigned n = order(w, rom, 0); if(n < 0x8d) OWN[n](w, rom); }
static void scene_order(uint8_t *w, const uint8_t *rom){ unsigned n = order(w, rom, 0); if(n < 0x12) SCENE[n](w, rom); }
static void (*const GENERAL[0x7f])(uint8_t *, const uint8_t *) = {
    own_order, mg_c1_piece_ally_pose, mg_c1_piece_target_pose, mg_c1_piece_move, mg_c1_piece_wait, mg_c1_piece_at_start, mg_c1_piece_move_actor, mg_c1_piece_move_target,
    mg_c1_piece_move_row, mg_c1_piece_loop, mg_c1_piece_loop_end, mg_c1_piece_loop_art, mg_c1_piece_loop_end_art, mg_c1_piece_move_from, mg_c1_piece_hide_from, mg_c1_piece_move_from,
    mg_c1_piece_layer_bits, mg_c1_piece_start_other, mg_c1_piece_along_go, mg_c1_piece_along_at, mg_c1_piece_aim_random, mg_c1_piece_aim, mg_c1_piece_boomerang, mg_c1_piece_boomerang_aim,
    mg_c1_piece_art, mg_c1_piece_priority, mg_c1_piece_flip_target, mg_c1_piece_hide_to, mg_c1_piece_move_to, mg_c1_piece_still, mg_c1_piece_flip_side, mg_c1_piece_loop_targets,
    mg_c1_piece_ally_go, mg_c1_piece_ally_come, mg_c1_piece_flip, mg_c1_piece_colors_up, mg_c1_piece_colors_down, mg_c1_piece_circle_set, mg_c1_piece_circle_move, mg_c1_piece_circle,
    mg_c1_piece_circle_start, mg_c1_piece_circle_move_side, mg_c1_piece_letters_dark, mg_c1_piece_letters_light, mg_c1_piece_waves_set, mg_c1_piece_layers_on, mg_c1_piece_waves,
    mg_c1_piece_ground_dark, mg_c1_piece_ground_light, mg_c1_piece_foes_dark, mg_c1_piece_foes_light, mg_c1_piece_letters_lighter, mg_c1_piece_letters_darker, mg_c1_piece_ground_lighter,
    mg_c1_piece_ground_darker, mg_c1_piece_foes_lighter, mg_c1_piece_foes_darker, mg_c1_piece_sprites_dark, mg_c1_piece_sprites_light, mg_c1_piece_sprites_lighter,
    mg_c1_piece_sprites_darker, mg_c1_piece_map_flip, mg_c1_piece_blend, mg_c1_piece_call, mg_c1_piece_return, mg_c1_piece_along_past, mg_c1_piece_release, mg_c1_piece_circle_end,
    mg_c1_piece_middle, mg_c1_piece_go_count, mg_c1_piece_chase_ally, scene_order, mg_c1_piece_ally_side, mg_c1_piece_sound, mg_c1_piece_ally_shade, mg_c1_piece_trail,
    mg_c1_piece_blow_dark, mg_c1_piece_blow_light, mg_c1_piece_blow_lighter, mg_c1_piece_blow_darker, mg_c1_piece_all_priority, mg_c1_piece_order, mg_c1_piece_end_set,
    mg_c1_piece_circle_ally, mg_c1_piece_lines_shift, mg_c1_piece_foe_flip, mg_c1_piece_quake, mg_c1_piece_sway, mg_c1_piece_ally_orbit, mg_c1_piece_ally_priority, mg_c1_piece_spiral,
    mg_c1_piece_skip_absent, mg_c1_piece_triangle, mg_c1_piece_triangle_set, mg_c1_piece_triangle_start, mg_c1_piece_triangle_end, mg_c1_piece_triangle_move, mg_c1_piece_show_actor,
    mg_c1_piece_foe_jump, mg_c1_piece_foe_back, mg_c1_piece_line, mg_c1_piece_ally_jump, mg_c1_piece_ally_back, mg_c1_piece_line_own, mg_c1_piece_orbit, mg_c1_piece_shake,
    mg_c1_piece_mosaic, mg_c1_piece_go_frame, mg_c1_piece_layer, mg_c1_piece_chase, mg_c1_piece_target_priority, mg_c1_piece_orbit_flat, mg_c1_piece_go_to, mg_c1_piece_show_target,
    mg_c1_piece_aim_back, mg_c1_piece_go_from, mg_c1_piece_hide, mg_c1_piece_loop_alive, mg_c1_piece_triangle_down, mg_c1_piece_wait_line, mg_c1_piece_go_mirror, mg_c1_piece_pose,
    mg_c1_piece_go, mg_c1_piece_allies_dark, mg_c1_piece_allies_light, mg_c1_piece_allies_lighter, mg_c1_piece_allies_darker
};
/* Um comando do roteiro da peca `x`; $5B fica no ultimo byte lido. */
void mg_c1_piece_command(uint8_t *w, const uint8_t *rom, unsigned x, uint8_t what){
    wr16(w + 0x7af6, x);
    skip(w, 1);
    if((what & 0x7f) < 0x7f) GENERAL[what & 0x7f](w, rom);                      /* o 7F da tabela cai no meio de outra rotina e nenhum roteiro usa */
}
static void command_next(uint8_t *w, const uint8_t *rom, unsigned x, unsigned what){ mg_c1_piece_command(w, rom, x, (uint8_t)what); skip(w, 1); }

/* ---- as pecas que sao uma camada inteira ---- */
static void layer_place(uint8_t *w, unsigned x, unsigned what, unsigned at, unsigned base){
    wr16(w + at + 5, (what << 9) + base);
    w[at + 7] = 0x7f;
    wr16(w + at + 8, rd16(w + AT_X + x) + rd16(w + MOVE_X + x));
    wr16(w + at + 10, rd16(w + AT_Y + x) + rd16(w + MOVE_Y + x));
}
/* Quadro da peca que e a camada de tras. Devolve 1 se um comando a tirou da camada: ai ela segue como peca comum. */
unsigned mg_c1_piece_back(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned what;
    while(w[LAYER + x] & 3){
        what = order(w, rom, 0);
        if(what == 0xff){
            w[ACTIVE + x] = 0;
            wr16(w + 0x43f5, 0x100);
            wr16(w + 0x64b4, 0x100);
            return 0;
        }
        if(what & 0x80){ command_next(w, rom, x, what); continue; }
        what = what == 0x1f ? 0xf : (what + w[ART + x]) & 0x7f;
        layer_place(w, x, what, 0x7b15, 0xc400);
        w[0x64de + x] = 0;
        w[0x7b15] = 1;
        return 0;
    }
    return 1;
}
void mg_c1_piece_front(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned what;
    while((what = order(w, rom, 0)) & 0x80){
        if(what == 0xff){ w[ACTIVE + x] = 0; wr16(w + 0x4af5, 0x100); return; }
        command_next(w, rom, x, what);
    }
    layer_place(w, x, (what + w[ART + x]) & 0x7f, 0x7b21, 0xe400);
    w[0x7b21] = 1;
}

/* ---- a animacao ---- */
static void piece_step(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned layer, what;
    if(!w[ACTIVE + x] || (w[0x99] && x < SHARED)) return;
    w[0x7b14]++;
    if(--w[0x6a35 + x]) return;
    w[0x6a35 + x] = w[WAIT + x];
    memmove(w + 0x5b, w + 0x6a31 + x, 3);
    for(;;){
        layer = w[LAYER + x] & 3;
        if(layer) w[0x64de + x] = 0;
        if(layer == 2){
            if(w[0x60ad]) return;
            mg_c1_piece_front(w, rom, x);
            break;
        }
        if(layer){
            if(w[0x60ac]) return;
            if(!mg_c1_piece_back(w, rom, x)) break;
        }
        what = w[0x9b] ? w[0x9b] : order(w, rom, 0);
        if(!w[0x9b] && what == 0xff){ w[ACTIVE + x] = w[0x64de + x] = 0; return; }
        if(!w[0x9b] && what & 0x80){ command_next(w, rom, x, what); continue; }
        w[0x9b] = 0;
        if(what != 0x1f) what = (what + w[ART + x]) & 0x7f;                    /* 1F: quadro vazio */
        w[0x64e3 + x] = (uint8_t)what;
        w[0x64e4 + x] = w[0x6a37 + x];
        wr16(w + 0x64df + x, rd16(w + AT_X + x) + rd16(w + MOVE_X + x));
        wr16(w + 0x64e1 + x, rd16(w + AT_Y + x) + rd16(w + MOVE_Y + x));
        w[0x64e5 + x] = w[FLIP + x];
        w[0x64e6 + x] = (w[LAYER + x] & 0x30) | w[PRIORITY + x];
        w[0x64de + x] = 1;
        break;
    }
    wr16(w + 0x6a31 + x, rd16(w + 0x5b) + 1);
}
void mg_c1_blow_play(uint8_t *w, const uint8_t *rom){
    unsigned i, x;
    memset(w + 0x6095, 0, 0x12);
    mg_c1_order_sort(w);
    w[0xebfa] = w[0x60a7] = w[0x60a8] = 0;
    memset(w + 0x6095, 0, 0x12);
    for(i = 0; i < 4; i++) w[0x616e + i] = w[0x61bc + 32 * i];
    for(i = 0; i < 6; i++) w[0x6172 + i] = w[0x80db + 2 * i];
    memset(w + 0x6085, 0, 0x10);
    do{
        w[0x7b14] = 0;
        for(x = 0; x < PIECES; x += 0x10){ w[0x9b] = 0; piece_step(w, rom, x); }
        mg_c1_frame(w, rom);
        if(!w[0x62d2]) mg_c1_order_sort(w);
    }while(w[0x7b14]);
    wr16(w + 0x10, 0);
    mg_c1_lines_shift_all(w, 0);
    w[0x62d2] = w[0x62af] = 0;
    mg_c1_order_sort(w);
    memset(w + 0x7b15, 0, 24);
    wr16(w + 0x43f5, 0x100);
    wr16(w + 0x64b4, 0x100);
    wr16(w + 0x4af5, 0x100);
    wr16(w + 0x64b6, 0);
    wr16(w + 0x4af7, 0);
}

/* ---- de onde sai e aonde chega cada peca ---- */
/* O segundo byte do desenho, em $22, diz que parte do corpo vale: `who` em pe, no centro, ao lado... */
static void point_of(uint8_t *w, const uint8_t *rom, unsigned x, unsigned who, int end){
    unsigned kind = rom[((w[0x24] << 16 | rd16(w + 0x22)) + 1) & 0x3fffff] >> 5, y, wide, at_x, at_y, lift;
    int away = 0, side;
    lift = w[0x64ba] ? 0xfff4 : 0;
    wr16(w + 0x18, lift);
    w[0x14] = (uint8_t)end;
    w[0xecb1] = (uint8_t)who;
    side = !(w[0x7b10 + (w[0x10] & 3)] & 1);
    if(who & 0x80){
        y = foe_of(who & 0x7f);
        at_x = rd16(w + 0x800f + y);
        at_y = rd16(w + 0x801b + y);
        switch(kind){
        case 0: wr16(w + 0x16, w[0x6a30 + x] << 3 & 0xff); at_y = rd16(w + 0x8027 + y) + 8 - rd16(w + 0x16); break;
        case 2: at_y = rd16(w + 0x80cf + y); break;
        case 4: case 6:
            wide = w[0x812f + y] << 2 & 0xff;
            wide = kind == 4 ? (wide + 0x10) & 0xff : wide + 0x20;
            at_x = side ? at_x + wide : at_x - wide;
            at_y = rd16(w + 0x8027 + y);
            break;
        case 5: at_x = rd16(w + 0x7b22); at_y = rd16(w + 0x7b24); break;
        }
    }else{
        y = who << 1 & 0xff;
        at_x = rd16(w + 0x8033 + y);
        at_y = rd16(w + 0x8043 + y);
        switch(kind){
        case 0: case 2:
            wr16(w + 0x16, kind ? 0x10 : w[0x6a30 + x] << 3 & 0xff);
            at_y += 8 - rd16(w + 0x16) + lift;
            break;
        case 1: at_y = rd16(w + 0x803b + y) + lift; break;
        case 7: at_x -= 8; at_y = rd16(w + 0x803b + y) + lift - 8; break;
        case 5: if(end){ at_x = rd16(w + 0x7b22); at_y = rd16(w + 0x7b24); break; }
        /* fallthrough */
        default:
            if(end && (kind == 4 || kind == 6)) away = side ? 0x18 : -0x18;
            wr16(w + 0xecb1, (unsigned)away);
            at_x = (at_x + (unsigned)away) & 0xffff;
            if(at_x & 0x8000) at_x = 0; else if(at_x > 0xfc) at_x = 0xfc;
            at_y += lift;
        }
    }
    wr16(w + 0x14, at_x);
    wr16(w + 0x16, at_y);
}
void mg_c1_point_end(uint8_t *w, const uint8_t *rom, unsigned x){ point_of(w, rom, x, w[0x12], 1); }
void mg_c1_point_start(uint8_t *w, const uint8_t *rom, unsigned x){ point_of(w, rom, x, w[0x10], 0); }

/* ---- montagem das pecas ---- */
void mg_c1_piece_clear(uint8_t *w){
    unsigned x = rd16(w + 0x7af6);
    memset(w + ACTIVE + x, 0, 0x10);
    memset(w + START_X + x, 0, 0x10);
    memset(w + MOVE_X + x, 0, 0x10);
    memset(w + 0x64de + x, 0, 0x10);
}
/* O resto da peca `x`, ja limpa: roteiro no endereco `at` do banco $26, de quem ($10) para quem ($12). */
static void piece_fill(uint8_t *w, const uint8_t *rom, unsigned x, unsigned at){
    unsigned y, flip;
    wr16(w + 0x22, at);
    wr16(w + 0x6a31 + x, at + 2);
    w[MOVE_X + 6 + x] = w[0x607e] & 1;
    w[PRIORITY + x] = 6;
    w[0x24] = w[0x6a33 + x] = w[0x26];
    w[WAIT + x] = (uint8_t)((rom[(w[0x26] & 0x3f) << 16 | at] >> 4) + 1);
    w[0x6a35 + x] = w[0x1c];
    w[0x1c] = (uint8_t)(w[0x1c] + w[0x60a9]);
    w[FRAME + x] = 0;
    w[0x6a37 + x] = 0x40;
    w[FROM + x] = w[0x10];
    w[TO + x] = w[0x12];
    mg_c1_point_end(w, rom, x);
    memmove(w + END_X + x, w + 0x14, 4);
    memmove(w + AT_X + x, w + 0x14, 4);
    mg_c1_point_start(w, rom, x);
    memmove(w + START_X + x, w + 0x14, 4);
    w[LAYER + x] = 0x30;
    mg_c1_actor_find(w);
    if(w[0x10] & 0x80){ y = foe_of(w[0x10] & 0xf); flip = w[0x80f3 + y] ^ w[0x617e + y] ^ 1; }
    else flip = w[0x7b10 + w[0x10]];
    w[FLIP + x] = flip << 6 & 0x40;
    if(w[0x12] & 0x80){ y = foe_of(w[0x12] & 0x7f); w[WIDE + x] = w[0x812f + y]; w[TALL + x] = w[0x8130 + y]; }
    else{ w[WIDE + x] = 2; w[TALL + x] = 3; }
    w[ART_WAIT + x] = 1;
    w[ACTIVE + x] = w[0x1a];
}
/* A peca 7AF6 com o desenho $22 e o roteiro de numero $24. */
void mg_c1_piece_build(uint8_t *w, const uint8_t *rom){
    unsigned x = rd16(w + 0x7af6), art = rd16(w + 0x22), script = rd16(w + 0x24);
    w[0x26] = 0xd0;
    mg_c1_piece_clear(w);
    wr16(w + 0x6a2f + x, art);
    piece_fill(w, rom, x, rd16(rom + 0x11ead8 + (script << 1 & 0xffff)));      /* roteiro: dois bytes de cabecalho e os comandos */
    wr16(w + 0x24, script);
    wr16(w + 0x22, art);
}
/* Uma peca avulsa em `x`: desenho $22 e o roteiro no endereco $24 do banco $26. */
void mg_c1_piece_alone(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned art = rd16(w + 0x22), at = rd16(w + 0x24);
    wr16(w + 0x7af6, x);
    w[0x607e] = w[0x607f] = 0xff;
    w[0x6082] = w[0x6083] = 0;
    w[0x12] = w[0x613f];
    w[0x60a9] = 0;
    w[0x1a] = w[0x1c] = 1;
    mg_c1_piece_clear(w);
    wr16(w + 0x6a2f + x, art);
    piece_fill(w, rom, x, at);
    wr16(w + 0x24, at);
    wr16(w + 0x22, art);
}
static void piece_one(uint8_t *w, const uint8_t *rom, unsigned x){
    wr16(w + 0x7af6, x);
    w[0x6084] = (uint8_t)(w[0x6084] + 8);
    w[0x10] = w[0x6140];
    w[0x12] = w[0x613f] < 4 || w[0x62d1] ? w[0x613f] : w[0x613f] | 0x80;
    w[0x1a] = 1;
    mg_c1_piece_build(w, rom);
}
/* As pecas contra o alvo 613F: uma, ou tres nos golpes 02 e 05. */
void mg_c1_pieces_target(uint8_t *w, const uint8_t *rom, unsigned x){
    unsigned kind = w[0x627d] & 0x7f;
    w[0x60a9] = w[0x6280];
    piece_one(w, rom, x);
    if(kind != 2 && kind != 5) return;
    piece_one(w, rom, x + 0x40);
    piece_one(w, rom, x + 0x50);
    wr16(w + 0x7af6, x);
}
/* A peca que acompanha quem ataca. */
void mg_c1_piece_actor(uint8_t *w, const uint8_t *rom, unsigned x){
    wr16(w + 0x7af6, x + (w[0x627d] == 0x18 ? 0x60 : 0x10));
    w[0x607e] = w[0x607f] = 0xff;
    w[0x12] = w[0x613f];
    w[0x60a9] = 8;
    w[0x1a] = 3;
    mg_c1_piece_build(w, rom);
}
static void piece_shared(uint8_t *w, const uint8_t *rom, unsigned x, unsigned art, unsigned script){
    w[0x613f] = w[0x12];
    w[0x1c] = 1;
    wr16(w + 0x22, art);
    wr16(w + 0x24, script);
    mg_c1_pieces_target(w, rom, x);
}
/* As pecas que sao a camada de tras e a da frente, quando o golpe tem. */
void mg_c1_pieces_layers(uint8_t *w, const uint8_t *rom){
    unsigned i;
    for(i = 0; i < 2; i++){
        if(w[0x6276 + 2 * i] & 0x80) continue;
        mg_c1_target_now(w);
        piece_shared(w, rom, SHARED + 0x10 * i, rd16(w + 0x7b31 + 2 * i), rd16(w + 0x6275 + 2 * i));
        w[LAYER + SHARED + 0x10 * i] |= i + 1;
    }
}

/* ---- a tela do golpe ---- */
static void layers_reset(uint8_t *w){ wr16(w + 0x64b4, 0); wr16(w + 0x64b6, 0); }
static void layers_zero(uint8_t *w){ layers_reset(w); wr16(w + 0x4af5, 0); wr16(w + 0x4af7, 0); }
void mg_c1_blow_screen(uint8_t *w, const uint8_t *rom){
    uint8_t which = w[0x627d];
    if(which & 0x80){                                                       /* o golpe quer os inimigos na outra camada */
        mg_c1_figures_front(w);
        w[0x7b67] = 0;
        w[0x896f] = (w[0x896f] & 0xef) | 0x40;
        w[0x60ab] = 0xff;
        mg_c1_map_other_clear(w, rom, 0xc00);
        mg_c1_frame(w, rom);
        w[0x8971] = 0xc;
        mg_c1_foe_map_empty(w, rom);
        mg_c1_foe_map_send_other(w, rom);
        layers_zero(w);
        mg_c1_frame(w, rom);
        mg_c1_foes_draw_all(w, rom);
        mg_c1_foe_map_send(w, rom);
        w[0x7b67] = w[0x7b0e] = w[0x7b0f] = 1;
    }else{
        mg_c1_blow_colors_ground(w, rom, w[0x6167]);
        mg_c1_foe_map_empty(w, rom);
        mg_c1_foe_map_blank(w);
        mg_c1_foe_map_send_other(w, rom);
        layers_zero(w);
        w[0x896f] |= 0x50;
        mg_c1_figures_below_target(w);
    }
    mg_c1_start(w, rom, which & 0x7f);
}
/* Depois do preparo: sem golpe que acerte, some a parte que mostra o acerto. */
void mg_c1_pieces_trim(uint8_t *w){
    unsigned x, i, part = rd16(w + 0x78), kept, bit, a, b, c;
    mg_c1_actor_find(w);
    if(w[0xe9ee]) return;
    kept = rd16(w + 0x6082);
    for(i = 0; i < 4; i++) w[0x62a5 + i] = w[(part + 10 + i) & 0xffff];
    wr16(w + 0x16, ~kept);
    wr16(w + 0x14, ~rd16(w + 0x6080));
    wr16(w + 0x2a, rd16(w + 0x607e) & rd16(w + 0x14) & rd16(w + 0x16));
    if(!rd16(w + 0x2a)){
        if(rd16(w + 0x6080) | rd16(w + 0x6082) | rd16(w + 0x607e)){
            for(i = 0; i < 5; i++) w[ACTIVE + SHARED + 0x10 * i] = 0;
            w[0x99] = w[0x60ad] = w[0x60ac] = 0;
        }
        for(i = 0; i < 5; i++) w[SIDE + SHARED + 0x10 * i] |= 0x80;
    }
    a = rd16(w + 0x6082); b = rd16(w + 0x607e); c = rd16(w + 0x6080);
    for(x = 0; x < SHARED; x += 0x80){
        if((a | c) & 1) for(i = 1; i < 8; i++) w[ACTIVE + 0x10 * i + x] &= 2;
        else if(!(b & 1)){ for(i = 0; i < 8; i++) w[SIDE + 0x10 * i + x] |= 0x80; w[0x18] = 0; }
        bit = a & 1; a >>= 1;
        c = c >> 1 | (b & 1) << 15;
        b = b >> 1 | bit << 15;
    }
    wr16(w + 0x607e, b);
    wr16(w + 0x6080, c);
    wr16(w + 0x6082, kept);
}

/* ---- golpe comum ---- */
static unsigned part_who(const uint8_t *w, unsigned y){                       /* aliados no byte y, inimigos no seguinte, numa mascara so */
    unsigned part = rd16(w + 0x78);
    return (w[(part + y) & 0xffff] & 0xf) | w[(part + y + 1) & 0xffff] << 4;
}
static int blow_quiet(const uint8_t *w){ return !(rd16(w + 0x6080) | rd16(w + 0x6082)) && w[0x6274] & 0x80; }
static unsigned row_of(const uint8_t *rom, unsigned who){ return rd16(rom + C2(0xce8b) + 2 * (who & 0xf)); }
void mg_c1_blow_build(uint8_t *w, const uint8_t *rom){
    unsigned i, who, art, script, hit, kept, missed, carry, v, bits;
    wr16(w + 0x12, part_who(w, 2));
    w[0x62af] = w[(rd16(w + 0x78) + 5) & 0xffff];
    hit = part_who(w, 4);
    missed = part_who(w, 6);
    if(w[0x62c0]){ missed = 0; hit = 0xffff; }
    wr16(w + 0x607e, hit);
    wr16(w + 0x6080, missed);
    mg_c1_actor_find(w);
    w[0x6140] = w[0x10];
    w[0x890b] = 0;
    w[0x1c] = w[0x6084] = 1;
    if(!blow_quiet(w)) do{
        who = w[0x890b];
        w[0x613f] = (uint8_t)who;
        carry = 0;
        v = 0;
        if(!w[0x62c0]){
            carry = who >= 4;
            if(who < 4){ v = w[(rd16(w + 0x78) + 10 + who) & 0xffff]; carry = v >= 3; }
        }
        if(v == 3){ art = 0x101; script = 0x63; }
        else if(w[0x6080] & 1){ art = 0x202; script = 0x42; }                   /* errou */
        else if(w[0x12] & 1){ art = rd16(w + 0x7b35); script = rd16(w + 0x6273); }
        else art = script = 0xffffff;
        if(script != 0xffffff){
            wr16(w + 0x22, art);
            wr16(w + 0x24, script);
            kept = rd16(w + 0x12);
            mg_c1_pieces_target(w, rom, row_of(rom, who));
            wr16(w + 0x12, kept);
            carry = 0;
        }
        bits = rd16(w + 0x12);
        wr16(w + 0x12, bits >> 1 | carry << 15);
        kept = rd16(w + 0x607e);
        wr16(w + 0x607e, kept >> 1 | (bits & 1) << 15);
        wr16(w + 0x6080, rd16(w + 0x6080) >> 1 | (kept & 1) << 15);
    }while(++w[0x890b] != 10);
    mg_c1_pieces_layers(w, rom);
    script = rd16(w + 0x627e);
    if(script & 0x8000 && script != 0xffff){                                  /* uma peca so, comum a todos */
        mg_c1_actor_find(w);
        mg_c1_target_now(w);
        piece_shared(w, rom, SHARED + 0x20, rd16(w + 0x7b37), script & 0x7fff);
    }else if(script != 0xffff){
        w[0x1c] = 1;
        wr16(w + 0x22, rd16(w + 0x7b37));
        wr16(w + 0x24, script);
        mg_c1_actor_find(w);
        who = row_of(rom, w[0x10]);
        i = (w[0x627d] & 0x7f) == 0x12 ? 3 : (w[0x627d] & 0x7f) == 0x11 ? 6 : 1;
        for(; i; i--, who += 0x10){
            mg_c1_target_now(w);
            w[0x613f] = w[0x12];
            mg_c1_piece_actor(w, rom, who);
        }
    }
    v = (rd16(w + 0x78) + 6) & 0xffff;
    w[0x6080] = (uint8_t)(w[v] << 4);
    w[0x6081] = w[(v + 1) & 0xffff];
    wr16(w + 0x607e, hit);
    w[0xe9ee] = 0;
    mg_c1_blow_screen(w, rom);
    wr16(w + 0x607e, hit);
    wr16(w + 0x6080, missed);
    mg_c1_pieces_trim(w);
    mg_c1_colors_save(w);
}

/* ---- depois do golpe ---- */
void mg_c1_waves_slope(uint8_t *w){
    unsigned x;
    for(x = 0; x < 0x40; x += 4){ memmove(w + 0x63b0 + x, w + 0x28, 2); wr16(w + 0x63f0 + x, ~rd16(w + 0x28)); }
}
void mg_c1_foe_colors_fade(uint8_t *w){
    unsigned i;
    wr16(w + 0x14, 0xe1);
    wr16(w + 0x16, 0xe1);
    wr16(w + 0x18, 0xe1);
    mg_c1_dark_setup(w);
    for(i = 0; i < 0x20; i += 2) wr16(w + 0x7e60 + i, mg_c1_dark_color(w, rd16(w + 0x7e60 + i)));
}
/* Os inimigos atingidos se desmancham em ondas, um de cada vez. */
void mg_c1_foes_dissolve(uint8_t *w, const uint8_t *rom){
    unsigned mask;
    mg_c1_start(w, rom, 9);
    w[0x800c] = 6;
    w[0x607f] = w[(rd16(w + 0x78) + 5) & 0xffff];
    w[0x607e] = 0;
    w[0x7b67] = 0;
    mg_c1_frame(w, rom);
    do{
        mg_c1_frame(w, rom);
        mask = w[0x607f] & mg_c1_bit(rom, w[0x607e]);
        if(!mask) continue;
        mg_c1_foes_draw_only(w, rom, (uint8_t)mask);
        mg_c1_actor_front(w);
        mg_c1_foe_map_send(w, rom);
        mg_c1_frame(w, rom);
        w[0x60ab] = (uint8_t)~mask;
        w[0x5f6d] = 0;
        w[0x10] = 0x80;
        mg_c1_sound_ask(w, 0xbe);
        do{
            mg_c1_frame(w, rom);
            wr16(w + 0x24, 0x10);
            mg_c1_polar(w, rom, w[0x5f6d]);
            mg_c1_waves_slope(w);
            mg_c1_foe_colors_fade(w);
            w[0x5f6d] += 2;
        }while(w[0x5f6d] != 0x40);
        wr16(w + 0x28, 0);
        mg_c1_waves_slope(w);
        w[0x201e] &= w[0x61ab] & w[0x60ab];
        mg_c1_foe_map_empty(w, rom);
    }while(++w[0x607e] != 6);
    mg_c1_frame(w, rom);
    mg_c1_foe_map_empty(w, rom);
    wr16(w + 0x10, 0);
    layers_reset(w);
    mg_c1_lines_shift_all(w, 0);
    w[0x800c] = 3;
}
/* A tela volta ao que era antes do golpe. */
void mg_c1_blow_finish(uint8_t *w, const uint8_t *rom){
    w[0x60ab] = 0xff;
    mg_c1_figures_front(w);
    w[0x7b67] = 0;
    mg_c1_frame(w, rom);
    mg_c1_foe_map_empty(w, rom);
    mg_c1_foe_map_blank(w);
    mg_c1_foe_map_send_other(w, rom);
    layers_reset(w);
    w[0x898d] = 0x17;
    w[0x896f] = (w[0x896f] & 0xaf) | 8;
    mg_c1_frame(w, rom);
    wr16(w + 0x10, 0);
    layers_zero(w);
    mg_c1_lines_shift_all(w, 0);
    mg_hw_out(0x2123, 0x33);
    mg_hw_out(0x2124, 0x33);
    w[0x961b] = 0;
    mg_c1_cut_open(w);
    w[0x60ab] = 0xff;
    if(w[0x627d] == 0x6b || w[0x627d] == 0x45 || w[0x627d] == 0x0b) mg_c1_foes_dissolve(w, rom);
    w[0x898d] = 0x17;
}
/* Um golpe inteiro, ja escolhido. */
void mg_c1_blow(uint8_t *w, const uint8_t *rom){
    mg_c1_blow_build(w, rom);
    mg_c1_blow_play(w, rom);
    mg_c1_foes_colors_back(w);
    mg_c1_blow_finish(w, rom);
}

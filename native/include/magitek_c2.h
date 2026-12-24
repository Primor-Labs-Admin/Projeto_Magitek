#ifndef MAGITEK_C2_H
#define MAGITEK_C2_H
/* Rotinas de batalha do banco C2 (FF3 USA 1.0) reescritas em C a partir do
 * codigo de maquina da ROM. `w` e a WRAM inteira (128 KiB); `rom` e a ROM de
 * 3 MiB sem cabecalho. Atores sao indices pares 0..18 (0..6 grupo, 8..18
 * inimigos). As areas de rascunho da pagina zero ($E8-$FF) sao gravadas como
 * no original, porque rotinas seguintes as leem.
 * Cada funcao e comparada com a original por tests/test_descomp_c2.py. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* aritmetica */
uint16_t mg_c2_mul8(uint16_t ab);                                   /* C2:4781 */
uint16_t mg_c2_div(uint16_t n, uint8_t d, uint8_t *remainder);      /* C2:4792 */
uint16_t mg_c2_mul24(uint8_t *w, uint16_t a);                       /* C2:47B7 */
uint8_t  mg_c2_add_half(uint8_t a);                                 /* C2:47D6 */
uint16_t mg_c2_shift_product(uint8_t *w, uint8_t n);                /* C2:0DD1 */
uint16_t mg_c2_ratio16(uint8_t *w, uint16_t a);                     /* C2:0DCB */
uint8_t  mg_c2_bit_index(uint8_t a);                                /* C2:51F0 */
uint8_t  mg_c2_mask_to_actor(const uint8_t *w, uint16_t mask);      /* C2:51F9 */
uint8_t  mg_c2_count_bits(uint16_t a);                              /* C2:520E */
uint8_t  mg_c2_bit_position(uint8_t n, unsigned high, uint8_t *byte_index); /* C2:5217 */
uint8_t  mg_c2_bit_from_index(uint8_t x);                           /* C2:1D2D, C2:1E57 */
/* sorteio */
uint8_t  mg_c2_rand(uint8_t *w, const uint8_t *rom);                /* C2:4B5A */
uint8_t  mg_c2_rand_below(uint8_t *w, const uint8_t *rom, uint8_t n); /* C2:4B65 */
unsigned mg_c2_rand_bit0(uint8_t *w, const uint8_t *rom);           /* C2:4B53 */
uint16_t mg_c2_rand_target(uint8_t *w, const uint8_t *rom, uint16_t mask); /* C2:522A */
uint8_t  mg_c2_rand_weighted(uint8_t *w, const uint8_t *rom, uint8_t mask, uint8_t row); /* C2:5247 */
uint8_t  mg_c2_rand_esper(uint8_t *w, const uint8_t *rom);          /* C2:37DC */
/* marcas e contadores de atores */
void mg_c2_flag0_clear(uint8_t *w, uint8_t x, uint8_t keep);        /* C2:0792 */
void mg_c2_flag0_set(uint8_t *w, uint8_t x, uint8_t bits);          /* C2:11B4, C2:4656 */
void mg_c2_flag1_clear(uint8_t *w, uint8_t x, uint8_t keep);        /* C2:0A43 */
void mg_c2_flag1_set(uint8_t *w, uint8_t x, uint8_t bits);          /* C2:5BAB */
void mg_c2_defend_clear(uint8_t *w, uint8_t x);                     /* C2:0A41 */
void mg_c2_char_flag_set(uint8_t *w, uint8_t y, uint8_t bits);      /* C2:464C */
void mg_c2_status1_set(uint8_t *w, uint8_t y, uint8_t bits);        /* C2:0E32 */
void mg_c2_mark_monster_gone(uint8_t *w, uint8_t y);                /* C2:469C */
void mg_c2_mark_dead(uint8_t *w, uint8_t y);                        /* C2:46A9 */
void mg_c2_clear_party_slot(uint8_t *w, uint8_t x);                 /* C2:47E3 */
void mg_c2_condemn_start(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:09B4 */
void mg_c2_condemn_stop(uint8_t *w, uint8_t x);                     /* C2:09CE */
void mg_c2_speed_rates(uint8_t *w, uint8_t x);                      /* C2:09D2 */
void mg_c2_morph_save(uint8_t *w);                                  /* C2:0B36 */
void mg_c2_revive_status(uint8_t *w, uint8_t x);                    /* C2:0728 */
void mg_c2_seize_update(uint8_t *w, uint8_t x);                     /* C2:0783 */
void mg_c2_control_release(uint8_t *w, uint8_t x, uint8_t y);       /* C2:075B */
void mg_c2_control_release_all(uint8_t *w, uint8_t x);              /* C2:0739 */
void mg_c2_love_release(uint8_t *w, uint8_t x, uint8_t y);          /* C2:082D */
void mg_c2_charm_release(uint8_t *w, uint8_t x, uint8_t y);         /* C2:0836 */
void mg_c2_last_attacker_set(uint8_t *w, uint8_t x, uint8_t y, unsigned carry); /* C2:362F */
void mg_c2_last_attacker_pick(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y); /* C2:361B */
void mg_c2_record_attack(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y); /* C2:35E3 */
void mg_c2_air_anchor(uint8_t *w, uint8_t x);                       /* C2:3838 */
void mg_c2_kill_actor(uint8_t *w, uint8_t x, uint8_t y, unsigned carry);     /* C2:3852 */
void mg_c2_kill_and_hide(uint8_t *w, uint8_t x, uint8_t y, unsigned carry);  /* C2:384A */
void mg_c2_no_damage(uint8_t *w);                                   /* C2:385E */
void mg_c2_sync_targets(uint8_t *w);                                /* C2:3865 */
/* estados */
void mg_c2_status_merge(uint8_t *w);                                /* C2:447F */
void mg_c2_status_plan(uint8_t *w);                                 /* C2:4490 */
void mg_c2_status_reset(uint8_t *w, uint8_t y);                     /* C2:44FF */
/* filas de acoes */
uint8_t mg_c2_node_alloc(uint8_t *w);                               /* C2:4E54 */
void mg_c2_queue_prepare(uint8_t *w, uint8_t x);                    /* C2:4E66 */
void mg_c2_queue_execute(uint8_t *w, uint8_t x);                    /* C2:4E77 */
void mg_c2_queue_retaliate(uint8_t *w, uint8_t x);                  /* C2:4E84 */
void mg_c2_action_immediate(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t x); /* C2:4E91 */
void mg_c2_action_default(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:4EAD */
void mg_c2_action_retaliate(uint8_t *w, const uint8_t *rom, uint8_t x); /* C2:4EB2 */
void mg_c2_action_normal(uint8_t *w, const uint8_t *rom, uint8_t x);    /* C2:4ECB */
uint8_t mg_c2_action_mp_cost(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:4F08 */
void mg_c2_action_remove(uint8_t *w, uint8_t x);                    /* C2:0301 */
void mg_c2_action_remove_all(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:0A0F */
void mg_c2_near_fatal(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:0A4A */
void mg_c2_veldt_reset(uint8_t *w, const uint8_t *rom);             /* C2:0A91 */
/* comandos graficos */
void mg_c2_gfx_params(uint8_t *w);                                  /* C2:35D4 */
void mg_c2_gfx_push(uint8_t *w);                                    /* C2:629E */
void mg_c2_gfx_append(uint8_t *w);                                  /* C2:35AD */
void mg_c2_gfx_replace(uint8_t *w);                                 /* C2:35BE */
void mg_c2_gfx_replace_params(uint8_t *w);                          /* C2:35BB */
/* propriedades */
uint16_t mg_c2_item_offset(uint8_t item);                           /* C2:2B63 */
uint8_t  mg_c2_character_id(const uint8_t *w, uint8_t slot);        /* C2:30DC */
uint16_t mg_c2_max_points(uint8_t *w, uint16_t packed);             /* C2:283C */
uint8_t  mg_c2_evade_convert(uint8_t a);                            /* C2:2861 */
void mg_c2_attack_load(uint8_t *w, const uint8_t *rom, uint8_t attack); /* C2:2966 */
void mg_c2_attacker_level(uint8_t *w, uint8_t x);                   /* C2:2C21 */
void mg_c2_attacker_init(uint8_t *w, uint8_t x);                    /* C2:2951 */
uint16_t mg_c2_magic_target_cost(const uint8_t *rom, uint8_t spell);/* C2:5723 */
uint8_t  mg_c2_mp_cost_relics(const uint8_t *w, uint8_t cost);      /* C2:5736 */
uint16_t mg_c2_take_gil(uint8_t *w, uint16_t amount);               /* C2:37B6 */
/* IA e alvos */
void mg_c2_ai_fetch(uint8_t *w, const uint8_t *rom);                /* C2:1A5F */
void mg_c2_ai_default_target(uint8_t *w, uint8_t y);                /* C2:1DEE */
void mg_c2_ai_var_set(uint8_t *w, uint8_t var, uint8_t y, uint8_t v);/* C2:1E38 */
void mg_c2_ai_var_get(uint8_t *w, uint8_t var, uint8_t y);          /* C2:1E45 */
void mg_c2_targets_remove_self(uint8_t *w, uint8_t y);              /* C2:202D */
void mg_c2_targets_dead(uint8_t *w);                                /* C2:2037 */
void mg_c2_targets_reflect(uint8_t *w);                             /* C2:204E */
void mg_c2_targets_present(uint8_t *w);                             /* C2:5A4D */
/* dano */
void mg_c2_damage_magic(uint8_t *w);                                /* C2:2B69 */
void mg_c2_damage_base(uint8_t *w, uint8_t x);                      /* C2:2B9D */
void mg_c2_damage_relics(uint8_t *w, uint8_t x);                    /* C2:0D4A */
void mg_c2_damage_scale(uint8_t *w);                                /* C2:0D3D */
uint16_t mg_c2_damage_multiplier(uint8_t *w, uint16_t d);           /* C2:370B */
void mg_c2_damage_modify(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y); /* C2:0C9E */
void mg_c2_damage_fraction(uint8_t *w, uint8_t x, uint8_t y);       /* C2:0D87 */
void mg_c2_damage_mp_actors(const uint8_t *w, uint8_t *x, uint8_t *y); /* C2:0DDD */
void mg_c2_damage_drain_cap(uint8_t *w, uint8_t x, uint8_t y);      /* C2:0DED */
unsigned mg_c2_zombie_touch(uint8_t *w, const uint8_t *rom, uint8_t y); /* C2:0E21 */
void mg_c2_damage_ultima(uint8_t *w, uint8_t x);                    /* C2:0E39 */
void mg_c2_damage_accumulate(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y); /* C2:0C2D */
void mg_c2_damage_target(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y); /* C2:0B83 */
uint16_t mg_c2_damage_net(uint8_t *w, uint8_t y, unsigned *heals);  /* C2:13A7 */
void mg_c2_hp_empty(uint8_t *w, uint8_t y);                         /* C2:1390 */
unsigned mg_c2_damage_apply_hp(uint8_t *w, uint8_t y);              /* C2:1323 */
unsigned mg_c2_damage_apply_mp(uint8_t *w, uint8_t y);              /* C2:1350 */
void mg_c2_damage_apply(uint8_t *w, uint8_t x, uint8_t y);          /* C2:12F5 */
#ifdef __cplusplus
}
#endif
#endif

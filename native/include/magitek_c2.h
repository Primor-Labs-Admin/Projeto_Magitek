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
/* ---- segundo grupo (magitek_c2b.c) ---- */
/* Recebe os pedidos que o original faz ao modulo grafico em C2:6411. */
typedef void (*MgC2Gfx)(void *user, uint8_t *w, uint8_t command);
void mg_c2_gfx_set_hook(MgC2Gfx hook, void *user);
void mg_c2_gfx_command(uint8_t *w, uint8_t c);                      /* C2:629B */
void mg_c2_gfx_command16(uint8_t *w, uint16_t c);                   /* C2:62BF */
void mg_c2_gfx_clear(uint8_t *w);                                   /* C2:6400 */
void mg_c2_gfx_store_targets(uint8_t *w);                           /* C2:63DB */
void mg_c2_show_numbers_single(uint8_t *w, unsigned many);          /* C2:6398 */
void mg_c2_show_numbers_block(uint8_t *w, unsigned many);           /* C2:63B4 */
void mg_c2_damage_apply_all(uint8_t *w, uint8_t x);                 /* C2:62EF */
uint8_t mg_c2_dodge_pick(uint8_t *w, const uint8_t *rom, uint8_t y);/* C2:23BF */
unsigned mg_c2_stamina_check(uint8_t *w, const uint8_t *rom, uint8_t y);/* C2:239C */
unsigned mg_c2_hit_check(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y);/* C2:220D */
void mg_c2_cover_candidate(uint8_t *w, uint8_t x);                  /* C2:12C0 */
void mg_c2_cover_assign(uint8_t *w, uint8_t y);                     /* C2:12A8 */
void mg_c2_cover_check(uint8_t *w, uint8_t x);                      /* C2:123B */
void mg_c2_status_also_remove(uint8_t *w, uint16_t bits);           /* C2:4598 */
void mg_c2_status_mark_changed(uint8_t *w, uint8_t y);              /* C2:45C1 */
void mg_c2_status_load(uint8_t *w, uint8_t y);                      /* C2:450D */
void mg_c2_status_store(uint8_t *w, uint8_t y);                     /* C2:4585 */
void mg_c2_status_update_all(uint8_t *w);                           /* C2:4391 */
void mg_c2_status_attack(uint8_t *w, uint8_t y);                    /* C2:4406 */
void mg_c2_menu_magic(uint8_t *w, const uint8_t *rom, uint8_t attack);/* C2:474F */
void mg_c2_actors_clear(uint8_t *w);                                /* C2:261E */
void mg_c2_gfx_queue_clear(uint8_t *w);                             /* C2:2639 */
void mg_c2_gauges_init(uint8_t *w, const uint8_t *rom);             /* C2:2575 */
void mg_c2_immunity_fix(uint8_t *w, uint8_t x);                     /* C2:2650 */
void mg_c2_immunity_update(uint8_t *w, uint8_t x);                  /* C2:2675 */
void mg_c2_immunity_update_all(uint8_t *w);                         /* C2:26C9 */
unsigned mg_c2_first_strike(uint8_t *w, uint8_t x);                 /* C2:2DA0 */
void mg_c2_monster_traits(uint8_t *w, const uint8_t *rom, uint16_t offset, uint8_t y);/* C2:2DC1 */
void mg_c2_rage_set(uint8_t *w, const uint8_t *rom, uint8_t y);     /* C2:0610 */
void mg_c2_character_load(uint8_t *w, uint8_t x);                   /* C2:27A8 */
void mg_c2_equip_to_battle(uint8_t *w, uint8_t x);                  /* C2:286D */
uint8_t mg_c2_hp_boost_bits(const uint8_t *w, uint8_t bit);         /* C2:0F7D */
void mg_c2_equip_item(uint8_t *w, const uint8_t *rom, uint8_t item, uint8_t slot);/* C2:0F9A */
void mg_c2_equip_update(uint8_t *w, const uint8_t *rom, uint8_t character);/* C2:0E77 */
void mg_c2_attacker_weapon(uint8_t *w, uint8_t x, unsigned left);   /* C2:299F */
void mg_c2_item_effect(uint8_t *w, const uint8_t *rom, uint8_t item, uint8_t x, unsigned thrown);/* C2:2A37 */
void mg_c2_target_rules(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t attack);/* C2:26D3 */
void mg_c2_targets_allowed(uint8_t *w);                             /* C2:5917 */
void mg_c2_targets_filter(uint8_t *w, uint8_t x);                   /* C2:58FA */
void mg_c2_targets_default(uint8_t *w, uint8_t x);                  /* C2:5937 */
void mg_c2_targets_split(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:59AC */
void mg_c2_targets_choose(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:587E */
void mg_c2_command_delay(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t command, uint8_t attack);/* C2:03E4 */
uint16_t mg_c2_attack_command(const uint8_t *rom, uint8_t attack);  /* C2:1DBF */
uint16_t mg_c2_roulette_fix(uint16_t a);                            /* C2:03B9 */
uint8_t mg_c2_rand_known(uint8_t *w, const uint8_t *rom, uint8_t start, uint8_t known);/* C2:0534 */
uint8_t mg_c2_rand_blitz(uint8_t *w, const uint8_t *rom);           /* C2:0575 */
uint8_t mg_c2_rand_tool(uint8_t *w, const uint8_t *rom);            /* C2:058D */
uint8_t mg_c2_rand_magitek(uint8_t *w, const uint8_t *rom);         /* C2:0584 */
uint8_t mg_c2_rand_dance(uint8_t *w, const uint8_t *rom, uint8_t y);/* C2:059C */
uint8_t mg_c2_rand_rage(uint8_t *w, const uint8_t *rom, uint8_t y); /* C2:05D1 */
void mg_c2_mimic_save(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:021E */
void mg_c2_control_check(uint8_t *w, uint8_t x);                    /* C2:07AD */
void mg_c2_jump_landed(uint8_t *w, uint8_t x);                      /* C2:0710 */
void mg_c2_reraise(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t status4);/* C2:0799 */
void mg_c2_links_release(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:07C8 */
void mg_c2_turn_cancel(uint8_t *w, uint8_t x);                      /* C2:0986 */
void mg_c2_turn_reset(uint8_t *w, uint8_t x);                       /* C2:0977 */
void mg_c2_turn_menu(uint8_t *w, uint8_t x);                        /* C2:11EF */
void mg_c2_turn_release(uint8_t *w, uint8_t x);                     /* C2:08C6 */
void mg_c2_turn_check(uint8_t *w, uint8_t x);                       /* C2:091F */
void mg_c2_escape_queue(uint8_t *w, const uint8_t *rom, uint8_t x); /* C2:5BE2 */
void mg_c2_gauge_tick(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:11BB */
void mg_c2_morph_tick(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:1211 */
void mg_c2_extra_turn(uint8_t *w, uint8_t x);                       /* C2:0B4A */
void mg_c2_living_update(uint8_t *w);                               /* C2:4AB9 */
void mg_c2_formation_pick(uint8_t *w, const uint8_t *rom);          /* C2:2E3A */
void mg_c2_no_escape_menu(uint8_t *w);                              /* C2:2EDC */
void mg_c2_preemptive_roll(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:2E9B */
void mg_c2_formation_apply(uint8_t *w, const uint8_t *rom);         /* C2:2E68 */
unsigned mg_c2_magic_blocked(const uint8_t *w, uint16_t entry);     /* C2:57AA */
void mg_c2_magic_enable(uint8_t *w, uint8_t x);                     /* C2:5763 */

/* ---- execucao do ataque (magitek_c2c.c) ---- */
void mg_c2_effect_miss(uint8_t *w, uint8_t y);                      /* C2:3B1B */
void mg_c2_mark_hidden(uint8_t *w, uint8_t y);                      /* C2:396C */
void mg_c2_mp_restore_max(uint8_t *w, uint8_t y);                   /* C2:3CAF */
void mg_c2_no_targets(uint8_t *w);                                  /* C2:409C */
void mg_c2_message(uint8_t *w, uint8_t n);                          /* C2:40D6 */
void mg_c2_follow_attack(uint8_t *w, uint8_t attack);               /* C2:3FB0 */
void mg_c2_bounce_hits(uint8_t *w, uint8_t y, uint8_t hits);        /* C2:4039 */
void mg_c2_mp_critical(uint8_t *w, const uint8_t *rom, uint8_t y, uint8_t cost);/* C2:3F24 */
void mg_c2_gfx_actors(uint8_t *w, uint8_t x);                       /* C2:57C2 */
void mg_c2_instant_death(uint8_t *w, const uint8_t *rom, uint8_t y, uint8_t animation, unsigned chance);/* C2:3890 */
unsigned mg_c2_level_check(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned harder);/* C2:3792 */
void mg_c2_control_menu(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y);/* C2:372F */
void mg_c2_random_status(uint8_t *w, const uint8_t *rom, uint8_t y);/* C2:3BD0 */
/* Tabelas C2:3DCD (em cada alvo) e C2:42E1 (antes do golpe); effect = $11A9. */
void mg_c2_hit_effect(uint8_t *w, const uint8_t *rom, uint8_t effect, uint8_t x, uint8_t y, unsigned carry);
void mg_c2_hit_effect_run(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t y, unsigned carry);/* C2:387E */
void mg_c2_pre_effect(uint8_t *w, const uint8_t *rom, uint8_t effect, uint8_t x, unsigned carry);
void mg_c2_pre_effect_run(uint8_t *w, const uint8_t *rom, uint8_t x, unsigned carry);/* C2:3E7D */
unsigned mg_c2_side_attack(uint8_t *w, uint8_t x);                  /* C2:14AD */
void mg_c2_follow_load(uint8_t *w, const uint8_t *rom, uint8_t x);  /* C2:37EB */
void mg_c2_weapon_spell(uint8_t *w, const uint8_t *rom);            /* C2:363E */
void mg_c2_show_attack_name(uint8_t *w, uint8_t x);                 /* C2:3666 */
void mg_c2_learn_lore(uint8_t *w);                                  /* C2:36D6 */
void mg_c2_dispel_marked(uint8_t *w);                               /* C2:352B */
void mg_c2_attack_once(uint8_t *w, const uint8_t *rom, uint8_t x);  /* C2:3292 */
void mg_c2_attack_bounce(uint8_t *w, const uint8_t *rom, uint8_t x, uint16_t from);/* C2:3483 */
void mg_c2_attack_run(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:317B */
void mg_c2_attack_self(uint8_t *w, const uint8_t *rom, uint8_t x);  /* C2:3167 */

/* ---- inteligencia dos inimigos (d), comandos (e), acao e formacao (f) ---- */
void mg_c2_gfx_call(uint8_t *w, uint8_t command);                   /* C2:6411 */
unsigned mg_c2_ai_targets(uint8_t *w, const uint8_t *rom, uint8_t code, uint8_t y, unsigned raw);/* C2:1F25 */
unsigned mg_c2_ai_condition(uint8_t *w, const uint8_t *rom, uint8_t n, uint8_t y);/* C2:1D55, tabela */
uint8_t mg_c2_ai_skip(const uint8_t *rom, uint16_t at, uint16_t *next);/* C2:1A43 */
void mg_c2_ai_run(uint8_t *w, const uint8_t *rom, uint8_t x);       /* C2:1A2F */
void mg_c2_ai_turn(uint8_t *w, const uint8_t *rom, uint8_t x);      /* C2:02DC */
void mg_c2_control_attack(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:0634 */
void mg_c2_plain_command(uint8_t *w, const uint8_t *rom, uint8_t command);/* C2:298D */
void mg_c2_both_weapons(uint8_t *w, const uint8_t *rom, uint8_t x); /* C2:17C7 */
void mg_c2_jump_weapon(uint8_t *w, uint8_t effect);                 /* C2:1512 */
void mg_c2_cast(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t kind);/* C2:1765 */
void mg_c2_command_attack(uint8_t *w, const uint8_t *rom, uint8_t y);/* C2:1554 */
void mg_c2_fight(uint8_t *w, const uint8_t *rom, uint8_t x);        /* C2:161B */
void mg_c2_umaro_fight(uint8_t *w, const uint8_t *rom, uint8_t y);  /* C2:163B */
void mg_c2_monster_switch(uint8_t *w, uint8_t how, uint8_t y);      /* C2:51E4, tabela */
void mg_c2_ai_special(uint8_t *w, const uint8_t *rom, uint8_t what, uint8_t y);/* C2:1F09, tabela */
void mg_c2_command(uint8_t *w, const uint8_t *rom, uint8_t command, uint8_t y);/* C2:19C7, tabela */
void mg_c2_panel_copy(uint8_t *w);                                  /* C2:5D26 */
void mg_c2_after_action(uint8_t *w, const uint8_t *rom);            /* C2:069B */
void mg_c2_menu_commands(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:527D */
void mg_c2_morph_change(uint8_t *w, const uint8_t *rom, uint8_t x); /* C2:0AA8 */
void mg_c2_pending_updates(uint8_t *w, const uint8_t *rom);         /* C2:083F */
void mg_c2_actors_enter(uint8_t *w);                                /* C2:147A */
void mg_c2_actors_leave(uint8_t *w, const uint8_t *rom);            /* C2:144F */
void mg_c2_keep_dead(uint8_t *w);                                   /* C2:1429 */
void mg_c2_item_entry(uint8_t *w, const uint8_t *rom, uint8_t item);/* C2:54DC */
void mg_c2_items_return(uint8_t *w, const uint8_t *rom);            /* C2:62C7 */
void mg_c2_party_counter(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:4CC3 */
void mg_c2_counters(uint8_t *w, const uint8_t *rom);                /* C2:4C5B */
uint8_t mg_c2_action_load(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t node, unsigned turn);/* C2:0276 */
void mg_c2_action_run(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:13D3 */
void mg_c2_immediate_run(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t node);/* C2:2163 */
void mg_c2_formation_load(uint8_t *w, const uint8_t *rom);          /* C2:30E8 */
void mg_c2_monster_script(uint8_t *w, const uint8_t *rom, uint16_t monster, uint8_t y);/* C2:2D71 */
void mg_c2_monster_load(uint8_t *w, const uint8_t *rom, uint16_t monster, uint8_t y);/* C2:2C30 */
void mg_c2_monsters_load(uint8_t *w, const uint8_t *rom);           /* C2:2EE1 */
void mg_c2_formation_change(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:5072 */

/* Laco principal da batalha (magitek_c2g.c). */
uint16_t mg_c2_confused_choice(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:0420 */
void mg_c2_action_choose(uint8_t *w, const uint8_t *rom, uint8_t x);/* C2:031C */
void mg_c2_turn_prepare(uint8_t *w, const uint8_t *rom, uint8_t x); /* C2:2188 */
void mg_c2_turn_run(uint8_t *w, const uint8_t *rom, uint8_t x);     /* C2:00F9 */
void mg_c2_counter_run(uint8_t *w, const uint8_t *rom, uint8_t x);  /* C2:4B7B */
void mg_c2_equip_changed(uint8_t *w, const uint8_t *rom);           /* C2:2095 */
void mg_c2_enemy_list(uint8_t *w);                                  /* C2:5C73 */
unsigned mg_c2_loop_before_end(uint8_t *w, const uint8_t *rom);     /* C2:0019-0080 */
unsigned mg_c2_loop_after_end(uint8_t *w, const uint8_t *rom);      /* C2:0084-00C4 */
uint16_t mg_c2_command_fix(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t command, uint8_t attack);/* C2:4D89 */
void mg_c2_menu_orders(uint8_t *w, const uint8_t *rom);             /* C2:4D1F */
void mg_c2_wait_tick(uint8_t *w, uint8_t x);                        /* C2:1193 */
void mg_c2_counters_tick(uint8_t *w, const uint8_t *rom);           /* C2:5A83 */
void mg_c2_gauges_copy(uint8_t *w);                                 /* C2:5C54 */
void mg_c2_clock(uint8_t *w, const uint8_t *rom);                   /* C2:111B */

/* Comeco e fim da batalha (magitek_c2h.c). */
void mg_c2_menu_effect(uint8_t *w, const uint8_t *rom, uint8_t x, uint8_t a);/* C2:4730 */
void mg_c2_magic_lists(uint8_t *w, const uint8_t *rom);             /* C2:5551 */
void mg_c2_magic_own(uint8_t *w, const uint8_t *rom, uint8_t x);    /* C2:568D */
void mg_c2_menu_build(uint8_t *w, const uint8_t *rom, uint8_t x);   /* C2:532C */
void mg_c2_inventory_load(uint8_t *w, const uint8_t *rom);          /* C2:546E */
void mg_c2_skills_load(uint8_t *w);                                 /* C2:580C */
void mg_c2_party_load(uint8_t *w, const uint8_t *rom);              /* C2:2544 */
void mg_c2_party_setup(uint8_t *w, const uint8_t *rom);             /* C2:2F2F */
void mg_c2_battle_setup(uint8_t *w, const uint8_t *rom);            /* C2:23ED */
void mg_c2_battle_start(uint8_t *w, const uint8_t *rom);            /* C2:0000, C2:000C-0018 */
void mg_c2_dialog(uint8_t *w, uint8_t n);                           /* C2:5FD4 */
void mg_c2_battle_close(uint8_t *w, const uint8_t *rom);            /* C2:4903 */
void mg_c2_battle_lost(uint8_t *w, const uint8_t *rom, uint8_t message);/* C2:5FCA */
void mg_c2_results_save(uint8_t *w);                                /* C2:4936 */
void mg_c2_rages_learn(uint8_t *w);                                 /* C2:4A07 */
void mg_c2_next_stage(uint8_t *w, const uint8_t *rom);              /* C2:4A22 */
void mg_c2_spell_teach(uint8_t *w, uint8_t spell, uint8_t rate);    /* C2:604B */
/* sheet = posicao da ficha do personagem a partir de $1600. */
void mg_c2_equip_teach(uint8_t *w, const uint8_t *rom, uint16_t sheet);/* C2:5FEF */
void mg_c2_esper_teach(uint8_t *w, const uint8_t *rom, uint8_t esper);/* C2:602A */
void mg_c2_exp_add(uint8_t *w, const uint8_t *rom, uint16_t sheet); /* C2:6235 */
void mg_c2_natural_learn(uint8_t *w, const uint8_t *rom, uint8_t id, uint8_t level);/* C2:61B6 */
void mg_c2_esper_bonus(uint8_t *w, uint8_t bonus, uint16_t sheet);  /* tabela C2:614E */
void mg_c2_level_raise(uint8_t *w, const uint8_t *rom, uint16_t sheet);/* C2:60C2 */
void mg_c2_levels_check(uint8_t *w, const uint8_t *rom, uint16_t sheet);/* C2:606D */
void mg_c2_magic_learned(uint8_t *w);                               /* C2:6133 */
void mg_c2_rewards(uint8_t *w, const uint8_t *rom);                 /* C2:5D57 */
enum { MG_C2_END_NO = 0, MG_C2_END_SCENE = 1, MG_C2_END_OVER = 2, MG_C2_END_NEXT = 3 };
/* NO: a volta continua. SCENE: o laco recomeca com uma cena na fila. OVER: acabou e a
 * ficha do campo esta gravada. NEXT: outra formacao; chame mg_c2_battle_setup. */
unsigned mg_c2_battle_end(uint8_t *w, const uint8_t *rom);          /* C2:47ED */

#ifdef __cplusplus
}
#endif
#endif

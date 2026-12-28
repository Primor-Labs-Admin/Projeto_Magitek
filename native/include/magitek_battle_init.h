/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#ifndef MAGITEK_BATTLE_INIT_H
#define MAGITEK_BATTLE_INIT_H
#include "magitek.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Exact ordinary RAM initialization prefix and fixed formation properties.
 * Does not initialize equipment, party, AI, gauges, graphics, or scheduler.
 * Verified headerless USA 1.0 ROM required. 1 success, -1 invalid, -2 unsupported. */
int magitek_battle_init_prefix(MagitekState *,const uint8_t *,size_t);
/* C2:4AB9-4B59: recompute target availability and living counts from
 * current battle flags/status. Does not set KO or remove action queues. */
int magitek_battle_update_dead(MagitekState *);
/* INT-06E isolated projections; no claim of complete battle setup. */
int magitek_battle_init_party_props(MagitekState *,const uint8_t *,size_t);
int magitek_battle_ai_pointers(const uint8_t *,size_t,unsigned,uint16_t *,uint16_t *);
int magitek_battle_init_monster_ai(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_gauges_normal(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_atb_rates(MagitekState *);
int magitek_battle_init_commands(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_inventory(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_equipped_inventory(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_equip_masks(MagitekState *,const uint8_t *,size_t);
int magitek_battle_init_master_magic(MagitekState *);
int magitek_battle_update_commands(MagitekState *,const uint8_t *,size_t,unsigned actor);
int magitek_battle_init_actor_magic(MagitekState *,const uint8_t *,size_t);
/* INT-06H: explicit runtime availability and ordinary list projection. */
int magitek_battle_update_enabled_magic(MagitekState *,unsigned actor);
int magitek_battle_init_ordinary_lists(MagitekState *,const uint8_t *,size_t);
/* Scoped monster-only normal action cancellation; retains counterattack queue. */
int magitek_battle_remove_monster_actions(MagitekState *,unsigned actor);
/* INT-06I: queue ordinary monster AI reactions, not execution. */
int magitek_battle_check_retal_monsters(MagitekState *);
int magitek_battle_check_dead_monsters(MagitekState *);
int magitek_battle_player_aftermath_begin(MagitekState *);
int magitek_battle_player_aftermath_finish(MagitekState *,const uint8_t *,size_t);
#ifdef __cplusplus
}
#endif
#endif

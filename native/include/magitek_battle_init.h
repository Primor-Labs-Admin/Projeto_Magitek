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
#ifdef __cplusplus
}
#endif
#endif

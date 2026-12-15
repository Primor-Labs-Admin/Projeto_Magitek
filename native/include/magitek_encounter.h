#ifndef MAGITEK_ENCOUNTER_H
#define MAGITEK_ENCOUNTER_H
#include "magitek_victory.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Opt-in native submap controller, separate from ABI4 state. Zero once.
 * Local verified USA 1.0 ROM required (field resources not migrated to MGAS).
 * INIT_READY and END_READY are explicit external handoffs, not inferred
 * timers or substitute implementations of battle init/UpdateDead/graphics. */
typedef struct {
 MagitekBattleReturn suspended;
 MagitekWinRewards xp;
 MagitekVictoryReceipt victory;
 uint32_t phase;
 uint16_t map;
 unsigned width,height;
 uint8_t tiles[16384],terrain[512];
} MagitekEncounter;
enum { MG_ENC_INVALID=-1, MG_ENC_UNSUPPORTED=-2, MG_ENC_FIELD=0,
 MG_ENC_INIT=1, MG_ENC_COMBAT=2, MG_ENC_GRAPHICS=3, MG_ENC_FADE=4,
 MG_ENC_RETURNED=5, MG_ENC_MAP_PENDING=6, MG_ENC_SPECIAL=7 };
enum { MG_ENC_NO_SIGNAL=0, MG_ENC_INIT_READY=1, MG_ENC_END_READY=2, MG_ENC_INIT_PREFIX=3, MG_ENC_REFRESH_DEAD=4, MG_ENC_FINISH_ORDINARY=5 };
/* INIT_PREFIX runs a single native initialization prefix, not complete init.
 * REFRESH_DEAD recalculates masks/counts outside active actions.
 * FINISH_ORDINARY acknowledges a genuine renderer completion for the single
 * supported monster action, then runs UpdateDead atomically; no time advance. */
/* Internal resolved paths: call only after transactional resolution of C2:4840-488C. */
int magitek_battle_check_end_resolved(const MagitekState *);
int magitek_battle_win_rewards_resolved(MagitekState *,MagitekWinRewards *);
int magitek_battle_finish_victory_resolved(MagitekState *,const MagitekVictoryTables *,const MagitekWinRewards *,MagitekVictoryReceipt *);
int magitek_battle_terminate_resolved(MagitekState *,MagitekBattleReturn *,const MagitekVictoryReceipt *);
/* A selected event remains a handoff, not a claim the event script ran. */
enum { MG_ENC_GAU_APPEARS=14, MG_ENC_SHADOW_LEAVES=15 };
/* Outputs exact underlying field/clock/end status via detail. The caller
 * owns graphical commands and player input, and must not call the free-loop
 * dispatcher while an action animation is in flight. */
int magitek_encounter_frame(MagitekState *,MagitekEncounter *,const uint8_t *,size_t,
 uint16_t joypad,unsigned signal,MagitekPhysicalHit *,int *detail);
#ifdef __cplusplus
}
#endif
#endif

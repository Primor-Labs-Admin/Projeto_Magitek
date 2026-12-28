/* SPDX-License-Identifier: GPL-3.0-only -- feito com a desmontagem everything8215/ff6: ver THIRD_PARTY_NOTICES.md */
#ifndef MAGITEK_VICTORY_H
#define MAGITEK_VICTORY_H
#include "magitek.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Caller supplies locally verified USA 1.0 table bytes, not generated defaults. */
typedef struct {
 uint8_t exp[196], hp[98], mp[98], magic_points[512], drops[1536], rng[256];
 uint8_t items[7680], espers[27*11], natural[64], skills[16];
} MagitekVictoryTables;
/* Load from verified ROM (with optional copier header) or MGAS containing types 36-43. */
int magitek_victory_tables(const uint8_t *,size_t,MagitekVictoryTables *);
typedef struct {
 uint8_t applied, magic_points, levels[4], drops[6], quantities[6], count;
} MagitekVictoryReceipt;
/* Ordinary victory only, after INT-05 XP/gil and graphics item/character handoff.
 * Does not write a physical save slot. Both receipts are caller-owned per battle. */
int magitek_battle_finish_victory(MagitekState *,const MagitekVictoryTables *,
 const MagitekWinRewards *,MagitekVictoryReceipt *);
/* Explicit frontend acknowledgment of the real termination/field restore. */
int magitek_battle_return_field(MagitekState *,const MagitekVictoryReceipt *,int restored);
/* Native field suspension: caller-owned context, ABI4 unchanged. Capture only
 * a pending ordinary submap battle. Never serialize this context as a save. */
typedef struct { MagitekState field; uint32_t phase; uint16_t formation; } MagitekBattleReturn;
/* capture enters battle mode but does not initialize combat tables. */
int magitek_battle_suspend_field(MagitekState *,MagitekBattleReturn *);
/* 1 restored, 0 waiting on original fade counter, -1 invalid, -2 unsupported.
 * Only ordinary victory with a receipt or supported immediate/Rage endings. */
int magitek_battle_terminate(MagitekState *,MagitekBattleReturn *,const MagitekVictoryReceipt *);
/* C2:4897-49xx / 4A07: prepare selected non-reward special endings.
 * 1 committed, 0 not selected, -1 invalid, -2 unsupported. Does not run events. */
int magitek_battle_special_end(MagitekState *,MagitekBattleReturn *);
#ifdef __cplusplus
}
#endif
#endif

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
#ifdef __cplusplus
}
#endif
#endif

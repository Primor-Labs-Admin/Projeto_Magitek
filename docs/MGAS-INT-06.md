# MGAS-INT-06 — ordinary victory (partial, experimental)

Base: MGAS-INT-05, commit `c7ea6a4627026cc26c6dfd3e6f8bf12d7e5bb8d2`. C99, ABI4 unchanged. Reference: USA 1.0 verified locally, private KB v2.0, battle/win.asm, battle/battle_end.asm and TerminateBattle/UpdateSRAM routines. No proprietary tables or ROM are included.

- `magitek_victory_tables`: locally verified ROM or MGAS, categories 36–43 (EXP, HP, MP, magic points, monster drops, esper, natural magic and skill learning). Reuses categories 5 and 9. Old MGAS without required sections is rejected; regenerate with local importer.
- `magitek_battle_finish_victory`: requires an applied INT-05 receipt; checks XP/gil values and commits a staged copy only on success. Applies ordinary level growth, esper bonuses, magic progress, eligible natural skills, item drops using original RNG stream, inventory and selected character/global WRAM save-mirror fields. Caller retains both receipts for the battle. Unsupported states are rejected, not emulated by guesswork. No physical SRAM write.
- `magitek_battle_return_field`: changes mode only with caller acknowledgement that field restore has already completed. Does not implement TerminateBattle, restore the field, or prove that restoration occurred. No scheduler hookup.

## Evidence
- 35 targeted tests passed (34 synthetic and one verified ROM/MGAS table equivalence).
- 298 asset-free tests passed, 15 deselected, strict C99 build and CMake/CTest 1/1. The test sets overlap.
- No independent Snes9x victory differential or full private regression performed. No playable checkpoint or ROM-free closure.

## Remaining
Independent differential against Snes9x; full UpdateDead / WinBattle integration, morph, curse shield, lore/dance, acquired/equipped-item graphics handshake, special events, TerminateBattle, actual field restoration and persistence. Preserve main/develop and previous checkpoints; promotion requires evidence. See `tests/test_mgas_victory_finish.py` and reports. 

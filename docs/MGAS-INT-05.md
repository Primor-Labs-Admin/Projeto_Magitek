# MGAS-INT-05 — battle-end decision and ordinary XP/gil

Base: INT-04, `063583ca64309e2c2902d7cbbd2000acd4395d74`. Experimental; not playable.

Reference: FFIII USA 1.0, original disassembly in private knowledge base:
- `battle/battle_end.asm`, C2:47ED–488F, C2:48F7, C2:4A76–4AB8.
- `battle/win.asm`, C2:5D91–5E59, C2:5F9D–5FC5, C2:6235–6276.
- `notes/battle-ram.txt`, `common/const.inc` (STATUS1, RELIC_EFFECT5).

`magitek_battle_check_end` projects the branch decision after UpdateDead, without mutating WRAM. Special-event indices are doubled; timer precedes hidden-monster guard; zero surviving allies branches to engulfed, warp, or defeat. Final-battle stages, Gau and Shadow random checks, and Colosseum return explicit handoffs, not ordinary victory. No RNG is consumed. No event is executed.

`magitek_battle_win_rewards` applies the ordinary victory XP/gil subset only: six enemy slots, status mask $C2, no XP on Veldt, integer division by living allies, per-survivor Experience Egg, single Cat Hood multiplier, limits 15,000,000 XP and 9,999,999 gil. Uses existing WRAM stats and actor pointers; no ROM or MGAS read needed. All preconditions are validated before writes; repeated call with same caller-owned zero-initialized-per-battle receipt is a no-op. Receipt is not persisted across saves and is not a global anti-replay mechanism. ABI4 unchanged. Invalid pointers, inconsistent survivor counts, unsupported conditions reject atomically.

Not implemented: full UpdateDead scheduler integration, Gau/Shadow RNG effects, special event execution, level-up, magic points, item drops, morph, victory fanfare/menu, UpdateSRAM, TerminateBattle and field return. No new Snes9x differential or full private regression executed in this checkpoint. Previous INT-04 626-test private report preserved, not a claim for INT-05.

## Evidence
- 51 new synthetic tests, all passed (`tests/test_mgas_victory.py`).
- 264 asset-free CI tests passed, 14 deselected (private/real cases).
- C99 strict make, CMake and 1/1 CTest passed.

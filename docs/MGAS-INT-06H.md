# MGAS-INT-06H — ordinary encounter initialization, spell availability and monster normal-action cancellation (partial)

Base `4a3098af5c307eab734ca44c0d835befb08795cd`, branch `experimental/mgas-int-06g`. ABI4, C99, Linux. Experimental only, no promotion or playable claim. ROM verified SHA-256 `0f51b4fca41b7fd509e4b8f9d543151f68efa5e97b08493e4b2a0c06f5d8d5e2`. KB consulted via `query_kb.py` (S4318, S3825, S3833 and S4035); no new infrastructure, no Rainbow Shell changes. Antigravity suspended.

## Scope

- `magitek_battle_update_enabled_magic` (C2:5763–57C1, S4318:893–952): existing 79 records (Esper + 54 spells + 24 Lores), MP threshold, Imp exception (0x23, immediate operand confirmed from USA ROM), prior Esper-use mask and exact disabled-byte rotate. No learned list synthesis, spell execution or animation. Monster no-op. Validate actor pointer and mask before writing.
- `magitek_battle_init_ordinary_lists`: transactional equipment masks, all hand reads, ordinary inventory, master/actor magic projection and runtime enablement. Absolute indexed hand access follows S4318:417–448 including bank carry for vacant actor offset `$ffff`. Vacant records are not certified: 20 bytes differ in the archived post-graphics observations; no archived data inserted. Prior occupied-only API retained. Does not initialize Esper/Lore entries, Gogo, all status/weapon effects or battle type.
- `MG_ENC_INIT_ORDINARY` signal 12, opt-in in phase 1: prefix, party props, monster AI pointers, commands and lists, then phase 5. Signal 6 also performs lists after prefix. Both atomic, retain INIT_READY external handoff; no claim of complete initialization, gauge/status/graphics setup, or autonomous battle. ABI layout unchanged.
- `magitek_battle_remove_monster_actions`: scoped C2:0301–031B/0A0F–0A38, S3825:313–328,1473–1504. Validate disjoint reachable action lists before freeing normal nodes, invalidate matching nonwrapped advance-wait entries and reset full gauge/flags. Preserve counterattacks. Refuse active actor, malformed/shared chain, immediate action and player (original player path requires pose action). Isolated API, not yet general AfterAction2/EndAction integration. No executable CheckRetal, player or multiple-enemy KO path.

## Evidence

`tools/mg06h_reference.py` checks ROM, R04 provenance and per-case state/WRAM SHA-256, GD210 state/WRAM identity. Four archived battle starts: reset flags to original pre-rotation FF, compare 948/948 enabled flag bytes using existing spell IDs/costs/MP (including existing Lore/Esper entries); independently invert and reconstruct 32 mask, 160 hand, 5120 inventory, 432 master and 1944 ordinary actor spell bytes. All selected non-vacant fields match; 20 vacant hand bytes differ. Total 8616/8636. Archive comparison is not a fresh replay or complete battle initialization from field. Victory reference 5778/5778 selected bytes, full save mirror still differs by 3 bytes. Synthetic queue cancellation does not prove original runtime timing. No private assets or captured bytes published.

Pinned core SHA-256 `370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3` (3324096 bytes) remains missing after local and Drive filename search. Original path `/home/kronn/Projetos/Projeto-Magitek/emu/snes9x_libretro.so`. GD210 anchor verified. Never substitute a different core or claim archived comparisons as live oracle execution. Two tests require pinned core.

## Reproduce

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
PYTHONPATH=.:tools python tools/mg06h_reference.py --rom /local/rom.zip --r04 /local/r04-private.zip --anchor /local/anchor.state
```

Remaining: actual CheckRetal creation and execution, general RemoveAllActions with player pose, wrapped queue semantics, player/multi-KO, AfterAction2/EndAction, executable magic and remaining equipment/Esper/Lore/Gogo initialization, actual graphics and leader restore, remaining special events, full field-battle-field loop, pinned Snes9x and live GD210 tests. No promotion.

## Final local evidence

# MGAS-INT-06C — experimental encounter controller (partial)

Base `9c2d7c3d808ee40a804da2f2ea4fa80be06982d4`. Preserve INT-05, INT-06, INT-06B, develop and main. C99 / ABI4. No ROM, extracted resources, private states or generated images distributed.

## Native control flow

`native/include/magitek_encounter.h` and `native/src/magitek_encounter.c` introduce an opt-in, caller-owned encounter context (zero before use). Call `magitek_encounter_frame` with a stable, verified headerless USA 1.0 ROM. It loads the native BG1 collision/layout and terrain resources, runs the field scheduler, suspends the field on a pending encounter, dispatches the supported ordinary combat loop, commits the existing victory receipts once, advances the supported fade counter and restores the resident native map and collision data. A second encounter clears both receipts. Unsupported transitions refuse before committing staged state. The external initializer and renderer must explicitly signal `MG_ENC_INIT_READY` and `MG_ENC_END_READY`; the latter requires completed UpdateDead and actual end graphics/item handoff. Player input and action animation/cleanup remain separate APIs. Do not drive the free loop while the renderer owns an action. Full battle initialization, natural complete battle, status/KO cleanup, menus, PPU/VBlank and audio synchronization are not implemented by this controller. No autosave.

`tools/encounter_scene.py` reconstructs the map's local static BG1/BG2/BG3 composition from the restored field state, in memory, using existing renderer research. Missing BG3 is legal; other unsupported assets are reported. This is a callable host-side background reload, **not** automatically integrated into C/PPU, not scroll, actors, sprites, color math or animated HDMA and not pixel-equivalent to a live original frame. Original reload (`$58=1`, interrupts) remains unimplemented. Warp, world-map and leader changes remain unsupported.

## Special checks

C2:4840–488C: consume Gau RNG first when eligible, clear the Veldt appearance flag, then consume Shadow RNG when present, respecting original thresholds and guards. If neither selected event is triggered, use resolved-path reward and termination helpers; do not repeat the checks or overwrite actor indexes. Selected Gau/Shadow scripts are reported distinctly and the staged state is discarded; their execution remains a handoff. The immediate, Rage and Gau leap paths from INT-06B are retained. Colosseum, defeat, Banon, timer, engulf, warp, final stages and event choreography remain explicit boundaries. No fabricated event script or reward. Existing public unresolved APIs retain their previous checks. Resolved helpers are internal controller contracts, not arbitrary calls bypassing event resolution.

References consulted locally: KB v2.0 S3432:19–160 (end branches, RNG and guards), 190–352 (UpdateSRAM, Rage, final stages); S3425:1601–1632 (CHAR_FLAG); S3748:65–91 (ExecBattle); original verified USA 1.0 ROM and TRS reuse matrix. No Rainbow Shell edits.

## Reproduction

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 python -m pytest -q -rs
# restore private R04 fixture bank in fixtures/r04 before the private suite
PYTHONPATH=.:tools python tools/mg06b_victory_reference.py --rom /local/rom.zip --fixtures /local/r04-private.zip
# for fresh independent replay append --core /local/pinned/snes9x_libretro.so
```

17 new directed cases include second encounter, special dispatch/atomicity, resource reload failure, static real scene and real archived ordinary victory controller boundary with non-triggering synthetic Gau/Shadow indexes. The archived capture in the test is a test input at the explicit boundary, never a production battle initializer. 330 asset-free CI passed / 20 deselected. Strict C99, CMake, CTest 1/1 passed. Archived original three-case comparison rerun: 5778/5778 scoped bytes match, full save mirror mismatches 2/0/1, ROM/MGAS equivalent. No fresh live differential: pinned core not present in filesystem or found by filename in Drive; network DNS unavailable. Full available private suite uses recovered R04 and GD35 banks and verified ROM; live core-dependent tests cannot pass without the exact core/anchor. See reports for actual counts and skips.

Remaining: real native battle initialization and action/status/renderer loop; original map reload and graphical output, event scripts and leader selection; exact core and GD210 anchor, live differential, full private regression without skips. Not a playable checkpoint; do not promote.

Final private suite: 755 passed, 2 skipped in 129.82s. Both skips require the pinned live emulator/anchor. See `reports/MGAS-INT-06C-private-final.txt`. This is not zero-skip homologation.

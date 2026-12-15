# MGAS-INT-06B — native return and save slots (partial experimental)

Base `5ec747dd8c88d65b728c16ab97e05236cef39f92`; preserve INT-05, INT-06, develop and main. C99, ABI4 unchanged. No private input is distributed.

## Implementation

- `magitek_battle_suspend_field`: capture an already pending, resident native submap (3..511), save direct page and character flags, facing, z-level and party pointer. The caller still initializes the battle. Caller-owned context starts zeroed, one context per encounter; not a disk save.
- `magitek_battle_terminate`: ordinary victory after the INT-06 receipt, or approved immediate/Rage endings. Process outstanding fade-delay counter one step at a time; reconstruct native field WRAM from the pre-battle resident snapshot while preserving post-battle save mirror, timers, play clock, SRAM, cursor memory and current input/frame count. Restore object flags, party tile and resume event position, clear pending battle. The snapshot is from the native pre-battle state, never a future reference trace. This restores the resident native field model; **not** the original graphical map reload/PPU/IRQ, battle music, world-map/warp routing or a complete scheduler hookup. Removed characters do not trigger a new leader selection automatically.
- `magitek_battle_special_end`: non-reward immediate termination, LearnRage and Gau leap projections, with bounded character/status validation and explicit refusal of unsupported events; partial save mirror and morph-counter decay. No fabricated graphics/event action; the caller supplies a battle state after graphics/item handoff. Other paths (Shadow/Gau random events, final-stage chain, Colosseum, loss, timer, engulf, warp, Lore/Dance and curse) remain outstanding. The normal victory receipt must come from the existing INT-05/06 chain; no extra XP/gil.
- Correct INT-06 rejection of temporary character property IDs (e.g. Biggs/Wedge) distinct from permanent character IDs. Validated against real R04 battle states. Original property-record match and pointer bounds remain mandatory.
- `magitek_save_slot_encode/decode/valid`: explicit USA 1.0 three-slot payload at 0x0000/0x0a00/0x1400, checksum from 65816 ADC carry propagation, SRAM signature and selected slot marker, time/timer copying, save-count increment. Reuses existing Linux atomic SRAM file transport; the battle never autosaves. These are isolated codec operations, not menu eligibility, save-point or boot/map reconstruction. Decode rejects corrupt checksums atomically.

Private reference KB v2.0: S3748:65–91 (ExecBattle), S3940:3595–3631 (character flags), S3432:19–352 (battle end, UpdateSRAM and LearnRage), S3889:97–145 (terminate graphics), S3912:1–48 (cursor memory), S3825:1662–1669 (morph), S3511:97–192,449–512 (WinBattle), S4094:33–128,741–770 (save slot), S3628:1–79 (SRAM signature), S4308:225–256 (time registers). Original USA 1.0 ROM identity verified by importer. TRS reuse matrix consulted; no change to Rainbow Shell.

## Evidence and reproduction

20 additional synthetic tests (19 termination/slot tests and one temporary-character regression); 318 asset-free tests passed, 15 deselected; 55 targeted tests passed including original verified ROM/MGAS table equivalence; strict C99 and CMake/CTest 1/1. Full private regression not repeated.

`tools/mg06b_victory_reference.py` verifies the ROM, route, snapshot and WRAM SHA-256, parses the original Snes9x 1.63 R04 state RAM chunks and compares native ordinary victory using both ROM and MGAS against three actual archived post-victory observations. 1926 fixed scoped bytes per case, 5778/5778 equal; full save mirror differences 2/0/1 (unmodeled unrelated field/event state). This is independent **archived-capture** comparison, not live Snes9x execution, no proof of full field return. Optional `--core` replays the original route and verifies reference capture equality before comparison; that mode was not run because the pinned binary is unavailable and network download failed. No private states or ROM bytes are published.

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip python -m pytest -q tests/test_mgas_victory_finish.py tests/test_mgas_terminate.py
PYTHONPATH=.:tools python tools/mg06b_victory_reference.py --rom /local/rom.zip --fixtures /local/r04-private.zip
# optional fresh independent replay (pinned Snes9x core): append --core /local/snes9x_libretro.so
```

Remaining: native battle init/continuous scheduler and victory integration, graphics fade/interrupt/audio/map reload, proper handling of leader changes, special events and world maps, live differential and full private regression, user-facing save/load and campaign. Do not promote until those criteria are met.

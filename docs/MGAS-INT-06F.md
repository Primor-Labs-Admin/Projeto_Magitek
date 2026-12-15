# MGAS-INT-06F — command initialization, inventory and bounded KO (partial)

Base `c669fd19b86d8022290736c041ed68dfc06a171c`, experimental/mgas-int-06e. Preserve all prior checkpoints, main, develop, Rainbow Shell and private data. C99 / ABI4. No Godot or Antigravity. No playable release or complete homologation.

## New native scope

- `magitek_battle_init_commands`: port of the scoped InitCmdList (S4318, C2:532C–5408). Resolve command substitutions from saved status, formation flags and relic effects from local ROM, apply Morph/Leap/Dance availability and Magic/X-Magic/Lore MP gate. Input spell availability is derived from mastered spells and esper equipment; Gogo and permanent Morph are rejected. Builds command ID, initial disabled byte and target property. Actual `UpdateCmdList` runtime disabled flags, sorted spell/esper/lore lists and magic execution remain pending. No overwrite of saved MP: battle current and maximum MP are zeroed only when no available MP command. Integrate the command stage into `MG_ENC_INIT_PROPERTIES` after party and AI projection; still gated by external `INIT_READY`.
- `magitek_battle_init_inventory`: S4318, C2:54DC–5549. Copies 256 five-byte item records from save inventory into battle RAM in reverse order, including sticky empty-entry targeting behavior, usage flags, equip flags and owned tools. Uses caller-provided actor masks and targeting seed. Does not synthesize the two equipped-hand lists or the complete actor-mask setup, and is intentionally not auto-called during incomplete initialization. Item use/throw/equipment-change execution is not implemented.
- `magitek_battle_player_hit_frame_ex` / encounter signal `MG_ENC_PLAYER_HIT_EXTENDED=9`: opt-in single ordinary physical hit with bounded lethal monster projection. Requires no active target action, pending retaliation or unusual status, no jump/forced target and validates mask and status immunity preconditions. Sets zero HP, status shadow, wound and update/death flags (S3476:322–499, S3825:966–1100, existing bounded GD190 projection). Legacy nonlethal function and signal 8 unchanged. Does not execute AfterAction1, CheckRetal, AfterAction2, original death graphics, action release or final field return. Returns graphics handoff; cannot be used to claim an autonomous KO-to-victory loop.
- `magitek_battle_check_dead_monsters`: C2:1429–144A (S3733:66–91), isolated exact mask update after caller-completed AfterAction1/CheckRetal, retaining dead monsters with pending counters unless hidden or piranha. Not yet automatically run during action execution.

## Evidence

Private USA 1.0 ROM hash verified by studio_import.read_rom, archived R04 state and WRAM hashes verified for four initial encounters. `tools/mg06f_commands_reference.py`: 336/336 party scalar bytes after command stage (six MaxMP discrepancies prior to command stage resolved), 96/96 command ID/target bytes, 5120/5120 inventory bytes. Inventory seed derived from last copied right-hand item's target property; actor masks supplied from captured state. Disabled flag bytes excluded because original capture is after later update routines. No live Snes9x instruction-boundary replay; no claim of independent validation of lethal action or equipped lists. New tests cover bounded synthetic KO and counter-death mask rules, command gate, relic substitutions, inventory flags and real archived comparisons. See reports for final test counts.

Exact GD210 anchor and WRAM hashes verified again. Pinned core SHA-256 `370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3` (3324096 bytes) remains missing; local and Drive search found no binary. Original location `/home/kronn/Projetos/Projeto-Magitek/emu/snes9x_libretro.so`. Two tests requiring this core remain unavailable. Do not fabricate an oracle or use an unverified substitute.

## Reproduction

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
PYTHONPATH=.:tools python tools/mg06f_commands_reference.py --rom /local/rom.zip --r04 /local/r04-private.zip --anchor /local/anchor.state
```

Remaining: actual equipped-hand lists, full equipment status/element/weapon effects, sorted spell lists and runtime command enabling, complete player/monster action aftermath including KO/counterattack queues and real graphics, native field renderer/leader and remaining special event scripts, pinned live replay. Do not promote to main or develop.

## Final local test evidence
Command initialization/MP gate, ordinary 256-slot inventory projection, bounded opt-in lethal Fight and isolated CheckDeadMonsters. 39 targeted, 434 asset-free CI, CTest 1/1, private regression 874 passed / 2 skipped (153.43s). Archived comparisons: 336/336 party (six previous MP divergences resolved), 96/96 command ID/target, 5120/5120 inventory, 5778/5778 scoped victory. No full spell lists, equipment effects, KO/action cleanup, original field graphics or fresh Snes9x replay. Pinned core missing; GD210 verified. No promotion.

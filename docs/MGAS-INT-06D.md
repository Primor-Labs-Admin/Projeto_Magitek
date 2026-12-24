# MGAS-INT-06D — native battle initialization prefix and UpdateDead (partial)

Base: `25b207d210ec74eb3e64c19a4fe401c3aecf40d0` (`experimental/mgas-int-06c`). C99, ABI4 unchanged. No changes to main, develop, earlier checkpoints or Rainbow Shell. Antigravity remains suspended. Not a playable or fully homologated checkpoint.

## Implemented

* `magitek_battle_init_prefix`: native projection of the C2 InitRAM/InitBattle RAM initialization blocks, target/spell-list pointers, global battle flags, original seed from game time, fixed formation table, presence flags and partial monster stats. USA 1.0 table pointer confirmed at file offset `$22602`. Reject conditional/randomized or selected special formations and malformed monster slots before committing. Does **not** initialize equipment, party records, actor AI, command lists, inventory, ATB, statuses, graphics or scheduler; the partial stats loader is reused, not a complete LoadMonsterProp.
* `magitek_battle_update_dead`: C2:4AB9–4B59 projection; checks canonical masks, untargetable and targetable overrides, presence, DEAD/PETRIFY/ZOMBIE, monster exclusion mask, eligible target mask and hostile characters. Recomputes living ally/enemy masks and counts without RNG, time, HP changes, action queue cleanup or animation. Does not set death status from zero HP.
* Encounter signals: `MG_ENC_INIT_PREFIX` invokes the prefix once (phase 4 then explicit `INIT_READY`), `MG_ENC_REFRESH_DEAD` refreshes the counters outside actions, `MG_ENC_FINISH_ORDINARY` uses the existing supported nonlethal monster action cleanup and then UpdateDead atomically, only on explicit genuine renderer completion. No invented timers or automatic graphics completion. Old signals retain behavior. A player action, concurrent action or unsupported status returns an explicit refusal; unsupported state is not modified. The full scheduler, lethal actions, native party/equipment/AI initialization and graphic handoffs are still incomplete.
* Archived reference validation: GD210 anchor recovered from the private GD130 fixture ZIP (`bridge_ordinary_loop_anchor.state`), exact file and WRAM hashes verified. Pinned core is only indexed by metadata in KB S3941, not stored as binary there. The original archive and exact core were not located in Drive/local environment; network DNS unavailable. No fresh Snes9x replay claimed. Keep the anchor private; reconstruct locally from the GD130 ZIP and validate the SHA in `tools/gd210_reference.py`.

## Evidence and limits

`tools/mg06d_dead_reference.py` compares all 18 R04 battle snapshots against recomputed UpdateDead fields, validates hashes, compares the 4 initial battle snapshots for the 59-byte fixed initialization scope, and checks the GD210 anchor. Four initialization cases: 236/236 scoped bytes equal. UpdateDead R04: 152/162 bytes equal, 13/18 cases fully equal; the 5 cases with differences have active actions and differences only in `$3a75/$3a77` (enemy alive mask/count), consistent with stale masks before original UpdateDead runs. These are observational snapshots, not synchronized instruction-boundary runs; do not label all cases equivalent. GD210 anchor: 9/9 UpdateDead bytes equal. Existing archived victory comparison: 5778/5778 scoped reward/progression bytes, with 2/0/1 save mirror differences outside scope. No new live emulator comparison, no ROM/MGAS migration for initialization prefix. Full original map graphical reload, leader selection and selected special event execution remain pending; INT-06C native resident map/static background and earlier supported event paths preserved.

Sources: private KB S3833:5–63, 273–310 (InitBattle, TargetMaskTbl, InitRAM), S3961:9–125, 380–420, 648–712 (fixed formation and partial monster loading), S3432:434–506 (UpdateDead). USA 1.0 ROM verified with `studio_import.read_rom`; machine-code offsets checked. No private resource bytes included in publication.

## Reproduction

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/bridge_ordinary_loop_anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
# restore private R04 bank in fixtures/r04 before private run; verify core SHA before executing
PYTHONPATH=.:tools python tools/mg06d_dead_reference.py --rom /local/rom.zip --r04 /local/r04-private.zip --gd130 /local/gd130-private.zip
PYTHONPATH=.:tools python tools/mg06b_victory_reference.py --rom /local/rom.zip --fixtures /local/r04-private.zip --core /local/snes9x_libretro.so
```

31 targeted tests passed (24 synthetic + 7 private), 354 CI-local passed / 27 deselected, strict C99, CMake, CTest 1/1 passed. Available full private suite 786 passed, 2 skipped (117.74s). Both skips require live pinned core, despite verified recovered GD210 anchor. See reports. No zero-skip homologation or promotion.

# MGAS-INT-06E — native party/equipment scalars, AI pointers and ATB (partial)

Base commit `4adb021af6bd1b0c0e64c845456f01bac517c341` on `experimental/mgas-int-06d`. Isolated C99/ABI4 revision. Prior code, private resources, main, develop, and Rainbow Shell remain unchanged. Antigravity remains suspended. Not a playable checkpoint or full homologation.

## Scope

- `magitek_battle_init_party_props`: ordinary party slot and actor record selection (including Biggs/Wedge), record pointers, initial HP/MP, max HP/MP boost flags, level, scalar stat and equipment bonuses, attack power, hit rate, defense, magic defense and inverted evade/mblock. Uses local verified USA 1.0 character/item data. Refuses malformed slot/actor records, invalid item evade encoding and scripted party selection transactionally. Does not populate all original character graphics, status immunities, relic effects, actor masks, spell lists or command lists. Not a full `UpdateEquip`/`LoadCharProp`. Special characters outside the scoped ID range and special battle selection are excluded.
- `magitek_battle_ai_pointers` and `magitek_battle_init_monster_ai`: normal and retaliation script pointers, advancing over documented command lengths rather than scanning operand bytes as opcodes. No general script execution or retaliation scheduling.
- `magitek_battle_init_gauges_normal`: normal battle gauge initialization permutation and RNG arithmetic, preserves prefilled gauges and low bytes, consumes the original RNG for all ten slots; refuses preemptive, special and scrolling battle conditions. Requires actual preceding status/type setup, not invoked automatically. `magitek_battle_init_atb_rates`: speed configuration and current status-dependent ATB constants for present targets. Does not advance time or draw RNG.
- `MG_ENC_INIT_PROPERTIES` after the earlier prefix stages party/equipment scalar and AI pointer projections in the encounter controller. Phase 5 requires the explicit `INIT_READY` boundary. It does not claim an autonomous battle start. `MG_ENC_PLAYER_PREPARE` handles exactly one already-submitted ordinary player command at a quiescent boundary; `MG_ENC_PLAYER_HIT` dispatches the existing bounded nonlethal Fight when the execution ring is ready. The renderer and wait/setup boundaries remain explicit. Lethal player actions, post-KO cleanup, player action completion, special spell execution, full status processing, battle inventory initialization, map graphics reload/leader selection, and remaining special events are **not complete**; previous partial native field/monster/special-event functionality preserved.

## Original reference evidence

`tools/mg06e_init_reference.py` checks ROM identity and hashes of four archived R04 initial battle states. It starts from a captured state, resets the relevant destination fields, and recomputes scoped fields from the save mirror and local ROM. This is an observational comparison, not an original execution of the initialization routines at the same instruction boundary. Full party scope: 330/336 bytes equal; six differences are MaxMP low bytes at `$3c32/$3c34` for temporary characters in three later snapshots. Earlier `LoadCharProp` projection produces 4; original later snapshot has 0. The subsequent spell/command/status handling must be implemented and checked; do not silently discard the differences. AI pointers: 96/96 bytes. ATB rate constants: 67/67 bytes. Gauge RNG order/arithmetic is covered by synthetic cases, not independently replayed. Existing archived victory comparison rerun separately. No private snapshots or ROM bytes are published.

Sources: KB S3961:424–641 (InitParty), S3414:7–129, S3454:33–95,193–393 (character and equipment scalars), S3961:140–166/S3972:23–39,754 (AI pointers), S3833:193–264 (InitGauge), S3825:1440–1472/S3833:65–96 (CalcSpeed and configuration). ROM USA 1.0 references checked with `studio_import.read_rom` and actual table operands (`CharProp` ED:7CA0, `ItemProp` D8:5000). These are independent native projections, not translated complete game code.

## Reproduction and blockers

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/bridge_ordinary_loop_anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
PYTHONPATH=.:tools python tools/mg06e_init_reference.py --rom /local/rom.zip --r04 /local/r04-private.zip --anchor /local/bridge_ordinary_loop_anchor.state
PYTHONPATH=.:tools python tools/mg06b_victory_reference.py --rom /local/rom.zip --fixtures /local/r04-private.zip --core /local/snes9x_libretro.so
```

Recover private R04/GD35 banks as previously documented. GD210 state SHA-256 and WRAM SHA-256 match the pinned values. Exact core SHA-256 `370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3`, size 3324096 bytes; KB inventory S3941 only stores metadata. Local search and Drive search for the named core and original archive found no binary. Network DNS unavailable in the execution environment. Do not substitute an unverified core, a fabricated trace or a skipped test for a live comparison. Remote CI only tests code without private assets; full homologation remains blocked.

## Final local test evidence
49 targeted passed; 399 asset-free CI passed / 31 deselected; strict C99 build and CTest 1/1; private regression 835 passed / 2 skipped in 109.34 s. See the checked-in logs.

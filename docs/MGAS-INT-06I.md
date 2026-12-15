# MGAS-INT-06I — reaction creation and bounded KO cancellation (partial)

Base `5535200ae49f87cc79818a3c19fff7ef82b9951b`, `experimental/mgas-int-06h`. C99, ABI4 unchanged. No promotion. Base ZIP SHA-256 and all source manifest entries verified. USA 1.0 ROM verified against pinned SHA-256; GD210 anchor state/WRAM verified by archived reference tool. KB consulted using `query_kb.py`: S3825:313–328,1224–1408,1473–1504; S4035:134–224,449–640. Reuse matrix consulted; no new infrastructure or changes to Rainbow Shell. Antigravity suspended.

## Scope

- `magitek_battle_check_retal_monsters`: C2:4C5B–4CC2 and C2:4EB2–4F08 (ordinary monster AI queue creation). Scan actors descending, resolve last attacker and clear retaliation-attacker mask, skip counter-to-counter unless death, respect disabled reactions and existing queue head, allocate highest free node and enqueue original RANDOM command with target and zero MP. Preserve normal nodes. Reject malformed attacker, invalid AI pointer, full ring/pool, overlapping chains, immediate action and player special reaction paths atomically. Does not execute AI or player relic/Retort/Interceptor reactions.
- Existing player aftermath invokes the scoped check before CheckDeadMonsters. Still rejects target with a valid retal script because execution is not implemented. Ordinary lethal single-Fight now permits a pending normal action of an otherwise supported monster after dry-run validation of its removal. The node remains until explicit renderer completion; then cancel its normal list with RemoveAllActions subset, preserve other lists and finish the existing bounded aftermath. Wrapped advance-wait, player pose, multiple KO and player KO are NOT implemented. No new signal or ABI change.
- Vacant-hand audit: in each of four archived starts, differences are in absent actor slot 3 only: hand 0 byte 0; hand 1 bytes 0,1,2,4. This is a diagnostic, not a fix; no captured values used in runtime. Instruction-boundary replay needed to identify later writers.

## Validation and limits

14 new synthetic tests, 41 directed including previous aftermath tests (4 private tests deselected). 496 asset-free CI passed, 43 deselected. Strict C99, CTest 1/1. Archived lists regression 8616/8636 selected bytes, victory 5778/5778 selected bytes, full save mirrors still differ by three bytes. No live differential for reaction/KO. No original animation, complete AfterAction2/EndAction, executable retaliation, player KO, multiple KO, spell execution, autonomous field return, leader selection, remaining events, or full ROM-free runtime. Original pinned Snes9x SHA-256 `370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3` remains unavailable after local and Drive filename search. The two live tests cannot be certified. Do not substitute a different core.

## Reproduction

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools python -m pytest -q tests/test_mgas_retal.py tests/test_mgas_aftermath.py -k 'not real_'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.sfc MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
PYTHONPATH=.:tools python tools/mg06h_reference.py --rom /local/rom.sfc --r04 /local/r04-private.zip --anchor /local/anchor.state
PYTHONPATH=.:tools python tools/mg06b_victory_reference.py --rom /local/rom.sfc --fixtures /local/r04-private.zip
```

## Final private regression

944 passed, 2 skipped in 105.85s. See `reports/MGAS-INT-06I-private.txt`. Both skips require the pinned live Snes9x core.

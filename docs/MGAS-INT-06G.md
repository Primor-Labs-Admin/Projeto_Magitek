# MGAS-INT-06G — ordinary spell/equipment projection and staged player aftermath (partial)

Base `b968d8b5850587e5ec7bec13d73fce84aecd6d9c`, branch `experimental/mgas-int-06f`. C99 / ABI4. Do not modify main/develop, prior checkpoints, Rainbow Shell or private data. No Antigravity or Godot. No playable release or complete homologation.

## Scope

- `magitek_battle_init_equip_masks`: S3961:609–621, S3414:225–233; reconstruct actor masks from ordinary actor identity, the original retained name word for temporary actors, and equipment effect bit. No captured actor masks supplied.
- `magitek_battle_init_equipped_inventory`: C2:546E–54C8, original reverse traversal of occupied party hand slots. Reuses the existing five-byte item projection and produces the sticky targeting byte for ordinary inventory. Vacant actor slots remain untouched; a skipped slot invalidates the target seed until a nonempty item reestablishes it. Refuse ambiguous empty-item reads. No fabricated residual bytes. These and the spell-list projections below are callable isolated APIs, not automatically run as part of the incomplete encounter initializer.
- `magitek_battle_init_master_magic` and `magitek_battle_init_actor_magic`: S4318:588–672 / C2:55F0–5749. Six original group orders, compact empty triples, inverse one-based indices and ordinary learned spell ID, target and MP cost; half/one MP relic behavior. Runtime disabled flag byte, learned count, Gogo, Esper and Lore lists, full `UpdateEnabledMagic`, spell effects/execution remain pending. Original actor list pointers are required. No use of captured state in native runtime.
- `magitek_battle_update_commands`: C2:527D–532B. Rotate the original command disabled byte; supported Imp, Silence, Morph, Runic/Bushido and ordinary targeting conditions. Does not execute the command or fully synthesize weapon effects.
- `magitek_battle_player_aftermath_begin` / `finish`: limited single-target Fight path derived from S3825:966–1024,1224–1408, S4035:134–224 and S3733:33–64. AfterAction1 wound/HP and death-mask projection; CheckRetal no-counter path (clear retaliation attacker mask if enabled); CheckDeadMonsters; renderer barrier; UpdateDead, command flags, last-attacker marker clearing, ordinary active-player release, bounded enemy KO ATB/flag cleanup. Reject linked actors, status effects, pending queues, multiple attackers, nonordinary targets, special event flags and executable counters. No counterattack creation, general queue removal, actual graphics script, ClearDef/NearFatal/obtained-items or complete original AfterAction2/EndAction. The KO target may remain present with the original stopped flags; further combat with remaining enemies is not certified. Neither player KO nor multi-KO continuation is supported.
- Encounter signal 10 (`MG_ENC_PLAYER_AFTER`) enters phase 6 after a supported hit; signal 11 (`MG_ENC_PLAYER_FINISH`) is an explicit host acknowledgement, not an inferred renderer result. Rejects other signals in phase 6, and rejects end-ready while a player action is active. Existing legacy hit APIs retained; structure layout unchanged. No real frame-level renderer or autonomous completion claim.

## Evidence and limits

`tools/mg06g_reference.py` verifies R04 provenance, ROM/state/WRAM SHA and GD210 anchor SHA/WRAM SHA. In four archived starts, invert selected output bytes before reconstructing 32 mask, 120 occupied hand, 5120 inventory, 432 master magic and 1944 actor magic bytes: 7648/7648 identical. This is not a fresh execution or instruction-boundary differential. The existing archived victory scope is 5778/5778; full save mirror still differs by three bytes in total (2, 0, 1) (see report). New aftermath tests are synthetic and do not validate animation or queue fidelity in the original game.

Pinned Snes9x core SHA-256 `370989f3d3873442299a6389718abb3bd369246daa1103b81f57c249bc1731b3` (3324096 bytes), originally `/home/kronn/Projetos/Projeto-Magitek/emu/snes9x_libretro.so`, remains unavailable after local and Drive filename search. GD210 anchor was recovered earlier and verified again. Never use a substitute core or archived WRAM as live execution evidence. No ROM, private fixtures, saves, extracted assets or binaries included.

## Reproduce

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/local/rom.zip MAGITEK_GD35_BANK=/local/gd35 MAGITEK_GD210_ANCHOR=/local/anchor.state MAGITEK_TEST_CORE=/local/snes9x_libretro.so python -m pytest -q -rs
PYTHONPATH=.:tools python tools/mg06g_reference.py --rom /local/rom.zip --r04 /local/r04-private.zip --anchor /local/anchor.state
```

Remaining: integrate list initialization into encounter, all equipment status/element/weapon effects, Esper/Lore/magic execution and runtime spell enablement; counterattack/KO action queues, real renderer feedback, complete scheduler and continuous battle; original graphical field restoration, leader and remaining event scripts; recover exact live core and run two GD210 tests. Do not promote.

## Final local evidence

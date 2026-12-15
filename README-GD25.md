# Projeto Magitek — GD25 experimental (GD16–GD25)

Base GD15 preserved. This is a source checkpoint and a private ROM data exploration tool, not a playable FF6 port. No copyrighted ROM, extracted graphics or save payloads are included. The exact USA 1.0 ROM hash is checked by the importer.

## Setup

```bash
python -m pip install -r requirements.txt
python tools/studio_import.py '/path/to/Final Fantasy III (USA)(Square)(24Mb).zip'
python tools/studio_field.py '/path/to/Final Fantasy III (USA)(Square)(24Mb).zip' --maps 0x12 0x13 0x14 0x15 0x16 0x27 0x28 0x29
make -C native
./build-godot.sh
GODOT=godot ./verify-godot.sh
```

`studio_field.py` always catalogs all 415 map records, including BG1/BG2/BG3 layouts where decodable, terrain tables, NPCs, chests, event triggers and exits. `--maps` limits PNG generation; omit it to generate all available BG1/BG2 previews. The first full PNG run hit the environment time limit; the selected eight-map run completed successfully. Use `--out` for an alternate private output directory. The Godot project reads `studio/local_assets/field_catalog.json` and the corresponding generated PNGs. This folder must never be distributed.

## What changed

- GD16: 16x32 padded pose previews from original six-offset formation and flip tables; 23 actor sets, 414 pose images/variants in sheets. DMA ordering checked against field/obj.asm; sampled visual inspection, not pixel-exact validation.
- GD17: documented field palette mapping for all 23 sets, soldier uses variant 0 (variant 1 documented); palettes represent selected defaults, not every runtime context.
- GD18: walking-position frames and mirrored variants available as pose sheets; no timing-accurate animation playback.
- GD19: graphics pointers, VRAM placement and 4bpp tiles decoded from original ROM.
- GD20: static BG1/BG2 rendering with palette and tile flips; separately rendered layers, 8 selected maps/16 images validated structurally. No BG3 art, priorities, HDMA, animated tiles or full compositing. 913 layout layer records decoded across 397 maps (390 BG1); 342 unique decompressed layouts. Missing/invalid layouts reported.
- GD21: 42 terrain tables decoded; all 415 map property records associated with a table. Raw two-plane 512-byte property tables.
- GD22: `magitek_probe_map_move` native read-only collision query uses original BG1 tile IDs and decoded property table, tested for actual Narshe data. Caller supplies z-level and occupied flag. No dynamic NPC/door collision, map wrapping or event handling. Not integrated into native field stepping; C++ binding and Godot controls written but not compiled/run in Godot.
- GD23: 2193 NPC records; initial event pointer, coordinates and graphic ID decoded. No spawn/visibility interpreter.
- GD24: 286 chest records, 1129 short entrances, 152 long entrances and 1164 event triggers; raw flags preserved. Long trigger length is inclusive per ASM. No transitions/treasure execution.
- GD25: 104 Python tests passed (including 7 tests on the private R04 fixture bank), 1 CTest session test passed; C99 build with -Werror. Seven scoped differential cases: 2 match, 4 divergent, 1 incomplete. No new campaign saves.

## Sources

Local `ffvi-main.zip` (everything8215/drmprod fork): `notes/rom-map.txt`, `src/field/map.asm`, `src/field/scroll.asm`, `src/field/obj.asm`, `src/field/sprite_data.asm`, `src/field/player.asm`, `src/field/entrance.asm`, `include/event/npc_prop.inc`, `include/field/{short_entrance,long_entrance,treasure_prop,map_tile_prop,map_tileset,sub_tilemap}.inc`, `include/gfx/{map_sprite_gfx,map_sprite_pal}.inc`. Preserve upstream GPL-3.0 notices. No external recompilation project code used.

## Testing

```bash
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
MAGITEK_TEST_ROM=/path/to/rom.zip python -m pytest -q
cmake -S . -B build-test && cmake --build build-test && ctest --test-dir build-test --output-on-failure
```

Private fixture tests require the R04 fixture ZIP unpacked in root; the differential script requires the hash-pinned reference core and extracted ROM. Neither fixture payloads nor reference emulator are shipped. Godot and godot-cpp are absent in the present environment; UI and GDExtension remain unverified. No gameplay fidelity improvement claimed from the read-only map probe.

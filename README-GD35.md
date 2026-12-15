# Projeto Magitek — GD35 Experimental

GD26–GD35 development checkpoint based on GD25. This is a native-core and field-research tool; not a playable FF6 port. GPL-3.0 upstream notices preserved. No third-party noncommercial recompilation code is used. No ROM or proprietary extracted images, emulator binaries or save states are distributed in this source package.

## Run locally

```bash
python -m pip install -r requirements.txt
ROM='/path/to/Final Fantasy III (USA)(Square)(24Mb).zip'
python tools/studio_import.py "$ROM"
python tools/studio_field.py "$ROM" --maps 0x12 0x13 0x27
python tools/studio_scene.py "$ROM" --out studio/local_assets --maps 0x12 0x13 0x27 --ticks 2
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
./build-godot.sh
GODOT=godot ./verify-godot.sh
```

Godot 4.3 and matching godot-cpp are needed for the graphical interface. They were not available here; git DNS failure is recorded in `reports/GD35-godot-dependencies.txt`. The `.gdextension` and GDScript were written but neither compiled nor executed in Godot. The native C99 and standalone C++17 session were compiled and tested.

## Implementations and scope

- GD26: 2bpp BG3 graphics and 64-metatile palette/flip formation decoded from original ROM. 135 of 415 map records have nonzero BG3 layouts with complete static graphics; 280 have empty layout. Sample renders, not full visual validation. BG3 graphics index 18 is not used by the decoded layouts and did not decompress within its documented region; not silently repaired.
- GD27: 20 BG1/BG2 animation table indices, six BG3 indices, 16 initial 128-byte BG1/BG2 transfers and eight cyclic updates; original 16-bit accumulator/phase masks. Selected phase applied to static previews. No independent IRQ scheduler or palette animation engine. `--ticks` means DMA invocations, not video frames.
- GD28: separate high/low tile priority planes, Mode 1 BG3 foreground bit and alpha composition. Full map preview uses zero scroll. Reference-conditioned viewport handles the normal field window, scanline main-screen masks, scroll origin, active palette and animation counters. No dynamic sprites, full windows, HDMA scroll effects, or color math.
- GD29: no-vehicle movement and special animation position selectors from `UpdateObjFrame`; tested as isolated helpers. No integrated object animation queue or vehicle playback.
- GD30: 415 map IDs, 1281 directed raw entrance edges, 74 targets outside this catalog; shortest potential path via BFS. No event/party gating, world map execution or entrance interpreter.
- GD31: added opt-in `magitek_step_map` single-frame native API, real BG1 terrain checks at tile boundaries, fixed caller-provided Z (0..3, including observed both-level state), optional captured occupancy mask. Old `magitek_step` behavior and state layout/ABI preserved. No dynamic object map writes, wrapping, door events, automatic height updates, or map transitions. GDExtension binding and diagnostic controls written, not tested in Godot. Legacy API remains intentionally unmodified.
- GD32: all 2193 NPC records decode initial switch, palette, scrolling, speed, movement, priority, animation and other bit fields. `npc_enabled` reads the exact `GetNPCSwitch0` bit. Initial flag prediction is not runtime visibility; no dynamic event engine. UI displays raw destinations and flag counts if WRAM context is available.
- GD33: three real reference captures compared against reconstructed backgrounds using the same saved camera/active palette/counters, not autonomous native frames. Pixel match 88.13%, 83.79%, 88.96%; baseline before alignment/window/RGB565 correction 11.36%, 6.67%, 9.41%. Not an estimate of whole-port completion. Old seven scoped movement cases remain 2 match/4 divergent/1 incomplete for both paths. Four additional bridge cases: legacy 2 match/2 divergent; collision opt-in 3 match/1 divergent. One real wall now blocks correctly. Right turn has cached-coordinate lag in reference, unresolved.
- GD34: Godot/godot-cpp absent; git ls-remote failed DNS. Native build and independent C++ session pass; extension/UI not homologated.
- GD35: 146 Python tests passed (42 additional over GD25), one CTest passed. Seven new real reference states on the unmodified ROM, two deterministic replay passes compare state/WRAM/SRAM/framebuffer hashes. 53 new-series verified reference states plus 50 legacy records with classification caveats = 103 accumulated records; not 103 unique campaign milestones. The new states are emulator snapshots, not native or ordinary save-point saves. Separate private fixture ZIP.

## Reproduce tests

```bash
MAGITEK_TEST_ROM="$ROM" MAGITEK_GD35_BANK=/private/gd35-fixtures python -m pytest -q
cmake -S . -B build-test && cmake --build build-test && ctest --test-dir build-test --output-on-failure
```

The R04 private fixture tests require `fixtures/r04/manifest.json` and referenced payloads. Other private reference commands:

```bash
python tools/gd35_extend_bank.py --rom "$ROM" --core /private/snes9x_libretro.so --bank /private/r04 --out /private/gd35-new
python tools/gd35_reference.py --rom "$ROM" --core /private/snes9x_libretro.so --bank /private/r04 --report reports/local-reference.json --private-out /private/gd35-previews
python tools/gd35_bridge_compare.py --rom "$ROM" --core /private/snes9x_libretro.so --bank /private/gd35-new --report reports/local-bridge.json
```

The original seven-case `tools/r04_diff_audit.py` expects the raw SFC, not ZIP. The GD35 tools accept the hash-pinned ROM ZIP or raw SFC. Keep `studio/local_assets`, all state/SRAM files, screenshots and ROM private.

## Upstream sources used

`ffvi-main.zip` (everything8215/drmprod fork): `src/field/{map,anim,obj,event,hdma,reset,player}.asm`, `map_bg_anim_prop.asm`, `map_bg3_anim_prop.asm`, `notes/{rom-map,field-ram}.txt`, `include/event/npc_prop.inc`. The local imported ROM supplies actual bytes. No claimed independent provenance for fork-derived data. See `docs/LICENSE-UPSTREAM-GPL-3.0.txt`.

## Next

GD36: investigate exact player tile-cache refresh ordering and the 1–2 frame input delay. GD37: automatic height and object map mutation. GD38: real entrance selection/transition (separate event conditions). GD39: initial event dispatch and deterministic route continuation. GD40: dynamic NPC rendering. GD41: color math and per-line scroll. GD42: Godot actual build/smoke when dependencies accessible. GD43: full scene integration and regressions. Preserve GD25 and GD35 snapshots; do not mark gameplay equivalent until differential evidence.

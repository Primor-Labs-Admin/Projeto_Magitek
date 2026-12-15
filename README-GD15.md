# Magitek Studio — GD15 experimental (GD02–GD15 partial series)

This checkpoint extends GD01, preserving R04-B02 C99. It is a developer laboratory, not a playable FF6 port. No ROM, game graphics, or save-state payloads are included. Do not redistribute local imported assets.

## Local setup (Linux, Godot 4.3 Compatibility)

Requirements: Python 3 + Pillow, CMake, C/C++ compiler, Git, Godot 4.3, godot-cpp compatible with Godot 4.3. `GODOT_CPP_REF` may be set to a compatible tag/branch; preferably use the matching pinned version. Godot and godot-cpp were unavailable in the build environment and GitHub DNS failed. No claim of Godot compilation or execution is made.

```sh
python -m pip install -r requirements.txt
python tools/studio_import.py '/path/to/Final Fantasy III (USA)(Square)(24Mb).zip'
./build-godot.sh
GODOT=godot ./verify-godot.sh
```

Then import `studio/project.godot`. The catalog can also be opened without the native extension (no simulated state is shown). Generated `studio/local_assets/` remains private. If Godot executable is `godot4`, set `GODOT=godot4`. Do not rename a different engine version as 4.3. Use a Python venv if your distribution prevents system pip installations.

## Tools
- Read-only WRAM (128 bytes per UI read), actor record (37 bytes), coordinates, frame step, synthetic collision draft export.
- Exact ROM SHA-256 check; 23 field sprite atlas previews, 415 map property records, 390 pseudocolor BG1 tile-ID images, 415 map startup pointers. No reconstructed map art or full animation. Special actor palettes are fallback palette 0; only the first 14 use a named documented default mapping.
- Map preview color denotes tile ID, not terrain or passability. Dimensions inferred from field RAM documentation, not verified visually against original. Zero/out-of-range layouts or too-short decoded blocks omitted. Event pointers are offsets relative to CA:0000, not interpreted event bytecode.
- Battle helper combines two isolated native arithmetic functions, not a validated attack pipeline. WRAM import is not SRAM/save-state import. Event and collision drafts are separate from actual game scripts and collision engine.
- UI window size presets and local OGG playback are prototypes, not original widescreen/audio support.

## Sources
Local archive `ffvi-main.zip` (everything8215 disassembly fork): `notes/rom-map.txt`, `notes/field-ram.txt`, `src/field/sprite_data.asm`, `src/field/map.asm`, `src/gfx/map_sprite_pal.asm`, `src/event/map_init_event.asm`, `tools/ff6_lzss.py` (format reference). Preserve upstream notices and GPL-3.0 license in `docs/` for derivative source; no third-party recompilation project code integrated. Private reference ROM SHA-256 is enforced by import tool.

## Test reproduction
```sh
make -C native
MAGITEK_TEST_ROM=/path/to/rom.zip python -m pytest -q tests/test_studio_import.py tests/test_r04_native.py tests/test_b02_collision.py
cmake -S . -B build-test && cmake --build build-test && ctest --test-dir build-test --output-on-failure
```
The seven fixture metadata/hash tests need the private R04 fixture archive unpacked in the project root; remove it before distribution. The Godot smoke test must still be run in a compatible environment. Full gameplay differential tests not rerun. Prior R04 divergences remain open.

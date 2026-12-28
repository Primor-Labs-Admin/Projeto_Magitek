CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Iinclude -fPIC
SRCS = src/magitek_core.c src/magitek_field.c src/magitek_menu.c src/magitek_battle.c src/magitek_battle_init.c src/magitek_victory.c src/magitek_encounter.c src/magitek_event.c src/magitek_map.c src/magitek_object.c src/magitek_shared.c src/magitek_assets.c src/magitek_persistence.c src/magitek_render.c src/shared/external_pcm.c src/magitek_audio.c vendor/lakesnes/apu.c vendor/lakesnes/dsp.c vendor/lakesnes/spc.c vendor/lakesnes/statehandler.c src/magitek_gfx.c src/magitek_ai.c src/magitek_c2.c src/magitek_c2b.c src/magitek_c2c.c src/magitek_c2d.c src/magitek_c2e.c src/magitek_c2f.c src/magitek_c2g.c src/magitek_c2h.c src/magitek_hw.c src/magitek_d4.c src/magitek_c3.c src/magitek_c3b.c src/magitek_c3c.c src/magitek_c3d.c src/magitek_c3e.c src/magitek_c3f.c src/magitek_c3g.c src/magitek_c3h.c src/magitek_c0.c src/magitek_c0b.c src/magitek_c0c.c src/magitek_c0d.c src/magitek_c0e.c src/magitek_c0f.c src/magitek_c0g.c src/magitek_c0h.c src/magitek_c0i.c src/magitek_c0j.c src/magitek_c1.c src/magitek_c1b.c src/magitek_c1c.c src/magitek_c1d.c src/magitek_c1e.c src/magitek_c1f.c src/magitek_c1g.c src/magitek_c1h.c src/magitek_c1i.c src/magitek_c1j.c src/magitek_c1k.c src/magitek_c1l.c src/magitek_c1m.c src/magitek_c1n.c src/magitek_c1o.c src/magitek_c1p.c src/magitek_game.c src/magitek_7e.c src/magitek_c5.c src/magitek_e5.c src/magitek_ee.c src/magitek_eeb.c src/magitek_eec.c src/magitek_eed.c src/magitek_eee.c src/magitek_mods.c
OBJS = build/magitek_core.o build/magitek_field.o build/magitek_menu.o build/magitek_battle.o build/magitek_battle_init.o build/magitek_victory.o build/magitek_encounter.o build/magitek_event.o build/magitek_map.o build/magitek_object.o build/magitek_shared.o build/magitek_assets.o build/magitek_persistence.o build/magitek_render.o build/external_pcm.o build/magitek_audio.o build/lake_apu.o build/lake_dsp.o build/lake_spc.o build/lake_statehandler.o build/magitek_gfx.o build/magitek_ai.o build/magitek_c2.o build/magitek_c2b.o build/magitek_c2c.o build/magitek_c2d.o build/magitek_c2e.o build/magitek_c2f.o build/magitek_c2g.o build/magitek_c2h.o build/magitek_hw.o build/magitek_d4.o build/magitek_c3.o build/magitek_c3b.o build/magitek_c3c.o build/magitek_c3d.o build/magitek_c3e.o build/magitek_c3f.o build/magitek_c3g.o build/magitek_c3h.o build/magitek_c0.o build/magitek_c0b.o build/magitek_c0c.o build/magitek_c0d.o build/magitek_c0e.o build/magitek_c0f.o build/magitek_c0g.o build/magitek_c0h.o build/magitek_c0i.o build/magitek_c0j.o build/magitek_c1.o build/magitek_c1b.o build/magitek_c1c.o build/magitek_c1d.o build/magitek_c1e.o build/magitek_c1f.o build/magitek_c1g.o build/magitek_c1h.o build/magitek_c1i.o build/magitek_c1j.o build/magitek_c1k.o build/magitek_c1l.o build/magitek_c1m.o build/magitek_c1n.o build/magitek_c1o.o build/magitek_c1p.o build/magitek_game.o build/magitek_7e.o build/magitek_c5.o build/magitek_e5.o build/magitek_ee.o build/magitek_eeb.o build/magitek_eec.o build/magitek_eed.o build/magitek_eee.o build/magitek_mods.o

all: build/libmagitek.so build/magitek_native

build:
	mkdir -p build

build/magitek_core.o: src/magitek_core.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_field.o: src/magitek_field.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_menu.o: src/magitek_menu.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_battle.o: src/magitek_battle.c include/magitek.h include/magitek_assets.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_battle_init.o: src/magitek_battle_init.c include/magitek_battle_init.h include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_victory.o: src/magitek_victory.c include/magitek_encounter.h include/magitek_victory.h include/magitek.h include/magitek_assets.h include/magitek_shared.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_encounter.o: src/magitek_encounter.c include/magitek_battle_init.h include/magitek_encounter.h include/magitek_victory.h include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_event.o: src/magitek_event.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_map.o: src/magitek_map.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_object.o: src/magitek_object.c include/magitek.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_shared.o: src/magitek_shared.c include/magitek_shared.h $(wildcard include/shared/*.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_assets.o: src/magitek_assets.c include/magitek_assets.h include/magitek_shared.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_persistence.o: src/magitek_persistence.c include/magitek_persistence.h include/magitek.h $(wildcard include/shared/*.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_render.o: src/magitek_render.c include/magitek_render.h include/magitek_audio.h include/magitek_assets.h include/magitek_shared.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/external_pcm.o: src/shared/external_pcm.c include/shared/external_pcm.h | build
	$(CC) $(CFLAGS) -Iinclude/shared -c $< -o $@

build/magitek_audio.o: src/magitek_audio.c include/magitek_audio.h $(wildcard vendor/lakesnes/*.h) | build
	$(CC) $(CFLAGS) -Ivendor/lakesnes -c $< -o $@

build/lake_%.o: vendor/lakesnes/%.c $(wildcard vendor/lakesnes/*.h) | build
	$(CC) $(CFLAGS) -c $< -o $@

build/libmagitek.so: $(OBJS)
	$(CC) -shared $(OBJS) -o $@

build/magitek_native: $(OBJS) src/magitek_cli.c include/magitek.h
	$(CC) $(CFLAGS) $(OBJS) src/magitek_cli.c -o $@

clean:
	rm -rf build

build/magitek_gfx.o: src/magitek_gfx.c include/magitek_gfx.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_ai.o: src/magitek_ai.c include/magitek_ai.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2.o: src/magitek_c2.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2b.o: src/magitek_c2b.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2c.o: src/magitek_c2c.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2d.o: src/magitek_c2d.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2e.o: src/magitek_c2e.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2f.o: src/magitek_c2f.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2g.o: src/magitek_c2g.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c2h.o: src/magitek_c2h.c include/magitek_c2.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_hw.o: src/magitek_hw.c include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_d4.o: src/magitek_d4.c include/magitek_c3.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c3.o: src/magitek_c3.c include/magitek_c3.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c3b.o: src/magitek_c3b.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c3c.o: src/magitek_c3c.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c3d.o: src/magitek_c3d.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c3e.o: src/magitek_c3e.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c3f.o: src/magitek_c3f.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c3g.o: src/magitek_c3g.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_game.o: src/magitek_game.c include/magitek_game.h include/magitek_c0.h include/magitek_c1.h include/magitek_c2.h include/magitek_c3.h include/magitek_7e.h include/magitek_e5.h include/magitek_ee.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_7e.o: src/magitek_7e.c include/magitek_7e.h include/magitek_c1.h include/magitek_c3.h include/magitek_ee.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c5.o: src/magitek_c5.c include/magitek_c5.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_e5.o: src/magitek_e5.c include/magitek_e5.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c3h.o: src/magitek_c3h.c include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0.o: src/magitek_c0.c include/magitek_c0.h include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0c.o: src/magitek_c0c.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0d.o: src/magitek_c0d.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0e.o: src/magitek_c0e.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0f.o: src/magitek_c0f.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0g.o: src/magitek_c0g.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0h.o: src/magitek_c0h.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0i.o: src/magitek_c0i.c include/magitek_c0.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0j.o: src/magitek_c0j.c include/magitek_c0.h include/magitek_hw.h include/magitek_c3.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1.o: src/magitek_c1.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1b.o: src/magitek_c1b.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1c.o: src/magitek_c1c.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1d.o: src/magitek_c1d.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1e.o: src/magitek_c1e.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c1f.o: src/magitek_c1f.c include/magitek_c1.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c1g.o: src/magitek_c1g.c include/magitek_c0.h include/magitek_c1.h include/magitek_c2.h include/magitek_c3.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c1h.o: src/magitek_c1h.c include/magitek_c1.h include/magitek_c3.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/magitek_c1i.o: src/magitek_c1i.c include/magitek_c1.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1j.o: src/magitek_c1j.c include/magitek_c1.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1k.o: src/magitek_c1k.c include/magitek_c1.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1l.o: src/magitek_c1l.c include/magitek_c1.h include/magitek_c3.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1m.o: src/magitek_c1m.c include/magitek_c1.h include/magitek_c3.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1n.o: src/magitek_c1n.c include/magitek_c1.h include/magitek_c3.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1o.o: src/magitek_c1o.c include/magitek_c1.h include/magitek_c2.h include/magitek_c3.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c1p.o: src/magitek_c1p.c include/magitek_c1.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_c1_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_ee.o: src/magitek_ee.c include/magitek_ee.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_ee_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_eeb.o: src/magitek_eeb.c include/magitek_ee.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_ee_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_eec.o: src/magitek_eec.c include/magitek_ee.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_ee_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_eed.o: src/magitek_eed.c include/magitek_ee.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_ee_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_mods.o: src/magitek_mods.c include/magitek_mods.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_eee.o: src/magitek_eee.c include/magitek_ee.h include/magitek_c0.h include/magitek_c3.h include/magitek_hw.h include/magitek_ee_piece.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/magitek_c0b.o: src/magitek_c0b.c include/magitek_c0.h include/magitek_c3.h include/magitek_c2.h include/magitek_hw.h | build
	$(CC) $(CFLAGS) -c $< -o $@

CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Iinclude -fPIC
SRCS = src/magitek_core.c src/magitek_field.c src/magitek_menu.c src/magitek_battle.c src/magitek_event.c src/magitek_map.c src/magitek_object.c src/magitek_shared.c src/magitek_assets.c src/magitek_persistence.c src/magitek_gfx.c src/magitek_ai.c
OBJS = build/magitek_core.o build/magitek_field.o build/magitek_menu.o build/magitek_battle.o build/magitek_event.o build/magitek_map.o build/magitek_object.o build/magitek_shared.o build/magitek_assets.o build/magitek_persistence.o build/magitek_gfx.o build/magitek_ai.o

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

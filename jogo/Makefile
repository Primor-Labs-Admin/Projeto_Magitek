# Jogo do Projeto Magitek (Linux, SDL2).  make -C jogo   ->   jogo/build/magitek
CC ?= cc
CFLAGS ?= -O2
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2)
SDL_LIBS ?= $(shell pkg-config --libs sdl2)
AVISOS ?= -Wall -Wextra -Wno-format-truncation
LAKE = ../oracle/lakesnes
FONTES = principal.c inicio.c mods.c menu.c conversa.c pausa.c loja.c batalha.c batalha_leitura.c tela.c filtro.c musica.c png.c dados.c gravador.c nucleo.c nucleo_ppu.c campo_fora.c
# ppu.c e largo.c entram por nucleo_ppu.c
NUCLEO = $(filter-out ppu.c,$(notdir $(wildcard $(LAKE)/*.c)))
OBJ = $(addprefix build/,$(FONTES:.c=.o)) $(addprefix build/lake_,$(NUCLEO:.c=.o))

build/magitek: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(SDL_LIBS) -lz -lm

build/tela.o: $(wildcard fontes/*.ttf arte/*.png)
build/musica.o: arte/musica.wav
build/nucleo_ppu.o: nucleo_ppu.c $(wildcard $(LAKE)/*) nucleo.h largo.c largo.h | build
	$(CC) -std=gnu99 $(CFLAGS) -w -I$(LAKE) -c -o $@ $<
build/campo_fora.o: campo_fora.c ../native/src/magitek_c0e.c largo.h nucleo.h | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -Wno-parentheses -isystem $(LAKE) -I../native/include -c -o $@ $<
build/%.o: %.c $(wildcard *.h) | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -isystem $(LAKE) $(SDL_CFLAGS) -c -o $@ $<
build/lake_%.o: $(LAKE)/%.c $(wildcard $(LAKE)/*.h) | build
	$(CC) -std=gnu99 $(CFLAGS) -w -I$(LAKE) -c -o $@ $<
build:
	mkdir -p build
clean:
	rm -rf build
.PHONY: clean

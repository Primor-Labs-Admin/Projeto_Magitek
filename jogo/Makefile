# Jogo do Projeto Magitek (SDL2).
#   Linux:    make -C jogo                                ->  jogo/build/magitek
#   Windows:  make -C jogo windows SDL_WIN=.../x86_64-w64-mingw32  ->  jogo/build/win/Magitek.exe
# O do Windows e montado no Linux, com o mingw-w64 e o pacote SDL2-devel-*-mingw da SDL. Tudo dentro de um so .exe.
CC ?= cc
CFLAGS ?= -O2
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2)
SDL_LIBS ?= $(shell pkg-config --libs sdl2)
AVISOS ?= -Wall -Wextra -Wno-format-truncation
LAKE = ../oracle/lakesnes
FONTES = principal.c inicio.c mods.c menu.c arvore.c conversa.c fala.c pausa.c loja.c batalha.c batalha_leitura.c tela.c filtro.c musica.c png.c dados.c gravador.c nucleo.c nucleo_ppu.c campo_fora.c sem_processador.c
# ppu.c, largo.c e luta_larga.c entram por nucleo_ppu.c
# o jogo reescrito em C (native/). So estes arquivos: os antigos de native/ sao GPL-3.0 (THIRD_PARTY_NOTICES.md).
PARTES_C = $(notdir $(wildcard $(foreach b,c0 c1 c2 c3 c5 d4 e5 ee 7e game hw spc mods,../native/src/magitek_$(b).c ../native/src/magitek_$(b)?.c)))
INC_C = -I../native/include -Ibuild
# sem ppu.c (entra por nucleo_ppu.c) e sem os dois processadores: ver sem_processador.c
NUCLEO = $(filter-out ppu.c cpu.c spc.c,$(notdir $(wildcard $(LAKE)/*.c)))
OBJ = $(addprefix build/,$(FONTES:.c=.o)) $(addprefix build/lake_,$(NUCLEO:.c=.o)) $(addprefix build/,motor_c.o som_c.o $(PARTES_C:.c=.o))

all: build/magitek
build/magitek: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(SDL_LIBS) -lz -lm

build/tela.o: $(wildcard fontes/*.ttf arte/*.png)
build/musica.o: arte/musica.wav
build/nucleo_ppu.o: nucleo_ppu.c $(wildcard $(LAKE)/*) nucleo.h largo.c largo.h luta_larga.c | build
	$(CC) -std=gnu99 $(CFLAGS) -w -I$(LAKE) -c -o $@ $<
build/campo_fora.o: campo_fora.c ../native/src/magitek_c0e.c largo.h nucleo.h | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -Wno-parentheses -isystem $(LAKE) -I../native/include -c -o $@ $<
build/%.o: %.c $(wildcard *.h) | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -isystem $(LAKE) $(SDL_CFLAGS) -c -o $@ $<
build/codigo_da_rom.h: ../docs/descompilacao/rotinas.tsv | build
	awk 'BEGIN { print "static const struct { uint32_t ini, fim; } codigo_da_rom[] = {" } /^[C-F]/ { print "{0x" $$1 " - 0xC00000, 0x" $$1 " - 0xC00000 + " $$2 "}," } END { print "};" }' $< > $@
build/motor_c.o build/som_c.o: build/%.o: %.c motor_c.h som_c.h nucleo.h build/codigo_da_rom.h $(wildcard ../native/include/*.h)
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(INC_C) -isystem $(LAKE) -c -o $@ $<
build/magitek_%.o: ../native/src/magitek_%.c $(wildcard ../native/include/*.h) | build
	$(CC) -std=c99 $(CFLAGS) $(AVISOS) $(INC_C) -c -o $@ $<
build/confere_motor build/confere_ponto: build/%: ../tools/jogo/%.c build/nucleo.o build/nucleo_ppu.o build/campo_fora.o $(addprefix build/lake_,cpu.o spc.o $(NUCLEO:.c=.o)) $(addprefix build/,motor_c.o som_c.o $(PARTES_C:.c=.o))
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -isystem $(LAKE) -o $@ $^ -lm
build/lake_%.o: $(LAKE)/%.c $(wildcard $(LAKE)/*.h) | build
	$(CC) -std=gnu99 $(CFLAGS) -w -I$(LAKE) -c -o $@ $<

MINGW ?= x86_64-w64-mingw32-
VERSAO ?= 0.0.0
virgula := ,
OBJ_WIN = $(addprefix build/win/,$(FONTES:.c=.o) escolhe.o magitek.res) $(addprefix build/win/lake_,$(NUCLEO:.c=.o)) $(addprefix build/win/,motor_c.o som_c.o $(PARTES_C:.c=.o))
AVISOS_WIN ?= $(AVISOS)
CFLAGS_WIN = -std=gnu99 $(CFLAGS) -D__USE_MINGW_ANSI_STDIO=1
windows: build/win/Magitek.exe
build/win/Magitek.exe: $(OBJ_WIN)
	$(MINGW)gcc $(CFLAGS) -static -mwindows -o $@ $(OBJ_WIN) -L$(SDL_WIN)/lib -lmingw32 -lSDL2main -lSDL2 -lz -lm \
	  -lcomdlg32 -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid
	$(MINGW)strip $@
build/win/tela.o: $(wildcard fontes/*.ttf arte/*.png)
build/win/musica.o: arte/musica.wav
build/win/nucleo_ppu.o: nucleo_ppu.c $(wildcard $(LAKE)/*) nucleo.h largo.c largo.h luta_larga.c | build/win
	$(MINGW)gcc $(CFLAGS_WIN) -w -I$(LAKE) -c -o $@ $<
build/win/campo_fora.o: campo_fora.c ../native/src/magitek_c0e.c largo.h nucleo.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -Wno-parentheses -isystem $(LAKE) -I../native/include -c -o $@ $<
build/win/%.o: %.c $(wildcard *.h windows/*.h) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -isystem $(LAKE) -isystem $(SDL_WIN)/include/SDL2 -c -o $@ $<
build/win/escolhe.o: windows/escolhe.c windows/escolhe.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -c -o $@ $<
build/win/magitek.res: windows/magitek.rc windows/magitek.manifest windows/magitek.ico | build/win
	$(MINGW)windres -Iwindows -DVERSAO_NUM=$(subst .,$(virgula),$(VERSAO)) -O coff -o $@ $<
build/win/motor_c.o build/win/som_c.o: build/win/%.o: %.c motor_c.h som_c.h nucleo.h build/codigo_da_rom.h $(wildcard ../native/include/*.h) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) $(INC_C) -isystem $(LAKE) -c -o $@ $<
build/win/magitek_%.o: ../native/src/magitek_%.c $(wildcard ../native/include/*.h) | build/win
	$(MINGW)gcc -std=c99 $(CFLAGS) $(AVISOS_WIN) $(INC_C) -c -o $@ $<
build/win/lake_%.o: $(LAKE)/%.c $(wildcard $(LAKE)/*.h) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) -w -I$(LAKE) -c -o $@ $<
build build/win:
	mkdir -p $@
clean:
	rm -rf build
.PHONY: all clean windows

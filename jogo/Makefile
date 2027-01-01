# Jogo do Projeto Magitek (SDL2).
#   Linux:    make -C jogo                                ->  jogo/build/magitek
#   Windows:  make -C jogo windows SDL_WIN=.../x86_64-w64-mingw32  ->  jogo/build/win/Magitek.exe
# O do Windows e montado no Linux, com o mingw-w64 e o pacote SDL2-devel-*-mingw da SDL. Tudo dentro de um so .exe.
VERSAO ?= 0.0.0
CC ?= cc
CFLAGS ?= -O2
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2)
SDL_LIBS ?= $(shell pkg-config --libs sdl2)
# libvpx le os filmes em VP9 do pacote. Sem ela o jogo se monta igual, e so le os .mpg
VPX_CFLAGS ?= $(shell pkg-config --exists vpx 2>/dev/null && pkg-config --cflags vpx || echo -DSEM_VP9)
VPX_LIBS ?= $(shell pkg-config --libs vpx 2>/dev/null)
# no Windows: a pasta com include/ e lib/ da libvpx (so o leitor de VP9)
VPX_WIN ?=
AVISOS ?= -Wall -Wextra -Wno-format-truncation
FONTES = principal.c inicio.c chamado.c envio.c mods.c menu.c arvore.c conversa.c fala.c pausa.c loja.c batalha.c batalha_leitura.c luta3d.c vp9.c sala3d.c arquivos.c tela.c placa.c filtro.c musica.c sons.c linha.c png.c dados.c gravador.c nucleo.c ritmo.c imagem.c console.c video.c chip_som.c campo_fora.c
# largo.c e luta_larga.c entram por imagem.c, menu_telas.c por menu.c
# o jogo reescrito em C (native/). So estes arquivos: os antigos de native/ sao GPL-3.0 (THIRD_PARTY_NOTICES.md).
PARTES_C = $(notdir $(wildcard $(foreach b,c0 c1 c2 c3 c5 d4 e5 ee 7e game hw spc mods,../native/src/magitek_$(b).c ../native/src/magitek_$(b)?.c)))
INC_C = -I../native/include -Ibuild
OBJ = $(addprefix build/,$(FONTES:.c=.o)) $(addprefix build/,motor_c.o som_c.o espelho.o $(PARTES_C:.c=.o) audio.o)

all: build/magitek
build/magitek: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(SDL_LIBS) $(VPX_LIBS) -lz -lm

# a versao que o programa mostra: so refaz quem a usa, e so quando ela muda
build/versao.h: SEMPRE | build
	@echo '#define VERSAO_PROGRAMA "$(VERSAO)"' > $@.novo; cmp -s $@.novo $@ && rm $@.novo || mv $@.novo $@
build/chamado.o build/win/chamado.o: build/versao.h
build/tela.o: $(wildcard fontes/*.ttf arte/*.png)
build/musica.o: arte/musica.wav
build/imagem.o: largo.c luta_larga.c
build/menu.o: menu_telas.c
build/campo_fora.o: campo_fora.c ../native/src/magitek_c0e.c largo.h nucleo.h console.h video.h | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -Wno-parentheses -I../native/include -c -o $@ $<
build/%.o: %.c $(wildcard *.h) | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(SDL_CFLAGS) -c -o $@ $<
build/vp9.o: vp9.c vp9.h | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(VPX_CFLAGS) -c -o $@ $<
build/audio.o: externo/audio.c $(wildcard externo/*) | build
	$(CC) -std=gnu99 $(CFLAGS) -w -c -o $@ $<
build/sons.o build/linha.o: build/%.o: %.c arquivos.h sons.h linha.h espelho.h sons_texto.h som_c.h console.h sistema.h ../native/include/magitek_spc.h | build
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(SDL_CFLAGS) $(INC_C) -c -o $@ $<
build/codigo_da_rom.h: ../docs/descompilacao/rotinas.tsv | build
	awk 'BEGIN { print "static const struct { uint32_t ini, fim; } codigo_da_rom[] = {" } /^[C-F]/ { print "{0x" $$1 " - 0xC00000, 0x" $$1 " - 0xC00000 + " $$2 "}," } END { print "};" }' $< > $@
build/motor_c.o build/som_c.o build/espelho.o: build/%.o: %.c motor_c.h som_c.h espelho.h ritmo.h nucleo.h console.h video.h chip_som.h build/codigo_da_rom.h $(wildcard ../native/include/*.h)
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(INC_C) -c -o $@ $<
build/magitek_%.o: ../native/src/magitek_%.c $(wildcard ../native/include/*.h) | build
	$(CC) -std=c99 $(CFLAGS) $(AVISOS) $(INC_C) -c -o $@ $<
JOGO_SO = $(addprefix build/,nucleo.o imagem.o console.o video.o chip_som.o campo_fora.o motor_c.o som_c.o $(PARTES_C:.c=.o))
build/confere_ponto: ../tools/jogo/confere_ponto.c $(JOGO_SO)
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -o $@ $^ -lm
build/confere_espelho: ../tools/jogo/confere_espelho.c build/espelho.o $(JOGO_SO)
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) $(INC_C) -I. -o $@ $^ -lm
build/confere_motor: ../tools/jogo/confere_motor.c $(JOGO_SO)
build/jogo_em_c: ../tools/descomp/jogo_em_c.c $(JOGO_SO)
build/confere_maquina: ../tools/jogo/confere_maquina.c build/video.o build/chip_som.o
build/confere_motor build/jogo_em_c build/confere_maquina:
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -o $@ $^ -lm

# o jogo em C como biblioteca, para tools/autoplay e tools/bancada_replay.py
SO_C = $(patsubst build/%.o,build/pic/%.o,$(JOGO_SO)) build/pic/jogador.o
build/jogador.so: $(SO_C)
	$(CC) -shared -o $@ $^ -lm
build/pic/jogador.o: ../tools/autoplay/nucleo.c motor_c.h nucleo.h console.h | build/pic
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -fPIC -c -o $@ $<
build/pic/imagem.o: largo.c luta_larga.c
build/pic/magitek_%.o: ../native/src/magitek_%.c $(wildcard ../native/include/*.h) | build/pic
	$(CC) -std=c99 $(CFLAGS) $(AVISOS) $(INC_C) -fPIC -c -o $@ $<
build/pic/%.o: %.c build/codigo_da_rom.h $(wildcard *.h ../native/include/*.h) | build/pic
	$(CC) -std=gnu99 $(CFLAGS) $(AVISOS) -Wno-parentheses $(INC_C) -fPIC -c -o $@ $<

MINGW ?= x86_64-w64-mingw32-
virgula := ,
OBJ_WIN = $(addprefix build/win/,$(FONTES:.c=.o) escolhe.o magitek.res audio.o) $(addprefix build/win/,motor_c.o som_c.o espelho.o $(PARTES_C:.c=.o))
AVISOS_WIN ?= $(AVISOS)
CFLAGS_WIN = -std=gnu99 $(CFLAGS) -D__USE_MINGW_ANSI_STDIO=1
windows: build/win/Magitek.exe
build/win/Magitek.exe: $(OBJ_WIN)
	$(MINGW)gcc $(CFLAGS) -static -mwindows -o $@ $(OBJ_WIN) -L$(SDL_WIN)/lib -lmingw32 -lSDL2main -lSDL2 $(if $(VPX_WIN),-L$(VPX_WIN)/lib -lvpx -lpthread) -lz -lm \
	  -lcomdlg32 -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid -lwinhttp
	$(MINGW)strip $@
build/win/tela.o: $(wildcard fontes/*.ttf arte/*.png)
build/win/musica.o: arte/musica.wav
build/win/imagem.o: largo.c luta_larga.c
build/win/menu.o: menu_telas.c
build/win/campo_fora.o: campo_fora.c ../native/src/magitek_c0e.c largo.h nucleo.h console.h video.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -Wno-parentheses -I../native/include -c -o $@ $<
build/win/%.o: %.c $(wildcard *.h windows/*.h) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -isystem $(SDL_WIN)/include/SDL2 -c -o $@ $<
build/win/vp9.o: vp9.c vp9.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) $(if $(VPX_WIN),-isystem $(VPX_WIN)/include,-DSEM_VP9) -c -o $@ $<
build/win/audio.o: externo/audio.c $(wildcard externo/*) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) -w -c -o $@ $<
build/win/sons.o build/win/linha.o: build/win/%.o: %.c arquivos.h sons.h linha.h espelho.h sons_texto.h som_c.h console.h sistema.h ../native/include/magitek_spc.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -isystem $(SDL_WIN)/include/SDL2 $(INC_C) -c -o $@ $<
build/win/escolhe.o: windows/escolhe.c windows/escolhe.h | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) -c -o $@ $<
build/win/magitek.res: windows/magitek.rc windows/magitek.manifest windows/magitek.ico | build/win
	$(MINGW)windres -Iwindows -DVERSAO_NUM=$(subst .,$(virgula),$(VERSAO)) -O coff -o $@ $<
build/win/motor_c.o build/win/som_c.o build/win/espelho.o: build/win/%.o: %.c motor_c.h som_c.h espelho.h ritmo.h nucleo.h console.h video.h chip_som.h build/codigo_da_rom.h $(wildcard ../native/include/*.h) | build/win
	$(MINGW)gcc $(CFLAGS_WIN) $(AVISOS_WIN) $(INC_C) -c -o $@ $<
build/win/magitek_%.o: ../native/src/magitek_%.c $(wildcard ../native/include/*.h) | build/win
	$(MINGW)gcc -std=c99 $(CFLAGS) $(AVISOS_WIN) $(INC_C) -c -o $@ $<
build build/win build/pic:
	mkdir -p $@
clean:
	rm -rf build
SEMPRE:
.PHONY: all clean windows SEMPRE

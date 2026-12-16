# Oraculo secundario: LakeSnes original (oracle/lakesnes, commit em UPSTREAM_COMMIT) atras da API libretro.
# Uso:  make -C oracle        ->  oracle/lakesnes_libretro.so
# Nao e o Snes9x fixado pelo projeto; ver oracle/README.md para o escopo e as limitacoes.
CC ?= cc
CFLAGS ?= -std=gnu99 -O2 -fPIC -Wall
SRC = $(wildcard lakesnes/*.c)

lakesnes_libretro.so: lakesnes_libretro.c $(SRC) $(wildcard lakesnes/*.h)
	$(CC) $(CFLAGS) -shared -I. -o $@ lakesnes_libretro.c $(SRC) -lm

clean:
	rm -f lakesnes_libretro.so

.PHONY: clean

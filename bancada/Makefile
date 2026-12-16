# Bancada FF6: nucleo wasm (zig) + pagina unica. Uso: make -C bancada   ->   bancada/build/index.html
ZIGCC ?= python3 -m ziglang cc
EXPORTS = bench_alloc bench_load_rom bench_load_sram bench_reset bench_set_buttons bench_run_frame bench_pixels bench_wram \
  bench_sram_size bench_sram_dump bench_state_size bench_state_dump bench_state_load
WASM_EXPORTS = $(foreach e,$(EXPORTS),-Wl,--export=$(e))
SRC = $(wildcard ../oracle/lakesnes/*.c)

build/core.wasm: bench_ff6.c $(SRC) $(wildcard ../oracle/lakesnes/*.h)
	mkdir -p build
	$(ZIGCC) -target wasm32-wasi -mexec-model=reactor -O2 -I ../oracle/lakesnes -o $@ bench_ff6.c $(SRC) \
	  -Wl,--no-entry -Wl,--strip-all $(WASM_EXPORTS)

build/index.html: build/core.wasm bancada_ff6.html build.py
	python3 -I build.py bancada_ff6.html build/core.wasm $@

clean:
	rm -rf build
.PHONY: clean

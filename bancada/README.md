# Bancada FF6 (gravador de cenas)

Emulador no navegador (LakeSnes compilado para WebAssembly) para gravar, cena a cena, entradas reproduzíveis do Final Fantasy VI. É ferramenta de laboratório: oráculo secundário, fora do produto.

- Salva/carrega o save normal do cartucho (.srm) e 3 espaços de estado; downloads saem em .zip.
- Grava "trechos": `trecho-NNN.txt` (`início fim BOTÕES` + marcas de cena) e o arquivo inicial (`.srm`/`.state`).
- A página não contém ROM, save nem dado do jogo; pede a ROM (CRC32 A27F1C7A) ao usuário.

Construir: `make -C bancada build/index.html` (precisa de `pip install ziglang`).
Testes: `node bancada/tests/core_test.mjs bancada/build/core.wasm ROM` e
`python3 bancada/tests/page_test.py bancada/build/index.html ROM oracle/lakesnes_libretro.so`
(o segundo prova que a gravação do pacote, reproduzida no oráculo libretro, refaz a mesma WRAM).

## Reproduzir um pacote fora do navegador
`gcc -O2 -shared -fPIC -I oracle/lakesnes -o bancada/build/libbench.so bancada/bench_ff6.c oracle/lakesnes/*.c` e
`python3 -I tools/bancada_replay.py bancada/build/libbench.so ROM PACOTE.zip --json saida.json` (mapas, batalhas, formações e ids de monstros por quadro).

Achado de 2026-12-19: o estado do LakeSnes não guarda todo o console. Carregar o `.state` de um trecho num núcleo novo
diverge da página. A reprodução tem de rodar os trechos **em sequência no mesmo núcleo**, como a página fez; assim o
save do fim bate byte a byte com o `save-atual.srm` do pacote. Registros públicos ficam em `docs/gravacoes/` (só números).

Causa achada e corrigida em 2026-12-24 (PATCHES.md #2): a tabela de tempo de acesso (FastROM, $420D) nao era refeita ao
carregar um estado. Agora um estado carregado num nucleo novo segue igual. Pacotes antigos continuam valendo.
Teste sem wasm: `python3 -I bancada/tests/core_test_nativo.py LIB ROM [PONTO.zip]`.

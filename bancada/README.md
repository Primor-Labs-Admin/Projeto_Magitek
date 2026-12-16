# Bancada FF6 (gravador de cenas)

Emulador no navegador (LakeSnes compilado para WebAssembly) para gravar, cena a cena, entradas reproduzíveis do Final Fantasy VI. É ferramenta de laboratório: oráculo secundário, fora do produto.

- Salva/carrega o save normal do cartucho (.srm) e 3 espaços de estado; downloads saem em .zip.
- Grava "trechos": `trecho-NNN.txt` (`início fim BOTÕES` + marcas de cena) e o arquivo inicial (`.srm`/`.state`).
- A página não contém ROM, save nem dado do jogo; pede a ROM (CRC32 A27F1C7A) ao usuário.

Construir: `make -C bancada build/index.html` (precisa de `pip install ziglang`).
Testes: `node bancada/tests/core_test.mjs bancada/build/core.wasm ROM` e
`python3 bancada/tests/page_test.py bancada/build/index.html ROM oracle/lakesnes_libretro.so`
(o segundo prova que a gravação do pacote, reproduzida no oráculo libretro, refaz a mesma WRAM).

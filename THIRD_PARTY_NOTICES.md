# Third-party notices / Avisos de terceiros

- The Rainbow Shell / The BelthasarProject: MIT source headers under `native/include/shared/`, with the complete original notice in `LICENSE.BelthasarProject.txt` in that directory. Reference commit `747b983c8b39c30310dab41d758bf27ef72ce1ad`, https://github.com/Primor-Labs-Admin/The_Rainbow_Shell . Adapted code and notices are preserved.
- everything8215/ff6: GPL-3.0 disassembly reference, commit `238a31097678b0f9154460f588d763323804259e`, https://github.com/everything8215/ff6 . License text: `docs/LICENSE-UPSTREAM-GPL-3.0.txt`. Maintain applicable GPL obligations for derivative portions; do not relicense without rights review. No original game ROM or upstream asset dump included.
- Snes9x: reference oracle only, not bundled. Consult its own noncommercial license before redistribution.
- Python, pytest, NumPy, Pillow, GCC, CMake and optional dependencies retain their respective licenses. No vendor binaries included.
- Final Fantasy VI belongs to its respective rightsholders. The original assets, music, dialogue, ROM and derived data containers are not licensed by these notices and must not be redistributed through this repository.

No new blanket project license is asserted here. Distribution of derived code requires review of applicable licenses and rights.

## LakeSnes (oráculo diferencial secundário)
Código em `oracle/lakesnes/`, commit upstream 048a0d72568668f74e0cdf371dcd9e8efd614965 (github.com/angelo-wf/LakeSnes), licença MIT (texto em `oracle/LICENSE-LakeSnes-MIT.txt`). Alterações: ver `oracle/PATCHES.md`. Não faz parte do produto.

## MGAS-INT-02 audiovisual reuse

Rainbow Shell commit 747b983c8b39c30310dab41d758bf27ef72ce1ad: `ct_hd_present.h`, `external_pcm.h`, `external_pcm.c` copied exactly; `magitek_brr_decode_block` adapted from `motor/src/sound/mixer.c` and LakeSnes `motor/snes/dsp.c`. MIT notices preserved under `native/include/shared/`, including LICENSE.LakeSnes.txt (angelo_wf and contributors). Exact source blob IDs and scope in docs/MGAS-INT-02.md. No commercial audio, graphics or other resources included.

## MGAS-INT-04 LakeSnes

Adapted SPC700, S-DSP, APU and state handler from Rainbow Shell `motor/snes` (LakeSnes MIT). Original notice retained in `native/vendor/lakesnes/LICENSE.LakeSnes.txt`. No proprietary IPL or commercial sound driver included. See `docs/MGAS-INT-04.md` and `tools/mg04_dsp_reference.py`.

## O que é GPL-3.0 e o que é MIT (decisão de 28/12/2026)

O começo do núcleo em C (até 15/12/2026) foi feito com a desmontagem everything8215/ff6 à vista. Por isso estes arquivos ficam sob a GPL-3.0, não sob a MIT, e levam a marca `SPDX-License-Identifier: GPL-3.0-only`:

- `native/src/magitek_{core,event,field,object,battle,battle_init,victory,menu,map,encounter}.c`
- `native/include/magitek.h` e `magitek_{victory,battle_init,encounter}.h`
- `magitek/r04_observe.py`, `tools/studio_field.py`, `tools/studio_animation.py`

Quem monta a biblioteca `native/` inteira (`make -C native`, CMake) junta esses arquivos: o conjunto fica sob a GPL-3.0.

O motor em C do jogo (`native/src/magitek_{c0,c1,c2,c3,c5,d4,e5,ee,7e,game,hw}*.c` e os cabeçalhos dele) foi escrito a partir da ROM, com o leitor `tools/descomp/desmonta.py`, e conferido rotina por rotina contra o original. Ele não usa nenhum dos arquivos acima (`tests/test_jogo_motor_c.py` confere) e fica sob a MIT. Da desmontagem vieram a lista de endereços e tamanhos das rotinas (`docs/descompilacao/rotinas.tsv`) e, em 15 nomes curtos, há coincidência. Só este motor entra no programa e nos pacotes.

## Jogo (`jogo/`)

- LakeSnes (MIT): nenhum arquivo dele entra no programa desde 28/12/2026, mas `video.c`, `chip_som.c` e `console.c` foram escritos com ele como referência, e o arquivo de estado segue o formato dele. O aviso continua nos pacotes. Texto em `oracle/LICENSE-LakeSnes-MIT.txt`.
- `jogo/externo/stb_truetype.h`: Sean Barrett, domínio público ou MIT (texto no fim do arquivo).
- `jogo/externo/stb_vorbis.c` (Sean Barrett), `dr_mp3.h` e `dr_wav.h` (David Reid; o de MP3 parte do minimp3, de Lieff): domínio público, ou MIT e MIT-0 (texto no fim de cada arquivo).
- `jogo/fontes/Cinzel.ttf`: SIL Open Font License 1.1 (`OFL-Cinzel.txt`); instância de peso 620 gerada da fonte variável.
- `jogo/fontes/BarlowSemiCondensed-*.ttf`: SIL Open Font License 1.1 (`OFL-Barlow.txt`).
- `jogo/arte/`: feita para este projeto. Cristal, molduras, pintura do fundo e peças soltas: imagens geradas por Alysson. Música do menu inicial (`musica.wav`): gerada no ElevenLabs Music a pedido de Alysson. Placa do título e ícones: gerados com o modelo gpt-image-2.5-sunburst, via ElevenLabs. Nada vem do jogo original.
- SDL2 e zlib (ambas licença zlib): no código, usadas a partir do sistema; nos pacotes para baixar, vão dentro do programa, com os textos na pasta `licencas`. No do Windows, também as bibliotecas de apoio do mingw-w64 (texto incluído) e do GCC (exceção de biblioteca de execução).
- `jogo/mods.c` e `tools/magimod.py`: regras e formato adaptados de `abalone/project/mods.gd` e `tools/trsmod.py` do The Rainbow Shell (MIT, Capivara Elétrica), commit 547fb6a.

## Mapa da ROM (`docs/rommap/`, `tools/rommap/`)

Nomes e limites de rotinas em `docs/rommap/rotinas.tsv` e a classificação em `tools/rommap/segmentos.tsv` vêm da desmontagem everything8215/ff6 e ficam sob a GPL-3.0 (`docs/LICENSE-UPSTREAM-GPL-3.0.txt`), não sob a licença MIT. Os nomes não entram no programa de `jogo/` nem nos pacotes; os endereços e tamanhos, sim (`docs/descompilacao/rotinas.tsv`).

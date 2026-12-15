# GD170 Parcial — quatro ataques consecutivos condicionados, interpretador D0
Base GD150 preservada. Sem Godot, Antigravity ou injeção de WRAM após a âncora.

## Implementações
- `magitek_anim_start` / `magitek_anim_step`: subconjunto transacional de uma thread de animação SPRITE no banco D0. Header, quadros, poses, movimento horizontal relativo, taxa, loops de um nível, chamada/retorno de um nível, salto e condições de passo/Magitek, ação e ação de armadura. Não é renderizador, máquina gráfica completa ou sincronizador do motor. O script real D0:6B40 termina sem frame no caminho do monstro, e produz 8/24 quadros no caminho comum/Magitek que exige deslocamento. Isso não modela a duração completa do ataque.
- `magitek_battle_animation_clock_frame_ex`: intervalo explícito de 2..255, preserva API anterior 2..8. Avança a espera de monstro preparado e enfileira quando a duração é atingida. RNG não avança nesse caminho.
- `magitek_battle_monster_hit_frame`: consome fila de execução preexistente, respeita prioridade de preparação/retaliação, permite outras ações pendentes. Suporta condição FC 0F 44 nn falsa, com seleção aleatória e comparação de nível, pula bloco por comprimento dos comandos; não executa condição verdadeira ou blocos aninhados. Ainda apenas hit físico ordinário não crítico não letal.

## Evidências executadas
- 391 testes Python (24 adicionais), nenhum ignorado; compilação GCC C99 com -Wall -Wextra -Werror; CMake/CTest 1/1.
- Trace Snes9x reconstruído da âncora GD130: SHA-256 868a94b12ade4ea6530ab276429bdd24ea424eb7bfe50bae91b06d504b8c4881 (frames 42..799), ROM USA 1.0 SHA-256 0f51b4fca41b7fd509e4b8f9d543151f68efa5e97b08493e4b2a0c06f5d8d5e2.
- Um único estado WRAM inicial (42). 552 frames (43..594), 326 bytes fixos por frame = 179952 comparações coincidentes. Quatro ataques 197/329/462/594: 424 bytes selecionados coincidentes por ataque; HP 32->24, 58->52, 43->42, 52->51; seis valores RNG por ataque. WRAM completa difere em 1128/12418/12381/12483 bytes respectivamente. O harness fornece sinais temporais medidos do trace e agenda explicitamente retomada, preparação e execução de filas já preenchidas. Não é autonomia completa de combate ou da renderização. Relatório em reports/GD170-differential.json.
- Cinco snapshots novos (397,460,466,565,593), duas reproduções, WRAM integral conferida contra o trace em 552 frames de cada reprodução, hashes dos estados/SRAM/WRAM/imagens coincidentes, sem duplicata nos ZIPs GD privados acessíveis. Banco acumulado 142 (92 verificados na série, 50 antigos com ressalvas). Snapshots de emulador, não saves convencionais.
- Quatro divergências antigas não reexecutadas isoladamente; miss/crítico/letal ainda rejeitados; jogador, status, vitória, recompensas, retorno ao campo, execução sem ROM, renderização completa pendentes. Nenhuma alegação de homologação do Godot.

## Reprodução
```
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
# Restaurar fixtures/r04 do banco privado R04-A20 e apontar banco GD35 descompactado.
MAGITEK_TEST_ROM=/caminho/rom.zip MAGITEK_GD35_BANK=/caminho/gd35 PYTHONPATH=.:tools pytest -q
cmake -S . -B build -DCMAKE_C_FLAGS='-Wall -Wextra -Werror' -DCMAKE_CXX_FLAGS='-Wall -Wextra -Werror'
cmake --build build && ctest --test-dir build --output-on-failure
PYTHONPATH=.:tools python tools/gd150_capture_trace.py --rom /caminho/rom.zip --core /caminho/snes9x_libretro.so --bank /caminho/gd130 --out /tmp/gd170trace.bin
PYTHONPATH=.:tools python tools/gd170_reference.py --rom /caminho/rom.zip --trace /tmp/gd170trace.bin --report reports/GD170-differential.json
PYTHONPATH=.:tools python tools/gd170_extend_bank.py --rom /caminho/rom.zip --core /caminho/snes9x_libretro.so --bank /caminho/gd130 --trace /tmp/gd170trace.bin --out /caminho/gd170-privado
```
Use `--prior /caminho/banco.zip` repetido para conferir duplicatas. ROM, trace, screenshots, snapshots, binários e SRAM não acompanham o código.

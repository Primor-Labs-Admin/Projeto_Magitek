# GD150 Parcial — dois ataques consecutivos, temporização condicionada
Base GD130 preservada. C99: `magitek_battle_animation_clock_frame` atualiza relógio, contadores, ATB e filas de preparação sem avançar RNG durante animação; `magitek_battle_animation_release` retoma o relógio/RNG; `magitek_battle_resume_preparation` consome preparação pendente. Todas são projeções transacionais para caminhos ordinários. A conclusão do ataque usa o gancho GD130. Não há renderizador implementado, nem previsão autônoma da duração das animações.

## Evidências
- 367 testes Python aprovados, 12 novos, nenhum ignorado. C99 e CMake/C++ com -Wall -Wextra -Werror, CTest 1/1.
- ROM USA 1.0, trace Snes9x original recuperado e integralmente reconstruído (758 frames relativos 42..799, SHA-256 868a94b12ade4ea6530ab276429bdd24ea424eb7bfe50bae91b06d504b8c4881). O trace é privado e não acompanha código.
- Uma única WRAM importada no frame 42. Frames 43..329: 287 x 326 bytes fixos = 93.562 comparações coincidentes. Em cada ataque 424 bytes selecionados também coincidem. Primeiro ataque HP 32→24, segundo HP 58→52, seis chamadas RNG cada. Não houve cópia de WRAM posterior à âncora. Sinais externos de temporização medidos no trace (intervalos 4,7,8,3 e 2, término no frame 299, liberação 327, preparação 328). Portanto não prova autonomia gráfica. WRAM completa diverge em 1.128 bytes no frame 197 e 12.418 no 329 na execução contínua.
- Três snapshots novos (224,269,328), duas reproduções completas do trecho e hashes coincidentes. Sem duplicatas nos ZIPs GD anteriores acessíveis. Banco acumulado 137 (87 verificados na série, 50 antigos com ressalvas); são snapshots, não saves convencionais.
- Ainda pendentes: temporização realmente autônoma, terceiro ataque e posteriores, miss/crítico/letal, status especiais, ações do jogador, vitória, recompensas, retorno ao campo, runtime sem ROM. Quatro divergências antigas não reexecutadas isoladamente. Sem Godot nem Antigravity.

## Reprodução
```
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
MAGITEK_TEST_ROM=/caminho/rom.zip MAGITEK_GD35_BANK=/caminho/banco-gd35 PYTHONPATH=.:tools pytest -q
cmake -S . -B build -DCMAKE_C_FLAGS='-Wall -Wextra -Werror' -DCMAKE_CXX_FLAGS='-Wall -Wextra -Werror'
cmake --build build && ctest --test-dir build --output-on-failure
PYTHONPATH=.:tools python tools/gd150_capture_trace.py --rom /caminho/rom.zip --core /caminho/snes9x_libretro.so --bank /caminho/gd130 --out /tmp/gd150trace.bin
PYTHONPATH=.:tools python tools/gd150_reference.py --rom /caminho/rom.zip --trace /tmp/gd150trace.bin --report reports/GD150-differential.json
PYTHONPATH=.:tools python tools/gd150_extend_bank.py --rom /caminho/rom.zip --core /caminho/snes9x_libretro.so --bank /caminho/gd130 --trace /tmp/gd150trace.bin --out /caminho/gd150-privado
```
Use --prior /caminho/banco.zip repetidamente para verificar duplicatas no gerador. Ver reports/GD150-*. O pacote de código não inclui ROM, trace, imagens, snapshots, binários ou SRAM.

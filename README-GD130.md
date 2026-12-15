# GD130 — primeiro ataque físico nativo (parcial)
Base: GD115 preservada. Novas APIs C99: magitek_battle_monster_hit_frame, magitek_battle_ordinary_frame, magitek_battle_finish_ordinary_hit. Integração transacional do ataque comum de monstro, RNG, IA inicial, alvo, acerto, defesa, dano, HP, filas e contadores ordinários. Caminhos críticos, letais, erros de acerto e status especiais não suportados são recusados explicitamente. O gancho de finalização recebe confirmação externa de fim de animação; não simula a animação nem sua duração.

## Evidências
- 355 testes Python aprovados (25 novos); nenhum ignorado. CMake/GCC 14.2.0 com -Wall -Wextra -Werror; CTest 1/1.
- ROM USA 1.0 e Snes9x de referência, duas reproduções determinísticas. Estado único importado no frame relativo 42; frames 43–197: 155 × 326 bytes = 50.530 comparações coincidentes. Não confundir com os 196 frames da GD115, que usavam outra âncora e outro conjunto de campos.
- Frame 197: 424 bytes selecionados coincidem tanto no passo isolado quanto na execução contínua; 38 alterações nativas coincidem; SNES altera 234 bytes; 196 divergências na WRAM completa no passo isolado. RNG A3→A9, ataque EE, alvo 0001, dano base 12, dano final 8, HP 32→24. A execução para explicitamente no meio da ação.
- Gancho de conclusão no frame relativo 299: 17 bytes coincidentes, ATB do atacante BF→01BF; requer estado prévio e conclusão externa de animação. Não prova continuidade autônoma entre 197 e 299.
- Cinco snapshots novos, reproduzidos duas vezes e distintos dos bancos anteriores acessíveis. Total acumulado 134 (84 verificados na série, 50 antigos com ressalvas). Não são saves convencionais.
- Quatro divergências antigas de jogabilidade não foram reexecutadas isoladamente. Sem Godot/Antigravity. Ainda depende da ROM; não é combate completo nem build jogável.

## Reprodução
```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
MAGITEK_TEST_ROM=/caminho/rom.zip MAGITEK_GD35_BANK=fixtures/gd35 PYTHONPATH=.:tools pytest -q
cmake -S . -B build -DCMAKE_C_FLAGS='-Wall -Wextra -Werror' -DCMAKE_CXX_FLAGS='-Wall -Wextra -Werror'
cmake --build build && ctest --test-dir build --output-on-failure
python tools/gd130_reference.py --rom /caminho/rom.zip --core /caminho/snes9x_libretro.so --bank /caminho/gd80 --gd115 /caminho/gd115 --out /caminho/novo-banco --report /caminho/relatorio.json
```
Para verificar duplicatas, repetir --prior-bank /caminho/banco para cada banco anterior. Bancos privados e ROM não incluídos no código. Ver reports/GD130-hit-differential.json, GD130-tests.txt, GD130-cmake.txt.

## Continuidade
Implementar temporização/flags durante animação, integrar finalização automática, comparar frames 198–327 e segundo ataque; depois ampliar miss/crítico/letal, status, IA, ataques de jogador, vitória/recompensas e retorno ao campo. Não preencher WRAM com resultados do emulador. Preservar testes e contratos explícitos de recusa.

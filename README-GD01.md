# Magitek Studio GD01 — protótipo de integração
Capivara Elétrica / Projeto Magitek

Base: R04-A20 + patches B01 e B02, aplicados nessa ordem em árvore separada. O núcleo C não foi alterado. Os documentos e relatórios históricos incluídos não são relatórios de homologação GD01.

## Teste independente do Godot
```
cmake -S . -B build-gd-test
cmake --build build-gd-test -j2
ctest --test-dir build-gd-test --output-on-failure
make -C native
PYTHONPATH=. python -m pytest tests/test_r04_native.py tests/test_b02_collision.py -q
```

Resultado desta rodada: compilação GCC 14.2 C99/C++17, CTest 1/1 (15 verificações), pytest 77/77. Não reexecutamos testes diferenciais nem testes de fixtures. Não há homologação de gameplay.

## Godot 4.3 (alvo inicial)
Instale Godot 4.3, Git, GCC/G++, CMake, Make e Python/pytest para os testes. Para outra versão do Godot, escolha a versão correspondente do godot-cpp e revise o manifesto. Em Linux x86_64:
```
./build-godot.sh
```
O script obtém godot-cpp se necessário, compila a extensão e ativa o manifesto somente depois da compilação. Se o clone falhar, obtenha manualmente godot-cpp e coloque a árvore em `godot-cpp/`. A seguir importe `studio/project.godot` no Godot e pressione F6 na cena main ou F5. O projeto também pode ser aberto sem a extensão, mostrando um diagnóstico, não um estado falso.

A extensão exporta reset, init_field, step, snapshot, load_wram (128 KiB mais contexto explícito) e inventory_count. A interface GD01 permite reset, campo sintético, movimento manual, menu/voltar, avanço de frame e leitura de mapa, coordenadas, modo e gil. Não há sprites ou mapas reais; a grade é apenas um diagnóstico de posição. Os valores vêm da sessão C++ quando a extensão estiver carregada.

## Limitações e continuidade
Godot e godot-cpp ausentes neste ambiente; git clone não pôde resolver github.com. Assim, `extension.cpp`, o manifesto e os scripts Godot são fontes não compiladas/não executadas aqui. A camada C++ independente foi compilada e testada. O manifesto Windows é preliminar; não há DLL nem build Windows. Não há renderizador SDL, editor de mapas, campanha, áudio, exportação de saves ou versão Enhanced jogável neste pacote. A extensão usa API direta do núcleo, não emulação. A importação de WRAM não equivale à restauração completa de um save state.

Próximo marco: instalar dependências, compilar a GDExtension, testar carregamento headless e interface, depois integrar recursos extraídos localmente. ROM, screenshots e estados privados não incluídos. Preserve a licença GPL-3.0 upstream para código derivado e audite proveniência antes de distribuir.

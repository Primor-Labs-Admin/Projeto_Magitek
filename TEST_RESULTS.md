# MGAS-INT-01 — experimental

Base TRS-EXP-GD210. 517 pytest + 1 CTest nesta sessão, 60 testes direcionados. MGAS1 inclui 12 categorias; as APIs de formação, atributos, RNG, IA, alvo, espera e projeções físicas aceitam ROM ou MGAS. Formações 576, monstros 384, RNG 5 limites x 256 índices, 384 ponteiros/primeiro opcode, todos os padrões F0 válidos de quatro bytes (não implicam alcançabilidade), preparação Fight/Magitek e rejeição transacional. Ver reports/MGAS-INT-*. A ROM original é necessária para gerar o contêiner local; não distribuir ROM, MGAS, fixtures ou screenshots. A API antiga exige ROM USA 1.0 verificada pelo chamador. A integridade SHA-256 do MGAS não é autenticação; o importador fixa a origem. Um MGAS antigo sem as novas seções é recusado pelas rotinas que precisam delas. Nenhuma prova de campanha, áudio/vídeo autônomo ou combate integral. Os 1269/424 bytes relatados antes são históricos não reexecutados neste checkpoint.

Bíblia v2.1 e matriz em docs/, IDs da base SQLite v2.0 mantidos. Próximo passo: GD210 natural input + Fight controlado em Snes9x, depois migrar recursos restantes. Preserve main do Rainbow Shell.

Reprodução:

```sh
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
PYTHONPATH=.:tools MAGITEK_TEST_ROM=/caminho/rom.zip MAGITEK_GD35_BANK=/caminho/gd35 python -m pytest -q
cmake -S . -B native/build/cmake -DMAGITEK_GODOT=OFF -DCMAKE_C_FLAGS='-Wall -Wextra -Werror'
cmake --build native/build/cmake
ctest --test-dir native/build/cmake --output-on-failure
```
Restaurar fixtures/r04 privadas conforme manifestos históricos (sem substituir manifestos versionados).

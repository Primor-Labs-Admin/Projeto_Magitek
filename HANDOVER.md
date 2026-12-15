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

## Repositório oficial e publicação inicial
O código limpo de MGAS-INT-01 está destinado a https://github.com/Primor-Labs-Admin/Projeto_Magitek. Main é um marco técnico experimental, não release jogável. Develop recebe integrações e experimental/mgas-int-02 recebe as próximas alterações isoladas. Preserve a cópia integral privada no Drive: https://drive.google.com/file/d/1fEBG7TR8h7WTN-6cj0iho4D8VRzNhPmY/view. O manifesto histórico integral foi preservado em reports/prior_manifests; os relatórios detalhados históricos ficam no ZIP privado, não no GitHub. CI não usa ROM ou fixtures privadas, não substitui a regressão privada. Próximo marco: MGAS-INT-02, testes diferenciais GD210 reproduzíveis e migração das dependências de animação. Não promover à main sem validação apropriada.


## MGAS-INT-02 (15/12/2026)

Checkpoint experimental: 561 pytest sem skips, 1 CTest, CI local sem ROM 172 testes (7 deselecionados). MGAS 18 categorias, interpretador e scheduler de oito threads. GD210: comando natural 1279/1279 bytes e ataque físico controlado 424/424, diferenças WRAM completa 177/145. Compositor HD, PCM WAV e BRR isolados; não há jogo completo ou autonomia ROM-free. Consulte `docs/MGAS-INT-02.md` e `reports/MGAS-INT-02-gd210.json`. Reproduza via `tools/gd210_reference.py` com ROM/core/anchor locais; fixtures R04 privadas para regressão completa. Próximo trabalho deve partir do commit experimental verificado, sem repetir auditorias. Preserve main, licenças e arquivos privados.

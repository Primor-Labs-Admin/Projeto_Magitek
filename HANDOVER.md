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


## MGAS-INT-03 — checkpoint experimental (15/12/2026)

Publicação da árvore de trabalho existente, sem alterações funcionais durante o empacotamento. Base remota: `cf0589de3cc4efe3ddec55c6750335ae5c5d306a` (`develop`); destino: `experimental/mgas-int-03`. O log `reports/MGAS-INT-03-pytest.txt` registra 613 testes aprovados em 109,40 s, preservado sem nova execução privada no empacotamento. O log direcionado `reports/MGAS-INT-03-targeted.txt` é parcial e não constitui uma contagem independente de testes. A CI remota sem ROM deve ser verificada no commit publicado.

Escopo: renderização planar 2/3/4 bpp, sprites e paletas de monstros, frames parciais de efeitos, scheduler de sprites/eventos (até 85 slots), 35 categorias MGAS e decodificação BRR. A prova `tools/mg03_render_reference.py` verifica 5.848 pixels opacos de quatro monstros contra Snes9x, tolerância de 2 por canal, sem comparação da composição integral. A prova é exercitada pelo teste privado `test_real_snes_monsters`. DSP/SPC integral, batalha contínua, vitória e retorno ao campo continuam pendentes; não é uma versão jogável nem um runtime integralmente ROM-free.

Preservar licenças, main e checkpoints anteriores. O manifesto novo `SHA256SUMS-MGAS-INT-03.txt` substitui o anterior apenas para verificação da árvore atual; os manifestos antigos são evidência histórica. Não distribuir ROM, MGAS derivado, fixtures, estados ou executáveis privados.


## MGAS-INT-04 — áudio experimental

Checkpoint recuperado sem alteração funcional durante o empacotamento. Base: 72bbb109aa7966f2a51985fe5e64b212a294e63d. Regressão privada preservada: 626 passed in 113.79s (reports/MGAS-INT-04-pytest.txt); CI local sem ROM: 213 passed, 14 deselected; CTest 1/1. DSP/SPC700 LakeSnes adaptado do Rainbow Shell (MIT, angelo_wf e contribuidores), licença integral em native/vendor/lakesnes/LICENSE.LakeSnes.txt. IPL excluído. Geração PCM estéreo a 32 kHz nominal; comparação sintética de 4096 frames com DSP de referência e audição isolada de 63 instrumentos ROM/MGAS. Não inclui driver musical FFVI, áudio de batalha integrado, vitória ou retorno ao campo. Não é uma versão jogável nem runtime integralmente ROM-free. Evidências e script reproduzível em reports/MGAS-INT-04-*.txt, tests/test_mgas_audio.py e tools/mg04_dsp_reference.py. CI remoto deve ser verificado no commit publicado.


## MGAS-INT-05 (experimental)
See `docs/MGAS-INT-05.md` and `CHECKPOINT.json`. Implemented battle-end decision and ordinary XP/gil projection with per-battle receipt. 51 new tests, asset-free CI 264 passed/14 deselected, strict C99 and 1 CTest passed. INT-04 private 626-test log preserved; no new full private or Snes9x regression. Remaining: UpdateDead integration, special events, full WinBattle, levels/items/magic, SRAM and field return.


## MGAS-INT-06 — partial

INT-06 PARCIAL: ordinary victory projection (levels, magic points, item drops and WRAM save mirror); explicit frontend field-return acknowledgement. No full TerminateBattle, independent Snes9x comparison or private full regression. No promotion to develop/main. See `docs/MGAS-INT-06.md`. Local: 298 asset-free tests, 35 targeted (overlapping), 1 CTest.


## MGAS-INT-06B — experimental partial
See `docs/MGAS-INT-06B.md` and `CHECKPOINT.json`. Native submap snapshot restoration, explicit save-slot codec, three special ending projections and temporary-character fix. 318 asset-free tests passed, 55 targeted, CTest 1/1. Archived Snes9x R04 victory scope: 5778/5778 bytes equal across three cases; no fresh emulator run. Original graphical reload, unsupported events, full scheduler and full private regression remain pending. Preserve main/develop and private assets.


## MGAS-INT-06C — experimental partial
See `docs/MGAS-INT-06C.md` and `CHECKPOINT.json`. Native encounter orchestration with explicit initializer/graphics barriers, real layout/terrain reload, host-side static background reconstruction, and original Gau/Shadow random checks with explicit event handoffs. 330 asset-free CI tests, 17 directed, CTest 1/1; archived differential 5778/5778 scoped bytes. Private regression evidence in reports. Live core unavailable; not a complete continuous battle or graphical reload, not playable. Preserve main/develop and private assets.

Final private suite: 755 passed, 2 skipped in 129.82s. Both skips require the pinned live emulator/anchor. See `reports/MGAS-INT-06C-private-final.txt`. This is not zero-skip homologation.


## MGAS-INT-06D — experimental partial
Native battle init prefix, UpdateDead and ordinary monster cleanup handoff; 31 directed tests, 354 asset-free CI, CTest 1/1, private suite 786 passed / 2 skipped (live core unavailable). GD210 exact anchor recovered privately from GD130 bank. Archived comparisons: 236/236 init-scope bytes, 152/162 UpdateDead bytes across all 18 R04 cases (five active-action observations differ in enemy masks/counts), anchor 9/9, victory 5778/5778. No live replay or full initialization, leader/PPU restoration or remaining special scripts. See `docs/MGAS-INT-06D.md`, `CHECKPOINT.json` and `reports/MGAS-INT-06D-*`. Do not promote; next prioritize completing native party/equipment/AI/ATB, lethal/player action paths, original field reload and special scripts, retrieve exact core from original private workspace and run both skipped tests.


## MGAS-INT-06E — experimental partial
Party/actor and equipment scalar initialization, ordinary/retaliation AI pointers, normal ATB gauge and rate initialization, explicit encounter property and nonlethal player command handoffs. 49 targeted, 399 asset-free CI, CTest 1/1, private regression 835 passed / 2 skipped (109.34s). Archived comparisons: party scalars 330/336 (six temporary-character MaxMP discrepancies), AI 96/96, ATB rates 67/67, victory 5778/5778 scoped bytes. GD210 anchor verified; pinned core missing. No fresh Snes9x replay, full equipment/inventory/commands, lethal player cleanup, original graphical return or remaining special events. See `docs/MGAS-INT-06E.md`, `CHECKPOINT.json` and `reports/MGAS-INT-06E-*`. Preserve main/develop and private assets; do not promote.


## MGAS-INT-06F — experimental partial
Command initialization/MP gate, ordinary 256-slot inventory projection, bounded opt-in lethal Fight and isolated CheckDeadMonsters. 39 targeted, 434 asset-free CI, CTest 1/1, private regression 874 passed / 2 skipped (153.43s). Archived comparisons: 336/336 party (six previous MP divergences resolved), 96/96 command ID/target, 5120/5120 inventory, 5778/5778 scoped victory. No full spell lists, equipment effects, KO/action cleanup, original field graphics or fresh Snes9x replay. Pinned core missing; GD210 verified. No promotion. See `docs/MGAS-INT-06F.md`, `CHECKPOINT.json` and `reports/MGAS-INT-06F-*`.


## MGAS-INT-06G — experimental partial
Scoped actor masks, occupied hand equipment and ordinary inventory/magic lists (isolated APIs), runtime command flags, staged single-Fight player aftermath with explicit host graphics acknowledgement. 31 targeted, 461 asset-free CI, CTest 1/1, private regression 905 passed / 2 skipped (93.17s). Four archived R04 starts: 7648/7648 selected equipment/inventory/magic bytes; victory 5778/5778 selected bytes (whole save mirror differs by 3 bytes). KO and aftermath synthetic only; no executable retal queues, complete AfterAction2, general KO, full magic execution, autonomous encounter initialization, original field graphics/leader, remaining event scripts or live Snes9x replay. Pinned core missing; GD210 verified. No promotion. See `docs/MGAS-INT-06G.md`, `CHECKPOINT.json` and `reports/MGAS-INT-06G-*`.


## MGAS-INT-06H — experimental partial
Transactional ordinary equipment/inventory/spell initialization integrated into encounter signals 6 and 12; UpdateEnabledMagic (79 existing entries); isolated monster-only normal action cancellation preserving retaliation. 25 targeted, 482 asset-free CI, CTest 1/1, private regression 930 passed / 2 skipped (95.70s). Four archived starts: 8616/8636 selected bytes equal, 20 vacant-hand differences, enabled flags 948/948; victory 5778/5778 selected bytes. No executable counterattacks, full AfterAction2/EndAction, multi-KO or player KO, complete spell execution, full autonomous initialization, original graphics/leader or special scripts. GD210 verified, pinned core unavailable. No promotion. See `docs/MGAS-INT-06H.md`, `CHECKPOINT.json` and `reports/MGAS-INT-06H-*`.


## MGAS-INT-06I — experimental partial
14 new synthetic tests; 41 directed including prior aftermath (4 deselected), 496 asset-free CI (43 deselected), 944 private passed / 2 skipped (105.85s), CTest 1/1. Scoped monster CheckRetal creates RANDOM reactions in descending order; existing player aftermath runs scoped check and integrates ordinary pending-action cancellation for a single enemy KO after renderer acknowledgment. No actual reaction execution, player KO, multi-KO, complete magic or field renderer. Archived lists 8616/8636, victory 5778/5778; absent actor hand differences remain. GD210 verified, pinned core unavailable. No promotion. See `docs/MGAS-INT-06I.md` and `CHECKPOINT.json`.


## First Playable R01 — experimental field sandbox
See `docs/FIRST-PLAYABLE-R01.md` and `demo/README.md`. SDL2 host, real map/terrain, native movement/collision, read-only formation inspector; not a battle or campaign playable build. C99/ABI4 core unchanged. 4 new tests (ROM local), 499 asset-free tests, 1/1 CTest, actual SDL2 readbacks; private full regression not rerun. Snes9x candidate built from user-provided source but GD210 unserialize fails; old pin preserved. Branch independent from INT-06. Preserve main/develop/private assets.


## First Playable R02 — experimental
See [R02 scope and evidence](docs/FIRST-PLAYABLE-R02.md) and [demo instructions](demo/README.md). One native ROM-derived ordinary lab battle reaches victory and returns to the field. 7 focused tests, 501 local asset-free tests, CTest 1/1; full private regression and live differential not repeated. Main and INT-06 remain independent.

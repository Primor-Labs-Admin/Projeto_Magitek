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


## Descompilação por rotina (24/12/2026)
Unidos em uma árvore o motor do First Playable R02 (inclui INT-06I) e IA/gráficos do GD210. Novo módulo `native/src/magitek_c2.c`: rotinas de batalha do banco C2 comparadas com a rotina original executada no 65816 do LakeSnes (`tools/descomp/conferidor.py`). A situação de cada uma das 3.646 rotinas fica em `docs/descompilacao/estado.tsv` e `resumo.md`. Não há jogo integrado.
Segundo grupo (27/12/2026), `native/src/magitek_c2b.c`: 72 rotinas de preparo, equipamento, acerto, estados, alvos, turnos e aplicação do dano; 176 ao todo sem diferença em 3.000 casos cada. Três têm trechos que nenhum caso alcança (`hit_check`, `monster_traits`, `rand_rage`) e ficam como parciais. Pedidos ao módulo gráfico (C2:6411) saem por `mg_c2_gfx_set_hook`; os gráficos em si não existem ainda.
O motor (`magitek_battle.c`, `magitek_battle_init.c`) passou a usar as rotinas conferidas em: propriedades e equipamento do grupo, vivos e mortos, ordem inicial, velocidades, magias habilitadas, filas de ação e retirada de ações de inimigos. Os estados do save ficam pendentes em $3DD4 e ainda não são aplicados. (Ataque, dano e acerto: ver o terceiro grupo.)
Terceiro grupo (27/12/2026), `magitek_c2c.c` a `magitek_c2g.c`: execução do ataque e efeitos especiais, roteiros dos inimigos, comandos de batalha, ação inteira, montagem da formação, laço principal e relógio. 328 das 3.646 rotinas estão conferidas ao fim deste grupo (18.290 de 233.545 bytes de instrução, 7,8%).
O motor ganhou `magitek_battle_frame` (uma volta completa do laço C2:0019, com ataque, dano, acerto, revides e IA de verdade) e `magitek_battle_player_order` (qualquer comando de menu); o controlador os usa com o sinal `MG_ENC_RUN`. As projeções antigas (GD100 a GD210) continuam só para os sinais e testes antigos. `tools/descomp/batalha.py` joga a mesma luta no motor e no código original e compara a WRAM a cada volta: 812 lutas (as formações 0 a 511, e três lutas de saves reais 100 vezes cada) sem diferença.
Limites: exige a ROM inteira (MGAS não serve); não há gráficos nem som, e cada volta conta como um quadro; a pilha ($0100 a $01FF) fica fora da comparação.

Quarto grupo (27/12/2026), `magitek_c2h.c`: preparo da batalha (C2:0000 a 0018: grupo, convidados, menus, listas de magia, inventário) e fim (C2:47ED: vitória, derrota, fuga, coliseu, Gau e Shadow, as quatro partes da última batalha, experiência, níveis, magias, itens, dinheiro e a ficha gravada de volta). 443 das 3.646 rotinas estão conferidas (22.890 de 233.545 bytes de instrução, 9,8%).
`magitek_battle_begin` prepara a luta (sinal `MG_ENC_START`) e `magitek_battle_frame` agora termina com as recompensas já aplicadas: não chamar `magitek_battle_win_rewards` depois. `tools/descomp/batalha.py` compara a WRAM do preparo à ficha gravada: 1.024 lutas das 512 formações, mais 300 a partir de três partidas reais, sem diferença.
No C2 antes de 6800 sobram oito entradas sem o selo de conferida. Seis têm versão em C, mas instruções que o sorteio não alcançou ou não contou por inteiro (em `hit_check`, 29 delas ficam atrás de um desvio que o original nunca toma: 11A2 bit 0 com carry aceso em C2:2342). `6411` e `643E` dependem do módulo gráfico e do vídeo e não têm versão em C. O retorno ao mapa ainda é o código anterior (`magitek_battle_terminate`), sem comparação com o original.

### Menus, primeira parte (27/12/2026)
`native/src/magitek_c3.c`, `magitek_c3b.c` e `magitek_d4.c`: base dos menus (texto, molduras, cursor, tarefas, paletas, DMA), saves, tela Config, desenho do menu principal, ordem do grupo, magia fora da batalha e carga de desenhos. Video, som e save saem por `magitek_hw.h`; o conferidor compara tambem a sequencia de escritas no console, a memoria do cartucho e a porta da WRAM. As rotinas de menu ficam em `tools/descomp/rotinas_menu.py`.

### Menus, segunda parte (27/12/2026)
`magitek_c3c.c` (controle, listas, Item e Skills), `c3d.c` (Equip, Relic, Status), `c3e.c` (nomes, escolha de grupo, lojas), `c3f.c` (estados do menu principal, saves, ordem dos comandos, controles, laço e entrada) e `c3g.c` (ordem da batalha final, coliseu e o descompactador C2:FF6D). Com isso o menu inteiro existe em C.
- Entrada: `mg_c3_menu(w, rom)` é a rotina C3:0000, com a tela pedida em `$0200` e a resposta em `$0205`. Ela só volta quando o menu fecha; a cada quadro chama `mg_hw_wait`, onde o programa deve desenhar e informar o controle com `mg_hw_set_pads`.
- O teste `menu` compara visitas inteiras: abre uma tela, aperta 100 botões ao acaso (o mesmo controle dos dois lados, quadro a quadro, por `Caso.roteiro`) e fecha. Compara WRAM, save e todas as escritas no console.
- As telas ficam em `tools/descomp/rotinas_telas.py`. A tabela de estados do original (C3:01DB) tem posições sem uso (2F a 32, 3F a 41, 44 a 46, 4E, 4F, 60, 61, 78, 7B, 7C); `mg_c3_state` responde 0 nelas.
- Limites: entradas impossíveis no jogo (magia, item ou endereço que não existe) não foram comparadas, e o menu ainda não está ligado ao programa em `jogo/`.

### Campo, primeira parte (27/12/2026)
`native/src/magitek_c0.c` (objetos, grupo, fichas, cores, portas, camera e baus) e `magitek_c0b.c` (o motor das cenas, C0:9A5A: todos os comandos de roteiro, das conversas as trocas de mapa). Testes em `tools/descomp/rotinas_campo.py`.
- Entrada: `mg_c0_event_frame(w, rom)` uma vez por quadro; o roteiro e lido da ROM pelo ponteiro `$E5`. As cenas que abrem menu chamam `mg_c3_menu` direto.
- O teste `event_run` com `cena` pega cenas de verdade (pisos, pessoas e entradas dos mapas), anda ate 60 comandos e compara dali ate a proxima espera.
- Finais, som e outros programas ainda sem versao em C, e o mapa-mundi, que ainda nao foi ligado ao campo, saem por `mg_c0_set_module_hook`; as respostas do som chegam por `mg_hw_set_sound_ports`.
- Defeitos do original mantidos: as saidas "volta por onde entrou" leem uma opcao de outra saida, e o bonus de 1/8 de MP desloca a tabela do comando 8C.
### Campo, segunda parte (27/12/2026)
`native/src/magitek_c0c.c` (conversas, janelas, titulos, cores e pisos animados, descompactador C0:046C), `c0d.c` (movimento, roteiros dos objetos, passo do jogador, portas, baus), `c0e.c` (desenho dos personagens), `c0f.c` (efeitos de tela), `c0g.c` (jogo novo, relogios, entradas, encontros, botao do menu), `c0h.c` (carga e desenho das tres camadas do mapa) e `c0i.c` (listas linha a linha: rolagem, janelas, luz, mosaico) e `c0j.c` (interrupcoes de video, carga completa do mapa, passagem para a batalha, o mapa-mundi e o menu, fim de jogo e o laco principal). Testes em `tools/descomp/rotinas_janelas.py`, `rotinas_movimento.py`, `rotinas_desenho.py`, `rotinas_efeitos.py` e `rotinas_mapa.py`.
- As tres camadas usam as mesmas funcoes, com o numero da camada (0 a 2); no original cada uma tem a sua copia.
- Comportamentos do original mantidos: depois de encostar em alguem, a vez continua com o personagem tocado, mas alguns comandos de roteiro voltam ao dono da vez (`$DA`); o encontro para o objeto 0, nao o da frente.
- O laco do campo e `mg_c0_field(w, rom)`: um quadro por volta (`mg_c0_field_frame`), conferido inteiro contra o original com estados sorteados. Faltam no campo o trecho C0:D397 a D57C e rotinas soltas. O laco ainda depende de partes sem C: som (C5) e ligacao com a batalha (C1) e o mapa-mundi (EE), que ja tem versao em C. Nada disso esta ligado a `jogo/`.
- Ao fim deste lote: 2.034 das 3.646 rotinas conferidas (107.786 de 233.545 bytes de instrucao, 46,2%). Pytest: 2.775 passaram, 33 pulados; `bancada/tests/page_test.py` ficou de fora por falta do Playwright para Python.

### Batalha na tela, em andamento (27/12/2026)
`native/src/magitek_c1.c` (cabecalho `magitek_c1.h`): contas, algarismos, copias para o video, som, listas por linha, ordem dos alvos e lugar de cada inimigo. `magitek_c1b.c`: desenho e mapa dos inimigos, bonecos por listas de pecas, rastro e numeros sobre as cabecas. `magitek_c1c.c`: os aliados (desenho, cores, poses, avisos de estado, armadura Magitek), pecas dos inimigos e cores do menu. `magitek_c1d.c`: o que cada quadro refaz (cursores, ordem dos bonecos, janelas que abrem e fecham, controle, relogios, fundo animado; parte vem do banco C2 depois de A88F, com nomes `mg_c1_`). `magitek_c1e.c`: textos, linhas das listas, molduras e abertura das janelas do menu. `magitek_c1f.c`: os 66 estados do menu da batalha (comandos, magias, itens e troca de maos, alvos, rolos, golpes por botoes, barra de espada). `magitek_c1g.c`: o quadro inteiro da luta (interrupcao de video, passo do quadro, vez de quem joga, janelas que faltavam, copias grandes) e as caixas de fala. `magitek_c1h.c`: preparacao da luta (cenario, inimigos, aliados, convidados, cursores lembrados, tabelas das janelas e dos efeitos). `magitek_c1i.c`: o que cada acao da luta usa (caixa de avisos, falas, escurecer das cores, numeros de dano, carga dos desenhos de um golpe). Os comandos das animacoes dos golpes estao em C (magitek_c1j.c e c1k.c). Os 127 preparos de animacao estao em magitek_c1l.c e a animacao de um golpe inteiro (pecas, roteiros e volta da tela) em magitek_c1m.c. As acoes inteiras (armas, magias, os 39 comandos, golpes em grupo) estao em magitek_c1n.c; as cenas dos inimigos, a queda de cenario, a troca de formacao, as falas e a fila de acoes em magitek_c1o.c; a abertura da luta e as perguntas que as regras fazem a tela (C1:0000) em magitek_c1p.c. Esses testes partem de uma luta aberta com formacoes do jogo; ate o PR 11 uma conta errada no sorteio das fichas de golpe so exercitava algumas magias. Os trechos que o jogo nunca usa estao em docs/descompilacao/inalcancaveis.tsv. Testes em `tools/descomp/rotinas_luta.py`: 1084, sem diferenca. Total: 3.802 de 3.802 rotinas (239.915 de 239.915 bytes, 100,0%). Do banco C1 faltam 0 rotinas. No conferidor, o banco C1 roda com a pilha em $15xx, porque o desenho da batalha usa a pagina $0100. Em testes que esperam quadros, o conferidor entra na interrupcao de video C1:0BA7 no laco de espera C1:1A26. 
- O numero em `count_draw` apaga a dezena zero mesmo depois de centena (105 aparece como "1 5"), como no original.
- `tools/descomp/desmonta.py` mostra um trecho da ROM para leitura (nao guardar a saida aqui) e `cabecalhos.py` refaz as listas de `magitek_c0.h` e `magitek_c1.h`.

`conferidor.py --so EXPRESSAO --grava` confere so as funcoes escolhidas e atualiza as linhas delas.

Para acrescentar uma rotina: escrever em C, registrar em `ROTINAS` no conferidor, rodar com `--grava` e depois `tools/descomp/estado.py`.

### Mapa-mundi (banco EE)

`native/src/magitek_ee.c` (cabecalho `magitek_ee.h`): camera, chao, horizonte e neblina. `magitek_eeb.c`: desenhos e as 24 tarefas dos objetos (nave, chocobo, grupo, nadador). `magitek_eec.c`: comandos, roteiros, portas, encontros e o passo a pe. `magitek_eed.c`: copias para o video, interrupcoes, carregamentos e canal submarino. `magitek_eee.c`: chegadas, saidas, cenas e os tres lacos.

- Entradas: `mg_ee_world(w, rom)` e `mg_ee_trench(w, rom)`; um quadro por vez em `mg_ee_ship_frame`, `mg_ee_foot_frame` e `mg_ee_trench_frame`. Ainda nao ligado ao campo nem a `jogo/`.
- Banco inteiro conferido. A cena da luz do julgamento nunca volta no original, e por isso foi conferida ate a abertura e quadro a quadro.
- As ordens E1 a F2 do roteiro da nave travam o original; o C so mostra a cena.
- Testes em `tools/descomp/rotinas_mundo.py`: 167.

### Fim do jogo e ligar o console (bancos C3 e C0)

`native/src/magitek_c3h.c`: o fim do jogo (C3:0012), do voo da nave com os creditos ate as cenas de cada personagem; `mg_c3_ending` recebe a cena em `$0201`. Testes em `tools/descomp/rotinas_final.py`: cada estado, cada tarefa, os desenhos do chao e as 24 cenas do comeco ao fim, com todos os quadros e escritas de video iguais. `mg_c0_power_on` (C0:FF00) prepara um jogo novo e `mg_c0_game` e o jogo inteiro. Bancos C0, C1 e C3 sem entradas faltando; os trechos que nenhum codigo alcanca estao em `inalcancaveis.tsv`, com o motivo.
### Som e ultima tela (bancos C5 e E5)

`native/src/magitek_c5.c`: o lado do console do som. `mg_c5_start` envia o programa de som ao ligar; `mg_c5_command` atende o pedido de `$1300` (musica, efeito, volume), carrega so os instrumentos que faltam e junta os que ficam quando a memoria aperta. O gancho de `magitek_hw.h` continua recebendo `MG_HW_SOUND`; quem tem um processador de som chama `mg_c5_command` e responde por `mg_hw_set_sound_reader`. O programa que roda dentro do processador de som vem da ROM e nao faz parte destes totais. `native/src/magitek_e5.c`: a tela "The End" com as estrelas. Testes em `tools/descomp/rotinas_som.py`; no conferidor, as portas devolvem o ultimo valor escrito, e na tela do fim um roteiro traz as respostas da musica.

### Telas compactadas (C2:686C, abertas em 7E:5000)

`native/src/magitek_7e.c`: o titulo, os creditos da abertura na neve, a ilha que sobe e o mundo que se parte. `mg_c2_screen_title`, `_credits`, `_island` e `_ruin` abrem o programa e rodam a tela inteira. As cores, letras e roteiros continuam vindo da ROM, abertos na WRAM. O conferidor trata o programa aberto como um banco F0 (`modulo.tsv`), agora dentro dos totais; cada tela roda do comeco ao fim, com e sem o botao que a pula, e e igual em todas as escritas de video.



### O programa sem emulador (28/12/2026)

O programa roda só o jogo reescrito em C, numa máquina escrita para ele. Desde a 0.11.0 o emulador saiu também das ferramentas e do repositório (`tests/test_jogo_motor_c.py` confere); veja "A conferência sem emulador", abaixo. O núcleo antigo de `native/`, feito com a desmontagem GPL-3.0, continua marcado e fora (THIRD_PARTY_NOTICES.md).

- `jogo/video.c`: registradores $2100 a $2133 e o desenho das linhas. Só os modos que o jogo usa (1, 2 e 7). Desenha qualquer faixa de colunas, então a tela original, a tela larga e a arena da luta saem do mesmo código.
- `jogo/chip_som.c`: as oito vozes, o eco, o ruído e os três relógios do chip de som.
- `jogo/console.c`: memórias, cópias em bloco e por linha, o relógio da tela (262 linhas de 1.364 ciclos) e o arquivo de estado, que tem a mesma arrumação do LakeSnes: os pontos antigos feitos no mapa abrem.
- Foram escritos com o LakeSnes (MIT) como referência de comportamento, por isso a licença dele continua citada e nos pacotes.
- Conferência: `tests/test_jogo_motor_c.py` sorteia memórias e registradores, sem ROM, e exige a imagem e o som iguais aos resultados gravados do LakeSnes (`tools/jogo/confere_maquina.c`). Com a ROM, 215 pontos de partida jogados por 15 segundos deram imagem e som iguais aos do programa anterior, que usava os chips do LakeSnes. Um quadro custa 3,9 ms; custava 6,3 ms.
- Só existe o que o FF6 usa: um mod que ligasse outro modo de vídeo do console apareceria sem imagem.
- `jogo/motor_c.c` roda `mg_game` numa pilha própria que para no fim de cada quadro, uma por cópia do jogo (a partida, o fundo do menu, a abertura do menu inicial).
- **Pontos em qualquer lugar.** Parado no mapa, a pé no mapa-múndi ou na nave, tudo o que o jogo sabe está na WRAM e no vídeo (`mg_hw_resting`), e o ponto é um estado comum. Numa luta, menu ou cena, o ponto leva o último estado desses (ou nada: desde ligar) e os botões apertados depois; ao abrir, o programa refaz esse trecho sem imagem, uns 900 quadros por segundo, e confere a memória. Se ela não bater (outra versão do programa, outros mods), a partida volta ao lugar parado anterior e o programa avisa.
- Ficou para trás: ponto feito numa luta ou num menu pelo emulador das versões até a 0.10.0 não abre. Os feitos no mapa e os saves do jogo abrem.
- **Mods.** Os que trocam dados valem como antes. Os quatro do programa que trocavam código foram refeitos em C (`native/src/magitek_mods.c`) e ligam quando o motor acha os bytes deles na ROM em memória. Outro mod que troque código (`docs/descompilacao/rotinas.tsv`) é recusado, com o motivo. `tests/test_mods_em_c.py` compara cada um com a ROM que leva o mod.
- `tools/jogo/confere_motor.c` anda a partir de pontos guardados e compara a WRAM e a imagem, quadro a quadro, com o que a ROM fez. Em 226 estados, o C entrou em 215; em todos, igual até o original atrasar numa carga (ou até o fim, 900 quadros). Os outros 11 não chegam ao mapa sozinhos. `tools/jogo/confere_ponto.c` guarda e abre no meio do jogo: 1.935 pontos, 1.093 deles no meio de algo, todos iguais.
- **Sons do jogador.** `jogo/sons.c` toca arquivos MP3, OGG e WAV da pasta `sons` no lugar de músicas e efeitos, pelos avisos de `magitek_spc.h`; as vozes originais seguem contando, caladas. `tests/test_sons.py` confere a troca, a memória do jogo igual e arquivos estragados.
- **Tempo.** O C não gasta tempo de processador. As cargas ficam mais curtas, e uma cena em que o original não dá conta de um quadro por quadro anda mais depressa. Duas foram acertadas pela medida do original, porque a música conta com elas: a neve da abertura (dois quadros por passo; sem isso durava metade) e o escuro antes de cada cena do final. As 19 cenas do final medidas têm a duração do original. Outras cenas lentas podem existir; o jeito de medir é comparar a duração nos dois.
- Os mesmos botões dão cenas mais adiantadas depois de uma carga. Por isso a gravação leva `# motor: C`; `tools/bancada_replay.py` repete essas no jogo em C e recusa as antigas, feitas no tempo do original.

### A conferência sem emulador (28/12/2026)

Antes de o emulador sair, tudo o que ele servia para comparar foi rodado uma última vez no código original e os resultados foram gravados. Guardam só resumos (números de conferência), sem nenhum dado do jogo, em `tests/gabaritos/`.

- `rotinas.tsv`: 3.243 rotinas, com até 300 situações sorteadas cada, e os mods de código. `tools/descomp/conferidor.py` repete os mesmos sorteios no C.
- `lutas.tsv`: 1.024 lutas inteiras e a batalha final, 1,59 milhão de quadros (`tools/descomp/batalha.py`).
- `som.txt`, `maquina.txt`, `andar.txt`: o programa de som, o vídeo e o chip de som, e o jogo andando.
- Os 215 pontos da história ficam fora do repositório, com o gabarito deles, porque vêm de partidas.
- **Quando algo não bate**, o resumo diz que mudou, não onde. `--contra COMMIT` monta o C de outro commit e mostra os bytes diferentes.
- **O que se perdeu:** uma situação nova (outra cena, outro mod de código) não pode mais ser comparada com o original. Para isso é preciso buscar as ferramentas antigas no histórico, no commit 23d1bd9.

### O que o jogador automático achou (28/12/2026)

- **Erro consertado:** na luta, usar um item ou magia cujo alvo de fábrica é um aliado (poção, Cure) travava o menu. O menu da luta é uma tabela de 66 passos em C1:552C, e os passos 40 e 41 (C1:55BA e C1:911C) não existiam no C. Eles também não estavam no inventário de rotinas, por isso "todas conferidas" não os acusava. Agora estão em `mg_c1_menu_state`, iguais ao original em 300 situações cada.
- Depois disso, todas as tabelas de desvio e todos os alvos de chamada dos bancos C0 a C3, C5, D4, E5 e EE foram conferidos contra o inventário. Nenhum outro caso que o jogo use ficou de fora.
- `tools/autoplay/viaja.py` jogou 49,7 horas de jogo em duas rodadas (215 pontos guardados, de Narshe ao incêndio de Thamasa; a segunda também desde o jogo novo), mais 2 horas numa versão que acusa erro de memória e de conta: 163 mapas, 175 lutas diferentes, nenhuma queda, nenhum quadro sem fim, nenhum erro de memória. Na primeira rodada oito paradas eram do próprio jogador (formar grupos, pousar a nave, inimigo com Vanish, folhear itens); ele aprendeu e a segunda não teve nenhuma.
- **O que isso não prova:** ele anda ao acaso e tem ajuda na luta, então não segue a história de ponta a ponta. A segunda metade (depois de Thamasa e o Mundo da Ruína) quase não foi andada, por falta de pontos guardados lá.

### O programa de som em C (28/12/2026)

`native/src/magitek_spc.c` é o programa que o original manda para o processador de som (C5:070E, 6.071 bytes): notas, volumes, efeitos, eco e a conversa com o jogo. `jogo/som_c.c` o liga ao chip que faz as ondas (`jogo/chip_som.c`).

- **Para trocar músicas e efeitos:** o programa avisa cada início, fim, parada, volta, pausa e mudança de volume (`MgSpcTell`), e `mg_spc_mute` cala a música sem parar a contagem, para o jogo continuar esperando os pontos certos dela. A troca por arquivos próprios está em `jogo/sons.c`; estes são os lugares onde ela entra.
- `tools/descomp/confere_som.c` (`toca` e `sorteia`) compara memória, escritas no chip e respostas com o que o programa da ROM fez, volta por volta: mais de 10 milhões iguais quando foi escrito, com todas as músicas, músicas inventadas e pedidos ao acaso. Ficaram sem exercício só o desligamento (FF/F0), o modo que joga fora um envio e um comando que o jogo não alcança. `tests/test_som_em_c.py` repete uma parte e tem controle negativo.
- O original perde um tique do relógio quando um passo demora demais (uns 1,4% deles). O C gasta um tempo calculado por tipo de trabalho para acompanhar; sem isso a música corria 0,6% mais depressa. O tempo é aproximado (erro médio de 54 em 1.625 ciclos), então a onda do áudio não sai idêntica: em geral uns 0,6 ms adiantada, e às vezes uma nota cai um passo (5 ms) ou mais fora.

## O jogo ligado (28/12/2026)
`native/src/magitek_game.c`: `mg_game(w, rom)` e o jogo inteiro, desde ligar o console, com campo, batalha, menus, mapa-mundi, titulo e final chamados uns pelos outros (`mg_game_link`). O programa que usa a biblioteca fornece o video, o som, o controle e as esperas por `magitek_hw.h` (quadro: `mg_hw_set_wait`; linha: `mg_hw_set_wait_line`; imagem comecada: `mg_hw_set_wait_picture`; som: `mg_hw_set_sound_reader`).
- `tools/descomp/jogo_em_c.c` roda isso pelo motor do programa e tira as telas.
- Ja visto em C, com as mesmas telas do original: titulo, creditos da neve, Narshe, conversas, varias batalhas e a volta ao campo; com saves carregados: todas as opcoes do menu principal, gravar, mapa-mundi a pe, luta no mapa, entrada em lugares, loja, fim de jogo, cena do navio e a aeronave nos dois mundos. A comparacao aqui e de imagem, a olho: o jogo em C carrega mais rapido, entao os quadros e os sorteios nao coincidem.
- O menu precisa de `mg_hw_set_wait_picture`: o original desliga o HDMA com a imagem ja comecada, e $212C guarda o valor daquela linha. Sem a espera, Item, Skills, Equip e Relic ficam pretos.
- Na nave, as linhas marcadas do quadro vem antes da interrupcao de video na espera (`marked_lines`): a rotina principal prepara o ceu no comeco do quadro. O oraculo segue a mesma ordem.
- Som: um pedido de musica logo depois de outro pode se perder enquanto o processador de som zera as portas; `ring_song` repete o pedido.
- O processador de som responde ao envio antes de ler os dados: `settle` da esse tempo. Sem isso toda musica chegava com bytes trocados, a tela nao mostrava nada e o final parava esperando um ponto da musica.
- `tests/test_jogo_em_c.py` joga do titulo ate a neve em C e na ROM e compara mapa, fichas, itens e dinheiro, e a memoria do som (programa, notas e instrumentos).
- 48 saves de pontos diferentes, de Narshe ate o incendio de Thamasa, rodaram 1.700 quadros cada (com carga e titulo) no C e na ROM: nenhum travamento. Em 36 os dois terminaram no mesmo mapa e programa; nos outros 12 o piloto automatico seguiu caminhos diferentes, o que se espera porque o C carrega antes, mas nao foi investigado caso a caso.
- Tambem vistos, postos direto na cena: abertura do final (livro e carta de Cyan), creditos com a nave, tela "The End" chamada pela musica, chocobo, Mundo da Ruina a pe e a opera (chegada, plateia, palco e passarelas).
- Ainda nao visto no jogo ligado: as outras cenas dos personagens no final (com o save de teste, sem o grupo completo, o C e a ROM param no mesmo ponto) e jogar a historia inteira de seguida.
- Nada disto esta ligado a `jogo/` ainda.

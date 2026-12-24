# Projeto Magitek — continuidade obrigatória
Leia CHECKPOINT.json, HANDOVER.md e TASK_QUEUE.json. Adote a Bíblia v2.1 em docs/ e a base privada v2.0 publicada no Drive (ID 1hrL_6yV22f5Gm4oKHkZZBwfc-1MgebTX). Antes de codificar, consulte módulos e SQLite via tools/query_kb.py da base, abra fontes originais e confira a ROM USA 1.0. Consulte a matriz de reaproveitamento e o Rainbow Shell pinado antes de reconstruir infraestrutura. Não altere sua main. C99, ABI4, Linux primeiro; sem Godot/Antigravity. Testes diferenciais com oráculo independente, não trace como controlador oculto. Registre escopo e limitações. Não dependa de scripts em /tmp. Publique cada checkpoint de código com scripts, testes, logs e hashes; preserve anteriores. Nunca publique ROM, MGAS local, saves, assets ou conteúdo privado.

## GitHub oficial
https://github.com/Primor-Labs-Admin/Projeto_Magitek é a referência permanente de código. Main inicial experimental MGAS-INT-01; não chamar de jogável. Trabalhar em develop/experimental/*, verificar CI limpa e teste privado antes de promover. Não modificar Rainbow Shell. Publicar commits completos e scripts reproduzíveis; Drive mantém checkpoints, fixtures e base privada. Não publicar conteúdo privado na CI, mesmo por logs ou artefatos. Antes do commit, conferir lista de arquivos e direitos de terceiros. Nunca inventar homologação, nem depender exclusivamente de /tmp.


## MGAS-INT-02 (15/12/2026)

Checkpoint experimental: 561 pytest sem skips, 1 CTest, CI local sem ROM 172 testes (7 deselecionados). MGAS 18 categorias, interpretador e scheduler de oito threads. GD210: comando natural 1279/1279 bytes e ataque físico controlado 424/424, diferenças WRAM completa 177/145. Compositor HD, PCM WAV e BRR isolados; não há jogo completo ou autonomia ROM-free. Consulte `docs/MGAS-INT-02.md` e `reports/MGAS-INT-02-gd210.json`. Reproduza via `tools/gd210_reference.py` com ROM/core/anchor locais; fixtures R04 privadas para regressão completa. Próximo trabalho deve partir do commit experimental verificado, sem repetir auditorias. Preserve main, licenças e arquivos privados.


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

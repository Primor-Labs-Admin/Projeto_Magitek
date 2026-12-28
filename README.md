# Projeto Magitek

**The Magitek Project**: Final Fantasy VI com menu inicial, mods e uma interface nova, para Windows e Linux.

### [Baixar a versão mais nova](https://github.com/Primor-Labs-Admin/Projeto_Magitek/releases/latest)

O jogo não vem aqui: o programa usa a ROM do próprio jogador (Final Fantasy III, Super Nintendo, USA 1.0). Como usar, teclas e detalhes: [jogo/README.md](jogo/README.md). Mods: [docs/MODS.md](docs/MODS.md).

*Final Fantasy VI with a start menu, mods and a new interface, for Windows and Linux. The game is not included: bring your own ROM (Final Fantasy III, SNES, USA 1.0). The program's text is in Brazilian Portuguese.*

O repositório tem dois trabalhos: o programa acima (`jogo/`), que roda o jogo original num emulador, e a reescrita do jogo em C (`native/`), ainda incompleta e descrita abaixo. Andamento: [docs/descompilacao](docs/descompilacao).

---

**Motor nativo / Native engine — MGAS-INT-02: experimental, não jogável / not playable.**

## Português
Motor nativo independente em desenvolvimento para Final Fantasy VI (Final Fantasy III, SNES USA 1.0). O objetivo é executar lógica reconstruída em C99 e utilizar recursos importados localmente da cópia legítima do jogador, sem exigir a ROM durante a execução final. Essa independência ainda não foi atingida para o jogo completo.

O checkpoint MGAS-INT-02 registra 561 testes Python e 1 CTest aprovados no ambiente privado, 18 categorias MGAS, interpretação parcial de animações e scheduler de oito threads. GD210 reproduziu comando natural (1279 bytes) e ataque físico controlado (424 bytes) em escopos fixos contra Snes9x. Compositor HD, PCM WAV e BRR estão implementados e testados isoladamente. Combate integral, campanha e backend audiovisual completo continuam pendentes. Consulte `CHECKPOINT.json`, `HANDOVER.md`, `docs/Biblia-Projeto-Magitek-v2.1.md` e `docs/reaproveitamento-v2.1.tsv`.

## English
Independent native engine under development for Final Fantasy VI (Final Fantasy III, SNES USA 1.0). The goal is reconstructed C99 game logic and locally imported resources from the player's lawful copy, with no original ROM required at runtime. Full-game ROM independence has not yet been achieved.

Checkpoint MGAS-INT-02 records 561 Python tests and one CTest passing in the private environment, 18 MGAS resource categories, a partial animation interpreter and eight-thread scheduler. GD210 replays natural input (1279 bytes) and controlled physical hit (424 bytes) in fixed scopes against Snes9x. HD compositor, WAV PCM and BRR primitives are implemented and tested in isolation. Full battles, campaign and complete AV backend remain pending. See `CHECKPOINT.json`, `HANDOVER.md`, `docs/Biblia-Projeto-Magitek-v2.1.md` and `docs/reaproveitamento-v2.1.tsv`.

## Build / Compilação (Linux)

```sh
python -m pip install -r requirements.txt
make -C native CFLAGS='-std=c99 -O2 -Wall -Wextra -Werror -Iinclude -fPIC'
cmake -S . -B build/ci -DMAGITEK_GODOT=OFF -DCMAKE_C_FLAGS='-Wall -Wextra -Werror'
cmake --build build/ci
ctest --test-dir build/ci --output-on-failure
PYTHONPATH=.:tools python -m pytest -q tests/test_r04_native.py tests/test_gd100_clock.py tests/test_gd130_hit.py tests/test_gd150_animation.py tests/test_trs_shared.py tests/test_trs_persistence.py tests/test_mgas_animation.py tests/test_trs_av.py -k "not real_"
```

This CI subset needs no commercial ROM, emulator or private fixtures. The full private regression uses `MAGITEK_TEST_ROM`, `MAGITEK_GD35_BANK` and locally restored R04 fixtures as documented in HANDOVER. The CI subset does not certify gameplay or ROM-free execution. Legacy Godot studio files are preserved for history and are not used in the current build.

Este subconjunto de CI dispensa ROM, emulador e fixtures privadas. A regressão integral privada usa os caminhos descritos no HANDOVER. O CI não homologa jogabilidade nem execução ROM-free. Os arquivos históricos do estúdio Godot são preservados, mas não usados na compilação atual.

## Continuity / Continuidade

- Official repository / Repositório oficial: https://github.com/Primor-Labs-Admin/Projeto_Magitek
- Private checkpoint / Checkpoint privado MGAS-INT-01: https://drive.google.com/file/d/1fEBG7TR8h7WTN-6cj0iho4D8VRzNhPmY/view
- Private knowledge base / Base de conhecimento privada: https://drive.google.com/file/d/1hrL_6yV22f5Gm4oKHkZZBwfc-1MgebTX/view
- `main`: verified technical checkpoints, experimental until release gates are met; `develop`: integrated work; `experimental/*`: isolated work. Never promote an unverified feature as playable.

## Rights and credits / Direitos e créditos

Independent project by Alysson Christiano Primor / Capivara Elétrica. Final Fantasy VI and its original program, graphics, sound and text belong to their respective rightsholders. No affiliation or endorsement. Never commit the ROM, generated MGAS data, proprietary resources, private saves or credentials. See `THIRD_PARTY_NOTICES.md`. Third-party notices and licenses remain intact; the repository does not assign a new blanket license to unreviewed original or derived code.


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

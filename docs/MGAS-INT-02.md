# MGAS-INT-02 — checkpoint experimental (15/12/2026)

Base: MGAS-INT-01, commit remoto c4349324a07c2be42287199ba1fe28c273207549. Não é jogável, não é um runtime integralmente ROM-free. Não altera The Rainbow Shell.

## Recursos e interpretação

A Bíblia v2.1, módulos M04/M11 e base SQLite v2.0 (S269 linhas 143–153; S3816 linhas 1665–1696 e 2529–2624) orientaram a implementação. MGAS v1 mantém compatibilidade estrutural e acrescenta seis tipos de registros:

| Tipo | SNES | Uso |
|---|---|---|
| 13 | D0:0000–7FB1 | scripts, leitura limitada à seção |
| 14 | D0:7FB2–97FF | 406 propriedades de 14 bytes |
| 15 | D0:9800–9841 | 33 ponteiros de eventos |
| 16 | D0:9842–CF49 | área opaca de eventos, incluindo ponteiros iniciais |
| 17 | D1:0141–EAD7 | frames |
| 18 | D1:EAD8–EFFF | 660 ponteiros de scripts |

`magitek_anim_start_index`, `magitek_anim_start`, `magitek_anim_step` e scheduler de grupos usam a fonte validada. O scheduler mantém oito slots e atualizações transacionais; não equivale às 85 threads originais. O interpretador continua parcial. O caminho ROM legado mantém o banco D0 inteiro para fixtures sintéticos; MGAS limita-se à área de scripts. Eventos e frames estão importados, não interpretados integralmente. Não se infere liberação da renderização por término de thread. Tests: `tests/test_mgas_animation.py`.

## GD210 — reprodução diferencial real

`tools/gd210_reference.py` + `tests/test_gd210_player_reference.py` usam ROM USA 1.0, Snes9x fixado e anchor privado com hashes no relatório `reports/MGAS-INT-02-gd210.json`. Duas reproduções independentes, mesmas saídas; cada projeção nativa executada com ROM e MGAS, mesmo estado nativo.

* Frame relativo 188: A por controle, slot 2, Magitek 0x1D, ataque 0x83, alvo 0x0200. Escopo fixo: 1279 bytes iguais; 21 bytes alterados nativamente coincidem; WRAM integral: 177 diferenças.
* Frame relativo 365: ataque físico controlado por quatro bytes de preparação de WRAM (não ROM), pré-estado frame 364. Escopo fixo: 424 bytes iguais; 30 bytes alterados nativamente coincidem; WRAM integral: 145 diferenças. Dano base 72, dano efetivo 51, HP 115→64, 4 chamadas RNG. Cenário distinto do histórico de dano 48. Cada prova importa seu pré-estado, não demonstra execução contínua de batalha.

```sh
PYTHONPATH=.:tools python tools/gd210_reference.py --rom /caminho/ROM.zip --core /caminho/snes9x_libretro.so --anchor /caminho/bridge_ordinary_loop_anchor.state --report reports/local/gd210.json
```

## Reaproveitamento audiovisual

Origem TRS commit `747b983c8b39c30310dab41d758bf27ef72ce1ad`. Cópias exatas: `ct_hd_present.h` (57b4d71fe5110a4ffa55342385a62dd7e1d3b713), `external_pcm.h` (d82386c892c40f07cb112927c59391725d2d9536), `external_pcm.c` (4b6c0f43fb7e411533e8624209198fe1c3f869b6). Compositor RGB/RGBA 2x/4x com autorização explícita, fallback original, wrapper de capacidades e sobreposição. Leitor WAV PCM16 mono/estéreo e reamostragem 32040 Hz. BRR: adaptação aritmética portátil de `motor/src/sound/mixer.c` (4b109abcd4897fe102850e7b4ea2b1a0297fb3a6) / LakeSnes `motor/snes/dsp.c` (dac916b9a8383f29c1ff2550b121b82d6acfddf3). Licenças MIT preservadas. `tests/test_trs_av.py`: 18 testes, incluindo 22.351 blocos dos 63 instrumentos da ROM, 357.616 amostras, comparados com uma implementação matemática independente do mesmo algoritmo (não contra hardware). Dois blocos shift 13 divergem do algoritmo da ferramenta FFVI `tools/brr.py`: pendência de validação do DSP real. Sem renderizador PPU completo, sequenciador, SPC700 integrado ou saída de áudio de jogo.

## Resultados reproduzidos

561 pytest, 0 skips, 25,73 s; strict C99, CMake e 1 CTest; subconjunto local de CI: 172 testes, 7 deselecionados (requerem ROM). Logs em reports/. Fixture R04 e ROM/core/anchor obtidos localmente do acervo privado, jamais distribuídos com código. Testes sem ROM não certificam campanha ou autonomia ROM-free.

Próximo: grafo de animação por ação, sprites/paletas/frames, handshakes gráficos reais, DSP/SPC e temporização; integrar luta de ponta a ponta com input, AI, dano, vitória, retorno. Antes de promover, verificar CI do commit exato. Main preservada.

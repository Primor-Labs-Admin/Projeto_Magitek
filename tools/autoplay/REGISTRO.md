# Registro das gravações do jogador automático (27/12/2026, 19:20)

Só números e nomes de pontos. Gravações, saves e estados ficam no PC, em `~/magitek/ff6/`, com cópia no Google Drive do Alysson, e não entram no repositório.

| Trecho | Quadros | Situação |
|---|---|---|
| início → Albrook | 1.992.232 | igual no núcleo original (memória inteira em Narshe, Kefka de Narshe, espers em Zozo e Albrook) |
| Albrook → Relm (`relm0`) | cerca de 6,15 milhões | 221 pedaços: 216 se repetem no núcleo antigo (sem FastROM ao retomar), a partir do ponto de cada um; 5 foram regravados em 2 gravações (`fabrica4`→`hist_fabrica5`, `selado2`→`hist_selado6`), iguais no núcleo rápido atual. Os regravados terminam com itens diferentes dos originais, então a emenda não é contínua |
| `relm0` → `locke2` | 411.854 | save igual no núcleo original; memória inteira não comparada |
| `locke2` → `fim` | 4.720.966 | igual no núcleo original, em 8 pedaços ligados por pontos |
| `pre_torre0` → `opc_b_umaro7` (Gogo e Umaro) | 240.422 | igual no núcleo original, corrida contínua |
| `opc_b_umaro7` → `opc_b_fim` (demais opcionais) | 2.319.823 | igual no núcleo original, em 7 pedaços ligados por pontos |
| `opc_b_fim` → `opc_b_gravado` (save com Gogo e Umaro) | 53.961 | igual no núcleo original |
| `opc_b_gravado` → `itens_kefka_vencido` (coleta de itens e espers) | 2.175.154 | igual no núcleo original, em 7 pedaços ligados por pontos |
| `itens_kefka_vencido` → THE END | 93.560 | igual no núcleo rápido |
| 5 voltas ao passado (itens que faltavam) | — | iguais no núcleo rápido |
| `opcionais-ate-gogo` (primeira versão) | 251.471 | com defeito, não usar |

"Igual": WRAM idêntica em todos os pontos comparados; no estado inteiro sobram até 6 bytes diferentes, não investigados.

Variações (magias, golpes, comandos, escolhas, lojas, telas, histórias alternativas): 976 listadas, 963 gravadas e conferidas no núcleo rápido, 13 impossíveis. Detalhes em `registros/variacoes/`.

Save do jogo: espaço 2 com Gogo, Terra, Umaro e Celes no grupo e os 14 personagens disponíveis; espaço 1 é o save antigo.

Inimigos: 364 em formações da ROM; 31 fora de alcance nesta partida; os outros 333 vistos, vencidos ou creditados pela história. Desses 31, 27 foram vencidos em voltas a pontos antigos (iguais no núcleo rápido, menos um, que está no trecho Albrook → Relm) e 4 não têm como ser vencidos.
Itens no começo da coleta (`opc_b_gravado`): faltavam 89 de 255, e 5 de 27 espers. Resultado: 238 itens e 27 espers na partida principal; os 17 restantes em 5 voltas a pontos antigos. Total 255 itens, 215 equipáveis vestidos, 27 espers.

Ferramentas: `inimigos.py`, `itens.py`, `confere_trechos.py` (núcleo original, por pedaços).
Ligar: `systemctl --user enable --now ff6-jogo ff6-jogador`. Parar: `systemctl --user disable --now ff6-jogador ff6-jogo`.

As quatro partes da tarefa terminaram em 27/12/2026 às 19:16.

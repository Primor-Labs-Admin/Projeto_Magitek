# Gravações da Bancada FF6

## g01 — rota completa (2026-12-17)
Partida nova, sem save, ROM FF3 USA 1.0 (CRC32 A27F1C7A). Só botões apertados (`g01/trecho-001.txt`); sem ROM, save ou estados. Números e hashes em `g01/registro.json`.

- 12 pacotes enviados (18:58 a 19:38). Cada um é um acúmulo do anterior (verificado: os eventos do anterior são prefixo do seguinte). **Vale só o último (19:38)**: 163.607 quadros, cenas 1–8, 12 e 13.
- O trecho 1 de cada pacote (21.590 quadros) é um teste descartado.
- Prova de reprodução: o replay do trecho no núcleo LakeSnes refaz um save de cartucho **idêntico** ao gravado (`srm_reproduzido_igual_ao_gravado: true`, SHA-256 no registro). Replay: `node tools/gravacao_cobertura.mjs PACOTE ROM bancada/build/core.wasm SAIDA.json` (≈15 min).
- Limite: a cobertura é medida por mudanças na memória do jogo (mapa, passos, Gil, XP, itens, equipamento, PV/PM). Texto de diálogo e imagem não são medidos; falar com NPC está "suficiente por indício" (946 apertos de A).

| Cena | Situação | Indício medido |
|---|---|---|
| 1 Abertura e Novo Jogo | suficiente | personagem novo, 5 trocas de mapa |
| 2 Andar pelo mapa | suficiente | 54 mudanças de passos, 2 trocas de mapa |
| 3 Falar e examinar | suficiente (indício fraco) | A apertado; um item ganho |
| 4 Menu principal | suficiente | itens e equipamento mexidos |
| 5 Primeira batalha | suficiente (só Magitek existe no começo do jogo) | XP e Gil subiram; ataques feitos com Magitek (várias vezes), informado pelo produtor, que viu a gravação. O PM não serve de prova: o Magitek não gasta PM, o que a medição não enxerga |
| 6 Item em batalha | suficiente | item consumido e itens ganhos; 2 janelas |
| 7 Fugir | suficiente | batalha sem XP nem Gil |
| 8 Curar com item | suficiente | item consumido, PV subiu |
| 9 Trocar equipamento | suficiente | arma/armadura tiradas e repostas (feito na cena 4) |
| 12 Salvar e continuar | suficiente | save reproduzido idêntico |
| 13 Mapa-múndi e encontro | suficiente | trocas de mapa, XP e Gil subiram |
| 10 Esper | **pendente** | nenhuma mudança de esper |
| 11 Loja | **pendente** | nenhuma compra/venda detectada |

Magia: Terra usou magia desde o começo (informado pelo produtor). A gravação confirma: o PM de Terra baixou 8 vezes, com a vida subindo junto em 3 delas (cura). Não distingo se a cura foi no menu ou na batalha. Por isso saíram da lista a magia em batalha e a magia de cura.

Fight: o produtor usou Fight em batalha no mapa com Locke e Terra. A gravação é coerente: o XP de Locke subiu 6 vezes, a partir do quadro 134359. O comando em si não é medido. Saiu da lista.

Cenas pedidas na bancada (lacunas), em ordem: equipar relíquia, loja, derrota (Game Over) e, só quando o jogo avançar, esper.

## Próxima: gravação geral (g02)
Decisão do produtor (2026-12-17): jogar desde o começo numa gravação só, anotando o que aparece. A bancada ganhou "Anotar agora" (marcas `ANOTAÇÃO:` no trecho). Cuidado de escala: o replay roda a ≈170 quadros/s, então 1 hora de jogo (≈216 mil quadros) leva ≈21 min para reproduzir. Por isso, guardar estados periódicos para dividir em trechos, e baixar o pacote a cada ~30 min.

## Inimigos encontrados em g01
`g01/inimigos.json` (gerado por `tools/enemy_scan.c` + `tools/enemy_registry.py`): 12 inimigos distintos em 26 batalhas, ids lidos da RAM de batalha. Nomes e PV vêm da própria ROM; **os 12 PV observados na batalha batem com a tabela da ROM** (prova de que id→tabela está certo). Nomes conferidos na tela da batalha para 9 deles.
Tabelas na ROM (arquivo): nomes `0xFC050 + 10*id`, estatísticas `0xF0000 + 32*id`. Só endereços e nomes são registrados; nenhum gráfico.

## Estados e save enviados em 2026-12-17/18 (privados, não commitados)
7 arquivos: 6 estados (18:58, 19:00, 19:16, 19:23, 19:38, 19:52) e 1 save (19:10). O de 19:52 está **além** da gravação g01 (mapa 57, 1770 passos contra 857 no fim de g01): falta o pacote de gravação correspondente.

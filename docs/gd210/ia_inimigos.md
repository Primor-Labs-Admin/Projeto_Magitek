# GD210 — roteiros de IA dos inimigos (o que o inimigo faz)

Estado: **leitor nativo implementado e testado**; **significado completo dos comandos ainda não decodificado**.
Nada aqui contém bytes ou nomes do jogo: o código lê a ROM do usuário (`native/src/magitek_ai.c`).

## Onde está na ROM (offsets de arquivo, FF3 USA 1.0)
| O quê | Onde |
|---|---|
| Tabela de 384 ponteiros (u16, relativos a 0xF8700) | 0xF8400 |
| Roteiros: por inimigo, principal + contra-ataque, cada um termina em 0xFF | 0xF8700… |
| Nomes de ataques (10 bytes; id = 0x51 + índice) | 0x26F7B9 |

## Como foi provado (sem confiar em memória)
`tools/ai_read_trace.c` repete a gravação g01 (163.607 quadros) numa **cópia** do LakeSnes com gancho de leitura
(`tools/make_hooked_lakesnes.sh`; `oracle/lakesnes` não é alterado) e registra cada leitura do CPU na área 0xF8700+.
- 1.175 leituras na área de roteiros; **1.175 batem byte a byte com a ROM**.
- 555 caem dentro do roteiro de um inimigo que estava na batalha; **controle negativo** (inimigos sorteados que não
  estavam): **0 de 1.175**. As demais são leitura adiantada após o fim do roteiro, nomes de inimigos e outras tabelas.
- Teste: `tests/test_ai_native.py` (3 sintéticos incl. casos negativos; 1 com ROM+rastro privados: `MAGITEK_TEST_ROM`, `MAGITEK_AI_TRACE`).

## O que o leitor faz hoje
Dado o id do inimigo: localiza roteiro principal e de contra-ataque, decodifica comando a comando e lista os ataques
possíveis (ids). Os 384 inimigos decodificam com dois `FF` (confere no teste com ROM). Registro público:
`ia_registro.json` (só endereços e ids; 174 ids de ataque distintos). Nomes/bytes ficam no arquivo privado (/tmp).

## Classificação
| Item | Estado |
|---|---|
| Localização da tabela e dos roteiros | Testado automaticamente (leitura real do CPU) |
| Leitor nativo, 384 inimigos | Testado automaticamente (ROM do usuário, local) |
| Ataques por inimigo (lista de ids) | Implementado; **ataque efetivamente executado: não confirmado** |
| Significado de `F2`–`FB` e das condições `FC` (ex.: concha do Whelk) | **Não decodificado** — guardado como bytes |
| `FE` dentro de `F0` = "nada", `FD` = "esperar" | Inferido, não provado |
| `Special` (0xEF) — qual ataque especial o inimigo usa | Vem dos dados do inimigo; **ainda não lido** |
| Soldier (id 377): leituras da gravação não casaram com o roteiro | Em aberto |

## Próximos passos
1. Descobrir qual byte da RAM guarda o ataque escolhido e comparar com o roteiro (isso fecha "ataque executado").
2. Decodificar condições `FC` e comandos `F2`–`FB` (concha do Whelk, Moogles que entram na batalha).
3. Ler o "Special" de cada inimigo; depois efeitos e sons por ataque.

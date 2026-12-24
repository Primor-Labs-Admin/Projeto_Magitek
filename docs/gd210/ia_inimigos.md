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

## O interpretador do próprio jogo (achado nesta rodada)
O jogo lê os roteiros com código em C2:1A43–1DBF (offsets 0x021A43…). Em vez de adivinhar, o leitor passou a seguir as
tabelas desse código, conferidas no teste com a ROM (`magitek_ai_tables_match`):
- tamanhos (incluem o byte do comando) em C2:1DAF: `F0=4 F1=2 F2=4 F3=3 F4=4 F5=4 F6=4 F7=2 F8=3 F9=4 FA=4 FB=3 FC=4 FD/FE/FF=1`.
  **Correção:** a primeira versão usava tamanhos errados para F2, F4, F6, F7 e FA (vinham de memória). Corrigido.
- despacho dos comandos em C2:1D8F; despacho das 29 condições `FC` em C2:1D55.
O código desmontado fica só em arquivo privado (é código do jogo, não vai ao GitHub).

### Comandos (lido dos handlers; não testado em batalha)
| Byte | O que o handler faz |
|---|---|
| `F0 a b c` | sorteia um dos três e dispara como ataque |
| `F4 a b c` | sorteia um dos três e dispara como comando 0 |
| `F6 x y z` | dispara como comando 1 (ou 8 se `x`≠0) |
| `F1 t` | escolhe o alvo (código `t`) |
| `F2 F3 F5 F7 F8 F9 FA FB` | enfileiram uma ação interna de batalha (códigos 0x20, 0x21, 0x24, 0x23, 0x2E, 0x2F, 0x2B, 0x30); ver tabela abaixo |
| `FC cc a b` | condição `cc`; se falsa, o jogo pula o trecho |
| `FD` / `FE` / `FF` | fim do turno / fim de linha / fim do roteiro (interpretação da leitura do fluxo; ver código) |

### Condições `FC cc a b` (resumo do handler; "?" = ainda não lido)
`05` houve atacante (e ele vira o alvo) · `06` PV do alvo abaixo de b×128 · `07` PM do alvo abaixo de b ·
`0D` variável a ≥ b · `0C` o contrário · `0F` nível do alvo ≥ b · `0E` o contrário · `11` inimigos da máscara a todos presentes ·
`12` inimigos da máscara a todos fora/mortos · `14` b pertence ao conjunto a · `15` o contrário · `1B` formação atual = a · `1C` sempre.

### Ações internas dos comandos F2–FB (lidas dos handlers em C2:1DFA–1F25 e C2:4F57–5100)
Parâmetros: arg1, arg2, arg3 são os três bytes depois do comando.
| Comando | O que o jogo faz |
|---|---|
| `F2` | **troca a formação da batalha**: grava o id da nova formação e reconstrói os inimigos (é o jeito de uma luta virar outra) |
| `F5 a sub máscara` | para cada inimigo da máscara aplica `sub`: 0 = cura total e volta à luta, 1 = tira da luta, 2 = volta sem curar, 3–5 = variações; `a` é uma animação (08, 09, 0C…) |
| `F8 v n` | variável de roteiro `v` recebe `+n`/`−n` (bit 0x40 = negativo) ou é redefinida (bit 0x80) |
| `F9 op v bit` | altera um bit da variável `v`: op 0 = inverte, 1 = liga, outro = desliga |
| `FB sub …` | subcomandos 0–13: 0 zera o contador do próprio inimigo; 4 reinicia o relógio da batalha; 1/5 liga/desliga alvos num conjunto; 6/7 ligam/desligam bits de estado; 2 e 9 definem um estado de batalha (valores 8 e 0A, significado não confirmado); 8 marca o alvo; 3, 10–13 mexem em fundo/flags (não interpretados) |
| `F3`, `F7` | disparam animações 0x10 e 0x0F do inimigo (qual é qual visualmente: não confirmado) |
| `FA` | handler em C2:642D, **ainda não lido** |

Ligação com o Whelk: o roteiro dele usa `F9` (liga/desliga um bit), `F7`, `F3`, `F5` com máscara 02 (tirar/trazer a Head) e `FB 00` (zerar contador): é um mecanismo de variável + sumir/voltar da Head, o que combina com a concha. **É leitura do código, não foi testada numa batalha do Whelk.**

Handlers de condição ainda não interpretados: `00 01 02 03 04 08 09 0A 0B 10 13 16 17 18 19 1A`.

## Classificação
| Item | Estado |
|---|---|
| Localização da tabela e dos roteiros | Testado automaticamente (leitura real do CPU) |
| Leitor nativo, 384 inimigos | Testado automaticamente (ROM do usuário, local) |
| Ataques por inimigo (lista de ids) | Implementado; **ataque efetivamente executado: não confirmado** |
| Tamanho e despacho de todos os comandos/condições | Testado automaticamente (tabelas do jogo vs. ROM) |
| Significado dos códigos 0x20–0x30 e de 16 condições (concha do Whelk, Moogles) | **Ainda não lido** |
| `FE` dentro de `F0` = "nada", `FD` = "esperar" | Inferido, não provado |
| `Special` (0xEF) — qual ataque especial o inimigo usa | Vem dos dados do inimigo; **ainda não lido** |
| Soldier (id 377): leituras da gravação não casaram com o roteiro | Em aberto |

## Próximos passos
1. Descobrir qual byte da RAM guarda o ataque escolhido e comparar com o roteiro (isso fecha "ataque executado").
2. Decodificar condições `FC` e comandos `F2`–`FB` (concha do Whelk, Moogles que entram na batalha).
3. Ler o "Special" de cada inimigo; depois efeitos e sons por ataque.

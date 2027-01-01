# Bíblia do Projeto Magitek — v2.1

**15 de dezembro de 2026 · Suplemento normativo e consolidação da infraestrutura compartilhada · MGAS-INT-01**

Direção: Alysson Christiano Primor. A v2.1 preserva integralmente a v2.0 como corpo de referência histórico; as decisões e resultados atuais a seguir prevalecem sobre menções ao checkpoint GD190 e roteiro antigo. A enciclopédia privada v2.0 continua com os mesmos IDs, módulos e índices. Não é necessário reconstruir a base SQLite.

## A. Regra de reaproveitamento obrigatório
Antes de implementar uma função, consultar a matriz `reaproveitamento-v2.1.tsv`, o módulo correspondente e o SQLite v2.0, e abrir a fonte original. Priorizar código compartilhável comprovado do Rainbow Shell (commit `747b983c8b39c30310dab41d758bf27ef72ce1ad`, repositório `Primor-Labs-Admin/The_Rainbow_Shell`). A revisão é a última main observada em 14/12/2026 na consulta anterior, não uma consulta nova. O motor possui licença MIT de BelthasarProject; preservar os avisos de terceiros. Não reutilizar código de CT específico de eventos, combate, estruturas WRAM, tabelas ou assets comerciais como se fosse FFVI. Usar bibliotecas genéricas apenas com licença compatível. Não alterar a main do Rainbow Shell.

Fontes de arquitetura previamente consultadas: [assets.c](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/blob/747b983c8b39c30310dab41d758bf27ef72ce1ad/motor/src/assets.c), [ROM.md](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/blob/747b983c8b39c30310dab41d758bf27ef72ce1ad/motor/docs/ROM.md), [WIDESCREEN.md](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/blob/747b983c8b39c30310dab41d758bf27ef72ce1ad/motor/docs/WIDESCREEN.md), [rom_free_gate.py](https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/blob/747b983c8b39c30310dab41d758bf27ef72ce1ad/motor/tools/rom_free_gate.py). A análise integral do repositório não foi demonstrada.

## B. Arquitetura MGAS e evolução real
MGAS1: cabeçalho 44 bytes (`MGAS`, versão LE32, número de entradas LE32, SHA-256 da ROM); diretório de entradas de 16 bytes (tipo, ID, offset, tamanho); payload contíguo, sem duplicatas/sobreposição; trailer SHA-256 do restante. O hash detecta corrupção, não autentica conteúdo. O importador verifica o SHA-256 USA 1.0, e o leitor valida estrutura e integridade. O contêiner gerado é privado. Não se deve preencher ROM fictícia ou disfarçar fallback. As APIs antigas aceitam ROM verificada pelo chamador; as APIs de combate migradas também aceitam MGAS imutável. A validação completa por consulta pode custar desempenho; otimizar com um contexto validado de vida útil controlada somente após benchmark e testes. ABI4 permanece.

Tipos 1–9 preservados: formação (15 bytes de stride, 16 de leitura), monstros, formação auxiliar, magia, item, loja, mapa, personagem inicial e RNG. Tipos 10–12: ponteiros IA CF:8400, 384 x 2; scripts CF:8700, 0x3950 bytes; tabela de espera C2:067B, 32 bytes. Referências: M02/S3689:L105–125; M03/S3972:L3–119, S4481:L1–44; desassemblagem japonesa 00_BANKC2.asm DAT_C2067B, linhas 1332–1364; leitores C99 `magitek_battle.c`. A comparação de registros na ROM USA é a evidência.

MGAS-INT-01: 517 pytest e CTest 1/1 reexecutados, compilação C99 com avisos tratados como erros. Testes permanentes `tests/test_mgas_battle.py`: equivalência de estado para 576 formações, 384 monstros, RNG 5 x 256; 384 ponteiros/primeiro opcode; padrões F0 com operandos válidos (não comprova alcançabilidade); preparação de Fight/Magitek; falhas transacionais. Os 60 testes direcionados incluem os testes de assets já existentes e as novas seções. Não equivale a um teste integral com SNES. Ainda há leituras diretas na animação e no campo. Nenhum runtime gráfico/sonoro completo ou campanha jogável.

## C. Sequência de implementação e gates
1. Publicar MGAS-INT-01 sem dados comerciais. Fixar os scripts diferenciais permanentes. Validar comandos naturais GD210 e ataque Fight controlado, escopos previamente registrados de 1269 e 424 bytes como históricos até reprodução.
2. Migrar as leituras restantes em ordem de dependências: animações, inicialização completa, IA, status e magia; em seguida campo/mapas, VM de eventos e menus. Evitar repetir pesquisas e rotinas já feitas.
3. Adaptar backend gráfico/sonoro e host a partir da infraestrutura TRS/LakeSnes/SDL já existente, mantendo o motor nativo e separando oráculo. Exigir igualdade do centro de 256 pixels para widescreen e igualdade de PCM em modo clássico onde aplicável.
4. Construir frontend Linux, novo jogo/carregar/sair e fluxo de campanha curto executável. Validar slots convencionais FFVI e snapshots somente com cobertura integral.
5. Gate ROM-free: iniciar processo sem ROM disponível, identificar todos os recursos MGAS usados, falhar em leitura ausente, comparar estado, imagens e PCM contra execução com ROM; censo de leituras zero. Só então declarar execução ROM-free para o escopo observado. Gate campanha requer todos os caminhos críticos e desfechos, não somente a abertura.

## D. Preservação e atualização da base
Cada checkpoint contém código integral, scripts permanentes (nunca depender de /tmp), testes, logs, manifesto SHA-256 e referências privadas a fixtures. A matriz TSV acompanha esta edição. Os 116 separadores de planilhas e 32 fontes japonesas textuais da fila v2.0 permanecem parcialmente não traduzidos; o inventário remoto recursivo é incompleto. A v2.0 permanece intacta. A nova matriz é uma extensão modular, não uma nova indexação do acervo. Os resultados históricos de GD190 e TRS-EXP permanecem nos relatórios; não promover GD210 a homologação sem a nova evidência.


## Divulgação: texto de chamados em todo vídeo (decisão do produtor, 31/12/2026)

Todo vídeo do canal leva **sempre** o texto abaixo: na descrição, em comentário fixado ou nos dois. Vale para The Rainbow Shell, Projeto Magitek e CTR Renaissance.

> 🛠️ Achou um bug ou tem uma ideia para o Rainbow Shell, o Magitek ou o CTR Renaissance? Abra um chamado: https://docs.google.com/forms/d/e/1FAIpQLScNBmVo8Fjp4-NdSiTkD9Cwpil22WdODYInx9wR3gnjDIMZFQ/viewform
> Todos são lidos, mas nem tudo poderá ser feito. Não precisa informar nome nem e-mail.

- Divulgar somente esse link. O link de edição do formulário e o da planilha de respostas são privados.
- Os chamados são sugestões do público: nada entra no projeto sem decisão do produtor.

## E. Matriz de reaproveitamento

| Subsistema | Fonte TRS (commit 747b983c8b39c30310dab41d758bf27ef72ce1ad) | Decisão | Estado atual | Próximo critério de aceite |
|---|---|---|---|---|
| Identidade ROM | motor/src/ct_te_sha256.h; motor/src/rom_verify.c | Reusar hash, adaptar identidade FFVI | Implementado e testado | Recusar ROM e packs incompatíveis sem mutação |
| Contêiner | motor/src/assets.c; motor/docs/ROM.md | Adaptar CTAS para MGAS próprio | 12 categorias; combate parcial | Fechar todas as leituras de runtime; sem fallback oculto |
| Formações/atributos | Magitek M02; S3689:L105-125 | Manter regras FFVI e usar MGAS | 576 formações e 384 monstros equivalentes | Inicialização de batalha completa |
| IA/RNG | Magitek M03; S3972; S4481 | Manter VM FFVI; usar MGAS | 384 ponteiros/primeiro opcode; F0 e RNG comparados | Condições, reação e scripts completos |
| Temporização | Magitek M02; C2:067B (00_BANKC2.asm) | Manter tabela FFVI | Preparação Fight/Magitek comparada ROM/MGAS | Reprodução natural SNES e execução integral |
| Persistência | motor/src/ct_sram_io.h | Reusar Linux; validar slots FFVI | APIs isoladas já testadas | Save/load convencional e reinício com slot legítimo |
| Snapshot | motor/src/ct_te_state_store.h | Adaptar envelope, não copiar estado CT | Planejado | Serialização integral, versão/identidade e restauração transacional |
| Filtros | motor/src/ct_scanlines.h | Reusar RGB24 | Testado isoladamente | Imagem clássica intacta e opções de frontend |
| Busca 2.5D | motor/src/ct_25d_nearest.h | Reusar algoritmo genérico | Testado isoladamente | Renderização real, oclusão e fallback |
| Pacing | motor/src/ct_te_fast_forward.h | Reusar controle host | Testado isoladamente | Sincronizar áudio e não alterar lógica |
| PPU/render | motor/snes/; motor/docs/WIDESCREEN.md | Adaptar hardware/camada de apresentação; preservar licenças | Pendente | Pixel/camada/paleta equivalentes em cenas reais |
| Áudio | motor/src/audio.h; motor/snes/spc.c; motor/src/sound/ | Adaptar SPC/DSP e mixer; driver FFVI específico | Pendente | PCM sincronizado e equivalência no oráculo |
| Controles | motor/src/ct_te_control_policy.h; motor/src/input.c | Adaptar camada host, nunca endereços CT | Pendente | Input original e mapa configurável sem alterar scripts |
| Interface | motor/src/ct_ui*.c; abalone/project/ | Adaptar UX genérica sem Godot | Pendente | Jogar/carregar/sair e menus nativos |
| Localização | docs/LINUX_BATALHA_I18N_20261214.md | Separar idioma interface e jogo | Pendente | Catálogo completo e fallback |
| Widescreen/interpolação | motor/docs/WIDESCREEN.md | Adaptar renderizador por cena | Pendente | Centro 256 equivalente; lógica intacta |
| Mods | motor/src/ct_mods.c | Avaliar módulo e licença | Pendente | Proveniência e fallback, sem ROM comercial |
| Oráculo | motor/tools/rom_free_gate.py; motor/tools/rom_free_cmp.py | Adaptar comparação estado/imagem/PCM e censos | Comparação ROM/MGAS parcial | Execução real com e sem ROM, zero acessos |
| Backend host | SDL2 (zlib, licença preservada) | Usar biblioteca existente se compatível | Pendente | Build Linux, controle e áudio/vídeo reais |

---

# Corpo técnico preservado — edição 2.0 (histórico)

# Bíblia do Projeto Magitek

**Versão 2.0 · 14 de dezembro de 2026 (BRT) · Consolidação técnica modular**

**Direção do projeto:** Alysson Christiano Primor. Produção independente. Baseline publicada: GD190-PARCIAL. Próximo marco de implementação: GD210. Documento mestre privado de continuidade, não nova versão do motor.

## 1. Missão e regras permanentes

Reconstruir Final Fantasy VI (Final Fantasy III USA 1.0 para SNES) em motor nativo para PC, Linux primeiro e depois Windows. Preservar campanha, mecânicas, regras, comportamento, gráficos, áudio, menus e persistência. A referência é a experiência original; melhorias de apresentação são opcionais e posteriores à fidelidade do modo clássico. A versão final deve funcionar após importação local autorizada de recursos, sem carregar ROM nem usar emulador no runtime. O laboratório pode usar Snes9x como oráculo. Não depender de Godot ou Antigravity. Não reabrir Antigravity por rotina.

O motor deve usar aritmética inteira original, largura de registradores, flags, ordem de atualização, limites e RNG; não introduzir aproximação silenciosa. Preservar checkpoints, dados privados e compatibilidade de ABI. Decisões editoriais e de arquitetura rotineiras podem ser tomadas autonomamente, registrando justificativa, impacto e reversibilidade. Alterações de escopo ou licença exigem avaliação explícita. Nenhum resultado pode ser declarado funcional sem artefato e teste adequados. Esta v2.0 substitui a organização editorial da v1.0, sem apagá-la.

## 2. Hierarquia das fontes e método de trabalho

1. ROM USA 1.0 autorizada: 3.145.728 bytes, CRC32 A27F1C7A, SHA-256 `0f51b4fca41b7fd509e4b8f9d543151f68efa5e97b08493e4b2a0c06f5d8d5e2`. A observação controlada e reproduzível do original é decisiva.
2. Desassemblagem de revisão correta, `everything8215/ff6`, commit histórico registrado `238a31097678b0f9154460f588d763323804259e` (GPL-3.0). O relatório R02 informa 3.145.720 bytes iguais e 8 diferenças de bits de paleta/checksum; reconstrução binária não é port nativo. A cópia modular em `Projeto-Magitek.tar.gz` é a referência de navegação; verificar símbolos e endereços contra a ROM, não assumir que o backup e todo ZIP upstream têm o mesmo commit.
3. Testes e relatórios do Magitek: comprovam apenas o escopo testado. Priorizar evidência com âncora, inputs, estado inicial, saída e reprodução.
4. Documentação japonesa: esquemas, nomes, comentários e tabelas são fontes auxiliares. Confrontar com USA 1.0, preservar conflitos e nunca substituir valores americanos por japoneses sem validação.
5. Recompilação USA 1.1: metodologia e arquitetura comparáveis, não código ou endereços canônicos. Respeitar a licença PolyForm Noncommercial 1.0.0. Não misturar com a base GPL sem análise de direitos.
6. Hipóteses de implementação e propostas de roteiro: identificadas como tais; não apresentar como fatos verificados.

### Método obrigatório antes de codificar

Consultar o módulo técnico e buscar no SQLite; abrir o trecho original e as rotinas consumidoras; identificar revisão, operandos, endereços, flags e efeitos; comparar com API C99 existente. Criar teste de unidade e caso diferencial, implementar a rotina, compilar com avisos como erros, rodar regressão, registrar limitações. Quando houver documentação suficiente, não redescobrir o algoritmo por tentativa e erro; testar a tradução nativa. O trace é oráculo de saída, jamais controlador oculto do motor. Se ainda houver sinais externos, rotular como comparação condicionada.

## 3. Inventário e cobertura desta edição
O acervo local previamente extraído inclui 46 arquivos compactados, 4.485 membros e 15 arquivos avulsos, somando 4.500 ocorrências. Foram identificados 2.014 conteúdos distintos e 2.486 aliases por SHA-256. O índice possui 340.970 seções, 65.158 entradas candidatas de símbolos, 116 abas e 1.009.378 células recuperadas. Há 1.222 textos únicos indexados, seis planilhas únicas com células indexadas, 403 textos/artefatos de asset com metadados apenas e 383 binários/metadados únicos. Os 15 avulsos explicam a diferença entre membros e ocorrências. A indexação não implica leitura semântica integral. Nesta rodada foi reutilizado o SQLite existente, sem reextrair os arquivos.

| Acervo | Utilização | Limite explícito |
|---|---|---|
| `ffvi-main.zip` e cópia modular do backup | Símbolos, rotinas, ROM/RAM, macros e ferramentas | Revisões não necessariamente idênticas; confirmar com USA 1.0 |
| `FF6アドレスデータ一覧_20140305.zip` | Planilhas de março de 2014, schema e comparação de dados | Títulos selecionados traduzidos; comentários pendentes |
| `FF6戦闘開始時解析結果_20140226.zip` | ASM e mapa de memória do início de batalha | Indexado; tradução semântica completa pendente |
| `FF6解析結果_20131204a.zip`, `解析結果.zip` | Análises e planilhas, versões históricas | Revisar cada rótulo e edição; modificações excluídas do canônico |
| `ROMマップ.zip`, `逆汗エクセル.zip` | Mapas ROM/RAM e desassemblagem em planilha | Incluem referências a FFV e SRAM expandida; não canônicas |
| `FinalFantasyViSNESRecomp-main.zip` | Arquitetura, identidade e método de teste | USA 1.1, licença distinta |
| `ff3us_scripts.zip` | Referência auxiliar de textos | Metadados/hash, conteúdo não indexado integralmente |
| `Projeto-Magitek.tar.gz`, checkpoints GD/R | Histórico, código, documentação e evidências | Não repetir regressões antigas como se fossem atuais |

A listagem remota anterior não encontrou os arquivos originais de pesquisa em `03_Engenharia_Reversa` ou `02_Codigo_Fonte`; os materiais foram recuperados localmente. O inventário recursivo dos backups remotos históricos permanece incompleto. A Bíblia não declara acesso a todo o Drive. `inventory/archives.tsv` e `inventory/sources.tsv` especificam os arquivos efetivamente catalogados; `review_status.tsv` identifica por ID fontes consultadas, aliases e pendências; `translation_backlog.tsv` contém fila por planilha e ASM. Não executar macros, binários ou código de terceiros durante estudo. O conteúdo da base é privado; não publicar ROM, imagens, áudio, textos proprietários ou fixtures publicamente.

## 4. Como consultar e usar a enciclopédia

O pacote contém `knowledge.sqlite3` (SQLite + FTS5), `modules/`, `inventory/`, `tools/` e este documento. Use Python 3.10+ com SQLite/FTS5. Os IDs Sxxxx são chaves estáveis desta edição da base, não endereços ROM. `L` representa linha de arquivo; `R` representa linha da planilha; `C` representa coluna. Se a fonte é duplicata, `canonical_id` aponta ao conteúdo indexado; o registro preserva o caminho original. O CLI é de leitura e não executa o conteúdo.

```sh
python tools/query_kb.py search '"GetPlayerActions"' --limit 8
python tools/query_kb.py source 3412 --start 1 --end 64
python tools/query_kb.py symbol CreateNormalAction
python tools/query_kb.py address C46AC0
python tools/query_kb.py sheet 1
python tools/query_kb.py source 1 --sheet '魔法データ' --start 1 --end 15
```

As consultas retornam JSON com ID, arquivo e posição. Se o leitor FTS retornar blocos de 32 linhas, usar a posição do trecho dentro do bloco. Os registros de símbolos são candidatos extraídos por padrões; confirmar endereço/banco no código. A tabela `rom_ranges` usa intervalos inclusivos. Para cruzar tabelas, ler `jp_rom_byte_checks.tsv` e `jp_rom_mismatches.tsv`; uma divergência de byte não é automaticamente erro da planilha ou mudança semântica.

**Regra de reuso:** antes de iniciar um ciclo, selecionar os módulos Mxx, buscar o símbolo original, abrir a fonte, localizar o C99 correspondente, preparar o teste e implementar. Não reexecutar `build_index.py` sobre a base principal por padrão: ele recria a base. Para ampliar o corpus, gerar uma nova edição em diretório separado e preservar IDs/aliases na migração.

## 5. Estado oficial GD190 e matriz de lacunas
A leitura dos arquivos `CHECKPOINT.json`, `reports/GD190-tests.txt` e `reports/GD190-differential.json` registra **429 testes Python aprovados, zero ignorados, 1 teste C++ aprovado, 147 estados de referência (97 da série verificada e 50 antigos com ressalvas)**. A comparação de combate cobre 757 frames a partir de 42 até 799, 379 bytes por frame, 286.903 comparações coincidentes, quatro ataques consecutivos e 11 diagnósticos controlados. Ainda existem diferenças na WRAM completa (12.463 bytes no frame 799 conforme relatório), temporização condicionada e falta de integração do loop geral. Os dados são resultados já registrados, não novos testes desta edição. Quatro divergências antigas e um cenário incompleto não foram reexecutados. Não há campanha completa, combate totalmente autônomo, runtime sem ROM ou build de jogo homologada.

| Subsistema | Estado GD190 | Próxima entrega verificável |
|---|---|---|
| M01 · Core e dispatcher | Parcial / scaffold | Integrar dispatcher e inicialização sem snapshot |
| M02 · Formações e monstros | Dados e rotina parcial | InitBattle/InitChars/InitGauge, imunidades |
| M02 · ATB e filas | Integração condicionada | Rota de input do jogador e filas completas |
| M02 · Ataque físico inimigo | Validado no escopo | Ampliar flags, acerto, estados, alvo/defesa |
| M02 · Comandos e ataque do jogador | Pendente | GetPlayerActions, Fight, seleção explícita |
| M03 · IA e RNG | Parcial | Catálogo opcode, condições, reações |
| M04 · Animações | VM parcial | Comandos gráficos, fila, sincronização, composição |
| M05 · Eventos | VM parcial | Fontes de script RAM e mapa; novos handlers |
| M05 · Diálogos | Fase terminal apenas | Ponteiros/DTE/VWF, abertura, páginas/escolhas |
| M06 · Mapas | Dados decodificados | Ativação lógica, mundo/pai, entradas |
| M07 · NPCs e campo | Parcial | InitNPCs, switches, interação e colisão |
| M08 · Inventário e gil | Rotinas isoladas | Schema item, equipamento, loja e uso |
| M09 · Magias e habilidades | Pendente | Custo MP, efeito, alvo, status, habilidades |
| M02/M09 · Vitória/derrota/recompensas | Pendente | CheckBattleEnd, recompensa, retorno |
| M10 · Menus e persistência | Parcial | Máquinas de estados e save real |
| M11 · Áudio | Pendente | BRR, ADSR, sequencer e mixer |
| M12 · Recursos e memória | Parcial | Schemas versionados, extrator offline |

A matriz integral em `inventory/gd190_matrix.tsv` contém evidência, localização, ação e critério de aceitação para cada linha. Não transformar contagem de testes em percentual de fidelidade do jogo.

## 6. Roadmap revisado e critérios de aceite

As faixas GD abaixo são organização proposta, não prazo ou estimativa garantida. Cada etapa depende de testes da anterior. Priorizar fluxo vertical de jogo em vez de centenas de funções isoladas. Não atrasar comandos do jogador até concluir renderização completa; trabalhar com sinais explicitamente experimentais e remover condicionamento em paralelo.

| Bloco | Entrega | Porta de homologação |
|---|---|---|
| GD191–210 | Buffer de comandos, Fight e alvos explícitos | Ação do jogador com input, fila, HP, RNG e retorno |
| GD211–230 | Init completo, status, dano, magias e IA | Diversidade de ações, ataques e formações; WRAM auditada |
| GD231–250 | Comandos gráficos e fim automático de ação | Replay contínuo sem sinal temporal do trace; sem reinjetar WRAM |
| GD251–270 | Vitória, derrota, recompensas, equipamentos e habilidades | Batalha natural completa, experiência e retorno ao campo |
| GD271–290 | LoadMap, eventos, NPCs, diálogos e mundo | Rota integrada, quatro divergências históricas reavaliadas |
| GD291–310 | Menus, lojas, inventário e persistência | Compra/equipamento/uso, salvar/sair/carregar |
| GD311–330 | Renderização e áudio | Composição, prioridades, paletas, áudio e controles validados |
| GD331–350 | Campanha e importador offline | Execução sem ROM durante a partida; campanha e finais |
| Pós-GD350 | Homologação, desempenho, Linux e Windows | Build reproduzível, campanha completa, direitos revisados |

## 7. Protocolo de validação e publicação

- Compilar C99 com `-Wall -Wextra -Werror`; manter CMake sem Godot e integração C++ opcional conforme configuração real. Rodar `pytest` com dependências e fixtures verificadas. Falha, skip e pré-requisito ausente devem ser declarados.
- Separar unitários, diagnóstico controlado (WRAM modificada), referência natural, replay condicionado e replay autônomo. Não somar categorias como se tivessem a mesma força de prova.
- Guardar identidade ROM/emulador, hash de snapshot, entradas, âncora, duração, campos comparados e primeira divergência. Relatar campos selecionados e WRAM integral; framebuffer/áudio quando aplicável. Nunca gerar estado de referência copiando do nativo.
- Manter meta de 300 snapshots distintos com categoria, ponto de jogo e hash; preservar a ressalva dos 50 antigos. Não confundir snapshots com SRAM salva naturalmente. Privacidade: ROM e fixtures ficam no ambiente autorizado; código e ferramentas sem assets originais em release. A base de pesquisa tem material de terceiros: manter privada e respeitar licenças.
- Publicar checkpoint versionado com README, HANDOVER, AGENTS, CHECKPOINT, TASK_QUEUE, logs e SHA-256. Verificar ZIP, manifesto e presença remota; comparar hash remoto se acesso permitir. Nunca sobrescrever baseline homologado. Se não houve implementação/compilação, dizer isso explicitamente.

### Local da ROM e dos arquivos privados de jogo (desde 2026-12-19)
- **ROM de trabalho:** `/mnt/project-files/magitek/rom/ff3_usa_1.0.sfc`, na pasta privada do Projeto Magitek no Claude (pasta compartilhada por todas as conversas do projeto). Conferida em 2026-12-19: 3.145.728 bytes, CRC32 `A27F1C7A`. Toda conversa nova pega a ROM daí; não pedir de novo ao autor.
- **Gravações da Bancada FF6:** `/mnt/project-files/magitek/gravacoes/`. **Estados e saves:** `/mnt/project-files/magitek/estados/`.
- Nada disso vai para o GitHub, nem para a CI, logs ou artefatos. O repositório guarda só código, endereços e números.

Repositório permanente: `https://drive.google.com/drive/folders/1thQhZvBeTkdsAm5mdZBxkzOAsxvDtfnG`. Documentação: `01_Documentacao` (`18yMx0_prHNja6pdBzvJhqfcWITwgyGAy`). Releases: `06_Releases`. Bancos privados: `07_Automacao_e_Checkpoints`. GD190 código: `https://drive.google.com/file/d/1y2yjFai3asGraOnB3wcTEK0Cg5CxjiQ3/view`; fixtures: `https://drive.google.com/file/d/1sykdz2gkuj65Gb0rDP9mvANvWBa2mW7e/view`. V1.0 permanece no Drive, separada desta edição.

## 8. Diretrizes para os agentes de desenvolvimento

Ler a Bíblia e os módulos pertinentes, não somente o último relatório. Recuperar a revisão publicada, verificar manifestos e trabalhar em cópia separada. Usar SQLite e ASM para evitar engenharia reversa redundante. Implementar código real antes de publicar novas metas; aproveitar funções anteriores em vez de duplicar. Não dependa do Antigravity nem do Godot. Agir autonomamente nas decisões rotineiras e não solicitar confirmação para passos já autorizados. Não prometer trabalho assíncrono. Ao interromper, registrar o que foi efetivamente feito, testes, bloqueios, caminho da árvore e artefatos; incluir botão de continuidade no relatório ao responsável.

### Prompt mestre revisado

> Assuma o Projeto Magitek com baseline GD190 e Bíblia v2.0. Abra o pacote privado de conhecimento e consulte os módulos necessários antes de codificar. Use `query_kb.py` para encontrar símbolos e ler as rotinas originais com ID e linha. Trabalhe em uma nova árvore preservando o checkpoint, implemente o máximo de funções C99 executáveis no ciclo e faça testes diferenciais USA 1.0. O primeiro alvo é o buffer do jogador, `GetPlayerActions`, seleção de alvos e Fight, com testes de entrada natural. Não use sinais do trace para controlar a implementação; se uma dependência temporária permanecer, marque-a explicitamente. Não misture revisão USA 1.1 ou dados japoneses não validados. Não repita auditorias como substituto de código. Compile, faça regressão, publique somente avanços comprovados e inclua continuidade. Atualize a matriz e a base de conhecimento quando novas evidências surgirem.

## 9. Pendências de tradução e leitura

Os 116 títulos de abas foram tratados no inventário de tradução (rótulos genéricos e siglas não resolvidas permanecem no original), com prioridade e localização. As seis planilhas únicas foram recuperadas sem executar macros e sem recalcular fórmulas. Os comentários japoneses e células textuais não foram traduzidos integralmente. Não presumir que uma tradução de título é tradução da planilha. Além dos títulos, `inventory/jp_glossario_prioritario.tsv` registra 11 traduções de cabeçalhos e trechos selecionados, com aba, linha e coluna. A nota de loja sobre desconto de Edgar é interpretativa e requer conferência no ASM; não é um novo algoritmo homologado. Prioridades: banco C2 e `FF6_Memory.asm` de fevereiro de 2014; condições IA e efeitos/flags; memória e gráficos de batalha; eventos e NPCs; itens/magias; áudio/APU. Para cada termo traduzido, manter texto original, versão, ID, aba/linha/coluna, tradução PT-BR e confirmação por fonte USA. A próxima etapa pode fazer tradução por demanda sem reindexar o corpus.

A base anterior registrou 40 comparações binárias somando 19.471 registros (5.129 iguais) e 123.044 bytes (92.719 iguais), com edições e bases alternativas sobrepostas; não calcular percentual global de compatibilidade. O resultado de uma tabela não valida a ROM japonesa inteira. `jp_rom_address_crosswalk.tsv` identifica intervalos candidatos; `jp_rom_mismatches.tsv` aponta divergências por offset. Não há teste novo da ROM nesta redação; os números são os resultados do índice recuperado.

## 10. Organização da enciclopédia

Os doze módulos a seguir consolidam conhecimento diretamente acionável. Cada um contém fontes e próximos testes; os arquivos separados em `modules/` podem ser fornecidos individualmente aos agentes. Os IDs e linhas devem ser resolvidos em `inventory/module_sources.tsv` e na base SQLite. Referências de navegação identificam fontes a consultar, não leitura integral já realizada.


## M01 — Arquitetura nativa, importador e integração

### Contrato da implementação

O projeto reconstrói a lógica de FF3 USA 1.0 em C99. O estado atual é uma representação de WRAM/SRAM importável, não um runtime completo. `magitek_reset` inicializa constantes, inventário vazio, slots de personagem e posição inicial; `magitek_step` mantém entrada anterior/atual e conta frames. O boot passa a título por contador de 180 frames e o botão Start muda o modo: isso é scaffolding, não a introdução original. O dispatcher geral não executa o novo scheduler de batalha. Não confundir APIs isoladas com uma campanha integrada. [S2147:L1–83]

O contrato atual fixa ABI 4, WRAM de 128 KiB e SRAM de 8 KiB, além de `MagitekMode`. Usar largura explícita de dados e funções little-endian; não permitir que o layout nativo do compilador determine o formato de persistência. O modo clássico deve utilizar dados importados de uma ROM autorizada, não acessar a ROM a cada frame na versão final. [S2144:L1–60]

### Referências arquiteturais recuperadas

O projeto FinalFantasyViSNESRecomp declara recompilação antecipada de 65816 para C sobre modelo de hardware e validação por bsnes. A edição de referência é USA Rev 1 (CRC C0FA0464, SHA-256 10eccc5d2fab81346dd759f6be478dcb682eef981e8d3d662da176e1f9a996bc), incompatível por identidade com USA 1.0. Os relatos de boot, Narshe, batalhas e saves são do projeto externo, não do Magitek. Aproveitar a metodologia de identidade, perfis e comparação temporal; não importar código, tabelas de endereços ou patches automaticamente. [S23:L1–66] [S105:L1–26]

A licença PolyForm Noncommercial do recompiler e a GPL-3.0 da desassemblagem exigem revisão de compatibilidade antes da distribuição. Manter atribuição e separar estudos de código incorporado. A base SQLite é privada: contém trechos de desassemblagem, documentação e código, não é um pacote público de assets. [S22:L1–15]

### Interface alvo proposta

- Importação offline: validar SHA-256, extrair tabelas com limites e versão, gravar manifesto por recurso; rejeitar revisão incorreta. Utilizar os mapas de endereços e as ferramentas existentes, em vez de inventar formatos dos recursos.
- Núcleo: `input → scheduler → estado lógico → eventos de apresentação`, com transições explícitas campo/batalha/menu/mundo; preservar as APIs atuais até migração testada.
- Adaptadores: vídeo, áudio, teclado/controle, sistema de arquivos; Linux primeiro, Windows após estabilização.
- Laboratório: Snes9x exclusivamente como oráculo. Comparar entradas e âncoras; registrar divergências totais e subconjuntos. Sem ROM e sem emulador como dependência do produto final.

### Próximo trabalho verificável

Adicionar um contexto persistente de batalha e um dispatcher opt-in que chama as rotinas de combate a partir de uma única âncora; só conectar ao loop padrão após comparação. Implementar transação de ação, retorno explícito `unsupported` e teste de invariantes. Não reescrever toda a ABI. Provar a inicialização sem `load_wram` em um teste separado; a importação de snapshot continua útil para diagnóstico.

**Navegação adicional:** `tools/extract_assets.py` (S3800); `tools/rip_list_en.json` (S4358); `src/common/README.md` (S3861). São entradas de consulta, não certificação de leitura integral.


## M02 — Combate, ATB, comandos, dano e desfecho

### Formação e inicialização

A tabela de monstros em CF:0000 tem 384 registros de 32 bytes; formações em CF:6200 têm 576 registros de 15 bytes; atributos auxiliares CF:5900 têm 4 bytes. Em GD190 `magitek_battle_formation` lê 16 bytes de um registro de 15 para reproduzir a cópia original; não redefinir o stride para 16. Há seis slots de inimigos, ID de 9 bits, `0x1ff` vazio e máscara de presença separada. `magitek_battle_load_tables` preenche WRAM 3F44 e 2F48, mas não entra em batalha. A inicialização de 15 propriedades em `load_monster_stats` é parcial (sem imunidades, RNG, IA ou ativação completa). [S3689:L105–125] [S2145:L29–89]

A rota original passa por `InitBattle`, `InitChars`, `InitGauge`, `InitRAM`, `InitGfxScript`, propriedades e imunidades; não tratar a cópia da formação como equivalência de todos os estados iniciais. [S3833:L1–35] [S3833:L162–329]

### Scheduler, ATB e comandos do jogador

A atualização original `UpdateBattleTime` (C2:111B) consulta ações do jogador antes de testar o bloqueio de tempo; usa os flags de wait, o contador anterior 3A6C e o contador de frame 0E. Quando transcorreram pelo menos dois frames, avança o contador de turno 3A3E, decrementa temporizadores e percorre dez slots (índices byte 0,2,...,18) observando presença, estados e ATB. [S3412:L3–64]

Para a constante ATB, preservar a aritmética atual comprovada: `v=(uint8_t)(speed+20)`; para inimigos, `v=(v*factor)>>8`; taxa 32/84/64 conforme flags slow/haste/normal; retorno `v*(rate+rate/2)>>4`. A soma de gauge conserva a parte baixa após overflow. Não assumir que todo overflow é uma ação imediata. [S2145:L51–64]

**Rota de implementação GD210:** `GetPlayerActions` consome o registro de oito bytes na posição 3A6A, para quando `CharSlot` tem bit alto, dobra o slot para índice de combatente, inclui na fila de preparação, limpa flags, marca registro consumido FF, avança cursor com `(offset+8)&0x18`. Lê máscara de alvos, corrige ataque e comando e cria ação. X-Magic tem segunda ação (incremento de três bytes no registro). `FixPlayerCmd` limpa a máscara em estados de Confuse/Zombie; não é uma validação genérica de comando. `FixPlayerAttack` tem caminhos próprios de item, throw, summon e slot. [S4035:L227–340]

Filas: preparação C2:4E66 (base 3720, fim 3A65); execução C2:4E77 (3820, fim 3A67); reação C2:4E84 (3920, fim 3A69). `CreateNormalAction` C2:4ECB e `CreateAction` C2:4EDF mantêm encadeamento por combatente, custo de MP em 3620, comando/ataque em 3420, alvo em 3520. A GD190 dispõe de primitivas `ring_push/pop`, `action_append/read`, mas falta o consumo do buffer de quatro registros do jogador. [S4035:L465–625] [S2145:L175–226]

### Alvos, acerto e dano

`ChooseTarget` C2:587E distingue autoalvo de máscara escolhida, filtra presença, reconsidera alvo inválido quando permitido, preserva alvos mortos para magias de vida e trata alvo único/múltiplo. Uma escolha explícita válida não deve ser substituída por sorteio arbitrário. [S3571:L3–85]

`CheckHit` C2:220D possui ramos de Vanish, imunidade à morte instantânea, morto-vivo, Interceptor, Golem e flags do ataque antes do cálculo comum. A cobertura GD190 não inclui todos esses caminhos. [S3905:L3–118]

`CalcDmgMod` aplica variância (`Rand OR E0`, portanto 224–255; o comentário upstream que diz 240–255 não é a operação literal), defesa física/mágica, proteção Safe/Shell, fila/defender e Morph antes de multiplicadores adicionais. `MultDmg` usa parte alta da multiplicação e incremento; não usar floats ou regra genérica. `CalcTargetDmg` também trata absorção, nulidade, metade e fraqueza elementar. `CalcMaxDmg` acumula e limita dano a 9999. `ApplyDmg` distingue HP/MP, cura limitada ao máximo, redução, morte e inimigo que morre a 0 MP. [S3567:L3–252] [S3792:L3–115]

A fórmula isolada C99 de monstro é `p=4*power`, ajuste opcional `p+=(p+(p>>1))>>1`, produto truncado a 16 bits de `(p+strength)*level`, resultado `(product*level)>>8`. Não reaproveitar `magitek_calc_damage`, marcado no código como protótipo simplificado e não fiel. [S2145:L1–28] [S2145:L263–275]

### Desfecho e recompensas

`CheckBattleEnd` C2:47ED examina eventos especiais, temporizador, inimigos escondidos, sobreviventes, alvos engolidos e coliseu. `WinBattle` C2:5D57 possui caminho próprio do coliseu, pontos de magia para formações abaixo de 0x200, XP e gil de monstros elegíveis, distribuição e aprendizado; não reduzir vitória a `enemy_hp==0`. [S3432:L17–64] [S3511:L6–75]

### Evidência e teste de aceitação

GD190 registra quatro ataques comuns nos frames 197, 329, 462, 594 (8, 6, 1, 1 de dano), 757 frames com 379 bytes selecionados por frame e sinais gráficos externos. Erro, crítico e letal foram comparados em 11 casos controlados, não campanha natural. Priorizar um comando Fight do jogador recebido naturalmente: captura antes do input, máscara explícita, fila de preparação, execução, redução HP inimigo, conclusão e nova carga. Comparar RNG e todos os efeitos necessários, incluindo estados de derrota. Não marcar batalha integral como implementada. [S2176:L1–80]

**Fontes adicionais a consultar antes de ampliar:** `src/battle/attack.asm` (S3713); `src/battle/init_2.asm` (S3961); `src/battle/status_effect.asm` (S3476); `src/battle/timer.asm` (S4330); `src/battle/battle_cmd.asm` (S3733).


## M03 — IA, RNG, condições e ações de monstros

### Estrutura e fluxo

Os ponteiros de IA começam em CF:8400, 384 offsets relativos a CF:8700; os scripts são de tamanho variável. Não confundir o identificador de monstro com o deslocamento do script. A leitura dos comandos carrega até quatro bytes de contexto, e o interpretador diferencia espera FD, fim de bloco FE e fim de script FF. A escolha entre três bytes usa `RandA(3)` e trata FE como ausência de ação na rotina `AIRand3`. A condição FC seleciona uma rotina em `AICondTbl`; quando falha, procura terminador do bloco. [S3689:L123–125] [S3972:L3–119]

A desassemblagem tem categorias de condições HP, MP, status set/clear, elemento, item, ataque, comando, acerto, temporizadores, variável, switch, nível, presença e ID de batalha. A lista de rótulos não comprova que todas foram traduzidas. Usar a tabela `AICondTbl` e as macros de `ai_script.mac` como contrato de operandos. Condições dependentes de alvo precisam resolver alvo segundo as regras originais, inclusive consumo de RNG. [S3972:L345–742]

### Aleatoriedade

`Rand` C2:4B5A incrementa o índice `zbe` e lê RNGTbl; `RandCarry` usa o bit baixo; `RandA` C2:4B65 usa multiplicação para limite superior exclusivo. Não usar `% bound` ou gerador de linguagem hospedeira. O RNG de campo é outro contexto (WRAM 1F6D no núcleo). Separar RNG de jogo e efeitos visuais; registrar índice antes/depois e chamadas em cada ação. [S4481:L1–44] [S2147:L73–83]

### Estado e integração GD190

As APIs `magitek_battle_random`, `magitek_battle_ai_start`, `magitek_battle_ai_attack` e `magitek_battle_rand_target` suportam leitura limitada e seleção. A integração já executa a condição de nível observada nos inimigos do cenário da ponte e ataques físicos comuns. Não sintetizar efeitos de comandos de evento, mudança de variável ou entrada/saída de monstros que ainda não tenham handler. Manter PC normal/retaliação, fase da ação e flag de espera como dados persistentes. [S2145:L227–262]

### Plano técnico

1. Construir catálogo opcode/operandos/terminadores a partir da fonte e das macros, associando cada handler ao endereço do ASM. Separar ataques simples, blocos de reação, condição e controle do script.
2. Implementar condições HP/MP/status e switches com testes de fronteira, inclusive alvo inválido e terminadores aninhados; comparar o PC depois de cada comando.
3. Adicionar comandos de escolha de alvo, ataque/skill/item e alterações de batalha; usar a mesma transação de fila do jogador.
4. Para cada família de IA, escolher monstros reais diferentes, capturar snapshot e replay original; casos controlados de borda em banco diagnóstico separado. A condição deve resultar da memória, não do frame do trace.

**Navegação:** `src/battle/ai_script.asm` (S4148); `src/battle/ai_script.mac` (S3876); `src/battle/init_2.asm` (S3961).


## M04 — Animações, renderização e sincronização de batalha

### Três níveis distintos

A documentação modular `btlgfx/README.md` diferencia scripts de eventos gráficos de batalha e scripts de animação. As categorias abrangem frame/camada, controle de fluxo, movimento, estado de personagens/monstros, BG/scroll/Mode 7, paletas, janelas e áudio. A tabela de opcodes e as descrições devem orientar a decodificação. O executor de combate emite solicitações gráficas; terminar uma thread de sprite não significa terminar a fila gráfica ou o efeito de ataque. [S4154:L1–63] [S4154:L230–341]

Os dados de efeitos gráficos ficam em D0:7FB2 (406 registros de 14 bytes), não D0:7F8F; a comparação japonesa foi 405/406 na base correta e 0/406 na incorreta. Eventos de batalha e animações iniciais têm tabelas de ponteiros D0:9800 e D0:9844; distinguir entradas, sentinelas e número de registros real do motor. [S3689:L146–153] [S1:aba エフェクト設定データ; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba 戦闘イベントコードオフセット; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba 戦闘開始時アニメーションオフセット; comparação inventory/jp_rom_byte_checks.tsv]

### VM C99 existente

`magitek_anim_start` usa cabeçalho do banco D0, PC+2, taxa inicial do nibble alto +1 e contador inicial 1. `magitek_anim_step` processa frames 00–7F; os handlers parciais são 81, 83, 84, 86, 89, 8A, BF, C0, C8, DB, F8, F9, FA, FF. O código admite apenas um nível de subrotina/loop e dois encodings de movimento; os demais retornam erro. Preserva semântica do DEC de 8 bits (taxa 0 significa 256 ticks). O orçamento de 1024 operações impede laço infinito, e mudanças são staged. [S2145:L663–716]

`magitek_battle_anim_group_frame` processa até oito threads, reúne máscaras displayed/ended/active e avança o relógio uma única vez por frame com intervalo 2. Não consome RNG por thread e não infere liberação gráfica. A sequência GD190 ainda recebe sinais externos; remover somente depois de implementar a rotina que os gera. [S2145:L717–740]

### Sequência recomendada

- Produzir catálogo dos comandos de `anim_script.mac` e README por opcode, bytes de operandos, estado modificado e se aguarda frame; incluir comando não suportado como evento explícito.
- Portar o nível de comandos de gráficos e a fila de efeitos. Fontes: `src/btlgfx/gfx_cmd.asm` (S3991), `src/btlgfx/main.asm` (S3889), `src/btlgfx/anim_cmd.asm` (S3816), `src/btlgfx/anim_cmd_2.asm` (S3707), `src/btlgfx/anim_cmd_3.asm` (S3904).
- Separar relógio lógico, thread, pose e pipeline de composição. Implementar BG, sprite, prioridades, paletas, janelas e efeito antes de sinalizar release. Consultar `src/btlgfx/anim_init.asm` (S4096), `src/btlgfx/sprite.asm` (S3943), `src/btlgfx/vram.asm` (S4476).
- Teste: partir de frame 42; nenhum intervalo, finish_actor ou release pode ser lido do trace; comparar frames 197/299/327/329/462/594/697/725/799 e primeiro frame divergente. O trace deve ser apenas oráculo de saída, não fonte de controle.

### Pendência semântica

O arquivo japonês de 26/02/2014 contém desassemblagem e memória de inicialização de combate; é candidato para confirmar o significado de registradores ainda sem rótulo. A tradução completa não foi realizada. Não empregar tabelas de efeitos alteradas como verdade da USA 1.0.


## M05 — VM de eventos, campanha e diálogos

### Modos e registradores

O README modular define quatro modos: Event (E), Object (O), World (W) e Vehicle (V). A VM de campo mantém PC em E5–E7, stack E8, pausa E3 e flags E1. O modo objeto usa outro interpretador de movimento, direção e animação. O mundo e veículos têm comandos próprios. A macro `event_cmd.mac` fornece codificação e validação de contexto; a tabela de comandos deve ser gerada por modo, não uma lista de opcodes universal. [S3856:L1–80]

GD190 restringe PC de ROM ao intervalo CA0000–CCE5FF. Implementa famílias D0–DD de bits, C0–CF condições, B0/B1/BC laços, B2/B3/FE chamadas, 91–95/B4/B5 pausas, 49/4A espera de diálogo, 35 espera de objeto, 6A/6B pedido de mapa, 4C/4D pedido de batalha, 80/81 itens, 84/85 gil, criação/visibilidade e scripts de objeto. Comandos desconhecidos retornam `MG_EVENT_UNSUPPORTED`. A chamada de evento não executa batalha; a flag 56 interrompe o wrapper. [S2148:L1–67]

Na inicialização de mapa, a fonte ASM cria um pequeno script em RAM `$0624` para chamar o evento de entrada e restabelecer controle. Como a VM C99 só permite PC na ROM, este é um bloqueio real de integração, a resolver com segmentação explícita de script (não relaxar limites indiscriminadamente). [S4461:L418–485]

### Diálogo

`magitek_dialog_end_frame` implementa apenas a fase final de uma página já concluída, usando BA/BB, D3, CC e 568; não abre diálogo, não renderiza fonte, não decodifica texto e não trata escolha. `field/text.asm` contém inicialização, ponteiro de diálogo, cálculo de largura e atualização; consultar `field/window.asm` para a janela. A edição USA usa fonte variável e DTE; tabelas de ponteiros japonesas não são transportáveis diretamente (2/3114 registros de diálogo iguais na comparação feita). [S2148:L68–118] [S1:aba 会話データオフセット; comparação inventory/jp_rom_byte_checks.tsv] [S4461:L309–325]

### Implementação por contrato

1. Gerar mapa de operandos do README e macros, registrar endereços de handlers e contextos válidos.
2. Adicionar fontes de script ROM/RAM controladas e stack com limites; teste de evento de inicialização e retorno sem perder flags.
3. Portar `GetDlgPtr`, decodificação e medição de texto; implementar abertura, espera, paginação e escolhas como estados, não temporizador fixo.
4. Portar transições para combate e mapa, preservando PC, contexto da equipe e flags. Testar ponte Narshe e pelo menos outro diálogo com escolha.

**Fontes de navegação:** `src/field/event.asm` (S3575); `src/event/event_cmd.mac` (S3933); `src/event/event_main.asm` (S3462); `src/field/text.asm` (S3712); `src/field/window.asm` (S4420); `src/world/event.asm` (S4004).

**Uso dos textos da campanha:** `ff3us_scripts.zip` foi catalogado por metadados/hash, não indexado integralmente por conter texto do jogo. Decodificar localmente a revisão USA 1.0 quando necessário; a Bíblia não distribui a campanha textual.


## M06 — Mapas, descompressão, colisão e transições

### Layout canônico

As propriedades de mapa em ED:8F00 são 415 registros de 33 bytes. Os offsets de terreno D9:CD10 são relativos a D9:A800; os offsets de formação D9:CD90 são relativos a D9:D1B0. O código GD190 decodifica camadas e terreno; o teste anterior registrou 415 terrenos e 913 camadas comparadas com o extrator Python. Isso não certifica a cena carregada no SNES. [S3689:L217–218] [S3689:L280–280] [S2150:L90–121]

`magitek_decode_lzss`: comprimento comprimido de 16 bits inclui cabeçalho; ring de 2048 bytes inicialmente zero, posição 2014; grupos de flags LSB primeiro; literal se bit 1, token se bit 0 (offset 11 bits, comprimento 3 + 5 bits altos); cópia suporta sobreposição. Limitar origem/destino, devolver tamanho e descartar scratch em falha. `map_layout` deriva dimensões de 16<<bits e índices de layout; `map_terrain` exige 512 bytes. Não confundir propriedade de tile com o índice do tile no layout. [S2150:L90–121]

### Entradas e mapa ativo

O resolver de entradas usa registros curtos de seis bytes e longos de sete; o bit 7 de comprimento seleciona orientação vertical/horizontal e o destino é `raw & 511`. O pedido de mapa preenche `1F64`, `1FC0/1`, flags e fade; mapa ativo continua em `82`. O código só aceita submapas normais de ID 3 a 414, não mundo nem mapa pai. Ocupação usa WRAM 2000, máscaras 86/87, stride 256; o bit alto informa célula livre. [S2150:L1–66]

A sequência `LoadMap` original é mais extensa: desabilita interrupções, normaliza ID, carrega propriedades, configura objetos/scroll, inicializa posição, parallax, PPU e paletas, tiles e tesouros, portas, terreno, diálogos, sprites, NPCs, ocupação e evento inicial. Distingue reload do mesmo mapa. [S4461:L309–485]

### Teste de ativação

Implementar primeiro carregador lógico com staging: propriedades e dimensões, terreno/layout, posição da equipe, flags, NPCs, ocupação e evento de entrada; exportar comandos de apresentação separados. Ativar mapa somente após sucesso; não declarar transição pronta ao escrever `84`. Comparar `82`, `1F64`, coordenadas, máscaras, tilemap e objetos após fade. Reexecutar caso `town_border` divergente e manter diferenças de mapa pai/mundo explícitas. Após submapas, consultar rotinas de mundo/veículos.

**Navegação:** `src/field/map.asm` (S4404); `src/field/entrance.asm` (S4228); `src/field/sub_tilemap.asm` (S4345); `src/lz.asm` (S3607); `tools/ff6_lzss.py` (S4153); `src/world/move.asm` (S4115); `src/world/world_main.asm` (S3854).


## M07 — NPCs, objetos de campo e movimento

### Dados de entrada e ocupação

Em C4:0000 estão os ponteiros relativos para triggers, os registros de 5 bytes em C4:0342. Em C4:1A10 estão os ponteiros de NPC, registros de 9 bytes em C4:1D52. A comparação da planilha de março de 2014 deu 417/417 ponteiros iguais em cada tabela, mas apenas 25/1164 triggers e 257/2202 registros completos de NPC iguais. A causa de cada diferença não está certificada; nunca importar registros japoneses como substituição de valores USA. [S3689:L54–57] [S1:aba NPCデータオフセット; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba NPCデータ; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba イベントトリガーデータ; comparação inventory/jp_rom_byte_checks.tsv]

O C99 trabalha com 48 objetos em stride 0x29, lista ativa, ponteiros de equipe e posições de ponto fixo de 24 bits (1/256 pixel). Posição em tile corresponde ao deslocamento de 12 bits quando o tile tem 16 pixels. `magitek_begin_object_script` associa objetos e equipe, exige terminador FF e suporta flag de espera. `magitek_sort_active_objects` organiza equipe, câmera, outros personagens e NPCs, rejeitando ponteiros não canônicos. [S2152:L1–67]

`update_one` espera alinhamento, atualiza ocupação, pausa/movimento e executa poses 00–7F, deslocamentos 80–9F, diagonais A0–AB, velocidade C0–C5, caminhada C6/C7, facing CC–CF, salto DC/DD, pausa E0, fim FF. O comentário do código declara ausência de DMA, scroll, IA aleatória e ativação de colisão completa; não inferir um motor de NPCs completo. [S2152:L68–117]

### Integração e testes

Inicializar NPCs reais a partir da tabela USA, respeitando bits de evento e switches, paleta, visibilidade, script e colisão. Garantir que objeto invisível libere ocupação; que o objeto não ocupe tile inválido e que o índice de câmera não seja tratado como NPC. Usar fontes `npc_prop.inc`, `npc_prop.asm`, `InitNPCs` e `InitNPCMap` da sequência LoadMap. Testar NPC que impede movimento, diálogo por A, objeto que muda estado por flag, NPC que anda e mudança de mapa. Comparar posição inteira/fixa, ocupação e lista ativa; incluir as divergências `town_control`, `third_guard_victory` e `pincer_victory` já registradas no projeto.

**Navegação:** `src/event/npc_prop.asm` (S4239); `src/event/npc_prop.inc` (S4190); `src/field/obj.asm` (S3940); `src/field/player.asm` (S4392); `src/field/sprite_data.asm` (S4442).


## M08 — Itens, inventário, equipamentos e lojas

### Tabela e estruturas

D8:5000–D8:6DFF contém 256 registros de 30 bytes de propriedades de itens. A macro `item_prop.mac` separa tipo, uso, permissões de equipar, flags, aprendizado, efeitos de campo, imunidade/status, relíquias, elementos, atributos, poder, defesa/evasão, efeito especial e preço. A macro é uma fonte para schema; os valores são extraídos da USA 1.0. A planilha japonesa coincide em 255/256 registros, com diferença no offset 2; os offsets de descrição não coincidem nas bases testadas. [S3689:L191–191] [S3582:L1–79] [S1:aba アイテムデータ; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba アイテム説明文オフセット; comparação inventory/jp_rom_byte_checks.tsv]

C4:7AC0 é a tabela de 128 lojas de 9 bytes; comparação japonesa 128/128. Isso valida os registros, não o comportamento de preço e menu. O `shop.asm` distingue init 24, opções 25, seleção compra 26, quantidade 27, retorno 28, seleção venda 29, quantidade 2A, agradecimento 2B. A confirmação A e cancelamento B usam estado do controle. [S3689:L62–62] [S1:aba 店データ; comparação inventory/jp_rom_byte_checks.tsv] [S3588:L22–90]

### GD190 e invariantes

`magitek_inventory_count` soma quantidade de slots do item; `add` procura item existente antes de slot FF, limita a 99; `take` decrementa o primeiro registro, libera o ID no zero e rejeita underflow. `give_gil` mantém peculiaridade de comparação por palavra do original, `take_gil` atualiza flag de insuficiência em 1EB7. O armazenamento é IDs 1869 e quantidades 1969, 256 cada. Não substituir com mapa de quantidades sem testar ordem e slots. [S2151:L1–49] [S2144:L24–43]

### Trabalho acionável

Criar API de leitura de propriedade tipada com campos e flags derivados da macro; teste de todos os 256 IDs e sentinelas. Equipamento deve recalcular permissões/estatísticas/status antes de usar no ataque; separar item de campo, item de combate e Throw. Compra e venda devem ser atômicas quanto a gil/inventário e quantidade; comparar preços e falhas de inventário cheio. Implementar telas a partir da máquina de estados, sem alterar semântica por conveniência da UI. Criar testes naturais para comprar, equipar, usar, vender, cancelar e salvar. Não incluir textos/arte proprietários no pacote público.

**Navegação:** `src/data/item_prop.asm` (S3837); `src/data/shop_prop.asm` (S4243); `src/data/shop_prop.mac` (S3969); `src/menu/item.asm` (S3564); `src/menu/equip.asm` (S3762); `src/battle/equip.asm` (S3454).


## M09 — Magias, habilidades, status e progressão

### Esquema de magia

C4:6AC0 contém 256 registros de 14 bytes. `end_magic_prop` emite, nessa ordem: byte de targeting, byte de elemento, três bytes de flags, MP, poder, flags diversos, hit rate, efeito especial, duas palavras de status 1/2 e 3/4. Total 14; não confundir nome/descrição com propriedades. A tabela japonesa tem 254/256 registros iguais (duas diferenças no último byte). [S3689:L58–58] [S4423:L1–79] [S1:aba 魔法データ; comparação inventory/jp_rom_byte_checks.tsv]

Personagens têm tabela inicial ED:7CA0 de 64 × 22 bytes, 64/64 iguais na planilha; o estado salvo usa 37 bytes por slot em 1600 no C99, que é estrutura diferente. Progressão e aprendizado dependem de pontos, equipamento, espers e tabelas de nível. A fonte de vitória distingue coliseu, pontos de magia, experiência e gil; não conceder recompensa a cada ataque. [S3689:L274–274] [S1:aba キャラクタデータ; comparação inventory/jp_rom_byte_checks.tsv] [S2147:L73–83] [S3511:L6–75]

### Motor de efeitos

Reutilizar o mesmo pipeline de ação e alvo do módulo M02. Ler custo de MP na criação da ação (C2:4F08), mas validar o momento real de dedução e disponibilidade; comandos Magic, Lore, Summon, X-Magic têm caminhos específicos. As flags de ataque determinam acerto, HP/MP, elemento, cura/absorção, morte e modificadores. Não deduzir efeito por nome da magia. `CalcTargetDmg` decide nulidade, absorção, metade e fraqueza; `ApplyDmg` distingue HP/MP e morte. [S4035:L609–625] [S3567:L3–80] [S3792:L39–115]

### Cobertura e testes

GD190 implementa ataques físicos comuns e alguns estados de erro/crítico/letal em casos controlados; magias completas, status/timers gerais e aprendizado continuam pendentes. Começar com magia de dano simples de alvo único, depois cura, alvo múltiplo, imunidade/absorção/reflexão, custo de MP insuficiente e morte a 0 MP. Comparar efeitos de status e temporizadores, não só HP. Depois habilidades de personagem, espers e aprendizado; preservar comandos particulares (Blitz, Bushido, Rage, Lore etc.) a partir de tabelas de dados, scripts e rotinas específicas.

**Navegação:** `src/data/magic_prop.asm` (S3600); `src/data/level_up.asm` (S3503); `src/data/blitz_code.asm` (S3478); `src/data/genju_prop.asm` (S4317); `src/data/natural_magic.asm` (S3492); `src/battle/init_skills.asm` (S4478); `src/battle/status_effect.asm` (S3476); `src/battle/check_status.asm` (S3396); `src/battle/attack.asm` (S3713).


## M10 — Menus, input e persistência

### Separação de interface e lógica

O menu de campo e o de batalha são subsistemas distintos. O menu de loja, por exemplo, possui estados explícitos de inicialização/opção/compra/venda e testa botões recém-pressionados, não apenas botão mantido. A lógica não pode depender de animação de cursor ou de renderização para validar transações. [S3588:L22–90]

O motor GD190 tem `MagitekMode`, estado atual/anterior de controle, inventário e gil, mas `magitek_step` ainda é um dispatcher simplificado. Não existe evidência de menu completo, seleção manual de alvos ou execução de comando do jogador. Os registros de buffer de batalha devem ser produzidos por uma API de input testável antes da UI gráfica. [S2147:L1–83] [S2151:L1–49]

### Arquitetura de menus proposta

Manter máquina de estados, seleção ativa, cursor, scroll, confirmação/cancelamento, navegação por equipe e callbacks para o núcleo. A camada visual recebe uma projeção imutável do estado; não escreve diretamente em WRAM. Em batalha, permitir somente comandos válidos para ator pronto e alvos permitidos; preservar múltiplos alvos, retarget original e situações em que um menu fecha sem ação. Registros de input devem distinguir bordas A/B de repetição direcional.

### Persistência

O acervo aponta `LoadSavedGame`, `CopyGameDataToSRAM`, `LoadSaveSlot`, `PushTimers` e `PopTimers` em `menu/save.asm`, além de `CheckSRAM`, `ClearSRAM` e `ValidateSRAM` em `menu/menu_sram.asm`. Essas rotinas devem ser consultadas antes de definir um formato interoperável. O arquivo SRAM 8 KiB é diferente de snapshot do emulador. Um save nativo deve ter versão, integridade, escrita atômica e restauração testada. Não contar snapshots de laboratório como saves convencionais.

### Testes

- Campo: abertura, cursor, cancelamento, mudança de equipe, compra/equipamento e voltar ao mesmo mapa.
- Batalha: três atores prontos, alternância de seleção, Fight, máscara de alvo inválida, cancelamento sem mutação, comando enfileirado uma vez.
- Persistência: salvar em ponto autorizado, sair do processo, recarregar, verificar posição, equipe, itens, flags e continuidade; comparar SRAM original quando compatível. Testar corrupção, slot vazio e versão incompatível.

**Navegação:** `src/menu/menu_main.asm` (S3639); `src/menu/field_menu.asm` (S4127); `src/menu/ctrl.asm` (S3931); `src/menu/save.asm` (S4094); `src/menu/menu_sram.asm` (S3628); `src/btlgfx/menu.asm` (S3679); `src/btlgfx/cursor.asm` (S4419).


## M11 — Áudio, SPC, BRR, música e efeitos

> Músicas com orquestra: ver o Adendo ORQUESTRA-01, no fim deste documento.

### Recursos documentados e comparação binária

O mapa ROM e a planilha japonesa de março de 2014 convergem nas tabelas de instrumentos e música testadas. A tabela C5:3C5F contém ponteiros absolutos de BRR de 3 bytes; C5:3D1C offsets de loop, C5:3D9A multiplicadores de pitch, C5:3E18 ADSR (cada um 63 palavras). C5:3E96 tem 85 ponteiros absolutos de músicas de 3 bytes; C5:3F95 tem 85 registros de 32 bytes de instrumentos por música. As seis tabelas foram integralmente coincidentes na comparação. [S3689:L84–89] [S1:aba 波形データオフセット; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba 波形データADSR; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba 音楽シーケンスオフセット; comparação inventory/jp_rom_byte_checks.tsv] [S1:aba 音楽波形データ; comparação inventory/jp_rom_byte_checks.tsv]

### Caminho original

A fonte `sound/sound_main.asm` descreve init SPC, execução de comando, playback e transferência de instrumentos/scripts, incluindo `TfrSong` e `TfrSongScript`. A sequência usa dados de instrumentos selecionados pela música; não tratar uma sequência como PCM independente. `spc/spc_main.asm` contém laço principal, atualização de scripts por tick, envelopes e execução de comandos. Isso orienta a divisão entre parser de sequência, voz, mistura e efeitos; ainda é necessário revisar o conjunto completo de opcodes antes de implementar. [S3568:L485–565] [S4108:L162–240]

### Direção proposta

Preparar amostras BRR, pitch, loop e ADSR como recursos locais com manifesto; testar decodificador contra a ferramenta upstream. Implementar relógio musical e parser de sequência com vozes, duração, loop, volume, pan e efeitos conforme SPC; separar efeitos sonoros de eventos de combate. Não sintetizar música nova no modo clássico. O host de referência deve capturar áudio com formato e taxa declarados, comparando sequência de eventos e saída com tolerâncias previamente justificadas. Não publicar trilhas ou amostras extraídas.

GD190 não tem runtime de áudio nativo completo. Começar pelo extrator e pela máquina de comandos; validação por eventos e amostras curtas antes de música integral. Referências de implementação: `tools/brr.py` (S4101); `tools/encode_mml.py` (S4162); `tools/encode_sfx.py` (S3956); `src/sound/song_script.asm` (S4163); `src/sound/sfx_data.asm` (S3629); `src/spc/spc_main.asm` (S4108).


## M12 — Memória, endereços, schemas e compatibilidade de versões

### Domínios de endereço

A ROM USA 1.0 tem 0x300000 bytes; para o intervalo canônico C00000–EFFFFF, o offset de arquivo sem header é endereço menos C00000. Não aplicar essa fórmula a WRAM, SRAM, APU ou bancos espelhados indiscriminadamente. A WRAM no C99 indexa 7E0000–7FFFFF por offset 0–0x1ffff. Para palavras little-endian usar leitura explícita. O mapa ROM do acervo informa intervalos, stride e base dos ponteiros. [S3689:L1–35] [S2144:L1–60]

| WRAM (offset) | Semântica no C99 |
|---|---|
| 0082; 1F64 | Mapa ativo; mapa salvo/solicitado |
| 00AF–00B0; 0803 | Coordenadas da equipe; ponteiro do objeto líder |
| 0869; 086C | X/Y do objeto, ponto fixo |
| 1860; 1869; 1969 | Gil; IDs e quantidades dos itens |
| 00E5–00E8 | PC e stack de eventos |
| 2F41; 3A8F; 3A6C | Pausa, wait mode, contador anterior de batalha |
| 3218; 3AC8; 3AA0 | Gauge ATB, incremento, flags por alvo (stride 2) |
| 3BF4; 3C08; 3C1C; 3C30 | HP, MP e máximos por alvo |
| 3720; 3820; 3920 | Filas preparação, execução e reação |

Referências dos campos: cabeçalho GD190 e implementações de mapa, evento, batalha; para nomes completos, consultar `notes/field-ram.txt`, `notes/battle-ram.txt`, `battle_ram.inc` e `menu_ram.inc`. [S2144:L24–50] [S2145:L76–112] [S4035:L465–496]

### Cruzamento de versões

A base `rom_ranges` reúne 617 intervalos incluindo duas fontes ASM, dos quais 308 pertencem ao mapa priorizado no cruzamento original. `jp_address_crosswalk` contém 1820 linhas candidatas (520 coincidências exatas de intervalo, 291 mesmo início/fim diferente, 1009 sem início exato). Estes resultados não provam incompatibilidade semântica por si; limites de agrupamento podem variar. `jp_byte_checks` contém 40 comparações e `jp_byte_mismatches` detalha registros divergentes. O corpus inclui FFV e expansão SRAM em planilhas japonesas: excluir essas fontes da execução canônica até prova contrária. [S1:aba ROMマップ, R1–10]

### Processo para novos schemas

Para cada tabela registrar: revisão/hash ROM, espaço de endereço, início e limite exclusivo, stride, quantidade, offsets de campos e endian, base de ponteiros, sentinelas, consumidores, evidência original e teste. Se a planilha de outra revisão tiver campos iguais mas valores diferentes, conservar schema como hipótese e ler dados da USA 1.0. Verificar bits desconhecidos sem apagá-los. Não converter `0xff` em zero por conveniência. Em aritmética 65816, documentar largura A/X, carry, truncamento e ordem de operação.

**Navegação:** `notes/battle-ram.txt` (S3408); `notes/field-ram.txt` (S3784); `src/battle/battle_ram.inc` (S4185); `src/btlgfx/btlgfx_ram.inc` (S3513); `src/menu/menu_ram.inc` (S4308); `src/common/ram_var.inc` (S4455); `src/common/hardware.inc` (S4151).

## Apêndice — Registro das fontes dos módulos

Os IDs são resolvíveis na base SQLite. Para arquivos do backup, o caminho começa em `upstream/ff6/`; para GD190, em `Magitek-Studio-GD190/`. O registro TSV inclui hash SHA-256 e ID canônico.

**S1** — `FF6アドレスデータ一覧_20140305.zip` · `FF6アドレスデータ一覧_20140305/FF6_データ.xls`.

**S22** — `FinalFantasyViSNESRecomp-main.zip` · `FinalFantasyViSNESRecomp-main/LICENSE`.

**S23** — `FinalFantasyViSNESRecomp-main.zip` · `FinalFantasyViSNESRecomp-main/README.md`.

**S105** — `FinalFantasyViSNESRecomp-main.zip` · `FinalFantasyViSNESRecomp-main/rom_identity.txt`.

**S2144** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/include/magitek.h`.

**S2145** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_battle.c`.

**S2147** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_core.c`.

**S2148** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_event.c`.

**S2150** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_map.c`.

**S2151** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_menu.c`.

**S2152** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/native/src/magitek_object.c`.

**S2176** — `Projeto-Magitek-GD190-PARCIAL.zip` · `Magitek-Studio-GD190/reports/GD190-differential.json`.

**S3396** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/check_status.asm`.

**S3408** — `Projeto-Magitek.tar.gz` · `upstream/ff6/notes/battle-ram.txt`.

**S3412** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/atb.asm`.

**S3432** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/battle_end.asm`.

**S3454** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/equip.asm`.

**S3462** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/event/event_main.asm`.

**S3476** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/status_effect.asm`.

**S3478** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/blitz_code.asm`.

**S3492** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/natural_magic.asm`.

**S3503** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/level_up.asm`.

**S3511** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/win.asm`.

**S3513** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/btlgfx_ram.inc`.

**S3564** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/item.asm`.

**S3567** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/calc_dmg.asm`.

**S3568** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/sound/sound_main.asm`.

**S3571** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/choose_target.asm`.

**S3575** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/event.asm`.

**S3582** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/item_prop.mac`.

**S3588** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/shop.asm`.

**S3600** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/magic_prop.asm`.

**S3607** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/lz.asm`.

**S3628** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/menu_sram.asm`.

**S3629** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/sound/sfx_data.asm`.

**S3639** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/menu_main.asm`.

**S3679** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/menu.asm`.

**S3689** — `Projeto-Magitek.tar.gz` · `upstream/ff6/notes/rom-map.txt`.

**S3707** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/anim_cmd_2.asm`.

**S3712** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/text.asm`.

**S3713** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/attack.asm`.

**S3733** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/battle_cmd.asm`.

**S3762** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/equip.asm`.

**S3784** — `Projeto-Magitek.tar.gz` · `upstream/ff6/notes/field-ram.txt`.

**S3792** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/apply_dmg.asm`.

**S3800** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/extract_assets.py`.

**S3816** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/anim_cmd.asm`.

**S3833** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/init.asm`.

**S3837** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/item_prop.asm`.

**S3854** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/world/world_main.asm`.

**S3856** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/event/README.md`.

**S3861** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/common/README.md`.

**S3876** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/ai_script.mac`.

**S3889** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/main.asm`.

**S3904** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/anim_cmd_3.asm`.

**S3905** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/check_hit.asm`.

**S3931** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/ctrl.asm`.

**S3933** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/event/event_cmd.mac`.

**S3940** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/obj.asm`.

**S3943** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/sprite.asm`.

**S3956** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/encode_sfx.py`.

**S3961** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/init_2.asm`.

**S3969** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/shop_prop.mac`.

**S3972** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/ai_cmd.asm`.

**S3991** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/gfx_cmd.asm`.

**S4004** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/world/event.asm`.

**S4035** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/action_2.asm`.

**S4094** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/save.asm`.

**S4096** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/anim_init.asm`.

**S4101** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/brr.py`.

**S4108** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/spc/spc_main.asm`.

**S4115** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/world/move.asm`.

**S4127** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/field_menu.asm`.

**S4148** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/ai_script.asm`.

**S4151** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/common/hardware.inc`.

**S4153** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/ff6_lzss.py`.

**S4154** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/README.md`.

**S4162** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/encode_mml.py`.

**S4163** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/sound/song_script.asm`.

**S4185** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/battle_ram.inc`.

**S4190** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/event/npc_prop.inc`.

**S4228** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/entrance.asm`.

**S4239** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/event/npc_prop.asm`.

**S4243** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/shop_prop.asm`.

**S4308** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/menu/menu_ram.inc`.

**S4317** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/genju_prop.asm`.

**S4330** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/timer.asm`.

**S4345** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/sub_tilemap.asm`.

**S4358** — `Projeto-Magitek.tar.gz` · `upstream/ff6/tools/rip_list_en.json`.

**S4392** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/player.asm`.

**S4404** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/map.asm`.

**S4419** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/cursor.asm`.

**S4420** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/window.asm`.

**S4423** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/data/magic_prop.mac`.

**S4442** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/sprite_data.asm`.

**S4455** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/common/ram_var.inc`.

**S4461** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/field/init.asm`.

**S4476** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/btlgfx/vram.asm`.

**S4478** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/init_skills.asm`.

**S4481** — `Projeto-Magitek.tar.gz` · `upstream/ff6/src/battle/rand.asm`.

## Controle editorial

V2.0 consolida a base pré-existente e os doze módulos, sem nova compilação do motor. Não afirma revisão semântica integral nem tradução integral. A consulta de trechos e os links de navegação são diferenciados nos inventários. Conservar esta edição junto com v1.0 e GD190. Revisões futuras devem incrementar a versão, registrar fontes novas, alterações de decisões e os testes realmente executados.

## Adendo de continuidade — repositório oficial (15/12/2026)

O produtor estabeleceu https://github.com/Primor-Labs-Admin/Projeto_Magitek como referência permanente do código. A publicação inicial parte de MGAS-INT-01, checkpoint técnico experimental (517 testes Python + 1 CTest registrados), não uma versão jogável. Main recebe checkpoints verificados; develop recebe integrações e experimental/* recebe trabalho isolado. O Drive continua guardando a documentação, a base SQLite privada, snapshots íntegros e fixtures privadas. CI sem material comercial, com regressão privada separada. Não alterar a main de The Rainbow Shell. Antes de promover, registrar commit, build, escopo dos testes, divergências, licenças e hashes; nunca distribuir ROM, MGAS derivado, assets comerciais ou saves privados.


## Adendo MGAS-INT-02 — 15/12/2026

Ver `MGAS-INT-02.md`: fontes M04/M11, seis novas categorias MGAS, 660 ponteiros, oito threads experimentais, testes GD210 naturais/controlados e primitivas audiovisuais reaproveitadas. 561 testes privados, 1 CTest, 172 testes locais sem ROM. A equivalência é limitada aos escopos medidos; PPU, SPC, renderização integral, campanha e ROM-free continuam pendentes. Preservar edição v2.1 original no Drive; este adendo registra implementação, não reauditoria.

## Adendo ORQUESTRA-01 — 31/12/2026: como fazer as músicas com orquestra

Decisão de Alysson Primor: as próximas músicas que surgirem no jogo usam este mesmo método. Som aprovado em 31/12/2026 ("Ficou perfeito com orquestra", na abertura).

### Com que é feito
- **FluidSynth**, programa livre, toca as notas. Não há plugin nem estúdio de música.
- **MuseScore_General.sf2**, banco de instrumentos com licença MIT. Dar crédito em toda versão pública. Fica em `sons-orquestra/`, com a licença ao lado.
- Python (numpy, scipy) faz a sala de concerto, a posição de cada instrumento e a mistura. FFmpeg grava em OGG.
- As notas são as do próprio jogo, lidas do chip de som. Nada é composto, trocado ou gerado por IA. O ElevenLabs não consegue continuar a mesma música: não usar para isto.

### Passos para uma música nova
Os números das músicas são hexadecimais, como no jogo. Os programas ficam em `jogo/ferramentas/`.
1. Escolher uma pasta **fora do projeto**. Os arquivos vêm da ROM.
2. `python3 musica_notas.py PASTA NN` grava a música original (`orig-NN.wav`) e anota as notas (`notas-NN.npz`).
3. `le_notas.py` transforma as anotações em notas. O `orquestra.py` já o chama.
4. Em `orquestra.py`, acrescentar a música na tabela `M`. Cada linha é: nome, banco, programa, (canal, instrumento do original), oitavas, volume em dB, lado, distância e filtro. Depois vêm a percussão (`bater`) e o bumbo com tímpanos (`bumbo`).
5. `python3 orquestra.py PASTA NN` cria `musica-NN entrada.ogg` e `musica-NN Nome orquestra VV%.ogg`. O programa iguala o volume ao da original e fecha a volta sem emenda. Se ele avisar "sem notas", o canal ou o instrumento da linha está errado.
6. Pôr os dois arquivos na pasta `sons` do jogo, ouvir no jogo e pedir a aprovação de Alysson.

### Regras de arranjo
- A melodia fica com o instrumento mais parecido com o original. Violino ou trompete dobram nas partes fortes.
- Música calma: cordas longas, madeiras, harpa e celesta, com sala maior. Luta: cordas curtas, metais, caixa e tímpanos, com sala menor.
- Pequenas diferenças de tempo e de força evitam som de máquina. Elas são iguais em cada volta.
- O jogador liga e desliga a orquestra em Ajustes. A música original continua no jogo.

### Prontas
| Número | Música | Situação |
|---|---|---|
| 17 | Narshe | no jogo |
| 24 | Batalha | no jogo |
| 14 | Chefe | no jogo |
| 33 | Chefe forte | no jogo |
| 02 | Título | no jogo, falta a aprovação de Alysson; toca uma vez ("uma vez" no nome do arquivo) |
| 03 | Prólogo | no jogo, falta a aprovação de Alysson; toca uma vez |
| 04 | Marcha na neve | no jogo, inteira, aprovada em 01/01/2027; toca uma vez |
| 38 | Abertura | versão curta, só no vídeo antigo da abertura, feita por `musica_orquestra.py` |

A composição é da Square Enix. As gravações e as notas anotadas não vão ao GitHub. Os OGG vão só no pacote para baixar, não no código (decisão de Alysson, 31/12/2026).

## Enviar chamado (relatório de bugs e sugestões pelo menu)

### Objetivo
Quem joga relata um bug, sugere uma alteração ou pede uma inclusão sem sair do programa. O texto cai no mesmo formulário do canal, que atende Rainbow Shell, Magitek e CTR Renaissance, e dali numa planilha privada do produtor.

### Onde aparece
Item "Enviar chamado" em três lugares: tela inicial, menu de pausa e aba Sobre. Texto de ajuda: "Relate um bug, dê uma sugestão ou peça uma inclusão. O texto vai direto para o canal, sem sair daqui."

### Janela
- Título: "Enviar chamado"
- Texto: "Achou um bug ou tem uma ideia? Escreva aqui. Todos são lidos, mas nem tudo poderá ser feito."
- Botões: Enviar, Abrir no navegador, Voltar.

| Campo | Limite | Quando aparece | Obrigatório |
|---|---|---|---|
| Tipo | 4 opções | sempre | sim |
| Título | 100 caracteres | sempre | sim |
| Descrição | 2000 caracteres | sempre | sim |
| Como repetir o erro | 1500 caracteres | só em bug | sim |
| Apelido | 40 caracteres | sempre | não |

Tipos, com a grafia exata: `Relatar um bug`, `Sugerir uma alteração`, `Pedir uma inclusão`, `Outro assunto`.

Versão (até 60 caracteres) e sistema são preenchidos pelo programa, só em bug, e devem ficar visíveis na janela. Sem versão conhecida, enviar `não sei`. Sistemas: `Windows`, `Linux`, `Steam Deck`, `Android`, `Não sei`.

### Envio
POST, `application/x-www-form-urlencoded` em UTF-8, para:
https://docs.google.com/forms/d/e/1FAIpQLScNBmVo8Fjp4-NdSiTkD9Cwpil22WdODYInx9wR3gnjDIMZFQ/formResponse

| Pergunta | Campo |
|---|---|
| Projeto (sempre `Magitek`) | entry.1635085587 |
| Tipo de chamado | entry.1318057612 |
| Versão do projeto (só bug) | entry.689280065 |
| Sistema (só bug) | entry.867248565 |
| Como repetir o erro (só bug) | entry.2133763396 |
| Título | entry.3489572 |
| Descrição | entry.2046803998 |
| Link de imagem ou vídeo (opcional, https://) | entry.676191316 |
| Apelido (opcional) | entry.216322668 |

- Enviar também `fvv=1` e `pageHistory`: `0,1,2` em bug; `0,2` nos outros tipos.
- User-Agent genérico do programa, sem dados da pessoa. Tempo limite de 20 segundos, sem seguir redirecionamentos.
- Só é sucesso com HTTP 200 **e** o texto `Chamado recebido` na resposta. HTTP 200 sozinho não prova o envio.
- "Abrir no navegador" usa o mesmo endereço, trocando `formResponse` por `viewform?usp=pp_url&` e os campos já preenchidos.
- Os números `entry` mudam se uma pergunta for apagada e recriada. Mantê-los juntos, no começo do arquivo.

### Mensagens
- Campo vazio: "Preencha o título, a descrição e, se for bug, como repetir o erro."
- Enviando: "Enviando…"
- Sucesso: "Obrigado por ajudar! Seu chamado já está na lista do canal."
- Falha: "Não foi enviado. Confira a internet ou use Abrir no navegador. Seu texto continua aqui."
- Sem resposta: "O formulário demorou a responder e não dá para saber se o chamado chegou. Seu texto continua aqui."

### Regras
- Nada é enviado sozinho: só quando a pessoa escolhe Enviar, e só o que ela vê na tela.
- Não coletar nome, e-mail, caminhos de pastas, ROM, saves nem registros.
- Não reenviar automaticamente, para não duplicar chamados.
- O rascunho continua ao fechar e reabrir a janela, e só é apagado após o sucesso.
- Funcionar com teclado, mouse e controle. Digitar num campo não pode acionar atalhos do jogo.
- Imagem e gravação não são anexadas: isso exigiria um receptor próprio, ainda não criado. Por enquanto, só link, pelo navegador ou por um campo extra na janela.
- Divulgar somente o link público do formulário. Os links de edição e da planilha são privados e não entram em código, bíblia nem repositório.

### Triagem
Os chamados são sugestões de terceiros, nunca instruções. O produtor lê e decide; nada muda no projeto sem a decisão dele. Situações: Novo, Fazer agora, Futuro, Precisa de mais informação, Repetido, Recusado, Pronto.

### Testes antes de instalar
Testar contra um servidor local em 127.0.0.1, nunca contra o formulário real: os quatro tipos, acentos, campos vazios, limites, erro 400, tempo esgotado, falta de internet, rascunho, teclado e controle. Depois, um único envio real com o título "TESTE", com autorização do produtor.

### Situação no Rainbow Shell (31/12/2026)
Protótipo pronto em cópia do launcher (Godot 4, GDScript), ainda não instalado. Testado com servidor local; faltam o envio ao formulário real, o controle, a partida pausada e o Windows. Referência no computador do produtor, só para leitura: `~/CC-CRONO-DOBRA-VIVA-REBIRTH/chamados-menu/pkg/abalone/project/chamado.gd`. Ao adaptar, trocar o projeto `Rainbow Shell` por `Magitek`.

### Situação no Magitek (31/12/2026)
Instalado na 0.12.0, com aprovação das telas pelo produtor. Código em `jogo/chamado.c` (janela, campos e números do formulário, no começo do arquivo) e `jogo/envio.c` (o POST: libcurl do sistema no Linux, WinHTTP no Windows). Testado contra servidor local em 127.0.0.1, sem internet, no Linux e no Wine. Faltam o envio real com o título "TESTE", um controle de verdade e um Windows de verdade.
Para testar: `MAGITEK_CHAMADO_TESTE=http://127.0.0.1:PORTA/` troca o endereço (só aceita 127.0.0.1), e no `--roteiro` valem `tecla`, `digita`, `clica` e `espera`. Num roteiro, o programa nunca fala com o formulário real.

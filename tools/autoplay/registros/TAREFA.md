# Tarefa: conseguir e equipar TODOS os itens, equipamentos e espers do FF6 (pedido de Alysson, 27/12/2026)

Você é o Claude no OpenCode deste PC. Palavras de Alysson: "Interessante você fazer uma gravação conseguindo e equipando virtualmente
TODOS os itens do jogo. Roubando de inimigos com Locke se necessário" e depois "Espera, equipamentos... Tudo" (lemos "Espera" como espers).
Continue o Final Fantasy VI (USA 1.0) do ponto `opc_b_gravado`: Mundo da Ruína, (60,189), ao lado da Falcon, grupo Gogo/Terra/Umaro/Celes, 14 personagens.
Ninguém está acompanhando: não faça perguntas, decida e siga. Escreva em português simples.
Quando seu turno acaba, um serviço abre outro nesta mesma pasta; o que não estiver em DIARIO.md se perde.

## Objetivo
Numa só gravação, a partir de `opc_b_gravado`: ter cada item do jogo pelo menos uma vez, equipar cada arma, escudo, capacete, armadura e
relíquia em alguém que possa usar, e equipar cada esper. O que já está no inventário também precisa ser equipado durante a gravação.
1. Listas: `ff6/itens/itens.tsv` (o que falta, quem equipa, e lojas, roubos, quedas, Coliseu e baús da ROM) e `ff6/itens/itens-espers.tsv`.
   Refaça com: `python3 repo/tools/autoplay/itens.py ff6/rom/ff3_usa_1.0.sfc ff6/conferencia/libbench.so ff6/run/pontos opc_b_gravado itens_ ff6/itens/itens.tsv`
   A lista só enxerga o que está no inventário ou no corpo num ponto `itens_*`: salve um ponto depois de vestir cada leva e antes de gastar,
   vender ou apostar algo que ainda não apareceu. Ela não diz se a fonte ainda é alcançável; número de loja não é número de mapa.
2. Ordem sugerida: (a) vestir em levas tudo o que já temos e trocar os espers em rodízio; (b) lojas de todas as cidades; (c) baús restantes;
   (d) roubar com o Locke (há `roubo raro`, `roubo`; Thief Glove ajuda); (e) quedas; (f) Coliseu, por último, porque a aposta some:
   só aposte item já registrado como tido e equipado, e siga as cadeias (o prêmio de uma aposta serve para a próxima).
3. Espers que faltam: Palidor, Raiden, ZoneSeek, Sraphim, Golem. Pelo que sei do jogo, sem conferir aqui: Palidor na praia da ilha
   solitária; ZoneSeek e Golem no leilão de Jidoor; Sraphim com um vendedor em Tzen; Raiden no castelo antigo e SUBSTITUI o Odin
   (equipe o Odin e salve um ponto antes).
4. Cuidados, também sem conferir: Cursed Shld vem de alguém em Narshe e vira Paladin Shld depois de 255 lutas vestido (equipe outra
   relíquia/arma que compense). A espada Ragnarok não vem mais da loja, porque ficamos com o esper; a lista mostra um roubo na luta
   final, então ela e o que depende dela (Illumina) ficam para o fim. Goddess, Doom e Poltrgeist já caíram? Confira antes de contar com as quedas deles.
5. O que não der mais para conseguir vai para `ff6/itens/inalcancaveis.txt`, com o motivo e o que você tentou. Não coloque item pela memória.
   Não abandone um item só por ser demorado; deixe os de sorte (roubo e queda raros) para depois dos certos.
6. Terminou quando cada item e cada esper estiver obtido e equipado (se for equipável), ou estiver em `inalcancaveis.txt`. Então salve o jogo no espaço 3.

## Segunda parte: voltar no tempo para o que ficou para trás (pedido de Alysson, 27/12: "Você pode carregar saves anteriores pra gravar o que ficou pra trás?")
Só depois de cumprir o objetivo 6 na partida atual. NÃO crie `ff6/FIM` antes de terminar esta parte também.
- Alvo: tudo o que foi para `ff6/itens/inalcancaveis.txt`, as escolhas que excluem outra (ex.: espada Ragnarok no lugar do esper, Odin e Raiden)
  e os 31 inimigos de `ff6/inimigos/inalcancaveis.txt`. Aproveite cada volta para os baús perdidos daquele lugar.
- Para cada alvo, ache o ponto salvo mais próximo antes da perda. Do Império em diante há `albrook`, `vector`, `fabrica*`, `selado*`, `banquete*`,
  `thamasa*`, `flut*`, `ruina*` etc. Do começo do jogo há `nuvem_espaco_1217` (Narshe, primeiros minutos), `nuvem_espaco_1219` (perto de Figaro),
  `nuvem_narshe_ini`, `nuvem_minas`, `nuvem_locke_ini`, `nuvem_sabin_acamp` (acampamento imperial), `nuvem_sabin_trem` (trem fantasma),
  `nuvem_veldt_gau`, `nuvem_narshe_batalha`, `nuvem_narshe_kefka`, `nuvem_zozo`. Esses `nuvem_*` têm um log postiço de 3000 quadros, só para servir de base.
- Cada volta é uma linha separada: abra o ponto, use nomes `volta_ASSUNTO_*`, e grave `ff6-gravacao-AAAAMMDD-volta-ASSUNTO.zip` com esse ponto como base.
  O que se consegue na volta NÃO passa para a partida atual; não misture as listas. Lista de cada volta: `itens.py ... PONTO_BASE volta_ASSUNTO_ ff6/itens/volta-ASSUNTO.tsv`.
- Anote em `ff6/itens/voltas.tsv`: alvo, ponto de partida, ponto de chegada, gravação, conferida ou não.
- O que nem voltando dá (não existe no jogo, ou não há ponto antes) fica em `ff6/itens/impossiveis.txt`, com o motivo. No fim, reabra o último ponto `itens_*`.

## Terceira parte: fechar a história sem buracos (Alysson, 27/12: "o que ainda vai precisar gravar ou regravar pra ter 100% gravado?")
Depois da segunda parte. O trecho de `albrook` (quadro 1.992.232) a `relm0` não tem gravação que se repita do começo ao fim.
- Teste cada par de pontos seguidos desse trecho com `refaz_pontos.py`, a partir do estado do primeiro ponto. Lembre que ele foi jogado em SlowROM (antes da
  correção do núcleo): teste também com o núcleo antigo `ff6/nucleo`, e anote qual núcleo repete cada pedaço em `ff6/conferencia/albrook-relm0.tsv`.
- Regrave no núcleo atual só os pedaços que não repetirem em nenhum: abra o ponto inicial, jogue até o mesmo marco, nomes `hist_*`, pacote com esse ponto como base.
- NÃO crie `ff6/FIM` antes desta parte terminar.

## Quarta parte: tudo que o jogo pode mostrar (Alysson, 27/12: "Sim. Coloque na fila")
Depois da terceira parte. Primeiro escreva `ff6/variacoes/lista.tsv` (item, ponto de partida, gravação, conferida ou não), completando com os eventos da ROM:
- Caminhos alternativos: salvar o Cid; perder o Shadow no Continente Flutuante; outras respostas e pontuações no banquete; escolhas de história com mais de
  uma resposta; ordens diferentes dos três cenários; grupos diferentes em cenas que mudam conforme quem está; derrota (game over).
- Comandos de cada personagem: todas as magias, espers invocados, golpes do Sabin, espadas do Cyan, ferramentas do Edgar, lores do Strago, rages do Gau,
  danças do Mog, sketch e controle da Relm, slots do Setzer, arremessos do Shadow, imitação do Gogo, ataques desesperados; itens usados em batalha e no menu.
- Menus e telas: configuração, todas as lojas, Coliseu, leilão, salvar e carregar.
Cada um em gravação própria e curta, nomes `var_*`, com o ponto de partida como base. NÃO crie `ff6/FIM` antes desta parte terminar.

## Proteger o que já existe
- Não apague nem substitua pontos, estados ou gravações antigos. O espaço 1 e o espaço 2 do save do jogo ficam como estão; use só o espaço 3.
- Nomes novos começados por `itens_`. Use `salva(nome)`, que recusa gravação torta.
- Gravação separada: `pacote('/home/kronn/magitek/ff6/gravacoes/ff6-gravacao-AAAAMMDD-itens-ate-LUGAR.zip','opc_b_gravado')`.
  Uma única linha contínua: se voltar a um ponto, o que veio depois dele deixa de contar; mova os pontos do ramo descartado para `ff6/run/pontos/descartados/`.
- Confira cada pacote com `ff6/conferencia/refaz_pontos.py`.

## Começo de cada turno
1. Leia `DIARIO.md` (fim do arquivo) e siga do ponto que ele descreve.
2. Rode `. ~/magitek/ff6/ambiente.sh`. O jogo fica num daemon separado (serviço `ff6-jogo`), que o serviço religa do último ponto em disco.
3. Se as rotinas não estiverem carregadas (daemon religado ou depois de S.restore): `$AP/ap $AP/rotinas.py; $AP/ap $AP/rotinas_roteiro.py; $AP/ap $AP/rotinas_pc.py` (nesta ordem; ignore o último se não existir).
4. Mande Python pelo `ap`: `echo 'look(); status()' | $AP/ap`. `view()` grava a tela em `~/magitek/ff6/run/s.png` (chame `E.draw()` antes); olhe a imagem quando estiver em dúvida.

## Ferramentas
Leia `repo/tools/autoplay/README.md` e use as rotinas de `rotinas.py` e `rotinas_roteiro.py` (várias funções são redefinidas; vale a última).
- `S.ck('nome')` / `S.restore('nome')`: ponto na memória, para tentar de novo. Recarregue as rotinas depois de restore.
- `salva('nome')`: ponto em disco com toda a gravação. Faça a cada avanço e antes de cada chefe ou trecho difícil. É daí que o jogo religa. O PC pode desligar a qualquer momento: salve a cada 10 minutos de trabalho, no máximo, e nunca depois de alterar a memória numa varredura.
- `S.abre('nome')`: volta a um ponto em disco.
- `estado('nome')`: save state para Alysson em `ff6/estados/`. `pacote(caminho, ponto_base)`: gravação com save (`pack` não funciona mais). Entregue os dois a cada marco: levas vestidas, lojas, espers, roubos, Coliseu.
- `varre_mapa.py`: acha caminho em mapa difícil com cópias do emulador. Guarde o andar ($B2). Porta fechada pede um segundo toque. Zerar $1F6E evita batalhas, só nas cópias, nunca no jogo real.
- Mapa 5 ou 22 depois de uma luta significa derrota: volte ao ponto anterior.
- Na batalha o inventário está em $2686 (5 bytes por item). Gau só defende (direita + A). `wgoto` longo pode travar: ande em trechos.
- Rotinas novas vão para `repo/tools/autoplay/rotinas_pc.py`. Comandos longos: rode em segundo plano ou em pedaços de menos de 2 minutos.

## Como jogar
- Jogo de verdade, só com botões: não escreva na memória do jogo nem use trapaças; a gravação precisa ser reproduzível.
- Cure com itens ou Cure, compre itens e equipamento melhor, equipe espers em todos que puderem e distribua magias úteis.
- Se o grupo estiver fraco para um chefe, treine antes. Se algo falhar 3 vezes, mude de abordagem e anote.
- Mapeie o que visitar (`atlas.py`).

## Limites
- Trabalhe só dentro de `~/magitek`. Não mexa em outros projetos, programas, serviços ou processos do PC.
- Git: commits só no branch `claude/autoplay-pc`, só código e notas em `tools/autoplay/`. Pode dar push nesse branch. Nunca envie ROM, saves, estados, gravações ou imagens do jogo. Não abra pull request.
- Não instale programas nem gaste dinheiro.

## Durante e no fim de cada turno
- A cada avanço, acrescente ao `DIARIO.md`: data e hora, onde está, grupo e nível, último `S.salva`, próximo passo, o que aprendeu.
- Mantenha `STATUS.md` com no máximo 5 linhas: marco atual, último ponto, última gravação, problema se houver.
- Não encerre o turno por ter chegado a um marco; siga para o próximo.
- Só quando o objetivo 6, a segunda, a terceira e a quarta parte estiverem cumpridos: salve, grave o pacote, escreva o resumo no diário e crie `ff6/FIM`. Isso para o serviço.

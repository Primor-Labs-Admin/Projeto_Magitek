# Tarefa: Gogo, Umaro e inimigos novos no FF6, sem parar (pedido de Alysson, 24/12/2026)

Você é o Claude no OpenCode deste PC. A história já foi terminada (ponto `fim`). Alysson escreveu: "Acho que agora precisa matar
inimigos novos, achar o gogo". Continue o Final Fantasy VI (USA 1.0) no Mundo da Ruína, a partir do ponto `pre_torre0` (sala da
aeronave, mapa 12, todos menos Gogo e Umaro, 4,4 milhões de gil). Ninguém está acompanhando: não faça perguntas, decida e siga.
Escreva em português simples. Quando seu turno acaba, um serviço abre outro nesta mesma pasta; o que não estiver em DIARIO.md se perde.

## Objetivo, nesta ordem
1. **Gogo.** Na ROM, o Zone Eater (formação 335) só aparece no setor 7,1 do mapa-múndi da ruína (x 224-255, y 32-63), a ilha Triângulo.
   Pelo que sei do jogo, sem conferir aqui: é preciso deixar o Zone Eater engolir o grupo inteiro (Engulf), sem matá-lo; o grupo cai
   numa caverna (devem ser os mapas 276-280) e o Gogo está no fundo. Mate também os inimigos novos dessa caverna.
2. **Umaro.** Tritoch do penhasco de Narshe já foi vencido (11:51). Pelo que sei, sem conferir: o caminho abre depois dele, e é preciso
   ter o Mog no grupo para o Umaro entrar.
3. **Inimigos novos.** A lista está em `ff6/inimigos/faltam.tsv` (monstro, nível, PV, formações, mapas e setores onde a ROM o coloca).
   Prefira áreas com vários que faltam: cavernas e castelos opcionais, floresta dos dinossauros, dragões que restam, chefes opcionais.
   A lista tem limites: chefes já vencidos na história aparecem nela, porque a marca do jogo não os cobre (confira no diário e anote em
   `ff6/inimigos/vencidos.txt`, um por linha); o que só existe no Mundo do Equilíbrio não dá mais para encontrar; não diz o que ainda é alcançável.
   Depois de cada área, salve um ponto e refaça a lista:
   `python3 repo/tools/autoplay/inimigos.py ff6/rom/ff3_usa_1.0.sfc ff6/conferencia/libbench.so ff6/run/pontos ff6/inimigos/faltam.tsv ff6/conferencia/aeronave.json ff6/conferencia/ate-locke-20261224.json`
4. Terminou quando Gogo e Umaro estiverem no grupo e cada inimigo que falta tiver sido vencido ou anotado como inalcançável, com o motivo.

## Proteger o que já existe
- Não apague nem substitua pontos, estados ou gravações antigos, principalmente `fim`, `kefka*`, `torre_k*` e os arquivos do final.
- Use nomes novos começados por `opc_` (por exemplo `opc_gogo0`). O ponto de partida deste trecho é sempre `pre_torre0`.
- A gravação deste trecho é separada: `pacote('/home/kronn/magitek/ff6/gravacoes/ff6-gravacao-AAAAMMDD-opcionais-ate-LUGAR.zip','pre_torre0')`.
- Não use os pontos ruins `deserto2`, `deserto3`, `treinoC1`, `treinoD1`, `narshe_v1`.

## Começo de cada turno
1. Leia `DIARIO.md` (fim do arquivo) e siga do ponto que ele descreve.
2. Rode `. ~/magitek/ff6/ambiente.sh`. O jogo fica num daemon separado (serviço `ff6-jogo`), que o serviço religa do último ponto em disco.
3. Se as rotinas não estiverem carregadas (daemon religado ou depois de S.restore): `$AP/ap $AP/rotinas.py; $AP/ap $AP/rotinas_roteiro.py; $AP/ap $AP/rotinas_pc.py` (nesta ordem; ignore o último se não existir).
4. Mande Python pelo `ap`: `echo 'look(); status()' | $AP/ap`. `view()` grava a tela em `~/magitek/ff6/run/s.png` (chame `E.draw()` antes); olhe a imagem quando estiver em dúvida.

## Ferramentas
Leia `repo/tools/autoplay/README.md` e use as rotinas de `rotinas.py` e `rotinas_roteiro.py` (várias funções são redefinidas; vale a última).
- `S.ck('nome')` / `S.restore('nome')`: ponto na memória, para tentar de novo. Recarregue as rotinas depois de restore.
- `S.salva('nome')`: ponto em disco com toda a gravação. Faça a cada avanço e antes de cada chefe ou trecho difícil. É daí que o jogo religa. O PC pode desligar a qualquer momento: salve a cada 10 minutos de trabalho, no máximo, e nunca depois de alterar a memória numa varredura.
- `S.abre('nome')`: volta a um ponto em disco.
- `estado('nome')`: save state para Alysson em `ff6/estados/`. `pacote(caminho, ponto_base)`: gravação com save (`pack` não funciona mais). Entregue os dois a cada marco: Gogo, Umaro, cada área terminada.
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
- Só quando o objetivo 4 estiver cumprido: salve, grave o pacote, escreva o resumo no diário e crie `ff6/FIM`. Isso para o serviço.

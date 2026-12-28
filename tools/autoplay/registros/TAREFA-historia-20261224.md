# Tarefa: jogar FF6 até o fim, sem parar (pedido de Alysson, dezembro de 2026)

Você é o Claude no OpenCode deste PC. Jogue Final Fantasy VI (USA 1.0) com o jogador automático até derrotar o Kefka
na torre final. Ninguém está acompanhando: não faça perguntas, decida e siga. Escreva em português simples.
Quando seu turno acaba, um serviço abre outro automaticamente nesta mesma pasta; o que não estiver em DIARIO.md se perde.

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
- `estado('nome')`: save state para Alysson em `ff6/estados/`. `pack('/home/kronn/magitek/ff6/gravacoes/ff6-gravacao-AAAAMMDD-ate-LUGAR.zip')`: gravação com save. Entregue os dois a cada marco da história.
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
- Só quando o final do jogo aparecer: salve, grave o pacote e crie `ff6/FIM`. Isso para o serviço.

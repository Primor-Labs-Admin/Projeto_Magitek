# Jogador automático (autoplay)

Joga o Final Fantasy VI sozinho no jogo em C do programa (`tools/autoplay/nucleo.c`) e grava as entradas em pacote
(`trecho-001.txt` + `trecho-001-inicio.srm` + `save-atual.srm`). Ferramenta de laboratório; não contém dado do jogo.

1. `sh tools/autoplay/nucleo_rapido.sh` monta o jogo em C como biblioteca em `/tmp/fastcore`.
2. `python3 tools/autoplay/apd.py SAVE.srm [log.json] &` liga o daemon (com `log.json` ele refaz as entradas já gravadas).
3. `tools/autoplay/ap tools/autoplay/rotinas.py` carrega as rotinas; depois, cada comando é um trecho de Python
   enviado por `ap` (entrada padrão). Exemplos: `legs((96,None))`, `T(bau,30,33)`, `wgoto(102,100)`, `heal()`, `pack('/tmp/p.zip')`.
4. `S.ck('nome')` guarda um ponto de retorno (fork do processo, estado completo) e `S.restore('nome')` volta a ele.

O que as rotinas leem (USA 1.0, conferido em jogo em 2026-12-22):
- posição no campo `$AF/$B0`, no mapa-múndi `$E0/$E2`; mapa `$1F64` (9 bits); ponteiro de evento `$E5-$E7` (`CA0000` = livre);
- mapa da sala já descomprimido em `$7F0000` (256 por linha) e propriedades dos tiles em `$7E7600/$7E7700`
  (byte 1: bits 0-2 nível, `7` = parede, `0x40`/`0x80` escadas diagonais; byte 2: `1` direita, `2` esquerda, `4` baixo, `8` cima);
- saídas curtas `1FBB00`, saídas longas `2DF480`, gatilhos de evento `040000`, baús `2D82F4` (dados em `2D8634`);
- quem está com o menu de batalha aberto `$62CA`; PV dos monstros `$3BFC+2n`; batalha = `bench_module()` no banco `C1`.

Toda gravação é conferida repetindo-a: `python3 -I tools/bancada_replay.py jogo/build/jogador.so ROM PACOTE.zip`
tem de terminar com `save_do_pacote_igual: true`.

## Viajante

`python3 tools/autoplay/viaja.py jogo/build/jogador.so ROM saida.jsonl --ajuda novo PONTO.state...` joga sozinho a partir de cada
ponto (ou do jogo novo), sem roteiro: procura portas, gatilhos, pessoas e baús que ainda não visitou, passa conversas, luta e abre
menus. Acusa queda do programa, quadro que não acaba e tela que fica quatro minutos igual. `--ajuda` mantém a equipe viva e encurta
as lutas. Para procurar erro de memória, use uma biblioteca montada com `-fsanitize=address,undefined`.

As pastas `pc/`, `registros/` e as rotinas de cada lugar vêm de partidas jogadas até 24/12/2026 no tempo do original. O jogo em C
carrega mais rápido, então as rotinas que contam quadros podem precisar de ajuste, e as gravações daquela época não se repetem nele.

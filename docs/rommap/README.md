# Mapa da ROM (FF3 USA 1.0) — uso por rotina

- `rotinas.tsv`: uma linha por rotina, com endereço, tamanho (bytes de instrução), nome e uso. `uso_jogando` conta só o jogo
  por botões; `uso_com_copias` soma situações criadas em cópias do emulador (prova mais fraca). Valores: `nenhuma`, `parcial`, `inteira`.
- `resumo.txt`: totais e legenda.

Gerado em 24/12/2026 por `tools/rommap/junta.py` a partir de registros que ficam só no PC. Executada não quer dizer entendida nem
reescrita em C. Nomes e limites das rotinas vêm da desmontagem everything8215/ff6 (GPL-3.0). Não contém bytes da ROM.

#!/bin/bash
# confere cada volta dos inimigos: refaz as entradas a partir do ponto-base e compara memoria e save
. /home/kronn/magitek/ff6/ambiente.sh
R="python3 -u /home/kronn/magitek/ff6/conferencia/refaz_pontos.py"
tail -n +2 /home/kronn/magitek/ff6/inimigos/voltas.tsv | awk -F'\t' '$2!="-"{print $2,$3}' | sort -u | while read b p; do $R $b $p 2>&1 | tail -1 & while [ $(jobs -r | wc -l) -ge 3 ]; do sleep 1; done; done; wait
echo FIM

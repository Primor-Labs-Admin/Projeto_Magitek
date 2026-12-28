#!/bin/bash
# confere cada volta: refaz as entradas a partir do ponto-base e compara memoria e save
. /home/kronn/magitek/ff6/ambiente.sh
R="python3 -u /home/kronn/magitek/ff6/conferencia/refaz_pontos.py"
$R itens_col5 volta_anel_1
$R narshe_v0 volta_ragnarok_1 volta_ragnarok_4
$R narshe0 volta_roupas_0
$R nave4 volta_lojas_v3 volta_lojas_shadow2
$R pos_portao volta_coin_0
echo FIM

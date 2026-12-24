#!/bin/bash
# refaz a lista de inimigos e tira os que estao em vencidos.txt e lutas.txt (nome); resultado em ff6/inimigos/restam.tsv
cd "$MAGITEK"
python3 $AP/inimigos.py ff6/rom/ff3_usa_1.0.sfc ff6/conferencia/libbench.so ff6/run/pontos ff6/inimigos/faltam.tsv ff6/conferencia/aeronave.json ff6/conferencia/ate-locke-20261224.json | tail -2
python3 - <<'P'
import os
v=set(); d='ff6/inimigos/'
if os.path.exists(d+'lutas.txt'):
    for l in open(d+'lutas.txt'): v|={x.strip() for x in l.split('\t')[3].split(',')}
ids=set()
for f in ('vencidos.txt','inalcancaveis.txt'):
    if os.path.exists(d+f): ids|={int(l.split()[0]) for l in open(d+f) if l.strip() and l[0].isdigit()}
L=open(d+'faltam.tsv').read().split('\n'); o=[L[0]]+[l for l in L[1:] if l and int(l.split('\t')[0]) not in ids and l.split('\t')[1] not in v]
open(d+'restam.tsv','w').write('\n'.join(o)+'\n'); print('restam',len(o)-1); print('\n'.join(l[:150] for l in o))
P

"""fecho.py: confere no disco se as quatro partes estao completas"""
import os,csv,zipfile
B='/home/kronn/magitek/ff6/'; tb=lambda p:[l.rstrip('\n').split('\t') for l in open(B+p)]
achou={}
for d,_,fs in os.walk(B+'gravacoes'):
    for f in fs: achou[f]=os.path.join(d,f)
def ok(f):
    if f not in achou: return False
    try: return zipfile.ZipFile(achou[f]).testzip() is None
    except Exception: return False
L=[x for x in tb('variacoes/lista.tsv')[1:]]
print('variacoes',len(L),'feitas',sum(x[2]!='-' for x in L),'conferidas',sum(x[5]=='sim' for x in L),'impossiveis',sum(x[5]=='IMPOSSIVEL' for x in L))
g=[x[4] for x in L if x[2]!='-']; print('  gravacoes ausentes ou ruins:',[f for f in g if not ok(f)][:10],'pontos ausentes:',[x[3] for x in L if x[2]!='-' and not os.path.exists(B+'run/pontos/%s.zip'%x[3])][:10])
I=tb('itens/itens.tsv'); print('itens colunas',I[0]); 
print('itens: linhas',len(I)-1,'com FALTA',[x[1] for x in I[1:] if any('FALTA' in y for y in x) or x[5:6]==['-']][:40])
E=tb('itens/itens-espers.tsv'); print('espers',len(E)-1,[x[:3] for x in E[1:] if any('FALTA' in y for y in x)])
V=tb('itens/voltas.tsv'); print('voltas itens',len(V)-1,'nao conferidas',[x for x in V[1:] if not x[4].startswith('sim')],'ausentes',sorted({x[3] for x in V[1:] if not ok(x[3])}))
W=tb('inimigos/voltas.tsv'); print('voltas inimigos',len(W)-1,'nao conferidas',[x for x in W[1:] if not x[-1].startswith('sim')],'ausentes',sorted({x[3] for x in W[1:] if not ok(x[3])}))
H=tb('conferencia/albrook-relm0-limpo.tsv'); print('albrook-relm0 pares',len(H),H[0],H[-1]); print('hist:',sorted(f for f in achou if 'hist' in f)); print('gravacoes itens:',sorted(f for f in achou if '-itens-' in f))

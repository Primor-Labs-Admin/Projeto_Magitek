"""le_albrook_relm0.py: limpa a saida de albrook_relm0.py (o nucleo escreve mensagens no meio) e grava albrook-relm0-limpo.tsv.
Cada registro traz a saida do nucleo2 (atual) e, separada por tab, a do nucleo antigo; o resultado e a linha 'N True|False [enderecos]'."""
import re, os, collections
D = os.environ['MAGITEK'] + '/ff6/conferencia/'
t = open(D + 'albrook-relm0.tsv').read().split('\n', 1)[1]
ini = [m.start() for m in re.finditer(r'(?m)^[A-Za-z_0-9]+\t\d+\t[A-Za-z_0-9]+\t\d+\t', t)] + [len(t)]
o = []
for a, b in zip(ini, ini[1:]):
    c = t[a:b].split('\t')
    res = []
    for x in c[5:7]:
        m = re.findall(r'(?m)^(\d+) (True|False) ?(.*)$', x)
        res.append(m[-1] if m else ('?', '?', x.strip()[-60:].replace('\n', ' ')))
    q = [n for n, r in zip(('nucleo2', 'nucleo'), res) if r[0] == '0' and r[1] == 'True']
    o.append(c[:4] + [q[0] if q else 'NENHUM'] + [' '.join(r) for r in res])
with open(D + 'albrook-relm0-limpo.tsv', 'w') as f:
    f.write('de\tquadro\tate\tquadro\tnucleo_que_repete\tnucleo2: bytes diferentes, save igual\tnucleo antigo\n')
    f.writelines('\t'.join(x) + '\n' for x in o)
print(len(o), 'pares', dict(collections.Counter(x[4] for x in o)))
for x in o:
    if x[4] == 'NENHUM': print(' ', *x[:4], '|', x[5][:70], '|', x[6][:70])

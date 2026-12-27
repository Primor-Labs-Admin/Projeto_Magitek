"""Transfere conjuntos sorteados pelo menu moderno e confere fichas e bolsa.

testa_transferencia.py SEMENTE ESTADO    (ROM em MAGITEK_TEST_ROM; compile antes com make -C jogo)
O estado precisa estar no campo, com Edgar, Sabin, Locke e Celes na equipe, nesta ordem.
"""
import os,random,subprocess,sys,tempfile
from pathlib import Path
RAIZ=Path(__file__).resolve().parents[2]; ROM=os.environ['MAGITEK_TEST_ROM']
S=sys.argv[2]; seed=int(sys.argv[1]); R=random.Random(seed)
S=str(Path(S).resolve()); os.chdir(tempfile.mkdtemp())
os.environ['SDL_VIDEODRIVER']='dummy'
rom=open(ROM,'rb').read()
def eq(a,i): return rom[0x185000+30*i+1+a//8]>>(a&7)&1
n=f'tr{seed}'
rel=[i for i in range(256) if rom[0x185000+30*i]&7==5]
V=[4,5,1,6]
es=R.sample(range(27),4); fich={}
L=['6','poe 1a69 ff ff ff 07']
for k,c in enumerate(V):
    r=[R.choice(rel+[255]*4+[208,209,210]) for _ in range(2)]; e=es[k] if R.random()<.8 else 255
    r=[x if x==255 or eq(c,x) else 255 for x in r]
    L.append(f'poe {0x1600+37*c+0x23:x} {r[0]:02x} {r[1]:02x}'); L.append(f'poe {0x1600+37*c+0x1e:x} {e:02x}'); fich[k]=(r[0],r[1],e)
def t(b,w): L.append('4 '+b); L.append(str(w))
L.append('2'); L.append(f'wram {n}a.bin')
t('X',60)
for _ in range(6): t('DOWN',10)
t('A',30); a=R.randrange(4); d=R.randrange(3); y=R.random()<.5
for _ in range(a): t('RIGHT',8)
t('A',20)
for _ in range(d): t('RIGHT',8)
b=[(a+1+i)%4 for i in range(3)][d]
t('Y' if y else 'A',10)
for q in range(30): L.append('200'); L.append(f'wram {n}q{q}.bin')
open(n+'.txt','w').write('\n'.join(L)+'\n')
subprocess.run([str(RAIZ/'jogo/build/magitek'),ROM,'--dados','dados','--sem-gravar','--estado',S,'--roteiro',n+'.txt'],capture_output=True)
A=open(n+'a.bin','rb').read(); Z=open(n+f'q29.bin','rb').read()
fim=next((q for q in range(30) if all(open(f'{n}q{j}.bin','rb').read()[0x26]==5 for j in range(q,30))),None)
def f(m,k): d=0x1600+37*V[k]; return m[d+0x23],m[d+0x24],m[d+0x1e]
def inv(m):
    c={}
    for i in range(256):
        if m[0x1869+i]!=255: c[m[0x1869+i]]=c.get(m[0x1869+i],0)+m[0x1969+i]
    for k in V:
        for o in list(range(0x1f,0x25)):
            v=m[0x1600+37*k+o]
            if v!=255:c[v]=c.get(v,0)+1
    return c
exp={k:list(f(A,k)) for k in range(4)}
x,z=exp[a][:],exp[b][:]
for s in range(2):
    if x[s]!=255 and eq(V[b],x[s]): exp[b][s]=x[s]; exp[a][s]=255
if x[2]!=255: exp[b][2]=x[2]; exp[a][2]=255
if y:
    for s in range(2):
        if z[s]!=255 and eq(V[a],z[s]): exp[a][s]=z[s]; exp[b][s]=exp[b][s] if exp[b][s]!=z[s] or x[s]==z[s] else 255
    if z[2]!=255: exp[a][2]=z[2]; exp[b][2]=x[2]
got={k:list(f(Z,k)) for k in range(4)}
ok=got==exp; ci=inv(A)==inv(Z)
print(seed,'troca' if y else 'transf',a,'->',b,'OK' if ok and ci else 'ERRO',('bolsa' if not ci else ''),'fim~',(fim+1)*200 if fim is not None else None,'' if ok else (exp,got), [x,z])

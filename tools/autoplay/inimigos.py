"""Lista inimigos e formacoes ainda nao vistos na campanha. Uso: inimigos.py ROM LIBBENCH PASTA_PONTOS SAIDA.tsv [REPLAY.json ...]
Visto = marca do Veldt ($1DDD, formacoes 0-511) em qualquer ponto + formacao pedida ($11E0) com monstros dela em memoria + batalhas dos
relatorios de bancada_replay. Tabelas USA 1.0: formacoes CF6200 (15 bytes), grupos CF4800 (4 x u16), mapas-mundi CF5400, salas CF5600, eventos CF5000.
A marca do Veldt nao cobre chefes, entao um chefe vencido entre dois pontos pode sair como 'nao visto': confira no DIARIO.md."""
import sys,os,glob,json,zipfile,io,contextlib
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); import bancada_replay as b
romf,lib,pp,sai,*js=sys.argv[1:]; rom=open(romf,'rb').read(); u=lambda o:rom[o]|rom[o+1]<<8
nome=lambda i:b.ff6_text(rom[0xFC050+10*i:0xFC050+10*i+10]); pv=lambda i:u(0xF0000+32*i+8); nv=lambda i:rom[0xF0000+32*i+16]
def form(f):
    d=rom[0xF6200+15*f:0xF6200+15*f+15]; return [d[2+s]|((d[14]>>s&1)<<8) for s in range(6) if d[1]>>s&1]
F={f:form(f) for f in range(576)}; c=b.Core(lib,rom); V=set()
for p in glob.glob(pp+'/*.zip'):
    c.load_state(zipfile.ZipFile(p).read('estado.state')); w=c.wram(); V|={f for f in range(512) if w[0x1DDD+f//8]>>(f&7)&1}
    f=w[0x11E0]|w[0x11E1]<<8; ids={w[0x2001+2*s]|w[0x2002+2*s]<<8 for s in range(6)}
    if f<576 and F[f] and set(F[f])<=ids: V.add(f)
M={i for f in V for i in F[f]}
for j in js:
    for t in json.load(open(j))['trechos']:
        for e in t['batalhas']: M|={x['id'] for x in e['inimigos']}; V|={e['formacao']} if e['formacao']<576 and sorted(F[e['formacao']])==sorted(x['id'] for x in e['inimigos']) else set()
G={}
for g in range(256):
    for k in range(4):
        x=u(0xF4800+8*g+2*k)
        for f in range(x&0x7FFF,(x&0x7FFF)+(4 if x&0x8000 else 1)): G.setdefault(f,set()).add(g)
onde={}
for m in range(415): onde.setdefault(rom[0xF5600+m],[]).append('mapa %d'%m)
for i in range(512): onde.setdefault(rom[0xF5400+i],[]).append('%s setor %d,%d'%('mundo da ruina' if i>=256 else 'mundo do equilibrio',(i//4)%8,(i//32)%8))
evt={}
for i in range(256):
    for k in range(2):
        x=u(0xF5000+4*i+2*k)
        for f in range(x&0x7FFF,(x&0x7FFF)+(4 if x&0x8000 else 1)): evt.setdefault(f,set()).add('evento %d'%i)
todos={i for f in F for i in F[f] if nome(i)}; L=[]
for i in sorted(todos-M):
    fs=[f for f in F if i in F[f]]; lug=[]
    for f in fs:
        for g in G.get(f,()): lug+=onde.get(g,[])
        lug+=sorted(evt.get(f,()))
    lug=list(dict.fromkeys(lug)); L.append((i,nome(i),nv(i),pv(i),fs,lug))
L.sort(key=lambda r:(not r[5],r[0]))
with open(sai,'w') as o:
    o.write('id\tnome\tnivel\tpv\tformacoes\tonde (nao diz se ainda da para chegar)\n')
    for r in L: o.write('%d\t%s\t%d\t%d\t%s\t%s\n'%(r[0],r[1],r[2],r[3],','.join(map(str,r[4])),'; '.join(r[5][:14])))
print('monstros em formacoes',len(todos),'vistos',len(todos&M),'faltam',len(L)); print('formacoes vistas',len(V))

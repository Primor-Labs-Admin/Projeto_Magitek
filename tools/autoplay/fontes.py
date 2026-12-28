"""fontes.py ROM LIBBENCH PONTO.zip ITENS.tsv: para cada item ainda FALTA, de quais inimigos ainda encontraveis ele sai (roubo r=raro c=comum, queda) e onde
(V = Veldt, com a marca da formacao acesa; rX,Y = setor do mundo da Ruina e chance; mNNN = sala ligada por portas ao mundo da Ruina), alem de baus fechados e Coliseu."""
import sys,os,zipfile
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); import bancada_replay as b
rom=open(sys.argv[1],'rb').read(); u=lambda o:rom[o]|rom[o+1]<<8; T=b.ff6_text
c=b.Core(sys.argv[2],rom); c.load_state(zipfile.ZipFile(sys.argv[3]).read('estado.state')); w=c.wram()
mon=lambda i:T(rom[0xFC050+10*i:0xFC050+10*i+10])
def nome(i): t=rom[0x12B300+13*i:0x12B300+13*i+13]; return T(t[1:] if t[0]>=0xD0 or t[0]==0xFF else t).strip()
def form(f): d=rom[0xF6200+15*f:0xF6200+15*f+15]; return [d[2+s]|((d[14]>>s&1)<<8) for s in range(6) if d[1]>>s&1]
def grupo(g): return [((x&0x7FFF)+j,(80,80,80,16)[k]/256/(4 if x&0x8000 else 1)) for k in range(4) for x in [u(0xF4800+8*g+2*k)] for j in range(4 if x&0x8000 else 1)]
def saidas(m):
    o=[]
    for B,L,D in ((0x1FBB00,6,2),(0x2DF480,7,3)):
        for a in range(B+u(B+2*m),B+u(B+2*m+2),L): o.append(u(a+D)&0x1FF)
    return o
vis=set(); q=[d for d in saidas(1) if d>2]+[11,12]
while q:
    m=q.pop()
    if m in vis or not 2<m<415: continue
    vis.add(m); q+=saidas(m)
onde={}
V={f for f in range(512) if w[0x1DDD+f//8]>>(f&7)&1}
for f in V: onde.setdefault(f,[]).append('V')
for i in range(256):
    for f,p in grupo(rom[0xF5500+i]): onde.setdefault(f,[]).append('r%d,%d/t%d(%.2f)'%(i//4%8,i//32,i%4,p))
for m in sorted(vis):
    for f,p in grupo(rom[0xF5600+m]): onde.setdefault(f,[]).append('m%d(%.2f)'%(m,p))
FM={}
for f in range(576):
    for i in form(f): FM.setdefault(i,[]).append(f)
fl=w[0x1E40:0x1E70]
for l in open(sys.argv[4]).read().split('\n')[1:]:
    a=l.split('\t')
    if len(a)<6 or a[5]!='FALTA': continue
    i=int(a[0]); o=[]
    for m in range(384):
        if not mon(m): continue
        for k,t in enumerate(('ROUBO raro','ROUBO','QUEDA rara','QUEDA')):
            if rom[0xF3000+4*m+k]==i:
                lu=[]
                for f in FM.get(m,[]): lu+=onde.get(f,[])
                lu=list(dict.fromkeys(lu)); o.append('%s %s(%d) nv%d form%s: %s'%(t,mon(m),m,rom[0xF0000+32*m+16],FM.get(m,[])[:4],' '.join(lu[:9]) or '-'))
    for k in range(255):
        r=rom[0x1FB600+4*k:0x1FB604+4*k]
        if r[2]==i: o.append('COLISEU %s x %s'%(nome(k),mon(r[0])))
    for m in range(415):
        for p in range(u(0x2D82F4+2*m),u(0x2D82F6+2*m),5):
            x,y,f0,f1,it=rom[0x2D8634+p:0x2D8639+p]; f=f0|(f1&1)<<8
            if f1&0x40 and it==i and not fl[f>>3]>>(f&7)&1: o.append('BAU %d (%d,%d) %s'%(m,x,y,'ligada' if m in vis else 'sem porta'))
    print(a[0],a[1]); [print('    ',x) for x in o]

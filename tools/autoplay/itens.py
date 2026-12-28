"""Lista os itens do jogo, o que o grupo tem num ponto, o que ja passou por ele num trecho, o que foi equipado e as fontes na ROM.
Uso: itens.py ROM LIBBENCH PASTA_PONTOS PONTO_BASE PREFIXO SAIDA.tsv
Tambem grava SAIDA-espers.tsv. Conta o ponto-base e todo ponto PREFIXO*. Item obtido e gasto entre dois pontos nao aparece: salve um ponto com ele na mao/no corpo.
Tabelas USA 1.0: itens D85000 (30 bytes), nomes D2B300 (13), lojas C47AC0 (9), roubo/queda CF3000 (4), Coliseu DFB600 (4), baus ED82F4/ED8634."""
import sys,os,glob,zipfile
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); import bancada_replay as b
romf,lib,pp,base,pre,sai=sys.argv[1:7]; rom=open(romf,'rb').read(); u=lambda o:rom[o]|rom[o+1]<<8
def nome(i):
    t=rom[0x12B300+13*i:0x12B300+13*i+13]; return b.ff6_text(t[1:] if t[0]>=0xD0 or t[0]==0xFF else t).strip()
mon=lambda i:b.ff6_text(rom[0xFC050+10*i:0xFC050+10*i+10])
TIPO=['Tool','arma','armadura','escudo','capacete','reliquia','consumo']; PER=['Terra','Locke','Cyan','Shadow','Edgar','Sabin','Celes','Strago','Relm','Setzer','Mog','Gau','Gogo','Umaro']
c=b.Core(lib,rom); tem={}; teve={}; eq={}; ET={}; EE={}
for p in [base]+sorted(os.path.basename(f)[:-4] for f in glob.glob('%s/%s*.zip'%(pp,pre))):
    c.load_state(zipfile.ZipFile('%s/%s.zip'%(pp,p)).read('estado.state')); w=c.wram(); flags=w[0x1E40:0x1E70]
    I={w[0x1869+j]:w[0x1969+j] for j in range(256) if w[0x1869+j]!=255 and w[0x1969+j]}
    if p==base: tem=dict(I)
    for i in I: teve.setdefault(i,p)
    for e in range(27):
        if w[0x1A69+e//8]>>(e&7)&1: ET.setdefault(e,p)
    for k in range(14):
        if w[0x161E+37*k]<27: EE.setdefault(w[0x161E+37*k],'%s@%s'%(PER[k],p))
        for s in range(6):
            i=w[0x161F+37*k+s]
            if i!=255:
                teve.setdefault(i,p); eq.setdefault(i,'%s@%s'%(PER[k],p))
                if p==base: tem[i]=tem.get(i,0)+1
fl={}
def fonte(i,t): fl.setdefault(i,[]).append(t)
for s in range(128):
    for i in rom[0x47AC0+9*s+1:0x47AC0+9*s+9]:
        if i!=255: fonte(i,'loja %d'%s)
for m in range(384):
    if not mon(m): continue
    for k,t in enumerate(('roubo raro','roubo','queda rara','queda')):
        i=rom[0xF3000+4*m+k]
        if i!=255: fonte(i,'%s %s(%d)'%(t,mon(m),m))
for i in range(255):
    r=rom[0x1FB600+4*i:0x1FB604+4*i]
    if r[2]!=255: fonte(r[2],'Coliseu apostando %s contra %s'%(nome(i),mon(r[0])))
for m in range(415):
    a,z=u(0x2D82F4+2*m),u(0x2D82F6+2*m)
    for o in range(a,z,5):
        x,y,f0,f1,i=rom[0x2D8634+o:0x2D8639+o]; f=f0|(f1&1)<<8
        if f1&0x40: fonte(i,'bau mapa %d (%d,%d)%s'%(m,x,y,' ABERTO' if flags[f>>3]>>(f&7)&1 else ''))
n=[0]*5
with open(sai,'w') as o:
    o.write('id\tnome\ttipo\tquem equipa\tno ponto-base\tobtido em\tequipado em\tfontes na ROM (nao diz se ainda da para chegar)\n')
    for i in range(255):
        d=rom[0x185000+30*i:0x18501E+30*i]; t=d[0]&7; q=d[1]|d[2]<<8; e=1<=t<=5; quem=[PER[k] for k in range(14) if q>>k&1] if e else []
        if not nome(i): continue
        f=list(dict.fromkeys(fl.get(i,[]))); n[0]+=1; n[1]+=i in teve; n[2]+=e; n[3]+=i in eq; n[4]+=i in tem
        o.write('\t'.join([str(i),nome(i),TIPO[t] if t<7 else str(t),','.join(quem) or '-',str(tem.get(i,0)),teve.get(i,'FALTA'),eq.get(i,'FALTA') if e else '-','; '.join(f[:12])])+'\n')
with open(sai.replace('.tsv','')+'-espers.tsv','w') as o:
    o.write('id\tesper\tobtido em\tequipado em\n')
    for e in range(27): o.write('%d\t%s\t%s\t%s\n'%(e,b.ff6_text(rom[0x26F6E1+8*e:0x26F6E9+8*e]).strip(),ET.get(e,'FALTA'),EE.get(e,'FALTA')))
print('espers 27 obtidos',len(ET),'equipados',len(EE))
print('itens',n[0],'no ponto-base',n[4],'obtidos no trecho',n[1],'| equipaveis',n[2],'ja equipados',n[3])

"""lista_variacoes.py: escreve ff6/variacoes/lista.tsv = tudo que o jogo pode mostrar (quarta parte), cruzando com feitas.tsv e conferidas.tsv.
Colunas: tipo, item, ponto de partida, ponto, gravacao, conferida, nota. As escolhas saem da ROM (falas com marca de opcao seguidas do comando B6)."""
import os,sys,re,bisect,collections
AP=os.environ['AP']; sys.path.insert(0,AP); import falas
R=open(os.environ['AP_ROM'],'rb').read(); D=os.environ['MAGITEK']+'/ff6/variacoes/'
def tb(p):
    return [l.rstrip('\n').split('\t') for l in open(D+p)] if os.path.exists(D+p) else []
def nome(a,w,i):
    t=lambda v:chr(65+v-0x80) if 0x80<=v<=0x99 else chr(97+v-0x9a) if 0x9a<=v<=0xb3 else chr(48+v-0xb4) if 0xb4<=v<=0xbd else {0xbf:'?',0xbe:'!',0xc4:'-',0xc5:'.',0xc3:"'"}.get(v,' ' if v in(0xff,0xfe) else '')
    return ''.join(map(t,R[a+w*i:a+w*i+w])).strip()
MAG=[nome(0x26F567,7,i) for i in range(54)]; ESP=[nome(0x26F6E1,8,i) for i in range(27)]; LORE=[nome(0x26F9FD,10,i) for i in range(24)]
MON=[nome(0xFC050,10,i) for i in range(384)]; ITE=[nome(0x12B300,13,i) for i in range(256)]
f={x[0]:x for x in tb('feitas.tsv')}; c={x[0]:x for x in tb('conferidas.tsv')}; o=[]; vistos=set()
def p(tipo,item,chave=None,nota=''):
    k=chave or tipo+' '+item; x=f.get(k); vistos.add(k)
    o.append((tipo,item,x[1] if x else '-',x[2] if x else '-',x[3] if x else '-',c.get(x[2],['','-'])[1] if x else '-',x[4] if x and len(x)>4 else nota))
for m in MAG: p('Magia',m)
for e in ESP: p('Esper',e)
for b in 'Pummel,AuraBolt,Suplex,Fire Dance,Mantra,Air Blade,Spiraler,Bum Rush'.split(','): p('Blitz',b)
for b in 'Dispatch,Retort,Slash,Quadra Slam,Empowerer,Stunner,Quadra Slice,Cleave'.split(','): p('SwdTech',b)
for b in 'AutoCrossbow,Bio Blaster,Chain Saw,NoiseBlaster,Flash,Debilitator,Drill,Air Anchor'.split(','): p('Ferramenta',b)
for i,l in enumerate(LORE): p('Lore',l,'Lore %02d'%i)
for d in 'Wind Song,Forest Suite,Desert Aria,Love Sonata,Earth Blues,Water Rondo,Dusk Requiem,Snowman Jazz'.split(','): p('Danca',d)
for i in range(255): p('Rage',MON[i],'Rage '+MON[i])
for s,k in (('Joker Doom',None),('Joker Doom do inimigo',None),('H-Bomb','Slot Trinca de naves'),('Chocobop',None),('7-Flush',None),('Lagomorph',None),('Mega Flare (Bahamut)','Slot Trinca de dragoes'),('Esper sorteado','Slot Trinca de barras')): p('Slot',s,k)
for k in 'Fight,Row,Defend,Steal,Capture,Runic,Runic absorvendo,Sketch,Control,Mimic,Morph,Revert,Leap,Jump,X Magic,GP Rain,Health,Shock,Possess,MagiTek,Fuga (L+R)'.split(','): p('Comando',k)
for k in 'Terra Riot Blade,Locke Mirager,Cyan Back Blade,Shadow Shadow Fang,Edgar Royal Shock,Sabin Tiger Break,Celes Spin Edge,Strago Sabre Soul,Relm Star Prism,Setzer Red Card,Mog Moogle Rush,Gogo Punishing Meteor'.split(','): p('Ataque desesperado',k)
for k in 'Bola de neve (Snowstorm),Charge,Arremesso de amigo'.split(','): p('Umaro',k)
for i in list(range(231,255)): 
    if ITE[i]: p('Item em luta',ITE[i])
for k in f:
    if k.startswith('Arremesso '): p('Arremesso',k[10:])
for i in list(range(231,255)):
    if ITE[i] and ITE[i] not in ('Megalixir','Magicite','Super Ball','Smoke Bomb'): p('Item no menu',ITE[i])     # esses quatro nao tem o bit 40h (uso no menu) na tabela de itens
for k in 'Item,Skills,Equip,Relic,Status,Config,Save,Ordem e fileira,Config janelas e cores,Batalha Active/Wait,Tela de nome,Selecao de grupo,Tela de titulo e abertura,Carregar jogo'.split(','): p('Menu',k)
# lojas da ROM: 128 fichas de 9 bytes em 47AC0
for i in range(128):
    b=R[0x47AC0+9*i:0x47AC0+9*i+9]
    if b[0]&7 and any(x!=255 for x in b[1:]): p('Loja','%03d %s'%(i,', '.join(ITE[x] for x in b[1:] if x!=255)),'Loja %03d'%i)
for k in ('Coliseu: luta ganha','Coliseu: luta perdida','Leilao: lance ganho','Leilao: lance recusado','Leilao: outro comprador','Salvar','Carregar','Tent no ponto de salvamento','Derrota (game over)'): p('Tela',k)
for k in ('Cid salvo','Cid morre','Shadow perdido no Continente Flutuante','Shadow salvo','Cenario Locke primeiro','Cenario Sabin primeiro','Cenario Terra primeiro','Banquete pontuacao baixa','Banquete pontuacao media','Banquete pontuacao maxima','Opera: Celes erra a letra e e expulsa','Opera: tempo esgotado','Vargas com grupo diferente','Final com todos os 14','Final com o grupo minimo (3)','Final sem Terra no grupo','Sonhos do Shadow'): p('Historia',k)
# escolhas: fala com marca de opcao + comando B6
tr=[]
for m in range(415):
    a,b=(R[0x40000+2*m+k]|R[0x40000+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,5): d=R[0x40000+i:0x40000+i+5]; tr.append((d[2]|d[3]<<8|(d[4]&3)<<16,'mapa %d gatilho (%d,%d)'%(m,d[0],d[1])))
    a,b=(R[0x41A10+2*m+k]|R[0x41A10+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,9): d=R[0x41A10+i:0x41A10+i+9]; tr.append((d[0]|d[1]<<8|(d[2]&3)<<16,'mapa %d npc %d (%d,%d)'%(m,16+(i-a)//9,d[4]&127,d[5]&63)))
tr.sort(key=lambda x:x[0]); K=[x[0] for x in tr]
txt={}
for n in range(3000):
    try: t=falas.fala(R,n)
    except Exception: break
    if '{15' in t: txt[n]=t
uso=collections.OrderedDict()
for i in range(0xA0000,0xCE600):
    if R[i] in (0x4B,0x48):
        n=(R[i+1]|R[i+2]<<8)&0x3fff
        if n in txt and 0xB6 in R[i+3:i+12]: uso.setdefault(n,[]).append(i-0xA0000)
for n,L in sorted(uso.items()):
    t=txt[n].split('{15'); q=re.sub(r'\{[0-9a-f ]+\}','',t[0]).replace('\n',' ').strip()[-70:]; j=bisect.bisect_right(K,L[0])-1; onde=sorted({x[1] for x in tr if x[0]==K[j]})[0]
    for k,x in enumerate(t[1:]):
        r=re.sub(r'\{[0-9a-f ]+\}','',x[x.find('}')+1:]).replace('\n',' ').strip(); p('Escolha','%x.%d %s -> %s'%(n,k,q,r),'Escolha %x.%d'%(n,k),'%s (evento %x)'%(onde,L[0]))
for k,x in f.items():
    if k not in vistos: o.append(('Outro',k,x[1],x[2],x[3],c.get(x[2],['','-'])[1],x[4] if len(x)>4 else ''))
imp={tuple(x[:2]):x[2] for x in tb('impossiveis.tsv') if len(x)>2}
with open(D+'lista.tsv','w') as g:
    g.write('tipo\titem\tponto de partida\tponto\tgravacao\tconferida\tnota\n')
    for x in o:
        if x[2]=='-' and (x[0],x[1]) in imp: x=x[:5]+('IMPOSSIVEL',imp[x[:2]])
        g.write('\t'.join(x)+'\n')
T=collections.OrderedDict()
for x in o: a=T.setdefault(x[0],[0,0,0]); a[0]+=1; a[1]+=x[2]!='-'; a[2]+=x[5]=='sim'
for k,v in T.items(): print('%-20s total %3d  feitas %3d  conferidas %3d'%(k,*v))
print('TOTAL',[sum(v[i] for v in T.values()) for i in range(3)])
if len(sys.argv)>1: [print(' ',*x[:2],'|',x[6]) for x in o if x[0].startswith(sys.argv[1]) and x[2]=='-']

p='/home/kronn/magitek/ff6/variacoes/te_over.py'; s=open(p).read()
a=s.index('def foge_('); b=s.index('def volta_gau(')
novo='''def temt(n):
    return next((E.r8(0x1969+j) for j in range(256) if E.r8(0x1869+j)==ITEMS.index(n)),0)
def foge_(lim=5000):
    """formacao fraca: vence; forte: foge. Depois cura com pocoes e, se nao bastar, Tent"""
    f0=E.frames; h=sum(x for x in mhp()[:6] if x<60000); forte=h>1100 or 'Intangir' in mons()
    while forte and inbattle() and E.frames-f0<lim: E.run('L+R',30)
    if inbattle(): q_(S.G['bfight'],20000)
    E.run(0,60)
    if not idle() and mode(4)!='mundo': q_(segue,3000)
    refresh()
    v=lambda: min(hp(c)[0]/hp(c)[1] for c in ORDER)
    if v()<.55 and temt('Potion'): q_(cuida,.8); refresh()
    if v()<.5: q_(descansa); refresh()
    S.G['nn']=S.G.get('nn',0)+1
    if S.G['nn']%6==0: print('   ',S.G['nn'],E.r8(0x1FA5),ORDER,[hp(c)[0] for c in ORDER],[E.r8(0x1608+37*c) for c in ORDER],{n:temt(n) for n in ('Potion','Fenix Down','Tent','Tonic')},gil(),flush=True)
'''
s=s[:a]+novo+s[b:]
s=s.replace("    if c==5: return ('blitz','Suplex'","    if c==11: return ('defende',)\n    if c==5: return ('blitz','Suplex'")
k=s.index("\nS.G['nlv']=0")
s=s[:k]+"\nS.G['nlv']=0; S.G['nn']=0\nprint(com_ramos(veldt_alvo)('var_over_15',15,((219,115),(219,114)),None,'var_overb',3400))\n"
open(p,'w').write(s)

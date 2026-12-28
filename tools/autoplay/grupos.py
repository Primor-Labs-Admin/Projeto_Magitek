"""Grupos de encontro por sala ou setor, com os nomes. Uso: grupos.py ROM m276 m277 r7,1 e2,3 (m=sala, r=mundo da ruina x,y, e=equilibrio) ou --monstro ID"""
import sys,os
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); import bancada_replay as b
rom=open(sys.argv[1],'rb').read(); u=lambda o:rom[o]|rom[o+1]<<8
nome=lambda i:b.ff6_text(rom[0xFC050+10*i:0xFC050+10*i+10])
def form(f):
    d=rom[0xF6200+15*f:0xF6200+15*f+15]; return [nome(d[2+s]|((d[14]>>s&1)<<8)) for s in range(6) if d[1]>>s&1]
def grupo(g): return [(x&0x7FFF)+j for k in range(4) for x in [u(0xF4800+8*g+2*k)] for j in range(4 if x&0x8000 else 1)]
for a in sys.argv[2:]:
    if a[0]=='m': gs=[rom[0xF5600+int(a[1:])]]; ta=[]
    else: x,y=map(int,a[1:].split(',')); o=0xF5400+(256 if a[0]=='r' else 0)+32*y+4*x; gs=list(rom[o:o+4])
    for i,g in enumerate(gs): print(a,'grupo',g,'terreno %d'%i if len(gs)>1 else '',[(f,form(f)) for f in grupo(g)])

dfs_tudo('/tmp/nv/dfs.log', mapas=(mapid(),))
import pickle
s=pickle.load(open('/tmp/nv/dfs.log.seen','rb')); P={k[1] for k in s if k[0]==mapid()}
perto=lambda x,y: any((x+a,y+b) in P for a in (-1,0,1) for b in (-1,0,1))
print('saidas', [(e[0],e[1],e[4],e[5],e[6]) for e in exits() if perto(e[0],e[1])])
print('gat', [(a,b) for a,b,c in triggers() if (a,b) in P])
print('npcs', [(i,x,y) for i,x,y in npcs() if i>=16 and perto(x,y)])
print('baus', [c[:2] for c in chests() if perto(c[0],c[1])])

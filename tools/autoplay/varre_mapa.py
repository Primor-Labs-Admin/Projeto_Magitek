import os, pickle, gc, signal
def dfs_tudo(logf, maxd=900, mapas=(221,225,226,179)):
    gc.collect(); gc.freeze()
    seen={(mapid(),pos(),E.r8(0xB2))}
    def log(s):
        open(logf,'a').write(s+'\n')
    def passo(d):
        m=mapid(); p=pos()
        E.ram[0x1F6E]=0; E.ram[0x1F6F]=0   # sem encontros nas copias descartaveis
        E.press(DIRS[d][2],5,30)
        if mapid()==m and pos()==p:   # porta fechada: o 1o toque so abre
            alvo=(p[0]+DIRS[d][0],p[1]+DIRS[d][1])
            for e in exits():
                for i in range(e[2]):
                    if alvo==((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i)):
                        E.press(DIRS[d][2],20,60); E.run(0,200)
        if assenta():
            for c in (1,4,5,6):   # so nas copias descartaveis da exploracao
                E.ram[0x1609+37*c]=E.ram[0x160B+37*c]; E.ram[0x160A+37*c]=E.ram[0x160C+37*c]&0x3F
        porta=False
        if mapid()==m:
            for e in exits():
                for i in range(e[2]):
                    if pos()==((e[0]+i,e[1]) if e[3] in('p','h') else (e[0],e[1]+i)): porta=True
        if porta:
            for i in range(20):
                if mapid()!=m: break
                E.run(0,20)
            assenta()
        if mapid()!=m or abs(pos()[0]-p[0])+abs(pos()[1]-p[1])>1:
            for i in range(12):
                a=(mapid(),pos()); E.run(0,50)
                assenta()
                if (mapid(),pos())==a and idle(): break
        return (mapid(),pos())!=(m,p)
    def rec(path):
        nonlocal seen
        if len(path)>=maxd: return
        for d in 'LRUD':
            r,w=os.pipe(); pid=os.fork()
            if pid==0:
                os.close(r)
                try:
                    m,p,b2=mapid(),pos(),E.r8(0xB2)
                    def estourou(*a):
                        log('LENTO %d %s %s ev %x modo %s cam %s'%(m,p,d,evp(),mode(),''.join(path+[d]))); os._exit(0)
                    signal.signal(signal.SIGALRM,estourou); signal.alarm(25)
                    mudou=passo(d); signal.alarm(0)
                    if mudou:
                        k=(mapid(),pos(),E.r8(0xB2))   # B2 = andar (por cima ou por baixo da escada)
                        if idle() and pos()!=(0,0):   # aresta do grafo, para caminho mais curto depois (caminho_curto)
                            open(logf+'.ar','a').write('%d %d %d %d %s %d %d %d %d\n'%(m,p[0],p[1],b2,d,k[0],k[1][0],k[1][1],k[2]))
                        if k not in seen and idle() and pos()!=(0,0):
                            seen.add(k)
                            open(logf+'.cam','a').write('%d %d %d %d %s\n'%(k[0],k[1][0],k[1][1],k[2],''.join(path+[d])))
                            if k[0]!=m or abs(k[1][0]-p[0])+abs(k[1][1]-p[1])>2:
                                log('%d %s %s -> %d %s prof %d cam %s'%(m,p,d,k[0],k[1],len(path)+1,''.join(path+[d])))
                            if k[0] in S.G.get('VARRE',mapas): rec(path+[d])
                    with os.fdopen(w,'wb') as f: pickle.dump(seen,f)
                except BaseException as ex:
                    log('ERRO %r'%ex)
                os._exit(0)
            os.close(w)
            with os.fdopen(r,'rb') as f: b=f.read()
            try: os.waitpid(pid,0)
            except ChildProcessError: pass
            if b: seen=pickle.loads(b)
    rec([])
    log('FIM %d quadrados'%len(seen))
    for m in sorted({k[0] for k in seen}):
        t=[k[1] for k in seen if k[0]==m]
        log('mapa %d: %d quadrados x %s-%s y %s-%s'%(m,len(t),min(a for a,b in t),max(a for a,b in t),min(b for a,b in t),max(b for a,b in t)))
    open(logf+'.seen','wb').write(pickle.dumps(seen))
S.G.update(dfs_tudo=dfs_tudo)

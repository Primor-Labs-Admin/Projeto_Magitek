# Busca de caminho em sala com pisos que aparecem e somem: roda numa copia (fork) do emulador,
# guardando o estado inteiro a cada passo e incluindo "esperar" como uma acao.
import os, ctypes as C
_D = {'L': 'LEFT', 'R': 'RIGHT', 'U': 'UP', 'D': 'DOWN'}
def _faz(a):
    if a == 'W': E.run(0, 24)
    else: E.press(_D[a], 5, 30)
def busca_tempo(alvo, mapa_destino=None, maxd=900, limite=1500):
    # busca em profundidade com um processo (fork) por passo: a copia e exata, inclusive o tempo
    import pickle, time
    m0 = mapid(); t0 = time.time()
    def chave():
        return (pos(), E.r8(0x1EBE), E.r8(0x118F) // 12, E.r8(0x1195) // 12, E.r8(0xB2))
    visto = {chave()}
    def rec(path, rastro=()):
        nonlocal visto
        if len(path) >= maxd: return None
        x, y = pos()
        dist = {'R': alvo[0] - x, 'L': x - alvo[0], 'D': alvo[1] - y, 'U': y - alvo[1], 'W': 0}
        for a in sorted('RDLUW', key=lambda a: -((dist[a] > 0) * 2 + (a != 'W'))):
            if time.time() - t0 > limite: return None
            r, w = os.pipe(); pid = os.fork()
            if pid == 0:
                os.close(r); out = (None, visto)
                try:
                    E.ram[0x1F6E] = 0; E.ram[0x1F6F] = 0   # so na copia
                    _faz(a)
                    for i in range(90):
                        if idle() and pos() != (0, 0): break
                        E.run(0, 10)
                    achou = None
                    if mapid() != m0:
                        if mapid() == mapa_destino: achou = (path + a, rastro + ((mapid(), pos(), E.r8(0x1EBE), idle()),))
                    elif pos() == alvo: achou = (path + a, rastro + ((mapid(), pos(), E.r8(0x1EBE), idle()),))
                    elif idle():
                        k = chave()
                        if k not in visto:
                            visto.add(k); achou = rec(path + a, rastro + ((mapid(), pos(), E.r8(0x1EBE), idle()),))
                    out = (achou, visto)
                except BaseException:
                    pass
                with os.fdopen(w, 'wb') as f: pickle.dump(out, f)
                os._exit(0)
            os.close(w)
            with os.fdopen(r, 'rb') as f: b = f.read()
            try: os.waitpid(pid, 0)
            except ChildProcessError: pass
            if b:
                achou, visto = pickle.loads(b)
                if achou: return achou
        return None
    res = rec('')
    if res:
        S.G['rastro'] = res[1]; res = res[0]
    return res or '!%d %s' % (len(visto), sorted({k[0] for k in visto}))
def passo_tempo(a):
    # mesma sequencia de quadros da busca (mode() avanca o jogo, entao so entra se o passo nao terminou)
    _faz(a)
    for i in range(90):
        if idle() and pos() != (0, 0): break
        E.run(0, 10)
    for i in range(40):   # evento com texto: avanca com A (nunca dentro de luta)
        if idle() or E.pcbank() == 0xC1: break
        E.press('A', 3, 30)
    for i in range(8):   # espera o passo acabar (escadas demoram mais)
        p = pos(); E.run(0, 16)
        if pos() == p: break
def segue_tempo(p):
    m0 = mapid()
    for i, a in enumerate(p):
        passo_tempo(a)
        if not idle() and mode() == 'batalha': return 'luta', i, pos()
        if mapid() != m0: return 'mapa', i, mapid(), pos()
    return 'fim', pos()
S.G.update(busca_tempo=busca_tempo, segue_tempo=segue_tempo, passo_tempo=passo_tempo, _faz=_faz)

def busca_curta(alvo, mapa_destino=None, maxn=20000, limite=480):
    # melhor-primeiro com estados em memoria (numa copia): acha caminhos curtos, que pegam menos lutas
    r, w = os.pipe(); pid = os.fork()
    if pid == 0:
        os.close(r); res = '!'
        try:
            import heapq, time
            L = E.l; L.bench_state_dump.restype = C.c_void_p
            snap = lambda: C.string_at(L.bench_state_dump(), L.bench_state_size())
            chave = lambda: (pos(), E.r8(0x1EBE), E.r8(0x118F) // 12, E.r8(0x1195) // 12, E.r8(0xB2))
            m0 = mapid(); fila = [(0, 0, snap(), '')]; visto = {chave()}; n = 0; t0 = time.time()
            while fila and n < maxn and res == '!' and time.time() - t0 < limite:
                _, _, s, path = heapq.heappop(fila)
                for a in 'RDLUW':
                    E._give(L.bench_state_load, s); n += 1
                    E.ram[0x1F6E] = 0; E.ram[0x1F6F] = 0   # so na copia
                    passo_tempo(a)
                    if mapid() != m0:
                        if mapid() == mapa_destino: res = path + a; break
                        continue
                    if pos() == alvo: res = path + a; break
                    if not idle(): continue
                    k = chave()
                    if k not in visto:
                        visto.add(k)
                        h = abs(pos()[0] - alvo[0]) + abs(pos()[1] - alvo[1])
                        heapq.heappush(fila, (h + 0.3 * len(path), n, snap(), path + a))
            if res == '!': res = '!%d %s' % (n, sorted({k[0] for k in visto}))
        except BaseException as ex:
            res = '!erro %r' % ex
        os.write(w, res.encode()[:4000]); os._exit(0)
    os.close(w)
    with os.fdopen(r, 'rb') as f: b = f.read()
    try: os.waitpid(pid, 0)
    except ChildProcessError: pass
    return b.decode()
S.G.update(busca_curta=busca_curta)

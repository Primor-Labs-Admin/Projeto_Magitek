import subprocess, json, time, sys
def ap(code, t=240):
    try:
        return subprocess.run(['/home/claude/projeto_magitek/tools/autoplay/ap'], input=code, capture_output=True, text=True, timeout=t, cwd='/home/claude/projeto_magitek').stdout
    except subprocess.TimeoutExpired:
        return 'TEMPO'
def carrega(n):
    ap("S.restore('%s')" % n); time.sleep(0.8)
    ap(open('/home/claude/ap2/h.py').read())
INFO = "a=alcance(); print('NO'+json.dumps([mapid(),list(pos()),[[list(e[0]),e[1]] for e in a[0]],[list(t) for t in a[1]],[hp(c)[0] for c in (1,4,5,6)]]))"
def info(out):
    for l in out.splitlines():
        if l.startswith('NO'): return json.loads(l[2:])
def sig(i): return (i[0], tuple(tuple(e[0]) for e in i[2]), tuple(tuple(t) for t in i[3]))
carrega('zz2')
i = info(ap("import json\n" + INFO))
vistos = {sig(i)}; fila = [('zz2', i, [])]; n = 0; t0 = time.time()
while fila and time.time() - t0 < 560:
    nome, i, cam = fila.pop(0)
    m, p = i[0], i[1]
    arestas = [('e', e[0], e[1]) for e in i[2] if e[1] != 511 and abs(e[0][0]-p[0]) + abs(e[0][1]-p[1]) > 2]
    arestas += [('t', t, None) for t in i[3] if t != p]
    for tipo, q, dest in arestas:
        if time.time() - t0 > 560: break
        carrega(nome)
        if tipo == 'e':
            cmd = "r=to(%d,at=(%d,%d))\nif mode()=='batalha': bfight(False,20000); E.run(0,100); r=to(%d,at=(%d,%d))" % (dest, q[0], q[1], dest, q[0], q[1])
        else:
            cmd = "walk(lambda a,b:(a,b)==(%d,%d))\nif mode()=='batalha': bfight(False,20000); E.run(0,100); walk(lambda a,b:(a,b)==(%d,%d))" % (q[0], q[1], q[0], q[1])
        out = ap("import json\n" + cmd + "\nE.run(0,200)\nif mode()=='batalha': bfight(False,20000); E.run(0,100)\nif mapid()!=5 and idle(): refresh(); cura_magica()\n" + INFO)
        j = info(out)
        if not j or j[0] == 5:
            print('falha', cam, (m, q), flush=True); continue
        s = sig(j)
        if s in vistos: continue
        vistos.add(s); n += 1; no = 'z%d' % n
        ap("S.ck('%s')" % no)
        print(no, 'de', nome, tipo, q, '-> mapa', j[0], 'pos', j[1], 'saidas', [e[0] for e in j[2]][:8], 'gat', j[3][:6], 'pv', j[4], flush=True)
        fila.append((no, j, cam + [(m, q)]))
        if j[0] in (226, 179):
            print('ACHEI', no, cam + [(m, q)]); sys.exit()
print('parou', len(vistos), 'fila', [f[0] for f in fila])

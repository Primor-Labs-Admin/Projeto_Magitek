"""congela_menu.py INI FIM COMANDO SAIDA [NUCLEO]: refaz a gravacao de FIM a partir do ponto INI ('-' = console ligado) e salva o ponto SAIDA
na primeira luta em que se abre o menu de alguem que tem o COMANDO (numero hexadecimal; mNNN = para no mapa NNN)"""
import sys, os, zipfile, json, ctypes as C
sys.path.insert(0, os.environ['AP']); P = os.environ['AP_RUN'] + '/pontos/%s.zip'
if len(sys.argv) > 5 and not os.environ.get('CM'):
    os.environ.update(CM='1', AP_NUCLEO=os.environ['MAGITEK'] + '/ff6/' + sys.argv[5]); os.execv(sys.executable, [sys.executable] + sys.argv)
import apd
ini, fim, sai = sys.argv[1], sys.argv[2], sys.argv[4]; mapa = int(sys.argv[3][1:]) if sys.argv[3][0] == 'm' else int(sys.argv[3][1:], 16) | 0x10000 if sys.argv[3][0] == 'f' else None; cmd = 0 if mapa is not None else int(sys.argv[3], 16); conta = 0
def log(n): return json.loads(zipfile.ZipFile(P % n).read('log.json'))
def norm(l):
    o = []
    for m, n in l:
        if n <= 0: continue
        if o and o[-1][0] == m: o[-1][1] += n
        else: o.append([m, n])
    return o
srm = zipfile.ZipFile(P % fim).read('inicio.srm'); L = norm(log(fim)); e = apd.Emu(srm); l = e.l
l.bench_state_load.argtypes = [C.c_void_p, C.c_uint32]; l.bench_state_dump.restype = C.c_void_p; f0 = 0
if ini != '-':
    A = norm(log(ini)); f0 = sum(n for _, n in A); k = len(A)
    assert A[:-1] == L[:k-1] and A[-1][0] == L[k-1][0] and A[-1][1] <= L[k-1][1], 'INI nao esta no caminho de FIM'
    assert e._give(l.bench_state_load, zipfile.ZipFile(P % ini).read('estado.state')) == 1
f = 0; x = f0; vistos = set()
for i, (m, n) in enumerate(L):
    f += n
    while x < f:
        k = min(f - x, 4 - x % 4); e.run(m, k); x += k
        if mapa is not None:       # COMANDO = mNNN: para quando o mapa NNN esta aberto ha 200 quadros
            conta = conta + k if (e.r16(0x1F64) & 0x1ff) == mapa else 0
            if mapa & 0x10000:     # COMANDO = fNNN: para quando a fala NNN (hex) esta na tela
                if not (e.r16(0xD0) == mapa & 0xffff and e.r8(0xBA)): continue
            elif conta < 200: continue
        elif e.pcbank() not in (0xC1, 0xC2): continue
        s = e.r8(0x62CA) & 3; c = e.r8(0x3ED8 + 2*s)
        cs = [e.r8(0x202E + 12*s + 3*q) for q in range(4)]
        if e.r8(0x7BCA) and c < 32: vistos.add((c, tuple(cs)))
        if mapa is not None or (e.r8(0x7BCA) and cmd in cs and c < 32):
            z = zipfile.ZipFile(P % sai, 'w', zipfile.ZIP_DEFLATED); z.writestr('estado.state', C.string_at(l.bench_state_dump(), l.bench_state_size()))
            z.writestr('inicio.srm', srm); z.writestr('log.json', json.dumps([list(y) for y in L[:i]] + [[m, n - (f - x)]])); z.close()
            print('congelei', sai, x, 'personagem', c, cs); sys.exit()
print('nao apareceu', x, sorted(vistos)[:12])

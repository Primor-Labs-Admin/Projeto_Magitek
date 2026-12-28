"""Junta registros do nucleo (jogo real 'R' e injecao de estado 'I') com a desmontagem ('D') num mapa unico da ROM.
Uso: junta.py ROM PASTA_REGISTRO PASTA_INJETADO SAIDA_TSV [--sem-injecao]
Le PASTA_REGISTRO/{*.reg,estatico.bin,rotulos.tsv}. A saida so tem enderecos, tamanhos, nomes e tipos; nenhum byte da ROM."""
import bisect, collections, ctypes as C, glob, os, subprocess, sys, tempfile, zipfile
AQ = os.path.dirname(os.path.abspath(__file__)); arg = [x for x in sys.argv[1:] if x[0] != "-"]; romf, preg, pinj, out = arg[:4]
rom = open(romf, "rb").read(); N = 0x300000; os.makedirs(out, exist_ok=True)
so = os.path.join(tempfile.mkdtemp(), "soma.so"); subprocess.run(["cc", "-O3", "-shared", "-fPIC", "-o", so, os.path.join(AQ, "soma.c")], check=True); L = C.CDLL(so)
def le(pasta):
    A = (C.c_uint16 * N)(); Q = (C.c_uint32 * N)(); P = set(); W = 0; S = 0; fs = sorted(glob.glob(os.path.join(pasta, "*.reg")))
    for f in fs:
        z = zipfile.ZipFile(f); L.soma(A, Q, z.read("uso"), z.read("quem"), N)
        P.update(memoryview(z.read("par")).cast("Q")); W |= int.from_bytes(z.read("ram"), "little"); S |= int.from_bytes(z.read("aram"), "little")
    P.discard(0); return A, Q, P, W.to_bytes(0x20000, "little"), S.to_bytes(0x10000, "little"), len(fs)
RA, RQ, RP, RW, RS, rn = le(preg); IA, IQ, IP, IW, IS, in_ = le(pinj) if "--sem-injecao" not in sys.argv else ((C.c_uint16 * N)(), (C.c_uint32 * N)(), set(), bytes(0x20000), bytes(0x10000), 0)
E = open(os.path.join(preg, "estatico.bin"), "rb").read(); info = {l.split("\t")[0]: l.rstrip("\n").split("\t")[1:3] for l in open(os.path.join(AQ, "segmentos.tsv")) if l[0] != "#"}
rot = [l.rstrip("\n").split("\t") for l in open(os.path.join(preg, "rotulos.tsv")) if l[0] != "#"]; rot = [(int(a, 16) - 0xC00000, int(b), s, t, n) for a, b, s, t, n in rot]; ra = [r[0] for r in rot]
seg = {}
for a, b, s, t, n in rot: seg.setdefault(s, [a, a]); seg[s][1] = a + b
seg = sorted((a, b, s) for s, (a, b) in seg.items())
cl = (C.c_uint8 * N)(); L.classe(cl, RA, IA, E, N); K = bytearray(cl)
i = 0
while i < N:   # 64 ou mais bytes iguais, nunca tocados, dentro de um segmento de dado
    j = i + 1
    if K[i] == 6:
        while j < N and K[j] == 6 and rom[j] == rom[i]: j += 1
        if j - i >= 64: K[i:j] = b"\x08" * (j - i)
    i = j
K = bytes(K); cab = ["executado_jogo", "lido_jogo", "executado_injecao", "lido_injecao", "deduzido_codigo", "deduzido_dado", "sem_uso", "repetido"]
def conta(a, b): return [K.count(i, a, b) for i in range(1, 9)]
def pc(x, t): return "%.1f" % (100 * x / t) if t else "-"
def rotulo(o):
    i = bisect.bisect_right(ra, o) - 1; return (rot[i][4].split(" ")[-1] + ("+%X" % (o - ra[i]) if o != ra[i] else "")) if i >= 0 else "?"
def rotina(o):
    i = bisect.bisect_right(ra, o) - 1; return rot[i][4].split(" ")[-1].split("::")[0] if i >= 0 else "?"
with open(os.path.join(out, "por_banco.tsv"), "w") as o:
    o.write("banco\t" + "\t".join(cab) + "\tprovado_jogo_%\tprovado_total_%\tconteudo (segmento: bytes)\n"); T = [0] * 8
    for b in range(48):
        c = conta(b << 16, b + 1 << 16); T = [x + y for x, y in zip(T, c)]
        o.write("%02X\t%s\t%s\t%s\t%s\n" % (0xC0 + b, "\t".join(map(str, c)), pc(c[0] + c[1], 65536), pc(sum(c[:4]), 65536), ", ".join("%s: %d" % (s, min(y, b + 1 << 16) - max(x, b << 16)) for x, y, s in seg if x < b + 1 << 16 and y > b << 16)))
    o.write("TOTAL\t%s\t%s\t%s\t\n" % ("\t".join(map(str, T)), pc(T[0] + T[1], N), pc(sum(T[:4]), N)))
leit = collections.defaultdict(lambda: collections.defaultdict(int))
def pag2seg(p): return [s for x, y, s in seg if x < p + 1 << 8 and y > p << 8]
pgs = {}; LE = collections.defaultdict(collections.Counter)
for i in range(N):
    q = RQ[i] or IQ[i]
    if q and not (RA[i] | IA[i]) & 3: LE[i >> 8][q & 0xFFFFFF] += 1
nome_leitor = {}
def quem(pcv):
    if pcv not in nome_leitor:
        b = pcv >> 16; off = pcv & 0x3FFFFF
        nome_leitor[pcv] = "WRAM:%06X" % pcv if b in (0x7E, 0x7F) else rotina(off) if b >= 0xC0 or pcv & 0x8000 else "WRAM:%06X" % pcv
    return nome_leitor[pcv]
with open(os.path.join(out, "por_segmento.tsv"), "w") as o:
    o.write("inicio\tfim\tbytes\tsegmento\tuso\t" + "\t".join(cab) + "\tprovado_jogo_%\tprovado_total_%\trotinas que leem (bytes, 6 maiores)\tdescricao\n")
    U = collections.defaultdict(lambda: [0] * 9)
    for a, b, s in seg:
        c = conta(a, b); r = collections.Counter()
        for i in range(a, b):
            q = RQ[i] or IQ[i]
            if q and K[i] in (2, 4): r[quem(q & 0xFFFFFF)] += 1
        o.write("%06X\t%06X\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n" % (a + 0xC00000, b + 0xBFFFFF, b - a, s, info[s][0], "\t".join(map(str, c)), pc(c[0] + c[1], b - a), pc(sum(c[:4]), b - a), ", ".join("%s (%d)" % x for x in r.most_common(6)), info[s][1]))
        u = U[info[s][0]]; u[8] += b - a
        for i in range(8): u[i] += c[i]
with open(os.path.join(out, "por_uso.tsv"), "w") as o:
    o.write("uso\tbytes\t" + "\t".join(cab) + "\tprovado_jogo_%\tprovado_total_%\n")
    for k, u in sorted(U.items(), key=lambda t: -t[1][8]): o.write("%s\t%d\t%s\t%s\t%s\n" % (k, u[8], "\t".join(map(str, u[:8])), pc(u[0] + u[1], u[8]), pc(sum(u[:4]), u[8])))
def origem(a, b):
    c = conta(a, b); return "R" if c[0] + c[1] == b - a else "R+" if c[0] + c[1] else "I" if c[2] + c[3] == b - a else "I+" if c[2] + c[3] else "D"
with open(os.path.join(out, "rotulos.tsv"), "w") as o, open(os.path.join(out, "ff6-usa10.mlb"), "w") as m:
    o.write("# origem: R todos os bytes provados jogando; R+ parte; I todos so por injecao de estado; I+ parte; D so deduzido (desmontagem)\n# nomes e tipos: everything8215/ff6 @238a310 (GPL-3.0)\nendereco\tbytes\tsegmento\ttipo\torigem\tnomes\n")
    for a, b, s, t, n in rot:
        g = origem(a, a + b); o.write("%06X\t%d\t%s\t%s\t%s\t%s\n" % (a + 0xC00000, b, s, t, g, n)); m.write("SnesPrgRom:%X:%s:[%s] %s\n" % (a, "".join(x if x.isalnum() else "_" for x in n.split(" ")[-1]), g, t))
buracos = []
i = 0
while i < N:
    if K[i] in (5, 6):
        j = i; k = i
        while j < N and j - k < 16 and K[j] < 7:   # tolera ate 15 bytes provados no meio
            if K[j] in (5, 6): k = j
            j += 1
        buracos.append((i, k + 1)); i = k + 1
    else: i += 1
with open(os.path.join(out, "sem_prova.tsv"), "w") as o:
    o.write("inicio\tfim\tbytes\tsegmento\tuso\tprimeiro rotulo\n")
    for a, b in sorted(buracos, key=lambda t: t[0] - t[1])[:400]:
        s = next((s for x, y, s in seg if x <= a < y), "?"); o.write("%06X\t%06X\t%d\t%s\t%s\t%s\n" % (a + 0xC00000, b + 0xBFFFFF, b - a, s, info.get(s, "?")[0], rotulo(a)))
nunca = []   # rotinas (escopo mais externo) sem nenhum byte executado
por = collections.OrderedDict()
for a, b, s, t, n in rot:
    if info[s][0] != "codigo": continue
    i = [x for x in range(a, a + b) if E[x] in (1, 2)]
    if not i: continue
    r = (s, n.split(" ")[-1].split("::")[0]); p = por.setdefault(r, [a, 0, 0, 0]); p[1] += len(i); p[2] += sum(K[x] == 1 for x in i); p[3] += sum(K[x] == 3 for x in i)
with open(os.path.join(out, "rotinas.tsv"), "w") as o:
    o.write("endereco\tsegmento\trotina\tbytes_de_instrucao\texecutados_jogo\texecutados_injecao\n")
    for (s, n), p in por.items(): o.write("%06X\t%s\t%s\t%d\t%d\t%d\n" % (p[0] + 0xC00000, s, n, *p[1:]))
T = conta(0, N); conf = collections.Counter(); ex = collections.defaultdict(list)
for i in range(N):
    u = RA[i] | IA[i]
    if not u: continue
    k = "dado_deduzido_executado" if u & 1 and E[i] == 3 else "operando_deduzido_executado_como_instrucao" if u & 1 and E[i] == 2 else "sem_uso_mas_usado" if E[i] == 0 else "codigo_sem_linha_resolvido" if u & 1 and E[i] == 5 else "outro_segmento_executado" if u & 1 and E[i] == 4 else "instrucao_lida_como_dado" if u & ~0xF03 and E[i] in (1, 2) else None
    if k: conf[k] += 1; ex[k].append(i)
with open(os.path.join(out, "divergencias.tsv"), "w") as o:
    o.write("tipo\tendereco\trotulo\torigem\tleitor\n")
    for k, l in ex.items():
        ult = -99
        for i in l:
            if i != ult + 1: o.write("%s\t%06X\t%s\t%s\t%s\n" % (k, i + 0xC00000, rotulo(i), "R" if RA[i] else "I", quem((RQ[i] or IQ[i]) & 0xFFFFFF) if RQ[i] or IQ[i] else ""))
            ult = i
ci = sum(1 for x in E if x in (1, 2)); xr = sum(1 for i in range(N) if E[i] in (1, 2) and K[i] == 1); xi = sum(1 for i in range(N) if E[i] in (1, 2) and K[i] == 3)
nr = [n for n, p in por.items() if not p[2] and not p[3]]
assert sum(T) == N and all(sum(conta(b << 16, b + 1 << 16)) == 65536 for b in range(48))
R = ["registros: %d de jogo real, %d de injecao" % (rn, in_), "classes: " + ", ".join("%s=%d" % x for x in zip(cab, T)), "provado jogando: %d (%s%%); com injecao: %d (%s%%); so deduzido: %d (%s%%); sem uso: %d; repetido (provavel sobra): %d" % (T[0] + T[1], pc(T[0] + T[1], N), sum(T[:4]), pc(sum(T[:4]), N), T[4] + T[5], pc(T[4] + T[5], N), T[6], T[7]),
     "instrucoes conhecidas: %d bytes; executadas jogando %s%%, com injecao %s%%" % (ci, pc(xr, ci), pc(xr + xi, ci)), "rotinas: %d; sem nenhuma execucao: %d" % (len(por), len(nr)), "divergencias (bytes): " + str(dict(conf)),
     "programa em RAM (cenas descomprimidas), enderecos com instrucao executada: jogo %d, so injecao %d" % (sum(map(bool, RW)), sum(1 for x, y in zip(RW, IW) if y and not x)),
     "chip de som: programa em C50710-C51EC6 (copiado para 0200-19B6 da RAM do som); instrucoes executadas dentro dele: jogo %d, so injecao %d; fora dele: %d" % (sum(map(bool, RS[0x200:0x19B7])), sum(1 for x, y in zip(RS[0x200:0x19B7], IS[0x200:0x19B7]) if y and not x), sum(1 for x in range(0x10000) if (RS[x] or IS[x]) and not 0x200 <= x < 0x19B7)), "pares leitor/pagina: jogo %d, injecao novos %d" % (len(RP), len(IP - RP))]
LEG = """
LEGENDA (cada byte entra em uma so classe; executado vale mais que lido; instrucao apenas lida continua 'deduzido_codigo')
executado_jogo / lido_jogo: PROVA. O nucleo registrou o byte sendo executado / lido (CPU ou DMA) num trecho jogado so com botoes.
executado_injecao / lido_injecao: PROVA MAIS FRACA. O codigo do jogo usou o byte, mas a situacao foi criada escrevendo na memoria de uma copia (tools/rommap/injeta.py).
deduzido_codigo / deduzido_dado: DEDUCAO. So a desmontagem everything8215/ff6 @238a310 (GPL-3.0) diz o que e; ela remonta a ROM com 8 bytes diferentes.
sem_uso: fora de todos os segmentos da desmontagem e nunca tocado.
repetido: dentro de um segmento de dado, nunca tocado, 64 ou mais bytes iguais seguidos; provavel sobra, mas pode ser area vazia de um desenho.
Um byte lido por DMA pode ser sobra de uma copia de tamanho fixo; por isso 'lido' prova o uso do bloco, nao o formato.
ARQUIVOS: por_banco, por_segmento, por_uso (tabelas); rotulos.tsv (todos os rotulos, com tipo e origem); ff6-usa10.mlb (os mesmos rotulos no formato do depurador Mesen);
rotinas.tsv (cada rotina e quanto dela executou); sem_prova.tsv (maiores blocos so deduzidos); divergencias.tsv (onde o jogo e a desmontagem discordam). ROM: FF3 USA 1.0, 3 MB, enderecos C00000-EFFFFF.
"""
open(os.path.join(out, "resumo.txt"), "w").write("\n".join(R) + "\n" + LEG); print("\n".join(R))

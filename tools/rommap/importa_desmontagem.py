"""Le a desmontagem ja montada (everything8215/ff6, GPL-3.0) e grava so enderecos, tamanhos, nomes e tipos.
Uso: importa_desmontagem.py PASTA_FF6_MONTADA ROM SAIDA_DIR   (le build/en/rom/ff6-en.{sfc,dbg}; nao altera a pasta)
Saida: rotulos.tsv (endereco, bytes ate o proximo, segmento, tipo, nome) e estatico.bin (1 byte por byte da ROM).
estatico: 0 fora de segmento, 1 inicio de instrucao, 2 resto da instrucao, 3 dado, 4 segmento de dado, 5 segmento de codigo sem linha."""
import collections, os, re, sys
AQ = os.path.dirname(os.path.abspath(__file__)); src, romf, out = sys.argv[1:4]; rom = open(romf, "rb").read()
B = os.path.join(src, "build/en/rom/ff6-en"); mont = open(B + ".sfc", "rb").read()
dif = [0xC00000 + i for i in range(len(rom)) if rom[i] != mont[i]]
print("remontada x original: %d bytes diferentes de %d: %s" % (len(dif), len(rom), " ".join("%06X" % x for x in dif[:20])))
OPS = set("adc and asl bcc bcs beq bit bmi bne bpl bra brk brl bvc bvs clc cld cli clv cmp cop cpx cpy dec dex dey eor inc ina dea inx iny jml jmp jsl jsr lda ldx ldy lsr mvn mvp nop ora pea pei per pha phb phd phk php phx phy pla plb pld plp plx ply rep rol ror rti rtl rts sbc sec sed sei sep sta stp stx sty stz tax tay tcd tcs tdc trb tsb tsc tsx txa txs txy tya tyx wai wdm xba xce sta blt bge tad tas tda tsa swa".split())
seg, spans, files, lines, syms, scopes = {}, {}, {}, [], [], {}
rx = re.compile(r'(\w+)=("[^"]*"|[^,\n]*)')
for l in open(B + ".dbg"):
    k, _, r = l.partition("\t")
    if k == "span":
        d = dict(rx.findall(r)); spans[int(d["id"])] = (int(d["seg"]), int(d["start"]), int(d["size"]), "type" in d)
    elif k in ("seg", "file", "line", "scope") or (k == "sym" and "type=lab" in r):
        d = {a: b.strip('"') for a, b in rx.findall(r)}
        if k == "seg": seg[int(d["id"])] = (d["name"], int(d["start"], 16), int(d["size"], 16))
        elif k == "file": files[int(d["id"])] = d["name"]
        elif k == "scope": scopes[int(d["id"])] = (d["name"], int(d.get("parent", -1)))
        elif k == "line":
            if "span" in d: lines.append((int(d["file"]), int(d["line"]), [int(x) for x in d["span"].split("+")]))
        else: syms.append(d)
E = bytearray(0x300000); nome_seg = [None] * 0x3000   # por pagina nao serve: usa intervalos
S = sorted((a, n, s) for n, a, s in seg.values() if 0xC00000 <= a < 0xF00000 and s)
for a, n, s in S:
    for i in range(a - 0xC00000, a - 0xC00000 + s): E[i] = 4
txt = {}
def fonte(f, n):
    if f not in txt:
        p = os.path.join(src, files[f]); txt[f] = open(p, encoding="utf-8", errors="replace").read().split("\n") if os.path.exists(p) and not p.endswith((".lz", ".gfx", ".bin")) else []
    return txt[f][n - 1] if 0 < n <= len(txt[f]) else ""
rl = re.compile(r"^\s*(?:@?[\w@]*:+\s*)?\.?(?:a8|a16|i8|i16)?\s*([a-zA-Z_.]\w*)"); ins = []; dad = []
for f, n, sp in lines:
    m = rl.match(fonte(f, n).split(";")[0]); op = m.group(1).lower() if m else ""
    for x in sp:
        g, st, sz, ty = spans[x]; a = seg[g][1] + st - 0xC00000
        if not 0 <= a < 0x300000: continue
        (ins if op in OPS and sz <= 4 and not ty else dad if ty or op.startswith(".") else [None]).append((a, sz)) if op else None
for a, sz in dad:
    if sz < 0x20000:
        for i in range(a, a + sz): E[i] = 3
for a, sz in ins:
    E[a] = 1
    for i in range(a + 1, a + sz): E[i] = 2
uso = {l.split("\t")[0]: l.rstrip("\n").split("\t")[1] for l in open(os.path.join(AQ, "segmentos.tsv")) if l[0] != "#"}
for a, n, s in S:
    if uso.get(n) == "codigo":
        for i in range(a - 0xC00000, a - 0xC00000 + s): E[i] = 5 if E[i] == 4 else E[i]
open(os.path.join(out, "estatico.bin"), "wb").write(E)
falta = [n for _, n, _ in S if n not in uso]; assert not falta, falta
def qual(d):
    p = []; s = int(d.get("scope", 0))
    while s > 0: 
        n, s2 = scopes[s]; 
        if n: p.append(n)
        s = s2
    return "::".join(p[::-1] + [d["name"]])
R = {}
for d in syms:
    if "val" not in d or "seg" not in d or d["name"].startswith(("@", "LOCAL-")): continue
    v = int(d["val"], 16)
    if 0xC00000 <= v < 0xF00000: R.setdefault(v, []).append(qual(d))
for a, n, s in S: R.setdefault(a, []).insert(0, "seg." + n)
ks = sorted(R); k = 0; T = ["instrucao" if E[i] == 1 else 0 for i in ()]
with open(os.path.join(out, "rotulos.tsv"), "w") as o:
    o.write("# endereco\tbytes_ate_o_proximo\tsegmento\ttipo\tnomes   (origem: desmontagem everything8215/ff6 @238a310, GPL-3.0; so enderecos e nomes)\n")
    for a, n, s in S:
        e = a + s
        while k < len(ks) and ks[k] < a: k += 1
        while k < len(ks) and ks[k] < e:
            v = ks[k]; prox = min(ks[k + 1] if k + 1 < len(ks) else e, e); c = E[v - 0xC00000]
            o.write("%06X\t%d\t%s\t%s\t%s\n" % (v, prox - v, n, "codigo" if c == 1 else "dado" if uso[n] == "codigo" else uso[n], " ".join(dict.fromkeys(R[v])))); k += 1
c = collections.Counter(E); print("rotulos", len(R), "| fora de segmento", c[0], "| instrucoes", c[1], "bytes de instrucao", c[1] + c[2], "| dado", c[3], "| segmento de dado", c[4], "| codigo sem linha", c[5])
fora = []; i = 0
while i < 0x300000:
    if E[i] == 0:
        j = i
        while j < 0x300000 and E[j] == 0: j += 1
        fora.append((i, j - i, len(set(rom[i:j])))); i = j
    else: i += 1
print("fora de segmento, com mais de 1 valor de byte:", [("%06X" % (0xC00000 + a), n) for a, n, v in fora if v > 1])
for n in ("field_code", "btlgfx_code", "battle_code", "btlgfx_code_far", "menu_code", "world_code", "sound_code", "decompress_code"):
    a, s = next((a - 0xC00000, s) for a, m, s in S if m == n); q = collections.Counter(E[a:a + s]); print("  %-16s %s" % (n, dict(q)))

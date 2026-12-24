"""Levantamento de graficos: para cada dump de VRAM (tools/ppu_dump.c) acha, byte a byte, os tiles 4bpp dentro da ROM
e junta sequencias de tiles consecutivos em "blocos". Saida: so enderecos e contagens (nenhum pixel, nenhuma imagem).
Uso: python3 -I tools/gfx_survey.py DIR_DOS_DUMPS ROM SAIDA.json"""
import sys, json, glob, re, collections
import numpy as np
dumps, romp, out = sys.argv[1], sys.argv[2], sys.argv[3]
rom = open(romp, "rb").read(); rom = rom[512:] if len(rom) == 3145728 + 512 else rom
idx = collections.defaultdict(list)
for o in range(0, len(rom) - 32, 2):
    k = rom[o:o+32]
    if len(set(k)) > 4:
        l = idx[k]
        if len(l) < 8: l.append(o)
frames = sorted(int(re.search(r"f(\d+)_vram", p)[1]) for p in glob.glob(dumps + "/f*_vram.bin"))
blocks = {}; per = []
for f in frames:
    v = np.fromfile(f"{dumps}/f{f}_vram.bin", dtype=np.uint8); nt = len(v) // 32; hit = [None]*nt; tot = ach = 0
    for t in range(nt):
        k = bytes(v[t*32:t*32+32])
        if len(set(k)) <= 4: continue
        tot += 1; c = idx.get(k)
        if c: ach += 1; hit[t] = c
    per.append(dict(quadro=f, tiles_com_conteudo=tot, achados_na_rom=ach))
    t = 0
    while t < nt:
        if hit[t]:
            for o in hit[t]:
                n = 1
                while t+n < nt and hit[t+n] and (o + 32*n) in hit[t+n]: n += 1
                if n >= 4:
                    b = blocks.setdefault(o, dict(rom=o, snes=f"${0xC0+(o>>16):02X}:{o&0xFFFF:04X}", tiles=0, quadros=[]))
                    b["tiles"] = max(b["tiles"], n); b["quadros"].append(f)
            t += 1
        else: t += 1
# funde blocos sobrepostos
bl = sorted(blocks.values(), key=lambda b: b["rom"]); merged = []
for b in bl:
    end = b["rom"] + 32*b["tiles"]
    if merged and b["rom"] <= merged[-1]["fim"]:
        m = merged[-1]; m["fim"] = max(m["fim"], end); m["quadros"] = sorted(set(m["quadros"] + b["quadros"]))
    else: merged.append(dict(rom=b["rom"], fim=end, quadros=list(b["quadros"])))
for m in merged: m["tiles"] = (m["fim"]-m["rom"])//32; m["snes"] = f"${0xC0+(m['rom']>>16):02X}:{m['rom']&0xFFFF:04X}"; m["n_quadros"] = len(m["quadros"]); m["quadros"] = m["quadros"][:6]
res = dict(quadros_analisados=len(frames), por_quadro=per, blocos=merged,
           media_achados_pct=round(100*sum(p["achados_na_rom"] for p in per)/max(1, sum(p["tiles_com_conteudo"] for p in per)), 1))
json.dump(res, open(out, "w"), ensure_ascii=False)
print("quadros", len(frames), "| blocos", len(merged), "| tiles com conteudo achados na ROM:", res["media_achados_pct"], "%")

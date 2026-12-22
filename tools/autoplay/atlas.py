"""Levanta da ROM (USA 1.0), para uma lista de mapas, as saidas, os gatilhos de evento e os baus.
Uso: python3 -I tools/autoplay/atlas.py ROM mapa [mapa...] [--nomes]   (sem --nomes sai so numero)"""
import json, sys, zlib


def txt(b):
    o = []
    for v in b:
        if 0x80 <= v <= 0x99: o.append(chr(65 + v - 0x80))
        elif 0x9A <= v <= 0xB3: o.append(chr(97 + v - 0x9A))
        elif 0xB4 <= v <= 0xBD: o.append(chr(48 + v - 0xB4))
        elif v in (0xFE, 0xFF): o.append(' ')
        else: o.append({0xBE: '!', 0xBF: '?', 0xC1: ':', 0xC3: "'", 0xC4: '-', 0xC5: '.'}.get(v, '~'))
    return ''.join(o).strip()


def rng(R, base, m, data=None):
    p0 = R[base + 2 * m] | R[base + 2 * m + 1] << 8; p1 = R[base + 2 * m + 2] | R[base + 2 * m + 3] << 8
    d = base if data is None else data
    return d + p0, d + p1


def atlas(R, m, nomes=False):
    out = {"mapa": m, "saidas": [], "gatilhos": [], "baus": []}
    a, b = rng(R, 0x1FBB00, m)
    for o in range(a, b, 6):
        out["saidas"].append({"x": R[o], "y": R[o + 1], "destino": (R[o + 2] | R[o + 3] << 8) & 0x1FF, "dx": R[o + 4], "dy": R[o + 5]})
    a, b = rng(R, 0x2DF480, m)
    for o in range(a, b, 7):
        out["saidas"].append({"x": R[o], "y": R[o + 1], "comprimento": (R[o + 2] & 0x7F) + 1, "vertical": bool(R[o + 2] & 0x80),
                              "destino": (R[o + 3] | R[o + 4] << 8) & 0x1FF, "dx": R[o + 5], "dy": R[o + 6]})
    a, b = rng(R, 0x40000, m)
    for o in range(a, b, 5):
        out["gatilhos"].append({"x": R[o], "y": R[o + 1], "evento": "CA%04X" % (R[o + 2] | R[o + 3] << 8 | R[o + 4] << 16) if R[o + 4] == 0 else "%06X" % (0xCA0000 + (R[o + 2] | R[o + 3] << 8 | R[o + 4] << 16))})
    a, b = rng(R, 0x2D82F4, m, 0x2D8634)
    for o in range(a, b, 5):
        c = {"x": R[o], "y": R[o + 1], "tipo": R[o + 3] >> 1, "conteudo": R[o + 4]}
        if nomes and (R[o + 3] >> 1) & 0x20: c["nome"] = txt(R[0x12B300 + 13 * R[o + 4] + 1:0x12B300 + 13 * R[o + 4] + 13])
        out["baus"].append(c)
    return out


if __name__ == "__main__":
    R = open(sys.argv[1], "rb").read(); assert zlib.crc32(R) == 0xA27F1C7A
    nomes = "--nomes" in sys.argv
    print(json.dumps([atlas(R, int(m), nomes) for m in sys.argv[2:] if m != "--nomes"], ensure_ascii=False, indent=1))

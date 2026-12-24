"""Monta o registro de inimigos encontrados numa gravacao: ids lidos da RAM de batalha (tools/enemy_scan.c),
nomes e PV lidos da propria ROM. Saida so com ids, enderecos, nomes e contagens (sem graficos).
Uso: python3 -I tools/enemy_registry.py inimigos.log ROM SAIDA.json
Tabelas na ROM (FF3 USA 1.0, arquivo): nomes 0xFC050 + 10*id (texto FF6); estatisticas 0xF0000 + 32*id (PV = palavra no byte 8)."""
import re, sys, json, collections
log, romp, out = sys.argv[1:4]
rom = open(romp, "rb").read(); rom = rom[512:] if len(rom) == 3145728 + 512 else rom
def dec(b):
    o = ""
    for c in b:
        if c == 0xFF: break
        o += chr(65+c-0x80) if 0x80 <= c <= 0x99 else chr(97+c-0x9A) if 0x9A <= c <= 0xB3 else str(c-0xB4) if 0xB4 <= c <= 0xBD else " " if c == 0xFE else "-" if c in (0xC4, 0xC5) else "<%02X>" % c
    return o
E = {}; bat = []; prev = -999
for l in open(log):
    m = re.match(r"(\d+) map=(\d+) form=(\d+):(.*)", l)
    if not m: continue
    f, mp, fm = int(m[1]), int(m[2]), int(m[3]); ens = [(int(a), int(b), int(c)) for a, b, c in re.findall(r"\[\d id=(\d+) hp=(\d+)/(\d+)\]", m[4])]
    if f - prev > 60: bat.append(dict(ini=f, ids=set(), form=fm, map=mp))
    prev = f
    for i, h, mh in ens:
        bat[-1]["ids"].add(i)
        d = E.setdefault(i, dict(primeiro_quadro=f, ultimo_quadro=f, mapas=set(), formacoes=set(), pv_max_observado=set()))
        d["ultimo_quadro"] = f; d["mapas"].add(mp); d["formacoes"].add(fm); d["pv_max_observado"].add(mh)
res = []
for i, d in sorted(E.items(), key=lambda x: x[1]["primeiro_quadro"]):
    pv = rom[0xF0000+32*i+8] | rom[0xF0000+32*i+9] << 8
    res.append(dict(id=i, nome=dec(rom[0xFC050+10*i:0xFC050+10*i+10]), endereco_nome=f"0x{0xFC050+10*i:06X}", endereco_estatisticas=f"0x{0xF0000+32*i:06X}",
        primeiro_quadro=d["primeiro_quadro"], ultimo_quadro=d["ultimo_quadro"], batalhas=sum(1 for b in bat if i in b["ids"]), mapas=sorted(d["mapas"]), formacoes=sorted(d["formacoes"]),
        pv_max_observado=sorted(d["pv_max_observado"]), pv_tabela_rom=pv, pv_confere=pv in d["pv_max_observado"]))
json.dump(dict(batalhas_detectadas=len(bat), inimigos=res), open(out, "w"), ensure_ascii=False, indent=1)
print(len(res), "inimigos;", sum(r["pv_confere"] for r in res), "com PV conferindo;", len(bat), "batalhas")

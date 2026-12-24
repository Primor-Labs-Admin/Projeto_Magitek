#!/usr/bin/env python3
"""Registro dos roteiros de IA dos 384 inimigos, lido da ROM do usuario pelo modulo nativo magitek_ai.
Saidas:
  --publico  : so enderecos, tamanhos e ids numericos (pode ir ao GitHub). Nao inclui nomes nem bytes do jogo.
  --privado  : inclui nomes de inimigos/ataques e bytes dos roteiros (fica fora do repositorio, ex.: /tmp).
Uso: ai_registry.py ROM --trace leituras.log --publico docs/gd210/ia_registro.json --privado /tmp/ai/ia_privado.json"""
import argparse, ctypes, json, re, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
class Scripts(ctypes.Structure):
    _fields_ = [("main_off", ctypes.c_uint32), ("main_len", ctypes.c_uint32), ("counter_off", ctypes.c_uint32), ("counter_len", ctypes.c_uint32)]
def dec(b):
    o = ""
    for x in b:
        if x == 0xFF: break
        o += chr(65+x-0x80) if 0x80 <= x <= 0x99 else chr(97+x-0x9A) if 0x9A <= x <= 0xB3 else str(x-0xB4) if 0xB4 <= x <= 0xBD else "-" if x in (0xC4, 0xC5) else " " if x == 0xFE else "?"
    return o
def main():
    ap = argparse.ArgumentParser(); ap.add_argument("rom"); ap.add_argument("--trace"); ap.add_argument("--publico"); ap.add_argument("--privado"); a = ap.parse_args()
    subprocess.run(["make", "-C", str(ROOT / "native")], check=True, capture_output=True)
    L = ctypes.CDLL(str(ROOT / "native/build/libmagitek.so"))
    L.magitek_ai_scripts_of.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.POINTER(Scripts)]
    L.magitek_ai_attacks_of.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_char_p, ctypes.c_uint]
    L.magitek_ai_attack_name.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_char_p, ctypes.c_size_t]
    rom = Path(a.rom).read_bytes(); spans = {}; rows = []
    for i in range(384):
        s = Scripts(); assert L.magitek_ai_scripts_of(rom, len(rom), i, ctypes.byref(s)), i
        buf = ctypes.create_string_buffer(64); n = L.magitek_ai_attacks_of(rom, len(rom), i, buf, 64)
        spans[i] = (s.main_off, s.counter_off + s.counter_len)
        rows.append({"id": i, "script_principal": [s.main_off, s.main_len], "script_contra": [s.counter_off, s.counter_len], "ataques_ids": list(buf.raw[:n])})
    seen = {}
    if a.trace:
        cur = set()
        for line in open(a.trace):
            m = re.match(r"(\d+) ENEMIES(.*)", line)
            if m: cur = {int(x.split("=")[1]) for x in m.group(2).split()}; continue
            m = re.match(r"(\d+) @([0-9a-f]{4}): (.*)", line.rstrip("\n"))
            if not m or int(m.group(2), 16) < 0x8700: continue
            ad = 0xF0000 + int(m.group(2), 16); n = len(m.group(3).split())
            for i in cur:
                if spans[i][0] <= ad and ad + n <= spans[i][1]: seen[i] = seen.get(i, 0) + 1
    for r in rows:
        r["script_lido_em_batalha"] = seen.get(r["id"], 0)                    # leituras reais do CPU dentro do roteiro
        r["ataque_executado_confirmado"] = None                                  # ainda nao medido (ver docs)
    pub = {"fonte": "tools/ai_registry.py + native/src/magitek_ai.c", "inimigos": rows,
           "resumo": {"inimigos": 384, "com_leitura_em_batalha": len(seen), "ataques_ids_distintos": len({x for r in rows for x in r["ataques_ids"]})}}
    if a.publico: Path(a.publico).write_text(json.dumps(pub, indent=1))
    if a.privado:
        priv = []
        for r in rows:
            i = r["id"]; nm = dec(rom[0xFC050+10*i:0xFC050+10*i+10]); atk = []
            for x in r["ataques_ids"]:
                b = ctypes.create_string_buffer(16); ok = L.magitek_ai_attack_name(rom, len(rom), x, b, 16); atk.append([x, b.value.decode() if ok else None])
            priv.append({**r, "nome": nm, "ataques": atk, "bytes_principal": rom[r["script_principal"][0]:r["script_principal"][0]+r["script_principal"][1]].hex(" "),
                         "bytes_contra": rom[r["script_contra"][0]:r["script_contra"][0]+r["script_contra"][1]].hex(" ")})
        Path(a.privado).write_text(json.dumps(priv, indent=1, ensure_ascii=False))
    print(json.dumps(pub["resumo"]))
main()

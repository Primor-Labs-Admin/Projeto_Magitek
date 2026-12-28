"""Refaz a lista de funcoes de native/include/magitek_c0.h, magitek_c1.h e magitek_ee.h a partir dos .c."""
import re
from pathlib import Path

NATIVO = Path(__file__).resolve().parents[2] / "native"

for banco in ("c0", "c1", "ee"):
    h = NATIVO / f"include/magitek_{banco}.h"
    s, novo = h.read_text(), ""
    for c in sorted((NATIVO / "src").glob(f"magitek_{banco}*.c"), key=lambda p: p.stem):
        novo += f"/* ---- {c.name} ---- */\n"
        for f in re.findall(rf"^((?:void|unsigned|uint8_t|uint16_t) mg_{banco}_[^{{;]*?\))\{{", c.read_text(), re.M):
            if "set_module_hook" not in f: novo += f + ";\n"
    ini, fim = s.index(f"/* ---- magitek_{banco}.c ---- */"), s.index("/* ---- fim ---- */")
    h.write_text(s[:ini] + novo + s[fim:])

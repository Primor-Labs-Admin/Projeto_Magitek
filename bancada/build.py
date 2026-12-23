"""Junta a pagina e o nucleo wasm num unico HTML. Uso: python3 -I build.py bancada_ff6.html build/core.wasm build/index.html
A pagina embute so codigo (emulador). Nunca contem ROM, save ou imagens do jogo."""
import base64, datetime, subprocess, sys, os
tpl, wasm, out = sys.argv[1:4]
html = open(tpl, encoding="utf-8").read()
b64 = base64.b64encode(open(wasm, "rb").read()).decode("ascii")
try:
    rev = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True, cwd=os.path.dirname(os.path.abspath(tpl))).stdout.strip() or "local"
except OSError:
    rev = "local"
info = "%s · %s" % (rev, datetime.date.today().isoformat())
assert html.count("__CORE_WASM_BASE64__") == 1
html = html.replace("__CORE_WASM_BASE64__", b64).replace("__BUILD_INFO__", info)
open(out, "w", encoding="utf-8").write(html)
print("%s: %d KB (wasm %d KB), build %s" % (out, len(html) // 1024, len(b64) * 3 // 4 // 1024, info))

"""Teste ponta a ponta da Bancada FF6 num Chrome real (sem janela).
Uso: python3 tests/page_test.py build/index.html ROM ../oracle/lakesnes_libretro.so
Prova: save do jogo e 3 espacos funcionam; o pacote baixado e um zip valido; e a gravacao do pacote,
reproduzida no oraculo (libretro), refaz exatamente a mesma WRAM que a pagina tinha."""
import sys, zlib, zipfile, io, re, tempfile, os
from pathlib import Path
from playwright.sync_api import sync_playwright
page_html, rom, core = map(Path, sys.argv[1:4])
ROOT = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT))
from magitek.libretro_host import LibretroHost
fails = 0
def ok(c, msg):
    global fails; print(("OK   " if c else "FALHA"), msg); fails += 0 if c else 1
BTN = ["B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R"]
tmp = Path(tempfile.mkdtemp())
with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome", args=["--no-sandbox"])
    pg = b.new_context(accept_downloads=True, viewport={"width": 1100, "height": 900}).new_page()
    errs = []; pg.on("pageerror", lambda e: errs.append(str(e))); pg.on("console", lambda m: errs.append(m.text) if m.type == "error" else None)
    pg.goto("file://" + str(page_html.resolve()))
    pg.set_input_files("#rom", str(rom)); pg.wait_for_function("!document.querySelector('#start').disabled")
    ok("ROM conferida" in pg.inner_text("#romMsg"), "ROM aceita (CRC conferido)")
    # ROM errada e recusada
    bad = tmp / "bad.sfc"; bad.write_bytes(b"\0" * 3145728); pg.set_input_files("#rom", str(bad)); pg.wait_for_timeout(300)
    ok(pg.is_disabled("#start") and "não é a ROM" in pg.inner_text("#romMsg"), "ROM errada recusada")
    pg.set_input_files("#rom", str(rom)); pg.wait_for_function("!document.querySelector('#start').disabled")
    pg.click("#start"); pg.wait_for_function("window.ffBench.trechos().length===1")
    pg.click("#play"); ok(pg.inner_text("#play") == "Rodar", "pausado (o teste conduz os quadros)")
    # cena 1: marca, jogo, marca
    pg.select_option("#sel", "0"); pg.click("#mkStart")
    pg.evaluate("window.ffBench.runFrames(700)")
    # Start apertado e solto (menu de titulo) + A
    pg.evaluate("window.ffBench.runFrames(6, 1<<3)"); pg.evaluate("window.ffBench.runFrames(90)")
    pg.click("#mkEnd"); ok(pg.evaluate("window.ffBench.done()") == [0], "cena marcada como feita")
    # espaco 1: salvar, andar, carregar -> WRAM igual ao momento do save
    h_save = pg.evaluate("window.ffBench.wramHash()")
    pg.click("#slots button[data-a=save][data-i='0']")
    pg.evaluate("window.ffBench.runFrames(120, 1<<8)")
    ok(pg.evaluate("window.ffBench.wramHash()") != h_save, "o jogo mudou depois do save")
    pg.click("#slots button[data-a=load][data-i='0']")
    ok(pg.evaluate("window.ffBench.wramHash()") == h_save, "carregar o espaço 1 volta exatamente ao instante salvo")
    ok(pg.evaluate("window.ffBench.trechos().length") == 2, "carregar estado abriu um novo trecho")
    # espacos 2 e 3 independentes
    pg.evaluate("window.ffBench.runFrames(30)"); pg.click("#slots button[data-a=save][data-i='1']"); hs2 = pg.evaluate("window.ffBench.wramHash()")
    pg.evaluate("window.ffBench.runFrames(30)"); pg.click("#slots button[data-a=save][data-i='2']"); hs3 = pg.evaluate("window.ffBench.wramHash()")
    pg.click("#slots button[data-a=load][data-i='1']"); ok(pg.evaluate("window.ffBench.wramHash()") == hs2, "espaço 2 carrega o seu estado")
    pg.click("#slots button[data-a=load][data-i='2']"); ok(pg.evaluate("window.ffBench.wramHash()") == hs3 and hs2 != hs3, "espaço 3 carrega o seu estado (diferente do 2)")
    # baixar estado do espaco
    with pg.expect_download() as d: pg.click("#slots button[data-a=dl][data-i='0']")
    z = zipfile.ZipFile(d.value.path()); ok(z.testzip() is None and z.namelist() == ["estado.state"] and z.read("estado.state")[:4] == b"LSSF", "estado baixado: .zip válido com estado.state")
    # save do jogo: gravar um save conhecido (via arquivo deflated) e baixar de volta
    fake = bytes((i * 7 + 3) & 255 for i in range(8192)); sz = io.BytesIO()
    with zipfile.ZipFile(sz, "w", zipfile.ZIP_DEFLATED) as zz: zz.writestr("pasta/ff6.srm", fake)
    (tmp / "meu.zip").write_bytes(sz.getvalue()); pg.set_input_files("#open", str(tmp / "meu.zip")); pg.wait_for_timeout(800)
    got = bytes(pg.evaluate("Array.from(window.ffBench.sram())"))
    ok(got == fake, "save de um .zip comprimido foi carregado no cartucho (ida)")
    with pg.expect_download() as d: pg.click("#dlSave")
    z = zipfile.ZipFile(d.value.path()); ok(z.testzip() is None and z.namelist() == ["ff6.srm"] and z.read("ff6.srm") == fake, "save baixado = save carregado (volta), dentro de um .zip válido")
    # .srm cru tambem
    (tmp / "cru.srm").write_bytes(fake[::-1]); pg.set_input_files("#open", str(tmp / "cru.srm")); pg.wait_for_timeout(800)
    ok(bytes(pg.evaluate("Array.from(window.ffBench.sram())")) == fake[::-1], ".srm cru também carrega")
    # arquivo invalido
    (tmp / "lixo.zip").write_bytes(b"nao e zip"); pg.set_input_files("#open", str(tmp / "lixo.zip")); pg.wait_for_timeout(500)
    ok("Não deu certo" in pg.inner_text("#svMsg"), "arquivo inválido é recusado com mensagem")
    # sessao limpa para a prova de reproducao: reinicia do zero e joga um roteiro simples
    pg.click("#start"); pg.wait_for_function("window.ffBench.trechos().length===1")
    pg.click("#play") if pg.inner_text("#play") == "Pausar" else None
    pg.evaluate("window.ffBench.runFrames(500)")
    for m, n in [(1<<3, 6), (0, 120), (1<<8, 6), (0, 120), (1<<8, 6), (0, 200), (1<<7, 40), (1<<4, 40), (0, 60)]: pg.evaluate(f"window.ffBench.runFrames({n},{m})")
    h_end = pg.evaluate("window.ffBench.wramHash()"); q = pg.evaluate("window.ffBench.trechos()[0].frames")
    with pg.expect_download() as d: pg.click("#dlPkg")
    pk = zipfile.ZipFile(d.value.path()); names = pk.namelist(); ok(pk.testzip() is None, "pacote da gravação: .zip válido")
    ok("trecho-001.txt" in names and "cenas.json" in names and "LEIA-ME.txt" in names and "save-atual.srm" in names, "pacote tem trecho, cenas, leia-me e save: " + ", ".join(names))
    ok(not any(n.endswith((".sfc", ".smc")) for n in names), "pacote não contém ROM")
    txt = pk.read("trecho-001.txt").decode(); ok("# fim quadros=%d" % q in txt, "trecho gravou %d quadros" % q)
    # reproduz no oraculo libretro a partir do texto do pacote
    ev = []
    for l in txt.splitlines():
        if not l or l[0] == "#": continue
        a, e, *bs = l.split(); ev.append((int(a), int(e), sum(1 << BTN.index(x) for x in bs)))
    h = LibretroHost(core); h.load_rom(rom.read_bytes(), "ff6.sfc")
    for f in range(q):
        m = 0
        for a, e, k in ev:
            if a <= f < e: m |= k
        h.step(tuple(BTN[i] for i in range(12) if m >> i & 1), 1)
    ok(zlib.crc32(h.read_wram()) == h_end, "a gravação do pacote, reproduzida no oráculo, refaz a mesma WRAM (CRC %08X, %d quadros)" % (h_end, q))
    ok(not errs, "sem erros no console do navegador" + ("" if not errs else ": " + "; ".join(errs[:3])))
    pg.screenshot(path=str(tmp / "pagina.png"), full_page=True); print("screenshot:", tmp / "pagina.png")
    b.close()
print("FALHAS:", fails); sys.exit(1 if fails else 0)

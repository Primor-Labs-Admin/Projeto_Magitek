"""Daemon do autoplay: segura o nucleo, grava entradas, aceita scripts python por socket, checkpoints por fork."""
import ctypes as C, os, sys, socket, json, zlib, time, signal, traceback, io, zipfile, contextlib

RUN = os.environ.get("AP_RUN", "/tmp/ap")
LIB = os.environ.get("AP_NUCLEO", "/tmp/fastcore") + "/libfast.so"
ROM = os.environ.get("AP_ROM", "/mnt/project-files/magitek/rom/ff3_usa_1.0.sfc")
SOCK = RUN + "/sock"
CK = RUN + "/ck"
BTN = ["B", "Y", "SELECT", "START", "UP", "DOWN", "LEFT", "RIGHT", "A", "X", "L", "R"]
M = {b: 1 << i for i, b in enumerate(BTN)}
M[""] = 0


class Restored(BaseException):
    pass


class Interrompido(Exception):
    """kill -USR1 no pid de run/vivo.pid para o comando atual sem perder o jogo"""


_DENTRO = [False, False]   # [rodando quadros, parada pendente]: a parada espera o log ser gravado


def _parar(*a):
    if _DENTRO[0]: _DENTRO[1] = True
    else: raise Interrompido("comando interrompido por SIGUSR1")


class Emu:
    def __init__(self, srm):
        rom = open(ROM, "rb").read()
        self.rom = rom
        L = self.l = C.CDLL(LIB)
        L.bench_alloc.restype = C.c_void_p; L.bench_alloc.argtypes = [C.c_uint32]
        for f in ("bench_load_rom", "bench_load_sram", "bench_state_load"): getattr(L, f).argtypes = [C.c_void_p, C.c_uint32]
        L.bench_run_n.argtypes = [C.c_uint32, C.c_int]
        for f in ("bench_wram", "bench_pixels", "bench_sram_dump"): getattr(L, f).restype = C.c_void_p
        assert self._give(L.bench_load_rom, rom) == 1
        self.state0 = None
        if srm and len(srm) > 100000:      # .state (ou zip com estado.state): retoma de um ponto salvo
            if srm[:2] == b"PK": srm = zipfile.ZipFile(io.BytesIO(srm)).read("estado.state")
            assert self._give(L.bench_state_load, srm) == 1
            self.state0, srm = srm, None
        elif srm: assert self._give(L.bench_load_sram, srm) == 1
        self.srm0 = srm
        self.log = []          # RLE [mask, n]
        self.frames = 0
        self.marks = []
        self.ram = (C.c_uint8 * 0x20000).from_address(L.bench_wram())
        L.bench_skip(1)

    def _give(self, fn, b):
        p = self.l.bench_alloc(len(b)); C.memmove(p, b, len(b)); return fn(p, len(b))

    def run(self, mask, n=1):
        if isinstance(mask, str): mask = sum(M[x] for x in mask.split("+")) if mask else 0
        if n <= 0: return
        _DENTRO[0] = True
        self.l.bench_run_n(mask, n)
        if self.log and self.log[-1][0] == mask: self.log[-1][1] += n
        else: self.log.append([mask, n])
        self.frames += n
        _DENTRO[0] = False
        if _DENTRO[1]:
            _DENTRO[1] = False
            _parar()

    def press(self, b, hold=4, wait=8):
        self.run(b, hold); self.run(0, wait)

    def pcbank(self): return self.l.bench_module()   # C0 mapa, C1 luta, C3 menu, EE mapa-mundi
    def r8(self, a): return self.ram[a]
    def r16(self, a): return self.ram[a] | self.ram[a + 1] << 8
    def mem(self, a, n): return bytes(self.ram[a:a + n])
    def wram(self): return bytes(self.ram)

    def shot(self, path, scale=2):
        # redesenha o quadro atual sem avancar o log: nao da; entao o ultimo quadro precisa ter sido desenhado.
        px = C.string_at(self.l.bench_pixels(), 256 * 224 * 4)
        rows = []
        for y in range(224):
            row = px[y * 1024:(y + 1) * 1024]
            if scale > 1:
                row = b"".join(row[i:i + 4] * scale for i in range(0, 1024, 4))
            rows.extend([b"\0" + row] * scale)
        raw = b"".join(rows)
        ch = lambda t, d: len(d).to_bytes(4, "big") + t + d + zlib.crc32(t + d).to_bytes(4, "big")
        open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", (256 * scale).to_bytes(4, "big") + (224 * scale).to_bytes(4, "big") + bytes([8, 6, 0, 0, 0]))
                               + ch(b"IDAT", zlib.compress(raw, 1)) + ch(b"IEND", b""))

    def draw(self, mask=0):
        """roda 1 quadro com desenho ligado (para captura)"""
        self.l.bench_skip(0); self.run(mask, 1); self.l.bench_skip(1)

    def sram(self):
        n = self.l.bench_sram_size(); return C.string_at(self.l.bench_sram_dump(), n)

    def trecho_txt(self):
        out = ["# trecho 1: começa %s" % ("no estado trecho-001-inicio.state" if self.state0 else "com o console ligado do zero e o save de trecho-001-inicio.srm"), "# motor: C"]
        f = 0
        for mask, n in self.log:
            if mask: out.append("%d %d %s" % (f, f + n, " ".join(b for i, b in enumerate(BTN) if mask >> i & 1)))
            f += n
        out.append("# fim quadros=%d" % f)
        return "\n".join(out) + "\n"


def frozen(name, conn, srv):
    """processo pai vira o checkpoint congelado; acorda com arquivo .wake"""
    try: conn.close()
    except Exception: pass
    open("%s/%s.pid" % (CK, name), "w").write(str(os.getpid()))
    wake = "%s/%s.wake" % (CK, name)
    while True:
        time.sleep(0.05)
        if os.path.exists(wake):
            os.remove(wake)
            pid = os.fork()
            if pid == 0: return  # filho: vira o servidor
            # pai continua congelado


class Srv:
    def __init__(self, emu):
        self.E = emu
        self.G = {"E": emu, "M": M, "S": self, "RUN": RUN}
        self.conn = None
        self.srv = None

    def ck(self, name):
        pf = "%s/%s.pid" % (CK, name)
        if os.path.exists(pf):
            try: os.kill(int(open(pf).read()), signal.SIGKILL)
            except Exception: pass
            os.remove(pf)
        sys.stdout.flush()
        pid = os.fork()
        if pid > 0:
            frozen(name, self.conn, self.srv)
            raise Restored()
        self.vivo()   # quem segue jogando e o filho
        return name

    def restore(self, name):
        assert os.path.exists("%s/%s.pid" % (CK, name)), "sem checkpoint " + name
        self.reply("restaurado " + name)
        open("%s/%s.wake" % (CK, name), "w").write("1")
        self.srv.close()
        os._exit(0)

    def vivo(self):
        open(RUN + "/vivo.pid", "w").write(str(os.getpid()))

    def salva(self, nome):
        """ponto em disco (estado + entradas gravadas); religa com: apd.py --ponto NOME"""
        L = self.E.l; L.bench_state_dump.restype = C.c_void_p
        n = L.bench_state_size(); b = C.string_at(L.bench_state_dump(), n)
        d = RUN + "/pontos"; os.makedirs(d, exist_ok=True); f = "%s/%s.zip" % (d, nome)
        if os.path.exists(f): return "JA EXISTE, nao gravei: " + nome
        z = zipfile.ZipFile(f + ".tmp", "w", zipfile.ZIP_DEFLATED)
        z.writestr("estado.state", b); z.writestr("inicio.srm", self.E.srm0); z.writestr("log.json", json.dumps(self.E.log)); z.close()
        os.replace(f + ".tmp", f)
        t = d + "/ultimo.tmp"; open(t, "w").write(nome); os.replace(t, d + "/ultimo")
        return nome, self.E.frames

    def abre(self, nome):
        """volta a um ponto em disco sem religar o daemon"""
        z = zipfile.ZipFile("%s/pontos/%s.zip" % (RUN, nome)); e = self.E
        assert z.read("inicio.srm") == e.srm0, "ponto de outra gravacao"
        e.l.bench_state_load.argtypes = [C.c_void_p, C.c_uint32]
        assert e._give(e.l.bench_state_load, z.read("estado.state")) == 1
        e.log = json.loads(z.read("log.json")); e.frames = sum(n for _, n in e.log)
        return nome, e.frames

    def reply(self, s):
        try:
            self.conn.sendall(s.encode()); self.conn.close()
        except Exception: pass
        self.conn = None

    def serve(self):
        if os.path.exists(SOCK): os.remove(SOCK)
        self.srv = socket.socket(socket.AF_UNIX); self.srv.bind(SOCK); self.srv.listen(8)
        signal.signal(signal.SIGCHLD, signal.SIG_IGN)
        self.vivo()
        while True:
            try:
                self.conn, _ = self.srv.accept()
                buf = b""
                while True:
                    d = self.conn.recv(65536)
                    if not d: break
                    buf += d
                out = io.StringIO()
                try:
                    with contextlib.redirect_stdout(out):
                        signal.signal(signal.SIGUSR1, _parar)
                        exec(compile(buf.decode(), "<cmd>", "exec"), self.G)
                except Restored: raise
                except SystemExit: raise
                except (Exception, KeyboardInterrupt):
                    out.write(traceback.format_exc())
                finally: signal.signal(signal.SIGUSR1, signal.SIG_IGN)
                open(RUN + "/saida.txt", "w").write(out.getvalue())
                if self.conn: self.reply(out.getvalue())
            except Restored:
                self.conn = None
                self.vivo()
                continue


if __name__ == "__main__":
    os.makedirs(CK, exist_ok=True)
    if len(sys.argv) > 1 and sys.argv[1] == "--ponto":
        nome = sys.argv[2] if len(sys.argv) > 2 else open(RUN + "/pontos/ultimo").read().strip()
        z = zipfile.ZipFile("%s/pontos/%s.zip" % (RUN, nome))
        e = Emu(z.read("inicio.srm"))
        e.l.bench_state_load.argtypes = [C.c_void_p, C.c_uint32]
        assert e._give(e.l.bench_state_load, z.read("estado.state")) == 1
        e.log = json.loads(z.read("log.json")); e.frames = sum(n for _, n in e.log)
        Srv(e).serve()
    srm = open(sys.argv[1], "rb").read() if len(sys.argv) > 1 else None
    e=Emu(srm)
    if len(sys.argv)>2:
        for m,n in json.load(open(sys.argv[2])): e.run(m,n)
    def olha(*a):      # kill -USR1: mostra onde o jogo esta sem parar o comando
        e.shot("/tmp/ap/olho.png")
        print("olho q", e.frames, "mapa", e.r16(0x1F64) & 0x1FF, "pos", e.r8(0xAF), e.r8(0xB0), "pv", [e.r16(0x3BF4 + 2 * i) for i in range(4)],
              "inimigos", [e.r16(0x3BFC + 2 * i) for i in range(6)], file=sys.__stdout__, flush=True)
    def para(*a):      # kill -USR2: interrompe o comando em curso (o jogo continua de onde estava)
        raise KeyboardInterrupt
    signal.signal(signal.SIGUSR1, olha); signal.signal(signal.SIGUSR2, para)
    Srv(e).serve()

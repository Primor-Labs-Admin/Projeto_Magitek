#!/usr/bin/env python3
"""magimod: prepara, empacota e confere mods do The Magitek Project (.magimod = ZIP com uma pasta por mod).

    python3 -I tools/magimod.py assinar PASTA --rom ROM.sfc         preenche orig_sha256 em cada troca do mod.json
    python3 -I tools/magimod.py empacotar PASTA [PASTA ...] -o SAIDA.magimod [--nome "Nome"] [--versao 1]
    python3 -I tools/magimod.py conferir ARQ.magimod --rom ROM.sfc

Formato e regras: docs/MODS.md. Quem decide no jogo e jogo/mods.c. Aqui ha uma conferencia a mais, feita antes de
distribuir: nenhum trecho de 24 bytes iguais aos da ROM pode ir no pacote. A ROM so e lida.
Adaptado de tools/trsmod.py do The Rainbow Shell (MIT)."""
import argparse, hashlib, json, os, re, sys, zipfile

FORMATO = "magimod/1"
EXT = {"json", "txt", "md"}
JANELA = 24
CRC_ROM = 0xA27F1C7A


def endereco(s):
    m = re.fullmatch(r"([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})", s or "")
    if not m or int(m[1], 16) < 0xC0:
        raise ValueError("endereço inválido: %s" % s)
    return (int(m[1], 16) & 0x3F) << 16 | int(m[2], 16)


def le_rom(c):
    import zlib
    r = open(c, "rb").read()
    if len(r) % 1024 == 512:
        r = r[512:]
    if zlib.crc32(r) != CRC_ROM:
        sys.exit("esta não é a ROM Final Fantasy III (USA 1.0)")
    return r


def coberto(t, rom):
    """Posicoes que a troca escreve e os bytes novos."""
    o, passo = endereco(t["addr"]), int(t.get("passo", 1))
    if "bytes" in t:
        novos = bytes.fromhex(t["bytes"].replace(",", " "))
    else:
        d = endereco(t["copiar"])
        novos = rom[d:d + int(t["tamanho"])]
    pos = [o + i * passo for i in range(len(novos))]
    if not novos or pos[-1] >= len(rom):
        raise ValueError("troca vazia ou fora da ROM em %s" % t["addr"])
    return pos, novos


def assinar(pasta, rom):
    c = os.path.join(pasta, "mod.json")
    m = json.load(open(c, encoding="utf-8"))
    for o in m["options"]:
        for t in o["patches"]:
            pos, _ = coberto(t, rom)
            t["orig_sha256"] = hashlib.sha256(bytes(rom[p] for p in pos)).hexdigest()
    with open(c, "w", encoding="utf-8") as f:
        json.dump(m, f, ensure_ascii=False, indent=1)
        f.write("\n")


def empacotar(pastas, saida, nome, versao):
    ids = [os.path.basename(os.path.normpath(p)) for p in pastas]
    with zipfile.ZipFile(saida, "w", zipfile.ZIP_DEFLATED) as z:
        def poe(n, dado):  # data fixa: a mesma pasta da sempre o mesmo pacote
            i = zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0))
            i.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(i, dado)
        poe("pacote.json", json.dumps({"formato": FORMATO, "nome": nome or ids[0], "versao": versao, "mods": ids}, ensure_ascii=False, indent=1))
        for p, i in zip(pastas, ids):
            for raiz, _, arqs in sorted(os.walk(p)):
                for a in sorted(arqs):
                    c = os.path.join(raiz, a)
                    if a.rsplit(".", 1)[-1].lower() not in EXT:
                        sys.exit("extensão não aceita: %s" % c)
                    poe(i + "/" + os.path.relpath(c, p).replace(os.sep, "/"), open(c, "rb").read())


_pedacos = set()


def trecho_da_rom(b, rom):
    # metade de JANELA em cada posicao multipla de (metade + 1): todo trecho igual de 24 bytes contem uma delas
    m = JANELA // 2
    if not _pedacos:
        _pedacos.update(rom[i:i + m] for i in range(0, len(rom) - m, m + 1))
    ate = -1
    for i in range(len(b) - m + 1):
        if b[i:i + m] in _pedacos:
            for k in range(max(ate, i - m, 0), min(i, len(b) - JANELA) + 1):
                j = b[k:k + JANELA]
                if len(set(j)) >= 8 and j in rom:
                    return k
            ate = i + 1
    return -1


def conferir(c, rom):
    erros = []
    z = zipfile.ZipFile(c)
    for n in z.namelist():
        if n.startswith("/") or "\\" in n or ":" in n or ".." in n.split("/") or n.rsplit(".", 1)[-1].lower() not in EXT:
            erros.append("arquivo não aceito: " + n)
        elif trecho_da_rom(z.read(n), rom) >= 0:
            erros.append("trecho da ROM em " + n)
    p = json.loads(z.read("pacote.json"))
    if p.get("formato") != FORMATO or not p.get("mods"):
        erros.append("pacote.json fora do formato " + FORMATO)
    for i in p.get("mods", []):
        m = json.loads(z.read(i + "/mod.json"))
        if m["id"] != i or not re.fullmatch(r"[a-z0-9_]{1,40}", i):
            erros.append("%s: id diferente da pasta ou inválido" % i)
        if len(m["options"]) < 2 or m["options"][0]["patches"] or "interface" in m["options"][0]:
            erros.append("%s: a primeira opção tem de ser a desligada" % i)
        for o in m["options"]:
            for t in o["patches"]:
                try:
                    pos, novos = coberto(t, rom)
                except (ValueError, KeyError) as e:
                    erros.append("%s: %s" % (i, e))
                    continue
                velhos = bytes(rom[q] for q in pos)
                if t.get("orig_sha256") != hashlib.sha256(velhos).hexdigest():
                    erros.append("%s: orig_sha256 não confere em %s (use assinar)" % (i, t["addr"]))
                if "bytes" in t and novos == velhos:
                    erros.append("%s: a troca em %s só repete a ROM" % (i, t["addr"]))
                if "bytes" in t and trecho_da_rom(novos, rom) >= 0:
                    erros.append("%s: a troca em %s leva trecho da ROM; use copiar" % (i, t["addr"]))
    return erros


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = a.add_subparsers(dest="ordem", required=True)
    p = s.add_parser("assinar"); p.add_argument("pasta"); p.add_argument("--rom", required=True)
    p = s.add_parser("empacotar"); p.add_argument("pastas", nargs="+"); p.add_argument("-o", required=True); p.add_argument("--nome"); p.add_argument("--versao", default="1")
    p = s.add_parser("conferir"); p.add_argument("pacote"); p.add_argument("--rom", required=True)
    a = a.parse_args()
    if a.ordem == "assinar":
        assinar(a.pasta, le_rom(a.rom))
    elif a.ordem == "empacotar":
        empacotar(a.pastas, a.o, a.nome, a.versao)
    else:
        erros = conferir(a.pacote, le_rom(a.rom))
        print("\n".join(erros) or "PACOTE OK")
        sys.exit(bool(erros))


if __name__ == "__main__":
    main()

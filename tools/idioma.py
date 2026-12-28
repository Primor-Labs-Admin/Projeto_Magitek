#!/usr/bin/env python3
"""idioma: monta um mod de idioma para o The Magitek Project a partir de uma pasta de textos.

    python3 -I tools/idioma.py montar PASTA --rom ROM.sfc -o SAIDA     cria SAIDA/<id>/mod.json
    python3 -I tools/idioma.py conferir PASTA --rom ROM.sfc            so confere (largura, linhas, espaco)

A pasta traz idioma.json (id, nome, opcao) e arquivos .txt com linhas "numero texto", separadas por secoes
"[secao]". Formato completo: docs/TRADUCAO.md. O texto do jogo nao vem no repositorio: quem traduz usa a propria ROM.
As letras com acento sao feitas aqui, juntando a letra que ja existe na ROM com um acento desenhado neste arquivo."""
import argparse, collections, glob, hashlib, json, os, re, struct, sys, zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from magimod import trecho_da_rom

CRC_ROM = 0xA27F1C7A

# ---- letras ---------------------------------------------------------------------------------------------------
# Letra pequena do menu (8x8) e letra larga das falas usam o mesmo codigo: larga = pequena - 60.
MENU = {'ç': 0xC8, 'ã': 0xC9, 'ê': 0xCF, 'á': 0xD0, 'é': 0xD1, 'í': 0xEB, 'ó': 0xEC, 'ú': 0xED, 'â': 0xEE, 'ô': 0xEF,
        'É': 0xFB, 'Á': 0xFC, 'õ': 0xFD}
# So na letra larga: avisos de batalha e descricoes alcancam os codigos 20 a 3F.
LARGA = {'À': 0x20, 'Ã': 0x21, 'Â': 0x22, 'Ç': 0x23, 'Ê': 0x24, 'Í': 0x25, 'Ó': 0x26, 'Ô': 0x27, 'Õ': 0x28, 'Ú': 0x29, 'à': 0x2A}
# Codigos de uma letra so, nas falas (as outras precisam de um par). Os icones das magias nao aparecem nas falas.
FALA = {'ç': 0x68, 'ã': 0x69, 'ê': 0x6F, 'á': 0x70, 'é': 0x71, 'Ê': 0x6E, 'í': 0x74, 'ó': 0x75, 'ú': 0x76, 'â': 0x78,
        'ô': 0x79, 'õ': 0x7A, 'É': 0x7B, 'Á': 0x7C, 'À': 0x7D, 'à': 0x7E}
NOTA, NOTA_ERA = 0x80, 0x71       # a nota musical da opera sai do lugar do e agudo
ACENTO = {'´': ("......#...", ".....#...."), '`': (".....#....", "......#..."), '^': ("......#...", ".....#.#.."), '~': (".....#.#..", "....#.#...")}
ACENTO_I = {'´': ("......#...", ".....#....")}
CEDILHA = {8: "......#...", 9: ".....#...."}
ACENTO_8 = {'´': ("....##-.", "...##-.."), '`': ("..##-...", "...##-.."), '^': ("...##-..", "..##-##-"), '~': ("..##-##-", ".##-##-.")}
ACENTO_I8 = {'´': ("...##-..", "..##-...")}
CEDILHA_8 = "...##-.."
PARTES = {'á': 'a´', 'à': 'a`', 'â': 'a^', 'ã': 'a~', 'é': 'e´', 'ê': 'e^', 'í': 'i´', 'ó': 'o´', 'ô': 'o^', 'õ': 'o~', 'ú': 'u´', 'ç': 'c,',
          'Á': 'A´', 'À': 'A`', 'Â': 'A^', 'Ã': 'A~', 'É': 'E´', 'Ê': 'E^', 'Í': 'I´', 'Ó': 'O´', 'Ô': 'O^', 'Õ': 'O~', 'Ú': 'U´', 'Ç': 'C,'}
LINHAS = {'A': (0, 1, 4, 5, 6, 7), 'E': (0, 1, 3, 4, 6, 7)}          # maiuscula de 8 linhas em 6, para caber o acento
LINHAS_8 = {'A': (0, 1, 4, 5, 6), 'E': (0, 1, 3, 4, 6), 'a': (1, 2, 3, 4, 6), 'e': (1, 2, 3, 5, 6)}

SINAIS = {'!': 0xBE, '?': 0xBF, '/': 0xC0, ':': 0xC1, '”': 0xC2, "'": 0xC3, '’': 0xC3, '-': 0xC4, '.': 0xC5, ',': 0xC6, '…': 0xC7,
          '+': 0xCA, '(': 0xCB, ')': 0xCC, '%': 0xCD, '=': 0xD2, '“': 0xD3, '×': 0xD7, ' ': 0xFF}
NOMES = 'TERRA LOCKE CYAN SHADOW EDGAR SABIN CELES STRAGO RELM SETZER MOG GAU GOGO UMARO'.split()
LARGURAS, LETRAS, PEQUENAS = 0x48FC0, 0x48E00, 0x47FC0
PARES, FIM_DA_LINHA = 0xDFA0, 0xE0


def simples(c):
    if 'A' <= c <= 'Z': return 0x80 + ord(c) - 65
    if 'a' <= c <= 'z': return 0x9A + ord(c) - 97
    if '0' <= c <= '9': return 0xB4 + ord(c) - 48
    return SINAIS.get(c)


def codigos_das_falas():
    """Codigo da letra larga -> letra, contando as que so saem em pares."""
    t = {v - 0x60 & 255: k for k, v in {**LARGA, **MENU}.items()}
    t.update((v, k) for k, v in FALA.items())
    return t


class Rom:
    def __init__(self, caminho):
        r = open(caminho, 'rb').read()
        if len(r) % 1024 == 512: r = r[512:]
        if zlib.crc32(r) != CRC_ROM: sys.exit("esta não é a ROM Final Fantasy III (USA 1.0)")
        self.limpa, self.d = r, bytearray(r)

    def p16(self, a): return struct.unpack_from('<H', self.limpa, a)[0]
    def poe16(self, a, v): struct.pack_into('<H', self.d, a, v)
    def poe(self, a, b): self.d[a:a + len(b)] = b


# ---- desenho das letras ---------------------------------------------------------------------------------------
def desenha_letras(rom):
    def larga(c): return [rom.p16(LETRAS + 22 * c + 2 * i) for i in range(11)]
    def linha(s): return sum(1 << 15 - i for i, x in enumerate(s) if x == '#')
    def grava(c, l, w):
        rom.poe(LETRAS + 22 * c, struct.pack('<11H', *l)); rom.d[LARGURAS + c] = w
    prontas = {}
    for c, (base, sinal) in PARTES.items():
        b = (simples(base) - 0x60) & 255
        l = larga(b)
        if sinal == ',':
            for i, s in CEDILHA.items(): l[i] |= linha(s)
        else:
            corpo = l[2:8]
            if base.isupper(): corpo = [l[i] for i in LINHAS.get(base, (0, 1, 2, 5, 6, 7))]
            a = (ACENTO_I if base == 'i' else ACENTO)[sinal]
            l = [linha(a[0]), linha(a[1])] + corpo + l[8:]
        prontas[c] = l, rom.limpa[LARGURAS + b]
    grava(NOTA, larga(NOTA_ERA), rom.limpa[LARGURAS + NOTA_ERA])
    for c, (l, w) in prontas.items():
        for lugar in {(MENU.get(c, LARGA.get(c)) - 0x60) & 255, FALA.get(c)} - {None}: grava(lugar, l, w)
    # letra pequena: 8 linhas de dois planos; '-' e a sombra
    def pequena(c): return [rom.limpa[PEQUENAS + 16 * c + 2 * i:PEQUENAS + 16 * c + 2 * i + 2] for i in range(8)]
    def linha8(s): return bytes([sum(1 << 7 - i for i, x in enumerate(s) if x in '#-'), sum(1 << 7 - i for i, x in enumerate(s) if x == '#')])
    for c, cod in MENU.items():
        base, sinal = PARTES[c]
        l = pequena(simples(base))
        if sinal == ',':
            l[7] = linha8(CEDILHA_8)
        else:
            quais = LINHAS_8.get(base) or ((0, 1, 2, 5, 6) if base.isupper() else (1, 2, 3, 5, 6))
            a = (ACENTO_I8 if base == 'i' else ACENTO_8)[sinal]
            l = [linha8(a[0]), linha8(a[1])] + [l[i] for i in quais] + [l[7]]
        rom.poe(PEQUENAS + 16 * cod, b''.join(l))


# ---- leitura dos textos ---------------------------------------------------------------------------------------
def le_pasta(pasta):
    conf = json.load(open(os.path.join(pasta, 'idioma.json'), encoding='utf-8'))
    partes = collections.defaultdict(dict)
    for arq in sorted(glob.glob(os.path.join(pasta, '*.txt'))):
        sec = None
        for n, l in enumerate(open(arq, encoding='utf-8'), 1):
            l = l.rstrip('\n')
            if not l or l[0] == '#': continue
            if l[0] == '[' and l[-1] == ']': sec = l[1:-1]; continue
            num, _, txt = l.partition(' ')
            try: k = int(num, 16 if sec in ('menus', 'soltos', 'creditos') else 10)
            except ValueError: sys.exit("%s:%d: linha sem número: %s" % (arq, n, l))
            if sec is None or k in partes[sec]: sys.exit("%s:%d: sem seção, ou número repetido" % (arq, n))
            partes[sec][k] = txt
    return conf, partes


class Montagem:
    def __init__(self, rom): self.rom, self.erros, self.avisos, self.uso = rom, [], [], []
    def erro(self, *a): self.erros.append(' '.join(map(str, a)))

    # texto com codigos do menu; o bastante para nomes, descricoes, avisos e telas
    def pequeno(self, t, onde, larga=False, controles=False):
        o = bytearray()
        i = 0
        while i < len(t):
            c = t[i]; i += 1
            if controles and c == '{':
                f = t.index('}', i); m = t[i:f]; i = f + 1
                if m in NOMES: o += bytes([2, NOMES.index(m)])
                else: o += bytes(int(x, 16) for x in m.split(':'))
                continue
            if c == '|' and larga: o.append(1); continue
            v = simples(c)
            if v is None: v = MENU.get(c)
            if v is None and larga: v = LARGA.get(c)
            if v is None: self.erro(onde, "letra que não existe aqui:", repr(c), "em", t); v = 0xBF
            o.append(v)
        return bytes(o)

    def largura(self, b, comeca=0):
        """Maior linha de um texto de codigos do menu, em pontos da letra larga."""
        w = m = 0
        i = 0
        while i < len(b):
            c = b[i]; i += 1
            if c == 1: w = 0
            elif c in (2, 6, 12, 14, 15, 18): i += 1; w += 60
            elif c in (16, 17, 19, 20): w += 48
            elif c >= 0x20: w += self.rom.d[LARGURAS + (c - 0x60 & 255)]
            m = max(m, w)
        return m

    # tabela de nomes de tamanho fixo
    def nomes(self, sec, textos, base, quantos, tam, icone):
        for k, t in textos.items():
            b = self.pequeno(t, sec + ' %d' % k).replace(b'\xff', b'\xfe')  # FF termina o nome; entre palavras o jogo usa FE
            if k >= quantos: self.erro(sec, k, "não existe"); continue
            if len(b) > tam - icone: self.erro(sec, k, "passa de", tam - icone, "letras:", t); continue
            a = base + tam * k
            self.rom.poe(a + icone, b + b'\xff' * (tam - icone - len(b)))

    # tabela de ponteiros de 16 bits: textos iguais (ou fim de outro) dividem o lugar
    def tabela(self, sec, textos, ponteiros, base, quantos, ini, fim, monta, terminos, vazio=True):
        todos = {}
        for i in range(quantos):
            if i in textos: todos[i] = monta(textos[i], sec + ' %d' % i) + b'\0'
            else:
                a = base + self.rom.p16(ponteiros + 2 * i)
                todos[i] = self.rom.limpa[a:a + terminos(self.rom.limpa, a) + 1]
                if vazio and len(todos[i]) > 1: self.avisos.append("%s %d ficou no original" % (sec, i))
        lugar, saida = {}, bytearray()
        for b in sorted(set(todos.values()), key=lambda b: (-len(b), b)):
            k = bytes(saida).find(b)
            if k < 0: k = len(saida); saida += b
            lugar[b] = k
        self.uso.append((sec, len(saida), fim - ini))
        if len(saida) > fim - ini: self.erro(sec, "não cabe:", len(saida), "de", fim - ini, "bytes"); return
        self.rom.poe(ini, bytes(saida))
        for i, b in todos.items(): self.rom.poe16(ponteiros + 2 * i, ini + lugar[b] - base)

    # telas de menu: posicao na tela, letras e 00. As que so aparecem em listas mudam de lugar se nao couberem.
    def menus(self, textos, livre):
        r = self.rom.limpa
        conhecidos = {a: len(self.fim_menu(a)) for a in MENUS_FIXOS + list(MENUS_DE_LISTA)}
        mudam = set()
        novos = {}
        for a, t in textos.items():
            if a not in conhecidos: self.erro("menus %X" % a, "endereço desconhecido"); continue
            m = re.match(r'@([+-]\d+) ', t)
            pos = self.rom.p16(a) + (2 * int(m[1]) if m else 0)
            novos[a] = struct.pack('<H', pos & 0xffff) + self.pequeno(t[m.end():] if m else t, 'menus %X' % a)
        for a in novos:
            if a in MENUS_DE_LISTA and len(novos[a]) > conhecidos[a]: mudam.add(a)
        ordem = sorted(conhecidos)
        for a in sorted(novos):
            b = novos[a]
            if a in mudam: continue
            fim = a + conhecidos[a] + 1
            while fim in mudam: fim += conhecidos[fim] + 1       # o vizinho saiu dali: o espaco dele serve
            if len(b) + 1 > fim - a: self.erro('menus %X' % a, "só cabem", fim - a - 3, "letras:", textos[a]); continue
            b = b.ljust(conhecidos[a], b'\xff')                  # cobre o que a tela tinha antes
            self.rom.poe(a, b + b'\0')
        for a in sorted(mudam):
            b = novos[a] + b'\0'
            achou = False
            for p in MENUS_DE_LISTA[a]:
                if self.rom.p16(p) != a & 0xffff: self.erro('menus %X' % a, 'lista errada em %X' % p)
                self.rom.poe16(p, livre[0] & 0xffff); achou = True
            assert achou
            if livre[0] + len(b) > livre[1]: self.erro("menus: acabou o espaço"); return
            self.rom.poe(livre[0], b); livre[0] += len(b)

    def fim_menu(self, a):
        r = self.rom.limpa
        return r[a:r.index(0, a + 2)]


# Onde cada texto de tela e pedido. Os da primeira lista sao pedidos direto pelo programa do jogo e nao podem sair do lugar.
MENUS_FIXOS = [int(x, 16) for x in """31A24 31A2C 31A34 31A3C 31A43 31A4A 31A5D 31A62 31A67 31A78 31A7F 337FD 33817 34918 3492D 34935 3493A
34940 34949 34950 34959 34963 349A1 349F1 349FA 34A03 34A0B 34A13 34AB3 34ABA 34AF1 34AFB 34B08 34B11 34B1A 34B23 34B2C 34B35 34B3E 34B47
3588E 35C48 35C51 35C59 35C63 35C6B 35C72 35C79 35C87 35C91 35C98 35C9F 35CA7 35CB0 35CB8 35CE2 35CEA 368E3 37A95 37AAE 37AB7 37ACE 38D16
38E1D 38E26 38E30 38E38 38E41 3A2BA 3A2C3 3A309 3A311 3A3EB 3A3F3 3A3FD 3A405 3A40F 3AD9A 3ADA6 3B40F 3C326 3C342 3C34B 3C357 3C361 3C36F
3C385 3C396 3C3A2 3C3B1 3C3BD 3C3CE 3C3E2 3C3F5 3376F 33774 33779 33786 3378B 33790 3379D 337A2 337A7 337B4 337B9 337BE 379CF 379D4 379D9
35889""".split()]
# Letras sem posicao, lidas por contagem: endereco e quantas.
MENUS_SOLTOS = {0x3371B: 8, 0x34AD5: 9, 0x34ADF: 9, 0x34AE9: 9, 0x35CD9: 8, 0x35CF7: 14, 0x38D34: 16, 0x2E084: 7, 0x2E165: 5, 0x2E16B: 6, 0x2E174: 6, 0x2E17C: 6}
MENUS_DE_LISTA = {int(a, 16): [int(p, 16) for p in b.split(',')] for a, b in (x.split(':') for x in """337CB:33729 337D2:3372B 337DB:33759
337E3:3372D 337EB:3372F 337F4:3375B 33804:33723 3380F:33725 3381C:3375D,33765 33822:3375F,33767 33827:33761 3382E:33763 33836:33769 33840:3376B
33848:3376D 33850:33727 3490B:34903 3491F:34907 34926:34909 3498A:34905 349AA:34993 349B5:34995 349C1:34997 349CD:34999 349D7:3499B 349DF:3499D
349E7:3499F 34A34:34A1C 34A40:34A1E 34A49:34A20 35CC2:35C81 35CC7:35C83 35CCC:35C85 3646F:36453 36488:36455 3648D:36457 36492:36459 36497:36437
3649F:36439 364A9:3643B 364B3:3643D 364BD:3643F 364EB:36463 364F3:36465 364FD:36467 36507:36469 36511:3646B 3651D:3646D 38D1D:38D10 38D23:38D12
38D2D:38D14 38D77:38D45 38D7F:38D47 38D89:38D49 38D93:38D4B 38D9D:38D4D 38DCB:38D61 38DD3:38D63 38DDD:38D65 38DE7:38D67 38DF1:38D69
38DFB:38D6B 38E07:38D6D 38E13:38D6F 3A2CC:3A2AE 3A2D3:3A2B0 3A2DA:3A2B6 3A2E2:3A2B8 3A31A:3A2A6 3A322:3A2A8 3A32C:3A2AA 3A334:3A2AC
3A33C:3A2B2 3A344:3A2B4 3A371:3A34D 3A379:3A34F 3A383:3A351 3A38D:3A353 3A397:3A355 3A3C5:3A369 3A3CD:3A36B 3A3D7:3A36D 3A3E1:3A36F
3AC8A:3AC84 3AC90:3AC86 3AC98:3AC88 3C2FC:3C00E 3C305:3C010 3C30D:3C012 3C314:3C014 3C31D:3C016""".split())}


# ---- creditos do final: cada cena tem ate dez lugares de palavra, e cada letreiro diz quais mostra e em que coluna ----
CENAS_DO_FINAL = ((0x9DC0, 4, (0x9894,)), (0x9DC4, 0x28, (0x98A0, 0x98B4, 0x98CC, 0x98E4, 0x98FC, 0x9908, 0x9918)),
                  (0x9DEC, 0x18, (0x9930, 0x9950, 0x9968, 0x9980)), (0x9E04, 0x20, (0x9990, 0x99A0, 0x99B4, 0x99D8, 0x99FC, 0x9A20, 0x9A34)),
                  (0x9E24, 0x24, (0x9A48, 0x9A58, 0x9A70, 0x9A88, 0x9AAC, 0x9AC4, 0x9ADC)), (0x9E48, 0x14, (0x9AF4, 0x9B1C)))


def creditos(m, textos, livre):
    """So os cargos; os nomes das pessoas ficam. Letras de A a Z, 8 pontos cada, sem acento."""
    r, rom = m.rom.p16, m.rom
    for tabela, tam, letreiros in CENAS_DO_FINAL:
        lugares = [r(0x20000 + tabela + i + 2) for i in range(0, tam, 4)]
        de = {}
        for a in letreiros:
            onde = 'creditos %X' % a
            entradas, q = [], a
            while r(0x20000 + q) in lugares: entradas.append(q); q += 4
            if tabela == 0x9E24 and a == 0x9A88: entradas.append(0x9AA0)          # aqui os nomes vem antes do ultimo cargo
            partes = textos.get(a, '').split('|')
            if len(partes) != len(entradas): m.erro(onde, "precisa de", len(entradas), "partes separadas por |"); return
            linhas = collections.defaultdict(list)
            for e, x in zip(entradas, partes):
                if not re.fullmatch('[A-Z .]{1,16}', x): m.erro(onde, "só letras de A a Z, até 16:", x); return
                if x not in de:
                    if len(de) == len(lugares): m.erro(onde, "palavras diferentes demais nesta cena"); return
                    de[x] = lugares[len(de)]
                rom.poe16(0x20000 + e, de[x]); linhas[rom.limpa[0x20003 + e]].append((e, x))
            for l in linhas.values():
                w = 8 * (sum(len(x) for _, x in l) + len(l) - 1)
                p = (256 - w) // 2
                for e, x in l: rom.d[0x20002 + e] = p; p += 8 * len(x) + 8
        por = {v: k for k, v in de.items()}
        for i, lug in enumerate(lugares):
            if lug not in por: continue
            b = bytes(0xFA if c == '.' else 0xFB if c == ' ' else 0xE0 + ord(c) - 65 for c in por[lug]) + b'\0'
            a = m.rom.d.find(b, *livre[:2])
            if a < 0:
                a = livre[0] + livre[2]; livre[2] += len(b)
                if a + len(b) > livre[1]: m.erro("creditos: acabou o espaço"); return
                m.rom.poe(a, b)
            rom.poe16(0x20000 + tabela + 4 * i, a & 0xffff)


# ---- falas ----------------------------------------------------------------------------------------------------
class Falas:
    """Falas da historia: pares de letras, quebra de linha igual a do jogo e lugar na ROM."""
    N, PONT, PRIMEIRA_CE = 3084, 0xCE602, 0xCE600
    INI, MEIO, FIM = 0xD0000, 0xE0000, 0xEEFB0

    def __init__(self, m): self.m, self.rom = m, m.rom

    def original(self, i):
        r = self.rom
        p = (0xE0000 if i >= r.p16(self.PRIMEIRA_CE) else 0xD0000) + r.p16(self.PONT + 2 * i)
        q = p
        while r.limpa[q]: q += 2 if r.limpa[q] in (0x11, 0x14, 0x16) or 0x1C <= r.limpa[q] < 0x20 else 1
        return r.limpa[p:q]

    def abre(self, b):
        """Bytes da ROM -> lista: numero = letra; bytes = controle."""
        o, i = [], 0
        while i < len(b):
            c = b[i]
            if c >= 0x80: o += self.rom.limpa[PARES + 2 * (c - 0x80):PARES + 2 * (c - 0x80) + 2]; i += 1
            elif c >= 0x20: o.append(c); i += 1
            else:
                n = 2 if c in (0x11, 0x14, 0x16) or c >= 0x1C else 1
                o.append(bytes(b[i:i + n])); i += n
        return o

    @staticmethod
    def cauda(l):
        """Esperas do fim da fala: ficam as do original."""
        k = len(l)
        while k and (l[k - 1] == 0x7F or isinstance(l[k - 1], bytes) and l[k - 1][0] in (1, 0x10, 0x11, 0x12, 0x16)): k -= 1
        return l[k:]

    def larg(self, c): return self.rom.d[LARGURAS + c]

    def le(self, t, onde):
        o, i = [], 0
        while i < len(t):
            c = t[i]; i += 1
            if c == '{':
                f = t.index('}', i); x = t[i:f]; i = f + 1
                if x in NOMES: o.append(bytes([2 + NOMES.index(x)]))
                elif x == 'P': o.append(b'\x13')
                elif x == 'C': o.append(b'\x15')
                else: o.append(bytes(int(y, 16) for y in x.split(':')))
            elif c == '|': o.append(b'\x01')
            elif c == '^': o.append('meio')
            elif c == '♪': o.append(NOTA)
            else:
                v = FALA.get(c)
                if v is None:
                    s = simples(c)
                    if s is not None: v = s - 0x60 & 255 if s != 0xFF else 0x7F
                    elif c in LARGA: v = LARGA[c] - 0x60 & 255
                    else: self.m.erro(onde, "letra que não existe:", repr(c)); continue
                o.append(v)
        return self.centra(o)

    def tamanho(self, l):
        w = 0
        for x in l:
            if isinstance(x, int): w += self.larg(x)
            elif isinstance(x, bytes) and 2 <= x[0] < 0x10: w += sum(self.larg(simples(c) - 0x60) for c in NOMES[x[0] - 2])
        return w

    def centra(self, l):
        o = []
        for i, x in enumerate(l):
            if x != 'meio': o.append(x); continue
            f = i + 1
            while f < len(l) and l[f] not in (b'\x01', b'\x13'): f += 1
            n = max(0, (FIM_DA_LINHA - 4 - self.tamanho(l[i + 1:f])) // 2 // self.larg(0x7F))
            if n: o.append(bytes([0x14, n]))
        return o

    def percorre(self, l, onde):
        """Refaz a quebra de linha do jogo: paginas, linhas, e onde cai cada opcao."""
        x, linha, pag, cheia = 4, 0, 0, False
        opc, i = [], 0
        def nova():
            nonlocal x, linha, pag
            x = 4; linha += 1
            if linha == 4: linha = 0; pag += 1
        while i < len(l):
            c = l[i]
            if isinstance(c, bytes):
                if c[0] == 1: nova(); i += 1; continue
                if c[0] == 0x13: x, linha, pag = 4, 0, pag + 1; i += 1; continue
                if c[0] == 0x14: x += c[1] * self.larg(0x7F); i += 1; continue
                if c[0] == 0x15: opc.append((pag, linha, x)); x += self.larg(0xFF); i += 1; continue
                if c[0] in (0x10, 0x11, 0x12, 0x16): i += 1; continue
            # palavra
            j, w = i, 0
            while j < len(l) and l[j] != 0x7F:
                if isinstance(l[j], bytes):
                    if 2 <= l[j][0] < 0x10: w += self.tamanho([l[j]]); j += 1
                    elif l[j][0] in (0x19, 0x1A, 0x1B): w += 70; j += 1
                    break
                w += self.larg(l[j]); j += 1
            if j == i:                                              # espaco
                if x + self.larg(0x7F) < FIM_DA_LINHA: x += self.larg(0x7F)
                else: nova()
                i += 1; continue
            if x + w >= FIM_DA_LINHA:
                if opc and opc[-1][0] == pag: self.m.erro(onde, "opção de escolha passa da linha")
                if w > FIM_DA_LINHA - 4: self.m.erro(onde, "palavra maior que a linha")
                nova()
            x += w; i = j
        if any(o[0] != opc[0][0] for o in opc): self.m.erro(onde, "opções em páginas diferentes")
        if len({(o[0], o[1]) for o in opc}) != len(opc) and len(opc) > 0: self.m.avisos.append(onde + ": opções na mesma linha")
        return pag, linha, opc

    def monta(self, textos):
        orig = [self.original(i) for i in range(self.N)]
        dono = {}
        for i, b in enumerate(orig): dono.setdefault(b, i)
        corpo = {}
        for b, i in dono.items():
            onde = 'falas %d' % i
            if i in textos:
                velho = self.abre(b)
                l = self.le(textos[i], onde) + (self.cauda(velho) if textos[i] else [])
                p1, p2 = self.percorre(velho, 'original'), self.percorre(l, onde)
                if len(p1[2]) != len(p2[2]): self.m.erro(onde, "número de opções diferente do original")
                if any(isinstance(x, bytes) and x[0] == 0x12 for x in velho) and p2[0] > p1[0]:
                    self.m.avisos.append("%s: %d páginas com tempo marcado (eram %d)" % (onde, p2[0] + 1, p1[0] + 1))
            else:
                if b: self.m.avisos.append(onde + " ficou no original")
                l = self.abre(b)
            corpo[i] = l
        self.m.erros = [e for e in self.m.erros if not e.startswith('original')]
        self.m.avisos = [e for e in self.m.avisos if not e.startswith('original')]
        pares = self.escolhe(list(corpo.values()) + self.lugares)
        self.pares = pares
        for i, (a, b) in enumerate(pares): self.rom.poe(PARES + 2 * i, bytes([a, b]))
        cod = {i: self.compacta(l, 'falas %d' % i) + b'\0' for i, l in corpo.items()}
        # na ordem, ate encher o banco CD; dali em diante, CE
        lugar, p, corte = {}, self.INI, None
        texto_em = {}
        for i in sorted(cod):
            b = cod[i]
            if b in texto_em and (corte is None or texto_em[b] >= self.MEIO): lugar[i] = texto_em[b]; continue
            if corte is None and p + len(b) > self.MEIO: corte = i; p = self.MEIO
            if corte is not None and p + len(b) > self.FIM: break
            self.rom.poe(p, b); lugar[i] = texto_em[b] = p; p += len(b)
        total = sum(map(len, cod.values()))
        self.m.uso.append(("falas", total, self.FIM - self.INI))
        if len(lugar) < len(cod): self.m.erro("falas não cabem:", total, "de", self.FIM - self.INI); return
        self.rom.poe16(self.PRIMEIRA_CE, corte if corte is not None else self.N)
        for i, b in enumerate(orig):
            a = lugar[dono[b]]
            if (i >= corte) != (a >= self.MEIO):                    # repetida do outro lado do corte: mais uma copia
                c = cod[dono[b]]
                if p + len(c) > self.FIM or i < corte: self.m.erro("falas: repetida sem lugar", i); return
                self.rom.poe(p, c); a = p; p += len(c)
                lugar[dono[b]] = a if dono[b] >= corte else lugar[dono[b]]
            self.rom.poe16(self.PONT + 2 * i, a & 0xffff)

    @staticmethod
    def trechos(ls):
        t = collections.Counter()
        for l in ls:
            s = []
            for x in l + [b'']:
                if isinstance(x, int): s.append(x)
                elif s: t[bytes(s)] += 1; s = []
        return t


    @staticmethod
    def divide(s, pares, custo=1):
        """Menor numero de bytes; letra sem codigo proprio so sai num par."""
        n = len(s)
        c = [0] * (n + 1); como = [0] * n
        for i in range(n - 1, -1, -1):
            a = c[i + 1] + (1 if 0x20 <= s[i] < 0x80 else 1000); como[i] = 1
            if i + 1 < n and s[i:i + 2] in pares and c[i + 2] + 1 <= a: a = c[i + 2] + 1; como[i] = 2
            c[i] = a
        o, i = [], 0
        while i < n: o.append(s[i:i + como[i]]); i += como[i]
        return o, c[0]

    def escolhe(self, ls):
        tr = self.trechos(ls)
        conta = collections.Counter()
        for s, n in tr.items():
            for i in range(len(s) - 1): conta[s[i:i + 2]] += n
        pares = [p for p, _ in conta.most_common(128)]
        def mede(ps):
            u, total = collections.Counter(), 0
            ps = set(ps)
            for s, n in tr.items():
                o, c = self.divide(s, ps); total += c * n
                for x in o:
                    if len(x) == 2: u[x] += n
            return total, u
        melhor, uso = mede(pares)
        for _ in range(60):
            # troca os menos usados pelos pares que mais sobram em letras soltas
            resto = collections.Counter()
            ps = set(pares)
            for s, n in tr.items():
                o, _c = self.divide(s, ps)
                for a, b in zip(o, o[1:]):
                    if len(a) == 1 and len(b) == 1: resto[a + b] += n * (1 if a[0] < 0x80 and b[0] < 0x80 else 1000)
            fora = sorted(pares, key=lambda p: uso[p])[:8]
            novos = [p for p, _ in resto.most_common(8)]
            feito = False
            for k in (8, 4, 2, 1):
                t = [p for p in pares if p not in fora[:k]] + novos[:k]
                m, u = mede(t)
                if m < melhor: pares, melhor, uso, feito = t, m, u, True; break
            if not feito: break
        return sorted(pares)

    def compacta(self, l, onde):
        num = {p: 0x80 + i for i, p in enumerate(self.pares)}
        o, s = bytearray(), []
        for x in l + [b'']:
            if isinstance(x, int): s.append(x); continue
            if s:
                for y in self.divide(bytes(s), num)[0]:
                    if len(y) == 1 and not 0x20 <= y[0] < 0x80: self.m.erro(onde, "letra rara sem par"); y = b'\x5f'
                    o.append(num[y] if len(y) == 2 else y[0])
                s = []
            o += x
        return bytes(o)




def monta(pasta, caminho_rom):
    rom = Rom(caminho_rom)
    conf, t = le_pasta(pasta)
    m = Montagem(rom)
    desenha_letras(rom)
    for sec, base, n, tam, ic in (('itens', 0x12B300, 256, 13, 1), ('tipos', 0x126F00, 16, 7, 0), ('magias', 0x26F567, 54, 7, 1), ('espers', 0x26F6E1, 27, 8, 0),
                                  ('ataques', 0x26F7B9, 175, 10, 0), ('ataques_esper', 0x26FE8F, 27, 10, 0), ('dancas', 0x26FF9D, 8, 12, 0),
                                  ('bushido', 0xF3C40, 8, 12, 0), ('comandos', 0x18CEA0, 32, 7, 0), ('estados', 0x2ADE1, 32, 10, 0), ('raros', 0xEFBA0, 20, 13, 0),
                                  ('inimigos', 0xFC050, 384, 10, 0), ('especiais', 0xFD0D0, 384, 10, 0), ('personagens', 0x478C0, 64, 6, 0)):
        m.nomes(sec, t.pop(sec, {}), base, n, tam, ic)
    def zero(r, a): return r.index(0, a) - a
    def batalha(r, a):
        q = a
        while r[q]: q += 2 if r[q] in (2, 6, 12, 14, 15, 18) else 1
        return q - a
    for sec, pont, base, n, ini, fim, lim in (
            ('desc_itens', 0x2D7AA0, 0x2D6400, 256, 0x2D6400, 0x2D77A0, 220), ('desc_magias', 0x18CF80, 0x18C9A0, 54, 0x18C9A0, 0x18CEA0, 220),
            ('desc_espers', 0xFFE40, 0xF3940, 27, 0xF3940, 0xF3C40, 220), ('desc_bonus', 0x2DFFD0, 0x2DFE00, 17, 0x2DFE00, 0x2DFFD0, 220),
            ('desc_saberes', 0x2D7A70, 0x2D77A0, 24, 0x2D77A0, 0x2D7A70, 220), ('desc_bushido', 0xFFFAE, 0xFFD00, 8, 0xFFD00, 0xFFE00, 220),
            ('desc_blitz', 0xFFF9E, 0xFFC00, 8, 0xFFC00, 0xFFD00, 220), ('desc_raros', 0xEFB60, 0xEFCB0, 20, 0xEFCB0, 0xEFFF0, 220)):
        def faz(x, onde, lim=lim):
            b = m.pequeno(x, onde, larga=True)
            if m.largura(b) > lim: m.erro(onde, "linha larga demais:", m.largura(b), "de", lim, x)
            if b.count(1) > 1: m.erro(onde, "mais de duas linhas")
            return b
        m.tabela(sec, t.pop(sec, {}), pont, base, n, ini, fim, faz, zero)
    def aviso(x, onde):
        b = m.pequeno(x, onde, larga=True, controles=True)
        if m.largura(b) > 236: m.erro(onde, "linha larga demais:", m.largura(b), x)
        return b
    m.tabela('avisos', t.pop('avisos', {}), 0x11F7A0, 0x110000, 256, 0x11F000, 0x11F7A0, aviso, batalha)
    fb = t.pop('falas_batalha', {})
    if 141 in fb: fb.update({i: fb[141] for i in range(142, 256)})
    m.tabela('falas_batalha', fb, 0xFDFE0, 0xF0000, 256, 0xFE1E0, 0xFF450, aviso, batalha)
    m.tabela('cenas_batalha', t.pop('cenas_batalha', {}), 0x10D000, 0x100000, 256, 0x10D200, 0x10FE00, aviso, batalha)
    m.menus(t.pop('menus', {}), [0x3FC00, 0x3FFB0])
    for a, x in t.pop('soltos', {}).items():
        n = MENUS_SOLTOS.get(a, 0)
        b = m.pequeno(x, 'soltos %X' % a)
        if len(b) > n: m.erro('soltos %X' % a, "só cabem", n, "letras:", x); continue
        rom.poe(a, b + b'\xff' * (n - len(b)))
    if 'creditos' in t: creditos(m, t.pop('creditos'), [0x2A670, 0x2A7F0, 0])
    f = Falas(m)
    lug = t.pop('lugares', {})
    lidos = {i: f.le(x, 'lugares %d' % i) for i, x in lug.items()}
    f.lugares = list(lidos.values())
    f.monta(t.pop('falas', {}))
    m.tabela('lugares', {i: i for i in lidos}, 0x268400, 0xEF100, 73, 0xEF100, 0xEF600, lambda x, onde: f.compacta(lidos[x], onde), zero)
    for sec in t: m.erro("seção desconhecida:", sec)
    return conf, m


def trocas(limpa, nova):
    """So os bytes que mudaram, juntando vizinhos proximos. Trecho que ja existe na ROM vira copia: o mod nao leva nada do jogo."""
    muda = [k for k in range(len(limpa)) if limpa[k] != nova[k]]
    faixas = []
    for k in muda:
        if faixas and k - faixas[-1][1] <= 12: faixas[-1][1] = k + 1
        else: faixas.append([k, k + 1])
    o = []
    def poe(a, b, **como):
        if limpa[a:b] == nova[a:b]: return
        o.append({"addr": "%02X:%04X" % (0xC0 | a >> 16, a & 0xffff), **(como or {"bytes": nova[a:b].hex().upper()}),
                  "orig_sha256": hashlib.sha256(limpa[a:b]).hexdigest()})
    for a, b in faixas:
        while (q := trecho_da_rom(nova[a:b], limpa)) >= 0:
            ini = a + q
            de = limpa.index(nova[ini:ini + 24])
            n = 24
            while ini + n < b and de + n < len(limpa) and limpa[de + n] == nova[ini + n]: n += 1
            if ini > a: poe(a, ini)
            poe(ini, ini + n, copiar="%02X:%04X" % (0xC0 | de >> 16, de & 0xffff), tamanho=n)
            a = ini + n
        if a < b: poe(a, b)
    return o


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('o_que', choices=('montar', 'conferir')); p.add_argument('pasta'); p.add_argument('--rom', required=True)
    p.add_argument('-o', '--saida'); p.add_argument('--rom-pronta', help="so para teste: grava a ROM ja trocada (nunca distribua)")
    a = p.parse_args()
    conf, m = monta(a.pasta, a.rom)
    for x in m.uso: print("%-14s %6d de %6d bytes" % x)
    for x in m.avisos: print("aviso:", x)
    for x in m.erros: print("ERRO:", x)
    if m.erros: sys.exit("%d erros" % len(m.erros))
    if a.rom_pronta: open(a.rom_pronta, 'wb').write(m.rom.d)
    if a.o_que == 'montar':
        if not a.saida: sys.exit("falta -o SAIDA")
        d = os.path.join(a.saida, conf['id']); os.makedirs(d, exist_ok=True)
        t = trocas(m.rom.limpa, bytes(m.rom.d))
        mod = {"id": conf['id'], "name": conf['nome'], "description": conf['descricao'],
               "options": [{"id": "original", "name": conf.get('original', 'Original'), "patches": []}, {"id": conf['opcao'], "name": conf['nome_opcao'], "patches": t,
                           "interface": {"letras": {"%02X" % v: k for k, v in {**LARGA, **MENU}.items()},
                                         "letras_falas": {"%02X" % v: k for v, k in codigos_das_falas().items()}}}]}
        with open(os.path.join(d, 'mod.json'), 'w', encoding='utf-8') as f: json.dump(mod, f, ensure_ascii=False, separators=(',', ':')); f.write('\n')
        print("%d trocas, %d bytes -> %s/mod.json" % (len(t), sum(len(x.get("bytes", "")) // 2 for x in t), d))


if __name__ == '__main__': main()

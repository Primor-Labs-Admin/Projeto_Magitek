"""Desmonta trechos dos bancos C0 a C3 da ROM, uma linha por rotina, com o nome em C das ja conferidas.

Uso: MAGITEK_TEST_ROM=rom.sfc python3 tools/descomp/desmonta.py C1 1000-1200 [mais faixas]
Segue os desvios a partir das rotinas da lista (A de 8 bits, X de 16 na entrada). `W` marca A de 16 bits.
Nao guardar a saida no repositorio."""
import csv
import os
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[2]
N="""brk:i1 ora:(d,x) cop:i1 ora:s tsb:d ora:d asl:d ora:[d] php ora:#m asl:A phd tsb:a ora:a asl:a ora:l
bpl:r ora:(d),y ora:(d) ora:(s),y trb:d ora:d,x asl:d,x ora:[d],y clc ora:a,y inc:A tcs trb:a ora:a,x asl:a,x ora:l,x
jsr:a and:(d,x) jsl:l and:s bit:d and:d rol:d and:[d] plp and:#m rol:A pld bit:a and:a rol:a and:l
bmi:r and:(d),y and:(d) and:(s),y bit:d,x and:d,x rol:d,x and:[d],y sec and:a,y dec:A tsc bit:a,x and:a,x rol:a,x and:l,x
rti eor:(d,x) wdm:i1 eor:s mvp:mv eor:d lsr:d eor:[d] pha eor:#m lsr:A phk jmp:a eor:a lsr:a eor:l
bvc:r eor:(d),y eor:(d) eor:(s),y mvn:mv eor:d,x lsr:d,x eor:[d],y cli eor:a,y phy tcd jml:l eor:a,x lsr:a,x eor:l,x
rts adc:(d,x) per:rl adc:s stz:d adc:d ror:d adc:[d] pla adc:#m ror:A rtl jmp:(a) adc:a ror:a adc:l
bvs:r adc:(d),y adc:(d) adc:(s),y stz:d,x adc:d,x ror:d,x adc:[d],y sei adc:a,y ply tdc jmp:(a,x) adc:a,x ror:a,x adc:l,x
bra:r sta:(d,x) brl:rl sta:s sty:d sta:d stx:d sta:[d] dey bit:#m txa phb sty:a sta:a stx:a sta:l
bcc:r sta:(d),y sta:(d) sta:(s),y sty:d,x sta:d,x stx:d,y sta:[d],y tya sta:a,y txs txy stz:a sta:a,x stz:a,x sta:l,x
ldy:#x lda:(d,x) ldx:#x lda:s ldy:d lda:d ldx:d lda:[d] tay lda:#m tax plb ldy:a lda:a ldx:a lda:l
bcs:r lda:(d),y lda:(d) lda:(s),y ldy:d,x lda:d,x ldx:d,y lda:[d],y clv lda:a,y tsx tyx ldy:a,x lda:a,x ldx:a,y lda:l,x
cpy:#x cmp:(d,x) rep:i1 cmp:s cpy:d cmp:d dec:d cmp:[d] iny cmp:#m dex wai cpy:a cmp:a dec:a cmp:l
bne:r cmp:(d),y cmp:(d) cmp:(s),y pei:d cmp:d,x dec:d,x cmp:[d],y cld cmp:a,y phx stp jml:[a] cmp:a,x dec:a,x cmp:l,x
cpx:#x sbc:(d,x) sep:i1 sbc:s cpx:d sbc:d inc:d sbc:[d] inx sbc:#m nop xba cpx:a sbc:a inc:a sbc:l
beq:r sbc:(d),y sbc:(d) sbc:(s),y pea:a sbc:d,x inc:d,x sbc:[d],y sed sbc:a,y plx xce jsr:(a,x) sbc:a,x inc:a,x sbc:l,x""".split()
TAM = {"i1": 2, "r": 2, "rl": 3, "mv": 3, "A": 1, "": 1}
MEMORIA16 = "lda sta adc sbc stz and ora eor cmp bit inc dec asl lsr rol ror tsb trb pha pla".split()


def instrucao(rom, o, m, x):
    nome, _, modo = N[rom[o]].partition(":")
    tam = 3 - m if modo == "#m" else 3 - x if modo == "#x" else TAM.get(modo) or (4 if "l" in modo else 3 if "a" in modo else 2)
    return nome, modo, tam, int.from_bytes(rom[o + 1:o + tam], "little")


def segue(rom, banco, e, vistas):
    """Percorre a rotina em e, guardando a largura de A e X em cada instrucao."""
    fila = [(e, 1, 0, ())]
    while fila:
        a, m, x, pilha = fila.pop()
        while banco <= a < banco + 0x10000 and a not in vistas:
            vistas[a] = m, x
            nome, modo, tam, v = instrucao(rom, a - 0xC00000, m, x)
            if nome == "php": pilha += ((m, x),)
            if nome == "plp" and pilha: (m, x), pilha = pilha[-1], pilha[:-1]
            if nome == "rep": m &= ~(v >> 5) & 1; x &= ~(v >> 4) & 1
            if nome == "sep": m |= v >> 5 & 1; x |= v >> 4 & 1
            if modo == "r": fila.append((a + 2 + (v ^ 128) - 128, m, x, pilha))
            if nome == "jsr" and modo == "a": fila.append((banco | v, m, x, ()))
            if nome == "jmp" and modo == "a": fila.append((banco | v, m, x, pilha))
            if nome in ("rts", "rtl", "rti", "jmp", "jml", "bra", "brl"): break
            a += tam


def main(banco, *faixas):
    rom = Path(os.environ["MAGITEK_TEST_ROM"]).read_bytes()
    banco = int(banco, 16) << 16
    docs = RAIZ / "docs/descompilacao"
    entradas = sorted(int(l["endereco"], 16) for l in csv.DictReader(open(docs / "rotinas.tsv"), delimiter="\t"))
    nomes = {int(l["endereco"], 16): l["funcao_c"] for l in csv.DictReader(open(docs / "conferidas.tsv"), delimiter="\t")}
    vistas = {}
    for e in entradas:
        if e >> 16 == banco >> 16: segue(rom, banco, e, vistas)
    for faixa in faixas:
        ini, fim = (banco | int(v, 16) for v in faixa.split("-"))
        linha, antes = [], None
        for a in sorted(k for k in vistas if ini <= k < fim):
            if antes is not None and (a != antes or a in entradas): print("; ".join(linha)); linha = []
            m, x = vistas[a]
            nome, modo, tam, v = instrucao(rom, a - 0xC00000, m, x)
            if not linha: linha.append(f"{a & 0xFFFF:04X} {nomes.get(a, '')}:")
            if modo == "r": arg = f"{a + 2 + (v ^ 128) - 128 & 0xFFFF:04X}"
            elif modo in ("", "A"): arg = modo
            elif modo[0] == "#" or modo in ("i1", "mv", "rl"): arg = f"#{v:0{2 * (tam - 1)}X}"
            else: arg = "".join(f"{v:0{2 * (tam - 1)}X}" if c in "lad" else c for c in modo) if modo != "s" else f"{v:02X},s"
            alvo = nomes.get(banco | v if modo == "a" else v, "") if nome in ("jsr", "jsl", "jmp", "jml") else ""
            linha.append(f"{a & 0xFF:02X} {nome} {arg}{'' if m or nome not in MEMORIA16 else 'W'} {alvo}".rstrip())
            antes = a + tam
        print("; ".join(linha))


if __name__ == "__main__":
    main(*sys.argv[1:])

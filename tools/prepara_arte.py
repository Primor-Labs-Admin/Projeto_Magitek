#!/usr/bin/env python3
"""Prepara a arte do menu a partir das imagens originais.

  python3 tools/prepara_arte.py PASTA_DOS_ORIGINAIS jogo/arte

A pasta tem cristal-original.png, moldura-original.png, emblema-original.png e assim por diante, um por funcao daqui.

cristal.png: limpa o ruido do fundo, corta a sobra e reduz.
moldura.png: tira o vidro desenhado (o do menu e ao vivo) e remonta o latao em
pecas que esticam so onde ele e reto. Os cortes, repetidos em jogo/tela.c:
  colunas  278 canto | 4 estica | 448 centro | 4 estica | 278 canto
  linhas   398 topo  | 4 estica |  95 meio   | 4 estica | 392 pe
emblema.png: limpa e corta a sobra.
icones.png: folha de 3 x 2; vira uma fila de seis, na ordem do menu.
pecas.png: idem, na ordem da folha: mao, seta, moeda, espada, escudo, pocao.
retratos.png: folha de 5 x 4 com os rostos pintados, na ordem dos retratos do jogo. Le retratos/NN-nome.png, com NN de
01 a 19; a casa de quem ainda nao tem pintura fica transparente, e o programa usa o retrato da ROM.
fundo.png: a pintura do menu inicial, so sem os dados extras do arquivo.
janela-texto.png, loja.png, batalha.png: molduras finas, remontadas como a grande (tabela LATOES, repetida em jogo/tela.c).
Precisa de Pillow e numpy.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

CANTO, CENTRO, TOPO, MEIO, PE, TIRA = 278, 448, 398, 95, 392, 4
X0, Y0 = 95, 70            # canto da moldura na imagem original
CORTE_L1, CORTE_L2 = Y0 + TOPO, Y0 + TOPO + MEIO
COLUNA_PE = X0 + CANTO     # no pe, aqui so ha frisos e canos retos
EIXO = 1023                # x + espelho(x)

# borda interna do latao, metade esquerda, de cima (meio do arco) para baixo
CONTORNO = [
    [(511.5, 193.3), (472, 196), (447, 203), (422, 215), (405, 229), (388, 246.7), (378.3, 258)],
    [(271, 258.6), (255, 265), (243, 277), (236, 291), (233.6, 306)],
    [(233.6, 306), (215, 308), (201, 315), (191, 327), (186.2, 344)],
    [(186.5, 721), (190, 735), (197.5, 747.5), (210, 756), (222.5, 759), (234.6, 760)],
    [(234.6, 760), (235.5, 771), (241, 787.5), (252.5, 801), (266, 809), (280, 811)],
    [(511.5, 811)],
]


def curva(pontos, passos=12):
    """Catmull-Rom pelos pontos."""
    p = [pontos[0], *pontos, pontos[-1]]
    saida = []
    for a, b, c, d in zip(p, p[1:], p[2:], p[3:]):
        for k in range(passos):
            t = k / passos
            saida.append(tuple(
                0.5 * (2 * b[i] + (c[i] - a[i]) * t + (2 * a[i] - 5 * b[i] + 4 * c[i] - d[i]) * t * t
                       + (3 * b[i] - a[i] - 3 * c[i] + d[i]) * t ** 3) for i in (0, 1)))
    return [*saida, pontos[-1]]


def limpa(img):
    """O fundo transparente veio com um chuvisco quase invisivel: zera e reescala o resto."""
    p = np.array(img.convert("RGBA")).astype(np.float32)
    p[..., 3] = np.clip((p[..., 3] - 7) * 255 / 248, 0, 255)
    return p


def estende_cor(p, voltas=3):
    """Da aos pixels transparentes a cor do vizinho, para a borda nao escurecer ao reduzir na tela."""
    a = p[..., 3:] / 255
    cor, peso = p[..., :3] * a, a.copy()
    for _ in range(voltas):
        soma_c, soma_p = np.zeros_like(cor), np.zeros_like(peso)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                soma_c += np.roll(cor, (dy, dx), (0, 1))
                soma_p += np.roll(peso, (dy, dx), (0, 1))
        falta = (peso == 0) & (soma_p > 0)
        cor = np.where(falta, soma_c / np.maximum(soma_p, 1e-6), cor)
        peso = np.where(falta, 1, peso)
    r = p.copy()
    r[..., :3] = np.where((a == 0) & (peso > 0), cor, np.where(a == 0, 0, p[..., :3]))
    return r


def salva(p, destino):
    Image.fromarray(np.clip(np.rint(p), 0, 255).astype(np.uint8), "RGBA").save(destino, optimize=True)
    print(destino, p.shape[1], "x", p.shape[0], destino.stat().st_size, "bytes")


def corta(p, sobra=4):
    ys, xs = np.nonzero(p[..., 3] > 60)
    y0, x0 = max(ys.min() - sobra, 0), max(xs.min() - sobra, 0)
    return p[y0:ys.max() + sobra + 1, x0:xs.max() + sobra + 1]


def reduz(p, largo, alto):
    a = p[..., 3:] / 255
    m = np.concatenate([p[..., :3] * a, p[..., 3:]], 2)
    canais = [np.array(Image.fromarray(m[..., i]).resize((largo, alto), Image.LANCZOS)) for i in range(4)]
    m = np.clip(np.stack(canais, 2), 0, 255)
    m[..., :3] = np.where(m[..., 3:] > 0, m[..., :3] / np.maximum(m[..., 3:] / 255, 1e-3), 0)
    return np.clip(m, 0, 255)


def cristal(origem, destino):
    p = corta(limpa(Image.open(origem)))
    alto = 720
    salva(estende_cor(reduz(p, round(p.shape[1] * alto / p.shape[0]), alto)), destino)


def emblema(origem, destino):
    salva(estende_cor(corta(limpa(Image.open(origem)))), destino)


def icones(origem, destino, lado=128):
    p = limpa(Image.open(origem))
    a, l = p.shape[0] // 2, p.shape[1] // 3
    fila = np.zeros((lado, 6 * lado, 4), np.float32)
    # na folha: jogar, mods, ajustes / sair, ponto guardado, voltar
    for i, (linha, coluna) in enumerate([(1, 2), (0, 0), (1, 1), (0, 1), (0, 2), (1, 0)]):
        q = corta(p[linha * a:(linha + 1) * a, coluna * l:(coluna + 1) * l], 0)
        e = (lado - 8) / max(q.shape[:2])
        q = reduz(q, round(q.shape[1] * e), round(q.shape[0] * e))
        y, x = (lado - q.shape[0]) // 2, i * lado + (lado - q.shape[1]) // 2
        fila[y:y + q.shape[0], x:x + q.shape[1]] = q
    salva(estende_cor(fila), destino)


def sem_vidro(p):
    esq = [q for trecho in CONTORNO for q in (curva(trecho) if len(trecho) > 1 else trecho)]
    volta = esq + [(EIXO - x, y) for x, y in reversed(esq)]
    f = 4
    m = Image.new("L", (p.shape[1] * f, p.shape[0] * f))
    ImageDraw.Draw(m).polygon([((x + .5) * f, (y + .5) * f) for x, y in volta], fill=255)
    m = m.resize((p.shape[1], p.shape[0]), Image.BOX)
    dentro = np.array(m).astype(np.float32) / 255
    # sombra do latao sobre o vidro
    sombra = 1 - np.array(m.filter(ImageFilter.GaussianBlur(9))).astype(np.float32) / 255
    r = p.copy()
    al = dentro * np.clip(sombra * 1.5, 0, .8)
    fora = 1 - dentro
    total = al + fora
    escuro = np.array([5, 6, 18], np.float32)
    r[..., :3] = (p[..., :3] * fora[..., None] + escuro * al[..., None]) / np.maximum(total, 1e-6)[..., None]
    r[..., 3] = np.where(dentro > 0, 255 * total, p[..., 3])
    return r


def perfil_topo(p):
    """Um corte reto da faixa de cima, sem os arabescos: cada altura vem de onde ela esta limpa."""
    c = np.zeros((TOPO, 4), np.float32)

    def de(y0, y1, colunas):
        c[y0 - Y0:y1 - Y0] = np.median(p[y0:y1][:, colunas], axis=1)

    friso = [x for x in range(262, 318) if not 282 <= x <= 304]
    de(Y0, 186, list(range(276, 284)))               # o cano por fora
    de(186, 211, list(range(240, 318)))
    de(238, Y0 + TOPO, friso)
    fundo = p[211:238, 215:318, :3].reshape(-1, 3)   # o rebaixo: a cor mais comum, escura nas beiras
    cor = np.median(fundo[np.abs(fundo.sum(1) - np.percentile(fundo.sum(1), 40)) < 12], axis=0)
    for y in range(211, 238):
        beira = min(y - 210, 238 - y)
        c[y - Y0, :3] = cor * (1 - .45 * np.exp(-beira / 2.5))
        c[y - Y0, 3] = 255
    return c


def emenda(destino, reto, y0, y1, x0, x1):
    """Passa aos poucos do latao original (x0) para o corte reto (x1): o brilho nao muda de repente."""
    t = np.linspace(0, 1, abs(x1 - x0) + 1)[None, :, None]
    fatia = slice(x0, x1 + 1) if x1 > x0 else slice(x1, x0 + 1)
    t = t if x1 > x0 else t[:, ::-1]
    destino[y0:y1, fatia] = destino[y0:y1, fatia] * (1 - t) + reto[y0:y1, None] * t


def moldura(origem, destino):
    p = sem_vidro(limpa(Image.open(origem)))
    alto, largo = TOPO + MEIO + PE + 2 * TIRA, 2 * (CANTO + TIRA) + CENTRO
    r = np.zeros((alto, largo, 4), np.float32)
    topo = perfil_topo(p)
    borda = 186 - Y0
    # canto de cima e canto de baixo, com os lados
    esq = p[Y0:, X0:X0 + CANTO].copy()
    esq[:borda, 280 - X0:] = topo[:borda, None]      # o ornamento de fora fica com o centro
    lisas = ((borda, 205 - Y0), (254 - Y0, 262 - Y0))  # alturas sem enfeite perto da emenda
    emenda(esq, topo, *lisas[0], 300 - X0, 350 - X0)
    esq[borda:TOPO, 351 - X0:] = topo[borda:, None]
    m1, m2 = TOPO + TIRA, TOPO + TIRA + MEIO
    m3 = m2 + TIRA
    r[:TOPO, :CANTO] = esq[:TOPO]
    r[TOPO:m1, :CANTO] = p[CORTE_L1 - 1:CORTE_L1 + 2, X0:X0 + CANTO].mean(0)
    r[m1:m2, :CANTO] = esq[TOPO:TOPO + MEIO]
    r[m2:m3, :CANTO] = p[CORTE_L2 - 1:CORTE_L2 + 2, X0:X0 + CANTO].mean(0)
    r[m3:, :CANTO] = esq[TOPO + MEIO:TOPO + MEIO + PE]
    # faixas retas
    pe = p[CORTE_L2:CORTE_L2 + PE, COLUNA_PE]
    cx = CANTO + TIRA
    r[:TOPO, CANTO:cx] = topo[:, None]
    r[m3:, CANTO:cx] = pe[:, None]
    # ornamentos do centro
    x0 = 512 - CENTRO // 2
    r[:TOPO, cx:cx + CENTRO] = p[Y0:Y0 + TOPO, x0:x0 + CENTRO]
    for a, b in lisas:
        emenda(r, topo, a, b, cx + 330 - x0, cx)
        emenda(r, topo, a, b, cx + EIXO - 330 - x0, cx + CENTRO - 1)
    r[lisas[0][1]:lisas[1][0], cx:cx + 320 - x0] = topo[lisas[0][1]:lisas[1][0], None]
    r[lisas[0][1]:lisas[1][0], cx + 704 - x0:cx + CENTRO] = topo[lisas[0][1]:lisas[1][0], None]
    r[m3:, cx:cx + CENTRO] = pe[:, None]
    fim = EIXO - COLUNA_PE
    r[m3:, cx + COLUNA_PE - x0:cx + fim - x0] = p[CORTE_L2:CORTE_L2 + PE, COLUNA_PE:fim]
    r[m3:, cx + fim - x0:cx + CENTRO] = p[CORTE_L2:CORTE_L2 + PE, fim - 1][:, None]
    emenda(r[m3:], pe, 0, PE, cx + fim - x0, cx + CENTRO - 1)
    # o lado direito e o espelho do esquerdo
    r[:, cx + CENTRO:] = r[:, :cx][:, ::-1]
    r[r[..., 3] < 3] = 0
    salva(estende_cor(r), destino)


def pecas(origem, destino, lado=128):
    p = limpa(Image.open(origem))
    a, l = p.shape[0] // 2, p.shape[1] // 3
    fila = np.zeros((lado, 6 * lado, 4), np.float32)
    for i in range(6):
        q = corta(p[i // 3 * a:(i // 3 + 1) * a, i % 3 * l:(i % 3 + 1) * l], 0)
        e = (lado - 8) / max(q.shape[:2])
        q = reduz(q, round(q.shape[1] * e), round(q.shape[0] * e))
        y, x = (lado - q.shape[0]) // 2, i * lado + (lado - q.shape[1]) // 2
        fila[y:y + q.shape[0], x:x + q.shape[1]] = q
    salva(estende_cor(fila), destino)


def fundo(origem, destino):
    Image.open(origem).convert("RGB").save(destino, optimize=True)
    print(destino, destino.stat().st_size, "bytes")


def retratos(pasta, destino, lado=320):
    folha = Image.new("RGBA", (5 * lado, 4 * lado))
    for n in range(19):
        achados = sorted(pasta.glob(f"{n + 1:02d}-*.png"))
        if achados:
            rosto = Image.open(achados[0]).convert("RGB").resize((lado, lado), Image.LANCZOS)
            folha.paste(rosto, (n % 5 * lado, n // 5 * lado))
    folha.save(destino, optimize=True)
    print(destino, destino.stat().st_size, "bytes")


# original, colunas e linhas das pecas (canto, centro, canto) e escala. Entre elas entram tiras de 4 pixels, que esticam.
# Um centro vazio quer dizer que o lado e uma tira so.
LATOES = {
    "texto": ("janela-texto", [(54, 250), (548, 796), (1094, 1290)], [(38, 232), (264, 492), (524, 718)], .84),
    "loja": ("loja", [(40, 184), (236, 628), (680, 824)], [(26, 250), None, (964, 1136)], .8),
    "comando": ("batalha", [(284, 356), (380, 484), (508, 580)], [(450, 522), (596, 700), (774, 846)], .8),
    "cartao": ("batalha", [(56, 130), (230, 328), (734, 808)], [(58, 132), None, (230, 304)], .8),
    "medidor": ("batalha", [(36, 162), (380, 484), (702, 828)], [(994, 1094), None, None], .84),
}


def latao(nome, pasta, destino):
    arquivo, colunas, linhas, escala = LATOES[nome]
    p = limpa(Image.open(pasta / f"{arquivo}-original.png"))

    def monta(q, partes):
        """Corta as colunas pedidas e poe entre elas o trecho reto, com passagem suave para a peca nao mostrar a emenda."""
        saida, n = [], len(partes)
        for i, parte in enumerate(partes):
            if parte is None:
                continue
            seguinte = next((r for r in partes[i + 1:] if r), None)
            peca = reduz(q[:, parte[0]:parte[1]], round((parte[1] - parte[0]) * escala), q.shape[0])
            if saida:
                peca = funde(peca, saida[-1][:, -1:], False)
            if seguinte:
                vao = q[:, parte[1]:seguinte[0]]
                meio = vao[:, vao.shape[1] // 4:max(vao.shape[1] * 3 // 4, 1)]
                a = meio[..., 3:]
                cor = (meio[..., :3] * a).sum(1) / np.maximum(a.sum(1), 1e-3)
                reto = np.concatenate([cor, a.mean(1)], 1)[:, None]
                peca = funde(peca, reto, True)
                saida += [peca, np.repeat(reto, 4, 1)]
            else:
                saida.append(peca)
        return np.concatenate(saida, 1)

    def funde(peca, reto, fim, n=10):
        t = np.linspace(0, 1, n)[None, :, None]
        r, fatia = peca.copy(), slice(-n, None) if fim else slice(0, n)
        t = t if fim else t[:, ::-1]
        a = r[:, fatia, 3:] * (1 - t) + reto[..., 3:] * t
        cor = r[:, fatia, :3] * r[:, fatia, 3:] * (1 - t) + reto[..., :3] * reto[..., 3:] * t
        r[:, fatia] = np.concatenate([cor / np.maximum(a, 1e-3), a], 2)
        return r

    r = monta(p, colunas)
    r = monta(r.transpose(1, 0, 2), linhas).transpose(1, 0, 2)
    r[r[..., 3] < 3] = 0
    salva(estende_cor(r), destino / f"latao-{nome}.png")
    print("   colunas", [q and round((q[1] - q[0]) * escala) for q in colunas], "linhas", [q and round((q[1] - q[0]) * escala) for q in linhas])


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    de, para = Path(sys.argv[1]), Path(sys.argv[2])
    para.mkdir(parents=True, exist_ok=True)
    for faz in (cristal, moldura, emblema, icones, pecas, fundo):
        faz(de / f"{faz.__name__}-original.png", para / f"{faz.__name__}.png")
    for nome in LATOES:
        latao(nome, de, para)
    retratos(de / "retratos", para / "retratos.png")

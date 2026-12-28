#!/usr/bin/env python3
"""Prepara a musica do menu inicial, que toca uma vez do comeco e depois repete um trecho sem emenda audivel.

  python3 tools/prepara_musica.py musica.mp3 jogo/arte/musica.wav

O trecho repetido tem 32 compassos (62,6 s). O fim do arquivo passa aos poucos para o som que vem logo antes do
comeco do trecho; os dois pontos estao tambem em jogo/musica.c. Precisa de numpy e ffmpeg.
"""
import subprocess
import sys

import numpy as np

TAXA = 32000
VOLTA, FIM = 584160, 2587616       # amostras: para onde volta e onde o arquivo acaba
PASSAGEM = 9600                    # 0,3 s


def main(origem, destino):
    cru = subprocess.run(["ffmpeg", "-v", "error", "-i", origem, "-ar", str(TAXA), "-ac", "2", "-f", "s16le", "-"],
                         check=True, stdout=subprocess.PIPE).stdout
    a = np.frombuffer(cru, "<i2").reshape(-1, 2).astype(np.float64)
    r = a[:FIM].copy()
    t = np.linspace(0, np.pi / 2, PASSAGEM)[:, None]
    r[FIM - PASSAGEM:] = a[FIM - PASSAGEM:FIM] * np.cos(t) + a[VOLTA - PASSAGEM:VOLTA] * np.sin(t)
    r = np.clip(np.rint(r), -32768, 32767).astype("<i2").tobytes()
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(TAXA), "-ac", "2", "-i", "-", "-map_metadata", "-1",
                    "-fflags", "+bitexact", "-flags:a", "+bitexact", "-c:a", "adpcm_ima_wav", destino], check=True, input=r)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])

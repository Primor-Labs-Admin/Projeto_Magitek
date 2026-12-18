# Sprites na ROM (primeiro resultado)

Método (sem adivinhar): replay da gravação g01 até um quadro, `tools/ppu_dump.c` copia VRAM/CGRAM/OAM do emulador, `tools/sprite_find.py` procura cada tile de sprite visível dentro da ROM, byte a byte.

Quadro 24000 de g01 (batalha, tela de vitória, Terra na armadura Magitek e dois soldados):
- 18 tiles de sprite não vazios; **18 achados na ROM**, idênticos. Logo, esses gráficos **não estão comprimidos** (4bpp planar, 32 bytes por tile).
- Regiões (arquivo): 0x150380–0x1506A0 (SNES $D5), 0x164080–0x164FA0 (SNES $D6) e 0x184520–0x184720 (SNES $D8).
- Ainda **não** feito: mapear as tabelas completas (quais tiles formam cada pose), as paletas e outros personagens/inimigos/mapas. Os gráficos em si ficam só no computador do produtor e não entram no repositório.

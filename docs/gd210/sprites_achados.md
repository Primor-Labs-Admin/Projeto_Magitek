# Sprites na ROM (primeiro resultado)

Método (sem adivinhar): replay da gravação g01 até um quadro, `tools/ppu_dump.c` copia VRAM/CGRAM/OAM do emulador, `tools/sprite_find.py` procura cada tile de sprite visível dentro da ROM, byte a byte.

Quadro 24000 de g01 (batalha, tela de vitória, Terra na armadura Magitek e dois soldados):
- 18 tiles de sprite não vazios; **18 achados na ROM**, idênticos. Logo, esses gráficos **não estão comprimidos** (4bpp planar, 32 bytes por tile).
- Regiões (arquivo): 0x150380–0x1506A0 (SNES $D5), 0x164080–0x164FA0 (SNES $D6) e 0x184520–0x184720 (SNES $D8).
- Ainda **não** feito: mapear as tabelas completas (quais tiles formam cada pose), as paletas e outros personagens/inimigos/mapas. Os gráficos em si ficam só no computador do produtor e não entram no repositório.

## Levantamento da rota g01 inteira (136 quadros, 1 a cada 1200)
`tools/gfx_survey.py` → `docs/gd210/graficos_g01.json` (só endereços).
- **58%** dos tiles com conteúdo na VRAM (mediana por quadro 70%, máx. 80%) existem byte a byte na ROM, sem compressão, em **200 blocos** de tiles consecutivos (4.788 tiles), nos bancos $C4, $D2, $D5, $D7, $D8, $DF, $E0–$E6, $E9, $EB–$ED.
- Os outros ~42% não aparecem na ROM como estão: provavelmente comprimidos (ou montados pelo jogo). Falta identificar o formato.
- Ainda não classificado: quais blocos são Terra, Vicks, Wedge, Locke ou cada inimigo. Isso exige ligar bloco → quadro (os quadros de cada bloco estão no JSON completo local).
- Código nativo: `native/include/magitek_gfx.h` e `native/src/magitek_gfx.c` (decodifica tiles 4bpp/2bpp e cores a partir de bytes da ROM passados pelo chamador). Teste: `tests/test_gfx_native.py` (4 sintéticos + 1 contra a VRAM do emulador, que roda só com ROM e dump privados).

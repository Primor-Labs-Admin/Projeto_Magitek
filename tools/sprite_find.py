"""Acha na ROM os tiles de sprite que estavam na tela de um quadro (dump de tools/ppu_dump.c).
Uso: python3 -I tools/sprite_find.py DIR_DO_DUMP QUADRO ROM
Imprime so enderecos (arquivo e SNES HiROM) e contagens; nao grava nenhum grafico."""
import sys, numpy as np
d, f, romp = sys.argv[1], sys.argv[2], sys.argv[3]
vram = np.fromfile(f"{d}/f{f}_vram.bin", dtype=np.uint8); oam = np.fromfile(f"{d}/f{f}_oam.bin", dtype="<u2")
obj = open(f"{d}/f{f}_obj.bin", "rb").read(); adr1 = obj[1] | obj[2] << 8; adr2 = obj[3] | obj[4] << 8
rom = open(romp, "rb").read(); rom = rom[512:] if len(rom) == 3145728 + 512 else rom
cands = set()
for i in range(128):
    w0, w1 = int(oam[2*i]), int(oam[2*i+1]); y = w0 >> 8
    if y < 224 or y >= 240:
        t, table = w1 & 255, (w1 >> 8) & 1
        for off in (0, 1, 16, 17): cands.add(((t + off) & 255, table))
hit = {}
for n, table in sorted(cands):
    b = (adr2 if table else adr1) + n * 16; v = bytes(vram[b*2:b*2+32])
    if len(set(v)) <= 4: continue
    j = rom.find(v); hit[(n, table)] = j
ok = {k: v for k, v in hit.items() if v >= 0}
print(f"tiles nao vazios: {len(hit)}; achados na ROM (byte a byte): {len(ok)}")
for (n, t), j in ok.items(): print(f"tile {n:3d} tabela {t}: arquivo 0x{j:06X}  SNES ${0xC0 + (j >> 16):02X}:{j & 0xFFFF:04X}")

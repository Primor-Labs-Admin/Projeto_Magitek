"""ROM inventada para testar o programa sem o jogo: python3 rom_de_teste.py SAIDA.sfc

So tem codigo proprio: liga a tela, pinta o fundo de azul, escreve no save e conta quadros. Os quatro ultimos bytes sao
calculados para o CRC32 ser o que o programa procura; nada aqui vem de Final Fantasy."""
import sys, zlib

TAM, CRC = 3145728, 0xA27F1C7A


def forja(d, alvo):
    """Ultimos 4 bytes que levam o CRC32 de d ao alvo."""
    t = [0] * 256
    for i in range(256):
        c = i
        for _ in range(8):
            c = c >> 1 ^ (0xEDB88320 if c & 1 else 0)
        t[i] = c
    volta = {v >> 24: i for i, v in enumerate(t)}
    v = alvo ^ 0xFFFFFFFF
    for _ in range(4):
        i = volta[v >> 24]
        v = (v ^ t[i]) << 8 & 0xFFFFFFFF | i
    return bytes(d) + (v ^ zlib.crc32(d) ^ 0xFFFFFFFF).to_bytes(4, "little")


def cria():
    d = bytearray(TAM - 4)
    codigo = bytes.fromhex(
        "78 18 fb e2 30"            # sei; clc; xce; sep #$30
        "a9 80 8d 00 21"            # tela apagada
        "9c 21 21 a9 00 8d 22 21 a9 28 8d 22 21"  # cor 0 = azul
        "a9 5a 8f 00 60 30"         # 1o byte do save = 5A
        "a9 0f 8d 00 21"            # tela acesa
        "a9 80 8d 00 42"            # interrupcao a cada quadro
        "cb 80 fd")                 # espera
    nmi = bytes.fromhex("48 ad 10 42 ee 00 1f d0 03 ee 01 1f 68 40")  # conta quadros em 7E:1F00
    d[0x8000:0x8000 + len(codigo)] = codigo
    d[0x8100:0x8100 + len(nmi)] = nmi
    d[0xFFC0:0xFFD5] = b"MAGITEK TESTE        "
    d[0xFFD5:0xFFDC] = bytes([0x31, 0x02, 0x0C, 0x03, 0x01, 0x00, 0x00])
    d[0xFFDC:0xFFE0] = bytes([0xFF, 0xFF, 0x00, 0x00])
    for v, a in ((0xFFEA, 0x8100), (0xFFFA, 0x8100), (0xFFFC, 0x8000)):
        d[v:v + 2] = a.to_bytes(2, "little")
    r = forja(d, CRC)
    assert len(r) == TAM and zlib.crc32(r) == CRC
    return r


if __name__ == "__main__":
    open(sys.argv[1], "wb").write(cria())

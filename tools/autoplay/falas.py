"""Le falas da ROM (USA 1.0) para entender eventos. Uso: python3 -I falas.py ROM NUM [NUM...] (hex)"""
import sys

def ch(v):
    if 0x20 <= v <= 0x39: return chr(65 + v - 0x20)
    if 0x3A <= v <= 0x53: return chr(97 + v - 0x3A)
    if 0x54 <= v <= 0x5D: return chr(48 + v - 0x54)
    return {0x5E: '!', 0x5F: '?', 0x60: '/', 0x61: ':', 0x62: '"', 0x63: "'", 0x64: '-', 0x65: '.', 0x66: ',',
            0x67: '...', 0x68: ';', 0x69: '#', 0x6A: '+', 0x6B: '(', 0x6C: ')', 0x6D: '%', 0x6E: '~', 0x7F: ' ',
            0x01: '\n', 0x10: '', 0x11: '', 0x12: '', 0x13: '\n'}.get(v, '{%02x}' % v)

def fala(R, n):
    tab = 0xCE602
    p = R[tab + 2 * n] | R[tab + 2 * n + 1] << 8
    # o banco muda de CD para CE quando o ponteiro volta a ser menor
    bank = 0xD0000
    for i in range(1, n + 1):
        if (R[tab + 2 * i] | R[tab + 2 * i + 1] << 8) < (R[tab + 2 * i - 2] | R[tab + 2 * i - 1] << 8): bank = 0xE0000
    a = bank + p; out = []
    names = ['Terra', 'Locke', 'Cyan', 'Shadow', 'Edgar', 'Sabin', 'Celes', 'Strago', 'Relm', 'Setzer', 'Mog', 'Gau', 'Gogo', 'Umaro']
    while R[a] != 0 and len(out) < 400:
        v = R[a]; a += 1
        if 2 <= v <= 0x0F: out.append('<%s>' % names[v - 2])
        elif v in (0x14, 0x15, 0x16, 0x1A, 0x1B): out.append('{%02x %02x}' % (v, R[a])); a += 1
        elif v >= 0x80:
            d = 0xDFA0 + 2 * (v - 0x80); out.append(ch(R[d]) + ch(R[d + 1]))
        else: out.append(ch(v))
    return ''.join(out)

if __name__ == '__main__':
    R = open(sys.argv[1], 'rb').read()
    for x in sys.argv[2:]:
        print(x, '|', fala(R, int(x, 16)).replace('\n', ' / '))

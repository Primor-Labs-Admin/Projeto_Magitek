"""Bounded original event-bit opcode runner, no unsupported opcode skipping."""
def step_event(wram, rom):
    if len(wram)!=131072 or len(rom)!=3145728: raise ValueError('memory size')
    pc=int.from_bytes(wram[0xe5:0xe8],'little')
    if pc==0xca0000: return 'idle'
    if not 0xca0000<=pc<0xcce600: return 'unsupported_address'
    off=pc-0xc00000; op=rom[off]
    if 0xd0<=op<=0xdd:
        if off+1>=0xce600: return 'unsupported_address'
        bit=((op-0xd0)//2)*256+rom[off+1]
        at=0x1e80+bit//8; mask=1<<(bit%8)
        wram[at]=(wram[at]&~mask) if op&1 else (wram[at]|mask)
        wram[0xe5:0xe8]=(pc+2).to_bytes(3,'little');return 'continue'
    if op in (0xfb,0xfd):
        wram[0xe5:0xe8]=(pc+1).to_bytes(3,'little');return 'yield'
    return 'unsupported_opcode'

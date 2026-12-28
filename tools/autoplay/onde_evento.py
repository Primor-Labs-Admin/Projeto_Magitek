R=E.rom; EV=[26,31,32,34,37,38,40,48,58,63,75,77,87,88,91,93,94,96,102,108,109,110,111,112,113,115,118,133,134,135,136,138,139,145,147,152]
pts=[]
import contextlib
for m in range(415):
    try:
        for x,y,e in triggers(m): pts.append((e,'m%d %s gat(%d,%d)'%(m,mnome(m),x,y)))
    except Exception: pass
# NPCs da ROM
base=0x41A10
for m in range(415):
    a=E.r16 and (R[base+2*m]|R[base+2*m+1]<<8); b=R[base+2*m+2]|R[base+2*m+3]<<8
    for i in range(a,b,9):
        d=R[base+i:base+i+9]; e=d[0]|d[1]<<8|(d[2]&3)<<16; fl=((d[2]>>6)|(d[3]<<2))&0x3ff  # marca aproximada
        pts.append((e,'m%d %s npc%d(%d,%d) f%x'%(m,mnome(m),16+(i-a)//9,d[4]&127,d[5]&63,(d[2]>>6)|(d[3]<<2))))
pts.sort()
import bisect
K=[p[0] for p in pts]
for g in EV:
    for i in range(0xA0000,0xCE600):
        if R[i]==0x4D and R[i+1]==g and R[i+2]<0x40 or R[i]==0x4C and R[i+1]==g and R[i+2]<0x40:
            o=i-0xA0000; j=bisect.bisect_right(K,o)-1; k=K[j]; print(g,hex(R[i]),hex(o),'d',o-k,[p[1] for p in pts if p[0]==k][:3])

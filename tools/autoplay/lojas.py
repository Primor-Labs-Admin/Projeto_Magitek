"""lojas.py: para cada ficha de loja da ROM (comando de evento 9B nn), qual NPC/gatilho leva a ela"""
import os,bisect
R=open(os.environ['AP_ROM'],'rb').read()
def alvos():
    tr=[]
    for m in range(415):
        a,b=(R[0x40000+2*m+k]|R[0x40000+2*m+k+1]<<8 for k in(0,2))
        for i in range(a,b,5): d=R[0x40000+i:0x40000+i+5]; tr.append((d[2]|d[3]<<8|(d[4]&3)<<16,'gat',m,d[0],d[1],-1))
        a,b=(R[0x41A10+2*m+k]|R[0x41A10+2*m+k+1]<<8 for k in(0,2))
        for i in range(a,b,9): d=R[0x41A10+i:0x41A10+i+9]; tr.append((d[0]|d[1]<<8|(d[2]&3)<<16,'npc',m,d[4]&127,d[5]&63,16+(i-a)//9))
    return sorted(tr)
if __name__=='__main__':
    tr=alvos(); K=[x[0] for x in tr]; o={}
    for i in range(0xA0000,0xCE600):
        if R[i]==0x9B and R[i+1]<128 and R[i+2] in (0xFE,0xB2,0x4B,0xC0,0xC1,0x49,0x92,0x9B,0x50,0x3C):
            j=bisect.bisect_right(K,i-0xA0000)-1
            if j<0: continue
            for x in tr:
                if x[0]==K[j]: o.setdefault(R[i+1],[]).append((hex(i-0xA0000),i-0xA0000-K[j],)+x[1:])
    for k in sorted(o): print(k,o[k][:4])

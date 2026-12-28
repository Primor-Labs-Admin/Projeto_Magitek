"""busca_fala.py REGEX: falas que casam e o gatilho/NPC mais proximo antes do evento que as usa"""
import sys,os,re,bisect
sys.path.insert(0,os.environ['AP']); import falas
R=open(os.environ['AP_ROM'],'rb').read(); tr=[]
for m in range(415):
    a,b=(R[0x40000+2*m+k]|R[0x40000+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,5): d=R[0x40000+i:0x40000+i+5]; tr.append((d[2]|d[3]<<8|(d[4]&3)<<16,'mapa %d gatilho (%d,%d)'%(m,d[0],d[1])))
    a,b=(R[0x41A10+2*m+k]|R[0x41A10+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,9):
        d=R[0x41A10+i:0x41A10+i+9]; f=(d[2]>>6|d[3]<<2)&0x3ff; tr.append((d[0]|d[1]<<8|(d[2]&3)<<16,'mapa %d npc %d (%d,%d) flag %x'%(m,16+(i-a)//9,d[4]&127,d[5]&63,0x300+f)))
tr.sort(key=lambda x:x[0]); K=[x[0] for x in tr]; T={}
for n in range(3100):
    try: t=falas.fala(R,n)
    except Exception: break
    if re.search(sys.argv[1],t,re.I): T[n]=t
for i in range(0xA0000,0xCE600):
    if R[i] in (0x4B,0x48):
        n=(R[i+1]|R[i+2]<<8)&0x3fff
        if n in T: j=bisect.bisect_right(K,i-0xA0000)-1; print('%x ev %x'%(n,i-0xA0000),sorted({x[1] for x in tr if x[0]==K[j]})[:3],'+%x'%(i-0xA0000-K[j]),re.sub(r'\{[^}]*\}|\n',' ',T[n])[:150])

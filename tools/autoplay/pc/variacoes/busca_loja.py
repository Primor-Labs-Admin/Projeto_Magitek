import sys,os,bisect
R=open(os.environ['AP_ROM'],'rb').read(); tr=[]
for m in range(415):
    a,b=(R[0x40000+2*m+k]|R[0x40000+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,5): d=R[0x40000+i:0x40000+i+5]; tr.append((d[2]|d[3]<<8|(d[4]&3)<<16,'mapa %d gatilho (%d,%d)'%(m,d[0],d[1])))
    a,b=(R[0x41A10+2*m+k]|R[0x41A10+2*m+k+1]<<8 for k in(0,2))
    for i in range(a,b,9):
        d=R[0x41A10+i:0x41A10+i+9]; f=(d[2]>>6|d[3]<<2)&0x3ff; tr.append((d[0]|d[1]<<8|(d[2]&3)<<16,'mapa %d npc %d (%d,%d) flag %x'%(m,16+(i-a)//9,d[4]&127,d[5]&63,0x300+f)))
def quem(ev): return [x[1] for x in tr if x[0]==ev]
for n in map(int,sys.argv[1:]):
    for i in range(0xA0000,0xCE600):
        if R[i]==0x9B and R[i+1]==n and R[i+2]==0xFE:
            ev=i-0xA0000; print('loja',n,'ev %x'%ev,'bytes antes',R[i-24:i].hex(' '))
            alvos=[x for x in {x[0] for x in tr} if ev-160<x<=ev]
            for a in sorted(alvos)[-2:]: print('    direto +%x'%(ev-a),quem(a)[:3])
            # saltos condicionais que chegam aqui
            for d in range(0,40):
                w=(ev-d).to_bytes(3,'little'); j=R.find(w,0xA0000,0xCE600); 
                while j>=0:
                    if R[j-3] in (0xC0,) or R[j-1]==0xB2 or R[j-3]==0xC0:
                        z=j-3-0xA0000; al=[x for x in {x[0] for x in tr} if z-120<x<=z]
                        if al: print('    salto de %x para -%x'%(z,d),R[j-3:j].hex(' '),quem(max(al))[:3])
                    j=R.find(w,j+1,0xCE600)

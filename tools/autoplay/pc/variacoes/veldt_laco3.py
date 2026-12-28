SEG=3000
import builtins
def log_(t): open(_os.environ['MAGITEK']+'/ff6/variacoes/veldt.log','a').write(_time.strftime('%H:%M:%S ')+t+'\n')
t9=_time.time(); falha=0
S.abre('var_veldt26000741'); refresh(); ult='var_veldt26000741'
while _time.time()-t9<SEG and falha<4:
    r=salta_veldt((221,102),(222,102),seg=120)
    if isinstance(r[0],int):
        ult='var_veldt%d'%E.frames; q=salva(ult); log_(str((r[0],r[1],r[3],r[5],q,[hp(c)[0] for c in ORDER]))); falha=0 if r[0]>3 else falha+1
        if islot('Tent') is None or E.r8(0x1969+islot('Tent'))<4: log_('poucas tendas')
    else:
        falha+=1; log_('FALHA '+str(r)[:200]); 
        if ult: S.abre(ult); refresh(); E.run(0,37*falha)
log_('fim '+str(len(rages())))

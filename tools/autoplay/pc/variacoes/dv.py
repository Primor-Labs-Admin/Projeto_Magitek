# leva cada grupo ao Veldt; guarda var_dvN_mundo. O grupo 4 (Celes, Gogo, Shadow, Terra) entra pela nave de var_g3_nave
def leva_(n,b,ids=None):
    if _os.path.exists(RUN+'/pontos/var_dv%d_mundo.zip'%n): return 'ja'
    S.abre(b); refresh(); PEND.clear()
    if ids: print(q_(troca,ids),ORDER)
    q_(porta,(17,43)); q_(decola); print(n,mode(),mapid(),flush=True)
    print(pousa(221,102)); E.run(0,100); refresh(); print(ORDER,mode(),wpos(),mapid())
    return salva('var_dv%d_mundo'%n) if mode()=='mundo' and abs(wpos()[0]-221)<4 else 'nao pousou'
for a in ((1,'var_g1_nave'),(3,'var_g3_nave'),(4,'var_g3_nave',[6,12,3,0])): print(leva_(*a),flush=True)

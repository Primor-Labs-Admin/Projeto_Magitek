"""roda no daemon: indice ponto -> mapa em ff6/variacoes/mapas.tsv (ponto, quadros, mapa, x, y, modo, npcs)"""
import glob as _gl
t0=_time.time(); arq=VARDIR+'mapas.tsv'
ja={l.split('\t')[0] for l in open(arq)} if _os.path.exists(arq) else set()
P_=[_os.path.basename(p)[:-4] for p in _gl.glob(RUN+'/pontos/*.zip')]
P_=[p for p in P_ if p not in ja and not p.startswith(('var_escolha','var_rage','var_lore','var_veldt','var_magia','var_arremesso','var_item','var_menu','esc_','var_cid'))]
with open(arq,'a') as o:
    for p in sorted(P_):
        if _time.time()-t0>500: break
        try:
            S.abre(p); m=mode()
            o.write('%s\t%d\t%d\t%d\t%d\t%s\t%s\n'%(p,E.frames,mapid(),pos()[0],pos()[1],m,' '.join(str(n[0]) for n in npcs()) if m=='campo' else '')); o.flush()
        except Exception as e: print(p,repr(e)[:80])
print(len(P_),_time.time()-t0)

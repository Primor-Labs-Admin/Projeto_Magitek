print('health',str(cmd_mao('Comando Health','var_banon',26))[:300])
if not _os.path.exists(RUN+'/pontos/var_novo2.zip'):
    S.abre('var_novo1'); refresh(); f0=E.frames
    while E.frames-f0<20000:
        E.run(M['UP'],60)
        if mode(4)=='batalha' or inbattle(): break
        if not idle(): E.press('A',4,20)
    print(mode(4),mapid(),pos(),E.frames-f0); 
    if inbattle(): print(salva('var_novo2'))
print('mtek',str(cmd_mao('Comando MagiTek','var_novo2',29,3))[:300]); E.draw(); E.shot(RUN+'/r0.png')

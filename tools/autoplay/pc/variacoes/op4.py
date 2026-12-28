n='Historia Opera: Celes erra a letra e e expulsa'
if not _os.path.exists(RUN+'/pontos/var_%s.zip'%slug(n)):
    S.abre('esc_4b9_1865832'); refresh(); esc(1); f0=E.frames
    while mapid()!=0 and E.frames-f0<6000: E.press('A',4,16)
    E.run(0,300); refresh(); print(mode(),mapid(),wpos()); print(mapid()==0 and grava_var(n,'esc_4b9_1865832','resposta errada na primeira linha; "You\'re outta here!" e volta ao mapa-mundi'))

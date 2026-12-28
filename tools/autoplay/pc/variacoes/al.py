for a in alvos_que_faltam():
    if 'loja' in str(a[0]) : print(a, sorted([(p[1],p[0]) for p in MAPAS.get(a[1],[])])[:3], [e for e in ENT if e[3]==a[1]][:3])

import traceback as _tb
S.abre('nuvem_minas'); refresh(); print(mapid(),pos(),mode(),idle(),npcs())
try: print(andar((55,11),150))
except Exception: print(_tb.format_exc()[-500:])
for b,cam in (('relm0',None),('itens_figaro',None),('sfigaro_r',None)):
    c=[p for p in ()]; S.abre(b); refresh(); print(b,mapid(),pos(),npcs()[:12],[e[:7] for e in exits()][:12])

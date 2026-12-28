def nomeia():
    """menu de nome: Start confirma o nome padrao"""
    for t in range(6):
        if mode()!='menu': return True
        E.press('START',4,60)
    return mode()
def anda_cena(lim=20000):
    for t in range(6):
        if mode()=='menu': nomeia()
        E.run(0,30)
        if idle(): break
        q_(segue,lim)
        if idle(): break
    refresh(); return E.frames,mapid(),pos(),mode(),idle(),ORDER,npcs(),saidas() if mode()=='campo' else ''
S.G.update(nomeia=nomeia,anda_cena=anda_cena)

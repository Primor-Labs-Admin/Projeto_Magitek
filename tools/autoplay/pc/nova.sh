#!/bin/bash
# nova.sh NOME...: carrega so as ultimas definicoes dessas funcoes de rotinas_pc.py (recarregar o arquivo inteiro exige os tres)
python3 - "$@" <<'P' > /tmp/opencode/x.py
import ast,sys,os
s=open(os.environ['AP']+'/rotinas_pc.py').read(); t=ast.parse(s); L=s.split('\n')
for n in sys.argv[1:]:
    f=[x for x in t.body if isinstance(x,ast.FunctionDef) and x.name==n][-1]
    print('\n'.join(L[f.lineno-1:f.end_lineno])); print('S.G[%r]=%s'%(n,n))
P
$AP/ap /tmp/opencode/x.py

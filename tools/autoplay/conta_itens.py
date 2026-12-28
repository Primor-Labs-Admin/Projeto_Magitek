import csv,sys
b=sys.argv[1] if len(sys.argv)>1 else 'ff6/itens/itens.tsv'
r=list(csv.reader(open(b),delimiter='\t'))[1:]
no=[x[1] for x in r if x[5] in('','-','0','FALTA')]
eqv=[x for x in r if x[3] not in('','-','FALTA') and x[2] in('arma','armadura','escudo','capacete','reliquia')]
print(len(r),'obtidos',len(r)-len(no),'faltam',no); print('equipaveis',len(eqv),'equipados',sum(x[6] not in('','-','FALTA') for x in eqv),[x[1] for x in eqv if x[6] in('','-','FALTA')])
ina={l.split('\t')[0] for l in open('ff6/itens/inalcancaveis.txt') if l[0]!='#'}; print('fora da lista:',set(no)-ina,ina-set(no)); print([x[:7] for x in r if x[1] in('Ragnarok','Illumina')])
e=list(csv.reader(open(b.replace('.tsv','-espers.tsv')),delimiter='\t'))[1:]; print(len(e),[x for x in e if x[2] in('','-','FALTA') or x[3] in('','-','FALTA')])

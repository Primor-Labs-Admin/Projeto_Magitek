import sys,os,json,time,zipfile,ctypes as C
sys.path.insert(0,os.environ['AP']); import apd
e=apd.Emu(open(apd.RUN+'/inicio.srm','rb').read()); t=time.time()
for m,n in json.load(open(apd.RUN+'/log-albrook.json')): e.run(m,n)
e.l.bench_state_dump.restype=C.c_void_p
b=C.string_at(e.l.bench_state_dump(),e.l.bench_state_size())
w=zipfile.ZipFile('estados/ff6-estado-albrook-grupo-curado.zip').read('estado.state')
print('igual',b==w,'dif',sum(x!=y for x,y in zip(b,w)),len(b),len(w),'frames',e.frames,'fps',e.frames/(time.time()-t))

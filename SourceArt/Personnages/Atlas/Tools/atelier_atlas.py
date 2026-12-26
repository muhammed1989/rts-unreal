import json
from compagnies import style,make,p,ROOT,peuples,monture
from roles_atlas import assign
from pathlib import Path
import sys
import zlib
D=json.loads((ROOT/'Registre.json').read_text('utf8'))['peuples']
jobs=assign(D)
out=ROOT/'Atelier'
out.mkdir(exist_ok=True)
shots=ROOT/'Planches'
p.setup()
p.s.render.threads=6
p.s.cycles.samples=2
for i,(key,(c,age,w,kind,cut)) in enumerate(jobs.items()):
    if len(sys.argv)>1 and peuples[c]['serie']%2!=int(sys.argv[1]):continue
    dest=out/(key+'.glb')
    if dest.exists() and (shots/(key+'.png')).exists():continue
    style(c)
    a,ob=make(c,age,w,key,kind,cut,1+zlib.crc32(key[:-3].encode())%101)
    p.export(ob,dest)
    obs=[ob]
    if a.rider:
        h=monture.horse(a.civ,age,a.horse=='Caparacon')
        path=out/(c.upper()+'_'+a.horse+'_A'+str(age)+'.glb')
        if not path.exists():p.export(h,path)
        obs.append(h)
    p.snap(obs,key,a.rider)
    for o in obs:p.remove(o)
    print('TERMINE',key,i,len(jobs),flush=True)

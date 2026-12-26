"""Contrôle structurel des GLB et export WebGL compact avec les outils de l’atelier."""
from peuples import ROOT
import sys,json,time
sys.path.insert(0,str(ROOT.parent/'Armees'/'Tools'))
import catalogue
from roles_atlas import assign
from PIL import Image
catalogue.web=ROOT/'Vision'
catalogue.web.mkdir(exist_ok=True)
D=json.loads((ROOT/'Registre.json').read_text('utf8'))['peuples']
jobs=assign(D)
import shutil
shutil.copyfile(ROOT.parent/'Armees'/'modele.js',ROOT/'modele.js')
def verify(key,folder):
    f=ROOT/folder/(key+'.glb')
    if not f.exists() or time.time()-f.stat().st_mtime<1:return
    planche=ROOT/'Planches'/(key+'.png')
    horse='Selle' in key or 'Caparacon' in key
    if not horse:
        if not planche.exists() or time.time()-planche.stat().st_mtime<1:return
        with Image.open(planche) as im:
            assert im.size==(360,416) and im.mode=='RGBA',key
            im.verify()
    m=catalogue.inspect(f,key)
    if '_cav_' not in key:assert abs(m['bounds'][0][1])<.015 or -.3<m['bounds'][0][1]<0,(key,m)
    else:assert .5<m['bounds'][0][1]<1.13,(key,m)
    assert m['triangles']>500
    m['chemin']=folder+'/'+key+'.glb'
    return m
d={}
for c in D:
    for age in range(1,5):
        code=c.upper()+'_A'+str(age)
        d[code]=verify(code,'GLB')
expected={}
for k,(c,age,w,kind,cut) in jobs.items():
    expected[k]=None
    if kind=='cav':
        armure=cut in ('chef','noble','lourd','pavois','prelat','fusilier','janissaire')
        mount=c.upper()+('_Caparacon_A' if armure else '_Selle_A')+str(age)
        expected[k]=mount
        expected[mount]=None
for file in (ROOT/'Atelier').glob('*.glb'):
    k=file.stem
    if k in expected:continue
    if '_cav_' in k:
        cut=k.split('_')[3]
        expected[k]=k.split('_')[0]+('_Caparacon_A' if cut in ('chef','noble','lourd','pavois') else '_Selle_A')+k[-1]
    else:expected[k]=None
for i in range(250):
    for k,mount in expected.items():
        if k not in d:
            info=verify(k,'Atelier')
            if info:
                d[k]=info
                if mount:info['monture']=mount
    (ROOT/'Modeles.json').write_text(json.dumps(d,ensure_ascii=False,indent=1),'utf8')
    (ROOT/'Vision'/'index.js').write_text('const maps='+json.dumps(catalogue.textures)+';const models='+json.dumps(d)+';','utf8')
    print(len(d),'sur',len(expected)+100,'modèles contrôlés',flush=True)
    if len(d)==len(expected)+100 or '--suivre' not in sys.argv:break
    time.sleep(8)
if '--complet' in sys.argv:assert len(d)==len(expected)+100,sorted(set(expected)-set(d))
print('Rôles indexés',len(jobs),'Montures',sum('Selle' in k or 'Caparacon' in k for k in expected))

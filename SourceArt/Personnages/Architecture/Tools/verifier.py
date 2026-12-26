"""Audit indépendant de l’export 3D par lecture des fichiers binaires."""
import sys,struct,json,hashlib,collections,io
import numpy as np
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
def read(path):return json.loads(path.read_text('utf8'))
models=read(root/'Manifest.json')['modeles']
registre=read(root.parent/'Atlas'/'Registre.json')['peuples']
allRows={(c,x['id']):x for c,p in registre.items() for x in p['entrees'] if x['type']=='Bâtiment' and x['famille']!='Mécanique'}
coverage={(c,k,a) for (c,k),x in allRows.items() for a in range(x['age'],5)}
assert len(coverage)==len(models)==2151
assert set((m['civilisation'],m['id'],m['age']) for m in models)==coverage
assert {m['fichier'] for m in models}=={p.relative_to(root).as_posix() for p in (root/'GLB').rglob('*.glb')}
seen=set()
maps=set()
checker=None
if len(sys.argv)>1:
    sys.path.insert(0,str(Path(sys.argv[1])/'Tools'))
    import validate
    checker=validate.check
def check(m):
    path=root/m['fichier']
    if checker:assert checker(path)==m['triangles'],path
    raw=path.read_bytes()
    assert hashlib.sha256(raw).hexdigest()==m['sha256']
    magic,version,total,length,label=struct.unpack_from('<4sIII4s',raw)
    assert (magic,version,total,label)==(b'glTF',2,len(raw),b'JSON')
    doc=json.loads(raw[20:20+length])
    size,tag=struct.unpack_from('<I4s',raw,20+length)
    assert tag==b'BIN\0' and size+length+28==total
    assert len(doc['nodes'])==len(doc['meshes'])==1 and doc['nodes'][0]['mesh']==0
    data=memoryview(raw)[28+length:]
    def view(i):
        d=doc['bufferViews'][i]
        j=d.get('byteOffset',0)
        assert j>=0 and 0<d['byteLength']<=size-j
        return data[j:j+d['byteLength']]
    def attr(i,n):
        v=doc['accessors'][i]
        arr=np.frombuffer(view(v['bufferView']),{5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[v['componentType']]).reshape(-1,n)
        assert v['count']==len(arr) and np.isfinite(arr).all()
        return arr
    parts=doc['meshes'][0]['primitives']
    assert doc['materials'][0]['name']=='M_Faience' and parts[0]['material']==0
    att=parts[0]['attributes']
    v=attr(att['POSITION'],3)
    col=attr(att['COLOR_0'],4)
    norm=attr(att['NORMAL'],3)
    uv=attr(att['TEXCOORD_0'],2)
    assert len(v)==len(col)==len(norm)==len(uv)
    assert abs(np.linalg.norm(norm,axis=1)-1).max()<.0001
    assert abs(v.min(axis=0)-m['min']).max()<.0001 and abs(v.max(axis=0)-m['max']).max()<.0001
    assert abs(v[:,1].min())<.001
    if m['id'] in ('capital-town-center','town-center'):assert abs(v[:,[0,2]]).max()*m['acteur']<=7.5
    sig=hashlib.sha256(v.tobytes()+col.tobytes()).digest()
    assert sig not in seen,m['code']
    seen.add(sig)
    total=0
    for part in parts:
        assert part['attributes']==att
        ids=attr(part['indices'],1).reshape(-1,3)
        assert len(ids)>0 and ids.max()<len(v)
        if part['material']==0:assert col[ids][:,:,0].min()==255
        vert=v[ids]
        face=np.cross(vert[:,1]-vert[:,0],vert[:,2]-vert[:,0])
        assert (np.linalg.norm(face,axis=1)>1.e-9).all(),m['code']
        total+=len(ids)
    assert total==m['triangles']
    for pic in doc.get('images',[]):
        img=view(pic['bufferView'])
        h=hashlib.sha256(img).digest()
        if h not in maps:
            with Image.open(io.BytesIO(img)) as im:im.verify()
            maps.add(h)
for i,m in enumerate(models):
    check(m)
    if i%400==0:print(i,m['code'],flush=True)
rapport={'civilisations':len(registre),'types':len(set(k for c,k in allRows)),'entrees':len(allRows),'variantes':len(seen),'parAge':dict(collections.Counter(m['age'] for m in models)),'parPeuple':dict(collections.Counter(m['civilisation'] for m in models)),'triangles':[min(m['triangles'] for m in models),max(m['triangles'] for m in models)],'controleProjet':bool(checker)}
print(rapport)
(root/'Verification.json').write_text(json.dumps(rapport,ensure_ascii=False,indent=2),'utf8')

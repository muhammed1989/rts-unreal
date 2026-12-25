"""Contrôle structurel des cinq GLB, des vues, des sources et de l'échelle."""
import json, struct, runpy, os
from pathlib import Path
from PIL import Image
import numpy as np
from anatomie import ROOT, ART

project=Path(os.environ.get('SEUIL_UE','C:/Jeux/RTS-Unreal'))
check=runpy.run_path(str(project/'Tools/validate.py'))['check'] if (project/'Tools/validate.py').exists() else None
assets={}
for name in ('Fusilier','Fusilier_LOD1','Giberne','Fusil','Sabre_et_fourreau'):
    path=ART/(name+'.glb')
    raw=path.read_bytes()
    magic,version,total,length,label=struct.unpack_from('<4sIII4s',raw)
    assert (magic,version,total,label)==(b'glTF',2,len(raw),b'JSON')
    model=json.loads(raw[20:20+length])
    assert len(model['nodes'])==1 and model['nodes'][0]==dict(mesh=0,name=name)
    assert all('bufferView' in img for img in model['images'])
    assert 'skins' not in model and 'animations' not in model
    def read(index,dims):
        acc=model['accessors'][index]
        view=model['bufferViews'][acc['bufferView']]
        offset=28+length+view.get('byteOffset',0)+acc.get('byteOffset',0)
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[acc['componentType']]
        assert 'byteStride' not in view
        a=np.frombuffer(raw,dtype,count=dims*acc['count'],offset=offset).reshape(-1,dims)
        assert np.isfinite(a).all()
        return a
    bounds=[]
    triangles=0
    for p in model['meshes'][0]['primitives']:
        attrs=p['attributes']
        pos=read(attrs['POSITION'],3)
        normal=read(attrs['NORMAL'],3)
        assert len(normal)==len(pos)
        if 'TEXCOORD_0' in attrs:
            assert len(read(attrs['TEXCOORD_0'],2))==len(pos)
        ids=read(p['indices'],1).reshape(-1,3)
        assert ids.max()<len(pos)
        bounds.extend((pos.min(axis=0),pos.max(axis=0)))
        triangles+=len(ids)
    if check: assert triangles==check(path)
    lo,hi=np.min(bounds,axis=0),np.max(bounds,axis=0)
    if name.startswith('Fusilier'):
        assert abs(lo[1])<.003 and 1.85<hi[1]<1.88
        assert len(model['images'])==9
    assets[name]=dict(triangles=triangles,materials=len(model['materials']),textures=len(model['images']),
                      size_m=[round(float(v),4) for v in hi-lo])
    print(name,assets[name])
assert assets['Fusilier_LOD1']['triangles']<.3*assets['Fusilier']['triangles']
images=sorted((ROOT/'Rodin').glob('*.png'))
assert len(images)==6
for file in images:
    with Image.open(file) as img:
        assert img.size==(1280,1280) and img.mode=='RGB'
        mask=np.max(abs(np.asarray(img).astype(int)-np.array(img.getpixel((0,0)))),axis=2)>20
        y,x=np.where(mask)
        assert x.min()>35 and x.max()<1245 and 62<=y.min()<=80 and 1200<=y.max()<=1219
        print(file.name,x.min(),x.max(),y.min(),y.max())
(ART/'manifest.json').write_text(json.dumps(dict(units='m',up='Y',front='+Z',models=assets),
                                           indent=2)+'\n',encoding='utf-8')

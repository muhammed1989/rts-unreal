"""Vérification, index et copies compactes des maillages pour la visionneuse hors ligne."""
from roles import *
import struct, json, numpy as np, base64, zlib, io, hashlib, sys
from PIL import Image
from collections import Counter
import zipfile

web=ROOT/'Vision'
web.mkdir(exist_ok=True)
textures={}
def pack(raw):
    return base64.b64encode(raw).decode('ascii')

def inspect(path,key):
    raw=path.read_bytes()
    magic,version,total,length,label=struct.unpack_from('<4sIII4s',raw)
    assert (magic,version,total,label)==(b'glTF',2,len(raw),b'JSON'),path
    model=json.loads(raw[20:20+length])
    size,tag=struct.unpack_from('<I4s',raw,20+length)
    assert tag==b'BIN\0' and size+length+28==total
    data=memoryview(raw)[28+length:]
    assert len(model['meshes'])==len(model['nodes'])==1 and model['nodes'][0]['mesh']==0
    assert not set(model['nodes'][0]).intersection(('translation','rotation','scale','matrix'))
    assert 'skins' not in model and 'animations' not in model
    def view(i):
        d=model['bufferViews'][i]
        j=d.get('byteOffset',0)
        assert j>=0 and 0<d['byteLength']<=size-j
        assert 'byteStride' not in d
        return data[j:j+d['byteLength']]
    def read(i,n):
        acc=model['accessors'][i]
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[acc['componentType']]
        arr=np.frombuffer(view(acc['bufferView']),dtype,count=acc['count']*n,offset=acc.get('byteOffset',0)).reshape(-1,n)
        assert np.isfinite(arr).all()
        return arr
    imgs=[]
    for im in model.get('images',[]):
        f=view(im['bufferView'])
        h=hashlib.sha256(f).hexdigest()[:16]
        if h not in textures:
            with Image.open(io.BytesIO(f)) as im2:
                assert im2.format in ('JPEG','PNG')
                im2.verify()
            textures[h]='data:'+im['mimeType']+';base64,'+pack(f)
        imgs.append(h)
    mesh=bytearray()
    groups=[]
    corners=[]
    triangles=0
    signature=hashlib.sha256()
    for p in model['meshes'][0]['primitives']:
        assert p.get('mode',4)==4
        attrs=p['attributes']
        pos=read(attrs['POSITION'],3)
        normal=read(attrs['NORMAL'],3)
        uv=read(attrs['TEXCOORD_0'],2) if 'TEXCOORD_0' in attrs else np.zeros((len(pos),2))
        assert len(pos)==len(uv)==len(normal)
        ids=read(p['indices'],1).ravel()
        assert len(ids)>0 and len(ids)%3==0 and ids.max()<len(pos)<65536
        assert abs(pos).max()<4
        corners.extend([pos.min(axis=0),pos.max(axis=0)])
        triangles+=len(ids)//3
        material=model['materials'][p['material']]
        pbr=material.get('pbrMetallicRoughness',{})
        col=pbr.get('baseColorFactor',[1,1,1,1])[:3]
        img=None
        if 'baseColorTexture' in pbr:
            img=imgs[model['textures'][pbr['baseColorTexture']['index']]['source']]
        signature.update(pos.tobytes())
        signature.update(material['name'].encode())
        groups.append([len(pos),len(ids),col,pbr.get('metallicFactor',1),pbr.get('roughnessFactor',1),img])
        mesh+=np.rint(pos*8000).astype('<i2').tobytes()
        mesh+=np.rint(normal*127).astype('i1').tobytes()
        if len(mesh)%2:mesh.append(0)
        mesh+=uv.astype('<f2').tobytes()
        mesh+=ids.astype('<u2').tobytes()
    low=np.min(corners,axis=0).round(5).tolist()
    high=np.max(corners,axis=0).round(5).tolist()
    bounds=[[round(v,5) for v in x] for x in [low,high]]
    script=web/(key+'.js')
    if not script.exists() or script.stat().st_mtime<path.stat().st_mtime:
        args=json.dumps([key,groups,bounds,pack(zlib.compress(mesh,3))],separators=(',',':'))
        script.write_text('unpackModel(...'+args+');',encoding='utf8')
    return dict(triangles=triangles,materials=len(groups),bounds=bounds,signature=signature.hexdigest()[:16])

def make(partial):
    index=[]
    mounts={}
    for age in range(1,5):
        for c in CIV:
            if partial and not (ROOT/'Blender'/f'{c}_Age{age}.blend').exists():continue
            base=ROOT/'GLB'/c/str(age)
            for name in ['Selle','Caparacon']:
                key=f'{c}{age}_{name}'
                mounts[key]=inspect(base/(name+'.glb'),key)
                assert abs(mounts[key]['bounds'][0][1])<.001
            for row in roster(c,age):
                code=row['code']
                item=inspect(base/(code+'.glb'),code)
                rider=row['famille']=='cav'
                assert .91<item['bounds'][0][1]<1.09 if rider else abs(item['bounds'][0][1])<.002,(code,item['bounds'])
                mount=('Caparacon' if row['coupe'] in ('chef','noble','janissaire','fusilier','prelat','lourd','pavois') or row['nom']=='Cavalier noir' else 'Selle') if rider else ''
                with Image.open(ROOT/'Planches'/(code+'.png')) as im:
                    assert im.mode=='RGBA' and im.size==(360,416)
                    x,y,X,Y=im.getbbox()
                    assert 0<x<X<360 and 0<y<Y<416,(code,x,y,X,Y)
                index.append(dict(**row,monture=mount,**item))
            print(c,age,len(index),flush=True)
    if not partial:
        assert len(index)==467 and len(mounts)==24
        assert len(set(r['code'] for r in index))==467
        assert len(list((ROOT/'GLB').rglob('*.glb')))==491
    print('Signatures',len(set(r['signature'] for r in index)))
    for k,n in Counter(r['signature'] for r in index).items():
        if n>1:print('Identiques',[r['code'] for r in index if r['signature']==k])
    (web/'data.js').write_text('const units='+json.dumps(index,ensure_ascii=False)+';\nconst maps='+json.dumps(textures)+';',encoding='utf8')
    (ROOT/'manifest.json').write_text(json.dumps(dict(units='m',up='Y',front='+Z',characters=index,horses=mounts),ensure_ascii=False,indent=2),encoding='utf8')
    with (ROOT/'Personnages.csv').open('w',encoding='utf-8-sig',newline='') as f:
        cols=['code','nom','civ','age','debut','famille','objet','coupe','triangles','materials','personnage','cheval']
        out=csv.DictWriter(f,cols,delimiter=';',extrasaction='ignore')
        out.writeheader()
        for row in index:
            base=f"GLB/{row['civ']}/{row['age']}/"
            out.writerow(dict(row,personnage=base+row['code']+'.glb',cheval=base+row['monture']+'.glb' if row['monture'] else ''))
    print('Cartes de matière',len(textures))
if __name__=='__main__':make('--partiel' in sys.argv)

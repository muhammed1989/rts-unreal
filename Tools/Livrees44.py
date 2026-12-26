"""Conversion non destructive des GLB du Seuil vers un lot compact par peuple."""
from pathlib import Path
import numpy as np
import json, struct, sys, zlib
def convert(path,pays):
    raw=path.read_bytes()
    size=struct.unpack_from('<I',raw,12)[0]
    doc=json.loads(raw[20:20+size])
    b=raw[size+28:]
    def read(i):
        a=doc['accessors'][i]
        v=doc['bufferViews'][a['bufferView']]
        assert 'byteStride' not in v
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
        n=a['count']
        k={'SCALAR':1,'VEC3':3,'VEC4':4}[a['type']]
        return np.frombuffer(b,dtype,n*k,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(n,k)
    parts=doc['meshes'][0]['primitives']
    assert len(doc['nodes'])==1 and all(p['attributes']==parts[0]['attributes'] for p in parts)
    att=parts[0]['attributes']
    v=read(att['POSITION'])[:,[0,2,1]].copy()
    n=read(att['NORMAL'])[:,[0,2,1]].copy()
    c=read(att['COLOR_0']).copy()
    ids=[]
    for p in parts:
        indices=read(p['indices']).ravel()
        ids.append(indices)
        ix=np.unique(indices)
        mat=doc['materials'][p['material']]['name']
        # M_FaienceCypres détermine la matière grâce aux rapports vert/rouge et bleu/rouge.
        col=np.power(c[ix,:3]/255.,1/2.1)*255.
        if p['material']==0:
            col[:]=[196,39,20]
        elif mat in ('Chaux','Appareil'):
            col=col[:,0,None]*[.98,.91,.79]
        elif mat=='Chaume':
            col=col[:,0,None]*([.95,.49,.30] if pays==7 else [.92,.75,.49])
        elif mat=='Couverture' and pays in (4,7):
            col=(col.mean(1)[:,None]*.44+102)*[1,.53,.31]
        elif mat=='Couverture' and pays in (1,2,3):
            col=col.mean(1)[:,None]*[.85,.94,1.10]
        elif mat=='Alliage':
            col*=.9
        elif mat.lower().startswith('ch'):
            col=col[:,0,None]*[.94,.65,.46]
        c[ix,:3]=np.clip(col,0,255)
    ids=np.concatenate(ids)
    assert ids.max()<len(v)<65536 and len(ids)%3==0 and np.isfinite(v).all()
    verts=np.concatenate([(v*1000).round().astype('<i2').view('u1').reshape(-1,6),(n*127).round().astype('i1').view('u1'),c],axis=1)
    return struct.pack('<ii',len(v),len(ids))+verts.tobytes()+ids.astype('<u2').tobytes()

if __name__=="__main__":
    art=Path(sys.argv[1])/'Architecture'
    out=Path(__file__).resolve().parents[1]/'Content'/'Osmanli'/'Livrees44'
    out.mkdir(parents=True,exist_ok=True)
    data=json.loads((art/'Manifest.json').read_text('utf8'))['modeles']
    codes=['ot','fr','hr','en','by','mo','ay','fr']
    wonders=['','notre-dame','great-palace-of-flensburg','cathedral-of-st-thomas','cathedral-of-divine-wisdom','monument-of-the-great-khan','prayer-hall-of-uqba','guild-hall']
    for i,civ in enumerate(codes):
        if i==0:continue
        pack=bytearray()
        for typ,model in enumerate(['capital-town-center','house','barracks','market','keep','stable','dock',wonders[i],'red-palace' if i==1 else 'burgrave-palace','mill']):
            if typ==8 and i not in (1,2):continue
            if civ=='mo':model={'house':'ger','keep':'steppe-redoubt','mill':'pasture'}.get(model,model)
            choices=[v for v in data if v['civilisation']==civ and v['id']==model]
            if not choices: raise ValueError((civ,model))
            for x in choices:
                key=10*typ+x['age']
                buf=convert(art/x['fichier'],i)
                blob=zlib.compress(buf,6)
                pack+=struct.pack('<iii',key,len(blob),len(buf))+blob
        (out/f'{i}.bin').write_bytes(pack)
        print(civ,i,len(pack))

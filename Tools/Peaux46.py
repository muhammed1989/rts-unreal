"""Adaptation de maillages existants uniquement. Exécuter avec Blender bpy et NumPy."""
import numpy as np, json, pathlib,struct,io,sys
from PIL import Image
root=pathlib.Path(__file__).resolve().parents[1]
base=pathlib.Path(sys.argv[1])/'Matieres'/'Modeles'
out=root/'SourceArt'/'Units46'
out.mkdir(parents=True,exist_ok=True)
atlases=[Image.new('RGB',(2048,2048),c) for c in [(255,255,255),(128,128,255),(255,188,0)]]
cells={}
def atlas(images):
    import hashlib
    key=tuple(hashlib.sha256(b).digest() for b in images)
    if key not in cells:
        i=len(cells)
        assert i<64
        cells[key]=i
        for a,b in zip(atlases,images):
            if b:a.paste(Image.open(io.BytesIO(b)).convert('RGB').resize((256,256)),(i%8*256,i//8*256))
    i=cells[key]
    return [i%8,i//8]
def pieces(name):
    j=json.loads((base/(name+'.gltf')).read_text());b=(base/(name+'.bin')).read_bytes()
    def view(i):
        v=j['bufferViews'][i];q=v.get('byteOffset',0)
        return b[q:q+v['byteLength']]
    def read(i):
        a=j['accessors'][i]
        return np.frombuffer(view(a['bufferView']),dtype={5126:'<f',5123:'<H',5125:'<I',5121:'u1'}[a['componentType']]).reshape(a['count'],-1)
    def tex(slot):
        if not slot:return b''
        img=j['images'][j['textures'][slot['index']]['source']]
        return (base/img['uri']).read_bytes() if 'uri' in img else view(img['bufferView'])
    for p in j['meshes'][0]['primitives']:
        a=p['attributes']
        v,n,uv,c=[read(a[k]) for k in ('POSITION','NORMAL','TEXCOORD_0','COLOR_0')]
        m=j['materials'][p['material']]
        paint=m['pbrMetallicRoughness']
        shade=np.array(paint.get('baseColorFactor',[1]*4)[:3])*c[:,:3]/255
        pic=tex(paint.get('baseColorTexture'))
        normal=tex(m.get('normalTexture'))
        orm=tex(paint.get('metallicRoughnessTexture'))
        if not orm:
            t=io.BytesIO()
            Image.new('RGB',(1,1),(255,int(255*paint.get('roughnessFactor',.8)),int(255*paint.get('metallicFactor',0)))).save(t,format='PNG');orm=t.getvalue()
        yield m['name'],v,n,uv,shade,read(p['indices']).ravel(),atlas([pic,normal,orm])
def skeleton(animal=False,rider=False):
    bones={'root':(None,(0,0,0))}
    def put(k,p,x,y,z): bones[k]=(p,(x,y,z))
    if animal or rider:
        k=.475 if animal else 1.
        put('body','root',0,1.22*k,0)
        put('neckH','body',0,1.4*k,.57*k)
        put('headH','neckH',0,1.84*k,.98*k)
        put('mane','neckH',0,1.91*k,.74*k)
        put('tail','body',0,1.43*k,-.88*k)
        put('brush','tail',0,.94*k,-1.09*k)
        for i in range(4):
            x=(1 if i%2 else -1)*.19*k;z=(.55 if i<2 else -.65)*k
            put('leg'+str(i),'body',x,1.09*k,z)
            put('shin'+str(i),'leg'+str(i),x,.56*k,z+(.0 if i<2 else -.13*k))
            put('hoof'+str(i),'shin'+str(i),x,.16*k,z)
    if not animal:
        dy=.805 if rider else 0
        dz=-.105 if rider else 0
        put('pelvis','body' if rider else 'root',0,.91+dy,dz)
        put('spine','pelvis',0,1.02+dy,dz)
        put('chest','spine',0,1.22+dy,dz)
        put('neck','chest',0,1.41+dy,dz)
        put('head','neck',0,1.48+dy,dz)
        for s,sg in [('l',1),('r',-1)]:
            put('upperarm_'+s,'chest',sg*.18,1.36+dy,dz)
            put('lowerarm_'+s,'upperarm_'+s,sg*.29,1.13+dy,.06+dz)
            put('hand_'+s,'lowerarm_'+s,sg*.31,.965+dy,.225+dz)
            put('thigh_'+s,'pelvis',sg*.10,.90+dy,dz)
            put('calf_'+s,'thigh_'+s,sg*.108,.49+dy,dz)
            put('foot_'+s,'calf_'+s,sg*.11,.115+dy,dz)
        put('weapon','hand_r',-.32,.945+dy,.297+dz)
        put('shield','hand_l',.32,.945+dy,.297+dz)
    return bones
def weights(v,name,bones,animal,rider,gun):
    x,y,z=v.T
    w=np.zeros((len(v),len(bones)))
    def assign(mask,b,other=None,f=1.):
        w[mask]=0;idx=list(bones).index
        if other:
            t=np.clip(f[mask],0,1)
            w[mask,idx(b)]=t;w[mask,idx(other)]=1-t
        else:w[mask,idx(b)]=1
    allv=np.ones(len(x),bool)
    if animal:
        if 'pelvis' not in bones:x=x/.475;y=y/.475;z=z/.475
        assign(allv,'body')
        assign(z>.41,'neckH','body',(z-.41)*3)
        assign((z>.84)&(y>1.17),'headH','neckH',(z-.84)*5)
        for i in range(4):
            side=(x>0)==bool(i%2)
            sel=side & ((z>0)==(i<2)) & (y<1.10) & (abs(z)>.26)
            assign(sel,'leg'+str(i),'body',(1.1-y)*4.6)
            assign(sel&(y<.71),'shin'+str(i),'leg'+str(i),(.71-y)*3.9)
            assign(sel&(y<.21),'hoof'+str(i),'shin'+str(i),(.21-y)*8)
        if name in ['Cheveux','Reflet']:
            assign(z<-.87,'tail','body',(1.53-y)*4)
            assign((z<-.87)&(y<1.),'brush','tail',(1.-y)*4)
            if name=='Cheveux':assign((z>.34)&(z<.87)&(y>1.52),'mane','neckH',(y-1.52)*2)
    else:
        if rider:y=y-.805;z=z+.105
        assign(allv,'pelvis')
        assign(y>.94,'spine','pelvis',(y-.94)*7.)
        assign(y>1.11,'chest','spine',(y-1.11)*6.)
        assign(y>1.39,'head','chest',(y-1.39)*14.)
        for s,side in [('l',x>=0),('r',x<0)]:
            if not rider:
                leg=side&(y<.90)
                assign(leg,'thigh_'+s,'pelvis',(.90-y)*5.*np.clip(abs(x)*12,.3,1))
                assign(leg&(y<.61),'calf_'+s,'thigh_'+s,(.61-y)*4.5)
                assign(leg&(y<.17),'foot_'+s,'calf_'+s,(.17-y)*10.)
            arm=side&(abs(x)>.185)&(y>.79)&(y<1.49)
            assign(arm,'upperarm_'+s,'chest',(abs(x)-.185)*16.)
            assign(arm&(y<1.22),'lowerarm_'+s,'upperarm_'+s,(1.22-y)*6.)
            assign(arm&(y<1.01)&(z>.135),'hand_'+s,'lowerarm_'+s,(1.01-y)*12)
        assign((x>.247)&(z>.14)&(y>.57)&(y<1.43),'shield')
        assign((x<-.254)&(z>.21)&(y>.53),'weapon')
        if name in ['Argent','Noyer']:assign(allv,'weapon')
        if rider:assign((x<-.33)&(z>.14)&(y>.5),'weapon')
        if gun:assign((z>.21)&(y>.74),'chest')
    idx=np.argsort(-w,axis=1)[:,:4]
    return idx.astype('u1'),np.take_along_axis(w,idx,axis=1).astype('<f')
def wool():
    import bpy
    bpy.ops.wm.open_mainfile(filepath=sys.argv[2])
    o=bpy.data.objects['Sheep'];o.parent=None
    for m in list(o.modifiers):
        if m.type=='ARMATURE':o.modifiers.remove(m)
    mod=o.modifiers.new('Fleece','SUBSURF');mod.levels=3
    dg=bpy.context.evaluated_depsgraph_get();dg.update()
    mesh=o.evaluated_get(dg).to_mesh()
    mesh.calc_loop_triangles()
    v=np.array([tuple(i.co) for i in mesh.vertices])[:,[0,1,2]]*[.143,-.143,-.143]
    n=np.array([tuple(i.normal) for i in mesh.vertices])*[1,-1,-1]
    # Blender local to glTF. Fleece relief is confined to the existing white coat.
    for slot in (0,1):
        ids=np.array([tuple(t.vertices) for t in mesh.loop_triangles if t.material_index==slot]).ravel()
        pts,faces=np.unique(ids,return_inverse=True)
        a=v[pts].copy();b=n[pts];uv=np.stack((a[:,0]*3+a[:,2]*2,a[:,1]*3),axis=1)
        if slot==0:
            from mathutils import noise,Vector
            d=np.array([noise.fractal(Vector(pt*34),1.,2.,3) for pt in a])
            a+=b*(np.clip((a[:,1]-.31)*6,0,1)*(.012+.026*d))[:,None]
        colors=np.tile([.85,.745,.58] if slot==0 else [.061,.037,.025],(len(pts),1))
        if slot==0:colors*=np.clip(.89+d[:,None]*.21,.57,1.08)
        mat='Drap' if slot==0 else 'Cuir'
        maps=atlas([b'']+[(base.parent/'Textures'/f'{mat}_{k}.png').read_bytes() for k in ['Normal','ORM']])
        print('toison',slot,a.min(0),a.max(0))
        yield 'Wool',a,b,uv,colors,faces,maps
def write(name,sources):
    rider=len(sources)==2
    bones=skeleton(name=='Brebis',rider)
    attrs=[[] for i in range(7)];tris=[];off=0
    for src in sources:
        beast=src is None or 'Selle' in src or 'Caparacon' in src
        for mat,v,n,uv,c,ix,cell in wool() if src is None else pieces(src):
            joint,w=weights(v,mat,bones,beast,rider,name=='Fusilier')
            flag=((mat=='Grenat' and beast) or (mat in ('Grenat','Bleu','Or') and not beast and not rider))
            mask=(v[:,0]>.25)&(v[:,2]>.14)&(v[:,1]>.6) if not beast else (v[:,1]<1.56)&(abs(v[:,2])<.9)
            col=np.column_stack([np.clip(c,0,1),np.where(mask&flag,.1,1.)])
            for ar,val in zip(attrs,[v,n,uv,np.tile(cell,(len(v),1)),col,joint,w]):ar.append(val)
            tris.append(ix.astype('int64')+off);off+=len(v)
    raw=bytearray();views=[];access=[]
    def acc(a,kind=''):
        while len(raw)%4:raw.append(0)
        dt={'uint8':5121,'uint32':5125,'float32':5126}[a.dtype.name]
        e=dict(bufferView=len(views),componentType=dt,count=len(a),type=kind or 'VEC'+str(a.shape[1]))
        if len(views)==0:e.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        views.append(dict(buffer=0,byteOffset=len(raw),byteLength=a.nbytes));raw.extend(a.tobytes());access.append(e)
        return len(access)-1
    tags=['POSITION','NORMAL','TEXCOORD_0','TEXCOORD_1','COLOR_0','JOINTS_0','WEIGHTS_0']
    atr={t:acc(np.concatenate(ar).astype('u1' if t=='JOINTS_0' else '<f')) for t,ar in zip(tags,attrs)}
    ids=acc(np.concatenate(tris).astype('<I'),'SCALAR')
    nodes=[];bind=[]
    for key,(parent,pt) in bones.items():
        local=np.array(pt)-np.array(bones[parent][1] if parent else [0]*3)
        if parent:nodes[list(bones).index(parent)].setdefault('children',[]).append(len(nodes))
        nodes.append(dict(name=key,translation=local.tolist()))
        ib=np.eye(4);ib[3,:3]=-np.array(pt);bind.append(ib)
    skin=dict(inverseBindMatrices=acc(np.array(bind,dtype='<f'),'MAT4'),joints=list(range(len(nodes))),skeleton=0)
    nodes.append(dict(name=name,mesh=0,skin=0))
    doc=dict(asset={'version':'2.0'},scene=0,scenes=[{'nodes':[0,len(nodes)-1]}],nodes=nodes,meshes=[dict(name=name,primitives=[dict(attributes=atr,indices=ids,material=0)])],materials=[dict(name='Etude'+name,doubleSided=True)],skins=[skin],buffers=[dict(byteLength=len(raw))],bufferViews=views,accessors=access)
    js=json.dumps(doc,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
    (out/(name+'.glb')).write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(js)+len(raw),len(js),b'JSON')+js+struct.pack('<I4s',len(raw),b'BIN\0')+raw)
    print(name,off,sum(map(len,tris))//3,len(bones),len(cells))
for name,src in {'Orta':['OT35_A4'],'Fusilier':['OT51_A4'],'Paysan':['OT01_A4'],'Maraichere':['OT02_A4'],'Sipahi':['OT4_Selle','OT27_A4'],'Garde':['FR08_A4'],'Chevalier':['FR4_Caparacon','FR40_A4'],'Brebis':[None]}.items():
    write(name,src)
for i,t in enumerate(['Couleur','Relief','Patine']):atlases[i].save(out/(t+'.png'))

"""Maillages en mètres. Z vertical, personnage tourné vers -Y."""
import bpy
from math import *
from mathutils import Vector as V
from anatomie import ART, ROOT

bpy.ops.wm.read_factory_settings(use_empty=True)
M={}
def material(name,color=None,metal=0,rough=.7):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    nt=m.node_tree
    bs=nt.nodes.get('Principled BSDF')
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=rough
    if color:
        m.diffuse_color=tuple(((q/255+.055)/1.055)**2.4 for q in bytes.fromhex(color))+(1.,)
        bs.inputs['Base Color'].default_value=m.diffuse_color
    else:
        tex=nt.nodes.new('ShaderNodeTexImage')
        tex.image=bpy.data.images.load(str(ART/(name+'.png')))
        tex.location=(-400,250)
        nt.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    M[name]=m

for m in ('Grenat','Feutre','Petrole','Galon','Safran','Cuir','Lin'):
    material(m,rough=.48 if m=='Cuir' else .8)
material('Acier',metal=.69,rough=.37)
material('Laiton','dda052',.68,.34)
material('Or','ffd27c',.66,.3)
material('Bruni','805022',.46,.48)
material('Ombre','371f1b')
material('Peau','b87550')
material('Levre','944738')
material('Barbe','895539')
material('Cheveux','261918')
material('Reflet','533323')
material('Ivoire','eadaca')
material('Encre','140e0b')
material('Noyer','623723',0,.49)

class Piece:
    def __init__(self,name):
        self.name=name
        self.v=[]
        self.faces=[]
        self.uv=[]
        self.mats=[]
    def face(self,idx,mat,uv=None):
        self.faces.append(idx)
        self.mats.append(mat)
        self.uv.extend(uv or [(0,0)]*len(idx))
    def grid(self,n,h,point,mat,repeat=(1,1),loop=True,cap=False,reverse=False):
        start=len(self.v)
        width=n if loop else n+1
        for j in range(h+1):
            for i in range(width):
                self.v.append(tuple(point(i/n,j)))
        for j in range(h):
            for i in range(n):
                ids=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
                if reverse: ids.reverse()
                self.face([start+b*width+a%width for a,b in ids],mat,
                          [(a/n*repeat[0],b/h*repeat[1]) for a,b in ids])
        if cap:
            for j,step in ((0,-1),(h,1)):
                self.face([start+j*width+i for i in range(width)][::step],mat)
    def loft(self,rows,mat,n=40,repeat=(3,2),fold=0,cap=True):
        def at(t,j):
            x,y,z,a,b=rows[j]
            u=2*pi*t
            f=1+fold*(sin(u*9+z*13)+.6*sin(u*15-z*17)+.55*cos(u*5+z*48))
            return x+a*f*sin(u),y-b*f*cos(u),z
        self.grid(n,len(rows)-1,at,mat,repeat,cap=cap)
    def oval(self,o,r,mat,n=16,h=10):
        def at(t,j):
            a=2*pi*t
            b=(j/h-.5)*(pi-.02)
            return o[0]+r[0]*sin(a)*cos(b),o[1]-r[1]*cos(a)*cos(b),o[2]+r[2]*sin(b)
        self.grid(n,h,at,mat,cap=True)
    def pipe(self,pts,radii,mat,n=10,repeat=(1,1)):
        pts=list(map(V,pts))
        if isinstance(radii,(float,int)): radii=[radii]*len(pts)
        axes=[]
        for j,p in enumerate(pts):
            d=(pts[min(j+1,len(pts)-1)]-pts[max(j-1,0)]).normalized()
            a=axes[-1][0] if j else (V((0,1,0)) if abs(d.y)<.9 else V((1,0,0)))
            b=d.cross(a).normalized()
            axes.append((b.cross(d),b))
        def at(t,j):
            a,b=axes[j]
            r=radii[j]
            x,y=r if isinstance(r,tuple) else (r,r)
            return pts[j]+x*a*cos(t*tau)+y*b*sin(t*tau)
        self.grid(n,len(pts)-1,at,mat,repeat,cap=True)
    def finish(self):
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.v,[],self.faces)
        slots=list(dict.fromkeys(self.mats))
        for name in slots: mesh.materials.append(M[name])
        for f,name in zip(mesh.polygons,self.mats):
            f.material_index=slots.index(name)
            f.use_smooth=len(f.vertices)<=4
        uv=mesh.uv_layers.new()
        uv.data.foreach_set('uv',[v for xy in self.uv for v in xy])
        assert not mesh.validate(),self.name
        mesh.update()
        ob=bpy.data.objects.new(self.name,mesh)
        bpy.context.collection.objects.link(ob)
        return ob

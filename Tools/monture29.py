"""Blender 5.3: python Tools/monture29.py. Centimetres, Y forward, Z up.
M29a: three blocks <vertex count, index count>, xyz float32, normal snorm8,
linear colour unorm8, u16 indices (Unreal winding)."""
from pathlib import Path
import bpy, struct, math
from math import sin,cos,pi
from mathutils import Vector as V

root=Path(__file__).resolve().parents[1]
art=root/'SourceArt/Monture29'
dest=root/'Content/Figures29/Monture29.bin'
for d in (art,dest.parent): d.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.scale_length=.01
raw=bytearray(b'M29a')
P,F,C=[],[],[]
bay=(.19,.058,.022)
dark=(.051,.019,.012)
hair=(.014,.009,.009)
gold=(.55,.283,.074)
edge=(.93,.638,.242)
steel=(.154,.167,.177)
silver=(.344,.369,.38)
wine=(.257,.013,.024)
red=(.45,.025,.04)
gem=(.012,.42,.421)
skin=(.55,.265,.136)
white=(.85,.75,.56)

def shade(c,k):return tuple(min(x*k,1) for x in c)
def loft(c,sections,n=12,fold=0):
    # Transport a local frame along the centreline.
    b=len(P)
    for i,(*p,a,h) in enumerate(sections):
        t=(V(sections[min(i+1,len(sections)-1)][:3])-V(sections[max(0,i-1)][:3])).normalized()
        if not i:x=V((1,0,0) if abs(t.x)<.94 else (0,1,0))
        y=t.cross(x).normalized()
        x=y.cross(t)
        for j in range(n):
            u=j*2*pi/n
            k=1+fold*cos(u*6)
            P.append(V(p)+k*(a*cos(u)*x+h*sin(u)*y))
            C.append(shade(c,(.93+.07*cos(3*u+i))*(.84 if i==0 else 1)))
            if i:
                l=b+(i-1)*n+j
                r=b+(i-1)*n+(j+1)%n
                F.append((l,r,r+n,l+n))
    F.append(tuple(range(b+n-1,b-1,-1)))
    F.append(tuple(range(len(P)-n,len(P))))
def line(c,r,*pts,n=6):
    loft(c,[(*p,r,r) for p in pts],n)
def oval(c,x,y,z,a,h,d,n=10):
    loft(c,[(x,y,z+d*sin(t),a*cos(t),h*cos(t)) for t in (-1.44,-.8,0,.8,1.44)],n)
def band(c,z,y,a,h,w,n=24):
    loft(c,[(0,y,z,a,h),(0,y,z+w,a*.99,h*.99)],n)
def export(name):
    m=bpy.data.meshes.new(name)
    m.from_pydata(P,[],F)
    m.update()
    assert not m.validate(verbose=True)
    obj=bpy.data.objects.new(name,m)
    bpy.context.collection.objects.link(obj)
    col=m.color_attributes.new(name="Patine",type="FLOAT_COLOR",domain="POINT")
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    attr=mat.node_tree.nodes.new('ShaderNodeVertexColor')
    attr.layer_name="Patine"
    mat.node_tree.links.new(attr.outputs[0],mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
    m.materials.append(mat)
    m.polygons.foreach_set('use_smooth',[True]*len(F))
    m.calc_loop_triangles()
    assert 0<len(P)<65536
    print(name,len(P),len(m.loop_triangles))
    raw.extend(struct.pack('<II',len(P),3*len(m.loop_triangles)))
    for v,c in zip(m.vertices,C):
        assert v.normal.length>.98 and all(math.isfinite(x) for x in v.co)
        c=shade(c,.85+.15*v.normal.z)
        col.data[v.index].color=(*c,1)
        raw.extend(struct.pack('<3f3b3B',*v.co,*(round(x*127) for x in v.normal),*(round(x*255) for x in c)))
    for tri in m.loop_triangles:
        assert tri.area>1e-8
        raw.extend(struct.pack('<3H',*reversed(tri.vertices)))
    P.clear();C.clear();F.clear()

# Croup, ribcage, shoulders.
loft(bay,[(0,y,z,a,b) for y,z,a,b in [
    (-101,124,3,6),(-97,126,19,21),(-88,127,30,30),(-73,127,35,35),(-59,125,34,36),
    (-42,121,30,34),(-29,119,32,34),(-7,119,36,37),(14,120,37,39),
    (36,122,35,40),(54,122,31,37),(69,122,24,31),(78,122,15,20),(81,124,4,8)]],32)
for s in (-1,1):
    oval(bay,19*s,-71,115,16,24,33,18)
    oval(bay,20*s,48,119,14,23,30,16)
    # Embroidered caparison, alternating raised folds and tassels.
    loft(wine,[(s*x,y,z,a,h) for x,y,z,a,h in [(32,-22,88,2,34),(34,-22,91,3,35),
        (37,-22,108,3,38),(37,-22,130,4,40),(32,-22,149,6,40),(22,-22,157,8,36)]],32,.055)
    for z in [91,94,137]:
        line(gold,1,(36*s,-56,z),(s*(37 if z<100 else 41),-21,z-2),(36*s,12,z))
    for j in range(13):
        y=-54+j*5.25
        loft(gold if j%2 else red,[(s*35,y,90,1,1),(s*35,y,83+cos(j),1.45,1.6)],6)
    for j in range(3):
        y=-46+14*j
        line(gold,.82,(40*s,y,102),(41*s,y-6,114),(41.5*s,y,125),(41*s,y+6,114),(40*s,y,102))
        oval(gold,s*41,y,114,1.5,3.8,4,8)
        oval(gem,s*42,y,114,1,1.9,2,8)
    line(dark,2,(30*s,22,150),(38*s,22,123),(31*s,22,98),(s*19,22,87))
oval(wine,0,-13,153,36,53,10,24)
oval(dark,0,-11,159,27,36,9,24)
# Articulated chest and rump armour, shaped per row.
for y,rows in [(51,[(94,26,26),(101,32,30),(108,35,33),(115,36,34),(122,36,34),(129,35,33),(136,33,31),(143,31,29),(150,26,25)]),
                (-73,[(102,33,26),(109,36,29),(116,37,30),(123,38,31),(130,38,30),(137,37,29),(144,34,28),(151,30,24),(158,22,18),(162,11,10)])]:
    for j,((z,a,h),(zz,aa,hh)) in enumerate(zip(rows,rows[1:])):
        loft(shade(steel,.91+.08*(j%3)),[(0,y,z,a+1,h+1),(0,y,z+1,a+1,h+1),(0,y,zz,aa,hh)],28)
        band(gold if j%4==0 else silver,z,y,a+1.35,h+1.35,1.15,28)
        for s in (-1,1):
            for t in (.3,1.02):
                oval(gold,s*(a+1)*cos(t),y+(1 if y>0 else -1)*(h+1)*sin(t),z+2,.98,.98,.98,6)
for s in (-1,1):
    line(dark,2.4,(s*29,55,147),(s*28,75,130),(s*8,86,117))
    line(gold,.85,(s*30,55,147),(s*29,76,130),(s*8,88,117))
oval(gold,0,86,117,11,3,11,20)
oval(dark,0,88,117,8,2,8,16)
oval(edge,0,90,117,5,2,5,16)
oval(gem,0,91,117,3,2,3)
export('Barde')

# Arch of neck. Raised steel lames taper towards the poll.
loft(bay,[(0,40,130,25,24),(0,56,143,26,33),(0,68,162,22,31),(0,75,179,17,26),
          (0,86,193,15,19),(0,96,198,12,11),(0,103,198,7,6)],26)
for j in range(6):
    y,z=54+j*6,148+j*8
    a,h=28-j*2.15,34-j*2.2
    loft(shade(steel,.95+.1*(j%2)),[(0,y,z,a,h),(0,y+.9,z+1.2,a,h),(0,y+6,z+8,a-3,h-3)],24)
    loft(silver if j%3 else gold,[(0,y,z,a+.3,h+.3),(0,y+.6,z+.8,a+.3,h+.3)],24)
    for s in (-1,1): oval(gold,s*a,y+1,z+2,1.45,1.45,1.45,6)
for j in range(15):
    u=j/14
    y,z=31+62*u,169+40*u+8*sin(pi*u)
    loft(shade(hair,1+j%3*.45),[(0,y,z-6,4,5),(0,y-3,z+1,4,5),(-6,y-8,z-3,3,4),(-11,y-11,z-14,.32,.5)],7)
loft(bay,[(0,82,191,4,7),(0,90,190,12,16),(0,101,187,15,20),(0,110,183,14,18),
          (0,117,176,11,14),(0,126,167,9,11),(0,133,159,10,10),(0,138,155,8,7)],24)
oval(dark,0,137,156,10.4,11,8.5,18)
for s in (-1,1):
    loft(dark,[(s*8,97,201,4,4),(s*9,98,209,4.4,5),(s*10,100,214,3,3.6),(s*11,104,220,.25,.3)])
    line(bay,1.6,(s*9,103,208),(s*10,104,213))
    oval(bay,11*s,100,182,5,10,12,14)
    oval(shade(bay,.64),12.8*s,111,188,2.6,5.7,3)
    line(shade(bay,.75),1.16,(s*14.1,105,193),(s*15.3,110,191),(s*15,115,189))
    line(shade(bay,.73),.77,(s*14,113,184),(s*12.7,119,178),(s*9,130,167))
    oval(hair,14.65*s,111,188,1.55,2.75,1.61,18)
    line(dark,.73,(s*15.5,107,189),(s*16.1,110,189.55),(s*15.85,113,188.7),(s*15,115,187.3))
    line(shade(bay,.74),.66,(s*15,108,187.2),(s*15.7,111,186.5),(s*15,114,187.2))
    oval(white,16.16*s,112,188.6,.245,.37,.295,6)
    oval(hair,8*s,142,159,2,3.5,2.2)
    line(hair,.63,(s*9,131,153),(s*10,137,152),(s*7,145,153),(0,147,153))
    line(dark,1.9,(s*11,98,205),(s*17,102,181),(s*11,130,155),(s*11,137,171),(0,140,174))
    line(gold,.66,(s*13,98,205),(s*18.6,102,181),(s*12.6,130,155),(s*12.6,137,171),(0,141,175))
    for x,y,z in [(17,102,181),(11,130,155)]:
        oval(gold,s*x,y,z,2.5,4,4)
        oval(dark,s*(x+2),y,z,1,2.6,2.6)
    line(gold,.82,(s*11,130,155),(s*13,129,146))
    loft(red,[(s*13,129,147,1,1),(s*13,129,145,2,2),(s*13,128,134,3.3,3.3)],12,.13)
loft(steel,[(0,103,205,10,4),(0,112,199,13,5),(0,119,193,9,4),(0,134,174,4,2)],18)
line(gold,1,(0,106,208),(0,116,203),(0,123,195),(0,136,175))
oval(gold,0,117,202,5,3,4)
oval(gem,0,119,204,2.6,2,2)
export('Chanfrein')

# Kaftan, cuirass, gloves, boots and stirrups.
loft(wine,[(0,-12,158,24,20),(0,-12,168,24,19),(0,-9,184,16,13),(0,-6,203,23,15),
           (0,-4,213,19,12),(0,-3,216,8,9)],32,.04)
band(dark,176,-10,22,18,8)
for z in (176,183):band(gold,z,-10,22.4,18.3,.8)
oval(gold,0,8,180,4.7,2,4.5)
for j in range(6):
    y,z,a,h=-9+j,184+5*j,19+5*sin(j*.64),15+2*sin(j*.64)
    loft(steel,[(0,y,z,a,h),(0,y,z+1,a,h),(0,y+1,z+6,a-.5,h-.8)],28)
    band(gold if j%5==0 else silver,z,y,a+.35,h+.35,.9,28)
    for s in (-1,1):
        for t in (.32,.78):
            oval(gold,s*a*sin(t),y+h*cos(t),z+2,.65,.65,.65,6)
for s in (-1,1):
    loft(wine,[(s*14,-12,168,12,15),(s*26,-4,159,13,16),(s*39,13,146,11,13),(s*42,13,138,10,12)],20,.05)
    loft(gold,[(s*42,13,138,10.5,12.5),(s*41,13,141,11,13)],18)
    loft(dark,[(s*42,14,140,8,9),(s*43,9,130,7,8),(s*43,3,114,5,6),(s*43,3,108,5,6)])
    oval(dark,s*43,9,108,6,14,5,14)
    oval(hair,s*43,10,105,6.3,14,2)
    line(gold,1.3,(s*36,9,104),(s*50,9,104),(s*50,9,112),(s*47,8,121))
    line(dark,1.6,(s*47,8,121),(s*44,-6,158))
    loft(wine,[(s*15,-5,209,6,7),(s*21,-4,206,9,10),(s*25,-2,195,8,7),(s*27,1,183,6,6)],16,.06)
    loft(steel,[(s*27,0,182,6,6),(s*26,8,184,7,7),(s*19,24,190,4.6,5),(s*16,31,192,4,4)])
    for j in range(3):
        x,z=s*(21+2*j),214-j*3
        loft(steel if j!=2 else gold,[(x,-4,z,6,8),(x,-4,z-4,9,11)],16)
    line(dark,5,(s*21,19,188),(s*18,27,191))
    oval(dark,s*16,31,192,4.4,5,4.7)
    for j in range(4):oval(bay,s*18.6,33,194-j*1.6,1.5,3.8,.93,8)
# Mail drape, cheeks, moustache, eyes recessed below brows.
loft(shade(steel,.52),[(0,-4,209,16,13),(0,-4,216,13,12),(0,-3,224,11,11),(0,-2,237,10,11)],32,.055)
# Same anatomical source as the Janissary. Use a darker beard below the cheekbones.
import numpy as np
from pathlib import Path
src=root/'SourceArt/Orta29'
source_obj=(src/'base.obj').read_text().splitlines()
a=np.array([[float(x) for x in l.split()[1:]] for l in source_obj if l.startswith('v ')])
for l in (src/'male.target').read_text().splitlines():
 if l and l[0].isdigit():
  i,*d=l.split();a[int(i)]+=np.array(d,float)
g={}
for l in source_obj:
 if l.startswith('g '): t=l.split()[1];g[t]=[]
 if l.startswith('f '):g[t].append([int(k.split('/')[0])-1 for k in l.split()[1:]])

index={}
for face in g['body']:
    if min(a[i,1] for i in face)<7.04 or max(a[i,1] for i in face)>8.95:continue
    for i in face:
        if i not in index:
            x,y,z=a[i]
            index[i]=len(P)
            P.append((10.1*x,2.45+(z-.55)*10.,230+(y-8.216)*10.25))
            beard=y<7.4+.68*abs(x) and (y<7.36 or abs(x)>.22)
            C.append(shade(hair if beard else skin,.75+.17*sin(i*3.1)))
    F.append(tuple(index[i] for i in reversed(face)))
for s in (-1,1):
    oval(shade(white,.65),s*3,10,230,1.32,1.22,1.14)
    oval(hair,s*3,11.19,230,.52,.21,.56)
    for j in range(5):
        line(shade(hair,1+j*.21),.34,(s*.12,14,225.6-j*.13),(s*2.7,13,225.1-j*.21),(s*5.1,10.2,223.6-j*.22))
    line(hair,.54,(s*1.3,11,231.3),(s*3.8,10.7,232),(s*6,8.7,231.6))

    loft(steel,[(s*10,3,214,3,5),(s*9,3,224,2,4),(s*8,3,235,2,4)],12,.09)
loft(steel,[(0,0,233,10.8,12.6),(0,0,237,10.6,12.4),(0,0,242,8,9),(0,0,248,3,3),(0,0,253,1,1)],32)
band(gold,233,0,11,13,2,32)
for j in range(10):
    t=j*pi/5
    line(gold,.52,(10.6*cos(t),12.4*sin(t),235),(8*cos(t),9*sin(t),242),(0,0,252))
line(gold,.78,(0,11,239),(0,13,234),(0,14,227))
oval(gold,0,0,252,2,2,3)
for j in range(-4,5):
    loft(red if j%3 else white,[(0,0,253,.7,.7),(j*.6,-4,259,1.25,1.8),(j,-12,262+j,1.6,2.1),
         (j,-22,259+j*1.6,1.4,1.8),(j,-32,246+j*2,.18,.18)],8)
# Convex shield, gilt lobed rosettes.
oval(gold,-43,14,189,6,32,32,32)
oval(wine,-45,14,189,5.6,30,30,32)
oval(gold,-51,14,189,4,9,9,20)
oval(gem,-54,14,189,2,4,4,16)
def point(r,t):return (-50.8+3.9*(r/30)**2,14+r*cos(t),189+r*sin(t))
for r in (12,27):
    line(gold,.74,*[point(r,j*pi/32) for j in range(65)])
for j in range(12):
    t=j*pi/6
    line(edge,.65,point(12,t),point(19,t+.17),point(26,t),point(19,t-.17),point(12,t))
    oval(gold,*point(19,t),1.25,1.8,1.8,7)
export('Garde')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(art/'Garde.blend'),compress=True)
dest.write_bytes(raw)
print(dest,len(raw))

"""Architectures ottomanes. Centimètres, façade +Y, Z vertical."""
import math,random,struct,sys
from math import sin,cos,pi,sqrt
from pathlib import Path
from array import array
root=Path(__file__).resolve().parents[1]
dest=root/'SourceArt/Batiments30'
dest.mkdir(parents=True,exist_ok=True)
palette=dict(wood='65402a',dark='402a22',oak='956543',stone='b9a78b',light='e6d6ba',plaster='efe1bf',red='a92f25',blue='297487',gold='d69a49',iron='545252',lead='686c74',straw='c39956',black='241c19',green='516239',water='478d96',tile='b75d38',brick='8f4931',white='fff0d3')
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,t):return tuple(x*t for x in a)
def cross(u,v):return (u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
def unit(a):return mul(a,1/max(1e-10,sqrt(sum(i*i for i in a))))
class Model:
 def __init__(self,a):
  self.a=a;self.v=[];self.f=[];self.c=[]
 def face(self,c,*v,light=1):
  n=len(self.v);self.v.extend(v)
  rgb=bytes.fromhex(palette.get(c,c))
  f=light*random.uniform(.948,1.045)
  self.c.append(tuple(min(255,int(x*f)) for x in rgb))
  self.f.append(tuple(range(n,n+len(v))))
 def prism(self,A,B,c):
  self.face(c,*A[::-1]);self.face(c,*B)
  for j in range(len(A)):self.face(c,A[j-1],A[j],B[j],B[j-1],light=.93)
 def box(self,x,y,z,w,d,h,c,angle=0):
  t=angle*pi/180
  def r(q):return [(x+i*w*cos(t)-j*d*sin(t),y+i*w*sin(t)+j*d*cos(t),z+q*h) for i,j in [(-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5)]]
  self.prism(r(-.5),r(.5),c)
 def tube(self,A,B,r,c):
  t=unit(sub(B,A));u=unit(cross(t,(0,0,1)));v=cross(t,u)
  def ring(p):return [add(p,add(mul(u,r*cos(i*pi/8)),mul(v,r*sin(i*pi/8)))) for i in range(16)]
  self.prism(ring(A),ring(B),c)
 def beam(self,A,B,r,c):
  t=unit(sub(B,A));u=unit(cross(t,(0,0,1) if abs(t[2])<.95 else (1,0,0)));v=cross(t,u)
  def ring(p):return [add(p,add(mul(u,i*r),mul(v,j*r))) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
  self.prism(ring(A),ring(B),c)
 def cyl(self,x,y,z,r,h,c,s=16,rt=None):
  def ring(Z,R):return [(x+R*cos(i*2*pi/s),y+R*sin(i*2*pi/s),Z) for i in range(s)]
  self.prism(ring(z,r),ring(z+h,max(.1,rt) if rt!=None else r),c)
 def ball(self,x,y,z,rx,ry,rz,c):
  for j in range(6):
   t=(j/6-.5)*pi
   ring=[(x+rx*cos(t)*cos(i*pi/5),y+ry*cos(t)*sin(i*pi/5),z+rz*sin(t)) for i in range(10)]
   if j:
    for k in range(10):self.face(c,prev[k-1],prev[k],ring[k],ring[k-1])
   prev=ring
  for i in range(10):self.face(c,prev[i-1],prev[i],(x,y,z+rz))
 def wall(self,x,y,z,w,d,h):
  c=['a58c6b','a79880','c5b59e','dfd1b8'][self.a-1]
  self.box(x,y,z+h/2,w,d,h,'88765e' if self.a<3 else 'ae9c80')
  rows=max(1,round(h/24));dy=h/rows
  for l in range(rows):
   for j in range(4):
    b,e=(w,d) if j%2==0 else (d,w)
    k=1 if j<2 else -1
    step=b/max(1,round(b/53))
    start=0
    while start<b-.1:
     end=min(b,start+step*(.5 if l%2 and start==0 else 1))
     q=(start+end-b)/2;L=max(1,end-start-1.6)
     self.box(x+(q if j%2==0 else k*e/2),y+(k*e/2 if j%2==0 else q),z+dy*(l+.5),L if j%2==0 else 4,4 if j%2==0 else L,dy-1.3,c)
     start=end
 def roof(self,x,y,z,w,d,h):
  # Hipped roof with overlapping convex clay rolls, clipped at hips.
  straw=self.a==1
  self.box(x,y,z-4,w,d,9,'wood')
  run=min(w,d)/2
  for j in range(4):
   W,D=(w,d) if j%2==0 else (d,w)
   def p(u,v,q=0):
    r=D*.5-v
    return (x+[u,r,-u,-r][j],y+[r,-u,-r,u][j],z+v*h/run+q)
   self.face('straw' if straw else 'brick',p(-W/2,0),p(-W/2+run,run),p(W/2-run,run),p(W/2,0))
   count=max(4,round(W/(10 if straw else 19)))
   width=W/count
   nr=max(2,round(run/(53 if straw else 27)))
   for i in range(count):
    u=-W/2+i*width
    col=random.choice(['bf995b','d3ad6b','b78d52','d6b983'] if straw else ['b7603f','ac583a','b86442','c47751','af593c','b66744'])
    for row in range(nr):
     v=row*run/nr
     if W/2-abs(u+width*.5)+width*.5<=v:break
     top=(row+1)*run/nr
     def tile(t,high):
      U=u+width*t
      V=min(top if high else v,W/2-abs(U))
      return p(U,V,(1 if high else 6)+(0 if t in (0,1) else 4))
     for a,b in [(0,.46),(.46,1)]:
      self.face(col,tile(a,0),tile(a,1),tile(b,1),tile(b,0),light=(1 if a==0 else .88))
     self.face('oak' if straw else 'brick',tile(0,0),tile(.46,0),tile(1,0),p(u+width*.5,v,0))
   self.beam(p(-W/2,0,6),p(-W/2+run,run,6),5,'straw' if straw else 'tile')
   if W>D and j<2:self.beam(p(-W/2+run,run,7),p(W/2-run,run,7),6,'dark' if straw else 'tile')
 def arch(self,x,y,z,w,h,depth=16):
  r=w*.42;spring=z+h-r-6
  for s in (-1,1):
   self.box(x+s*w*.46,y,(z+spring)*.5,w*.08,depth,spring-z,'light')
   self.box(x+s*w*.46,y,spring,w*.14,depth+6,10,'stone')
  for j in range(12):
   def v(u,t,Y):return (x+u*cos(t*pi/12),Y,spring+u*sin(t*pi/12))
   def row(Y):return [v(r,j,Y),v(r,j+1,Y),v(w*.5,j+1,Y),v(w*.5,j,Y)]
   self.prism(row(y-depth/2),row(y+depth/2),'light')
 def window(self,x,y,z,w,h):
  self.box(x,y+3,z+h/2,w,6,h,'dark')
  self.box(x,y+7,z+h/2,w*.81,3,h*.85,'382f29')
  for k in (-1,0,1):self.box(x+w*k*.27,y+9,z+h/2,2,2,h*.85,'oak')
  for i in (1,2,3):self.box(x,y+9,z+i*h*.25,w*.86,2,2,'oak')
  self.box(x,y+5,z,w+7,15,5,'wood')
 def banner(self,x,y,z):
  self.box(x,y,z-46,33,3,92,'red');self.box(x,y,z,45,6,5,'gold')
  for k in (-1,1):self.box(x+k*15,y+2,z-46,2,2,92,'gold')
  self.ball(x,y+3,z-27,7,2,7,'gold')
  self.ball(x+3,y+4,z-25,5,2,5,'red')
 def barrel(self,x,y,z):
  self.cyl(x,y,z,16,42,'oak',12)
  for j in (5,32):self.cyl(x,y,z+j,17,4,'iron',12)
 def dome(self,x,y,z,r):
  # Un seul volume fermé, sans les disques intérieurs des anciens anneaux.
  for j in range(9):
   t=j*pi/18
   ring=[(x+r*cos(t)*cos(i*pi/12),y+r*cos(t)*sin(i*pi/12),z+r*sin(t)) for i in range(24)]
   if j:
    for i in range(24):self.face('787e85' if i%2 else '686c74',prev[i-1],prev[i],ring[i],ring[i-1])
   else:self.face('lead',*ring[::-1])
   prev=ring
  for i in range(24):self.face('lead',prev[i-1],prev[i],(x,y,z+r))
  self.cyl(x,y,z+r-2,3,23,'gold',8,1);self.ball(x,y,z+r+10,5,5,5,'gold')
 def frieze(self,x,y,z,w):
  self.box(x,y,z,w,5,16,'blue')
  for i in range(int(w/21)):
   self.box(x-w/2+11+i*21,y+3,z,7,2,7,'white')
 def wing(self,x,y,w,d,h,side=False):
  self.wall(x,y,0,w,d,h*.46)
  self.box(x,y,h*.73,w+6,d+6,h*.54,'plaster' if self.a!=3 else 'oak')
  for z in [h*.46,h-5]:self.box(x,y,z,w+19,d+19,10,'wood')
  if self.a==4:self.frieze(x,y+d/2+6,h*.46,w)
  n=max(1,round(w/72))
  for j in range(n):
   u=x-w/2+(j+.5)*w/n
   self.window(u,y+d/2+3,h*.59,min(w/n*.57,45),h*.29)
   if self.a<3:self.box(u-w/n*.5,y+d/2+5,h*.73,7,7,h*.52,'wood')
  for s in (-1,1):
   for j in range(max(1,round(d/81))):
    v=y-d/2+(j+.5)*d/max(1,round(d/81))
    self.box(x+s*(w/2+5),v,h*.73,4,36,h*.29,'dark')
    self.box(x+s*(w/2+8),v,h*.73,3,3,h*.29,'oak')
  self.roof(x,y,h+4,w+36,d+36,min(w,d)*.33)

def make(n,a):
 random.seed(n*100+a)
 m=Model(a)
 b,c=m.box,m.cyl
 if n not in (1,2,7,10,11,14):
  from ouvrages30 import construire
  construire(m,n,a)
  return m
 for i in range(14):
  for j in range(19):
   b(-325+50*i,-324+36*j,-7,49,35,14,'ad956e' if a<3 else 'd3c5ad')
 def fountain():
  for z,r,h,col in [(0,67,13,'stone'),(13,60,6,'water'),(19,11,35,'light'),(54,34,10,'stone'),(64,28,4,'water'),(68,6,16,'gold')]:c(0,125,z,r,h,col)
 def gate():
  for s in (-1,1):
   m.wall(205*s,310,0,261,40,103)
   m.wall(328*s,200,0,25,220,103)
   m.banner(s*97,337,108)
   b(s*91,310,79,35,50,158,'oak' if a<3 else 'light')
  if a>=3:m.arch(0,310,0,166,155,40)
  m.roof(0,310,155,252,95,52)
 if n in (1,10):
  m.wing(0,-232,642,176,253)
  for s in (-1,1):
   m.wing(250*s,22,143,327,220)
   for i in range(3):
    if a>2:m.arch(s*(62+i*99),-98,0,99,112)
    else:b(s*(73+i*86),-98,55,9,10,110,'wood')
   b(165*s,-119,113,319,66,12,'wood' if a<3 else 'light')
  if n==1:
   m.wall(0,-212,210,137,139,166)
   b(0,-212,377,163,165,14,'wood')
   for s in (-1,1):
    for t in (-1,1):b(63*s,-212+63*t,421,14,14,100,'wood' if a<3 else 'light')
   if a>=3:m.arch(0,-149,381,128,95)
   m.roof(0,-212,471,195,195,126)
   c(0,-212,594,5,39,'gold',8,1)
   if a==4:fountain()
  else:
   for s in (-1,1):
    for j in range(3):
     y=-44+j*104
     for i in range(7):
      m.beam((s*179,y+i*13,130),(s*92,y+i*13,92),6.6,'white' if i%2 else ['red','blue','gold'][j])
     b(s*123,y+40,28,48,90,54,'oak')
     for i in range(6):m.ball(s*121,y+i*14,58,14,8,9,['red','green','gold'][j])
     m.barrel(s*75,y,0)
  gate()
 elif n==2:
  m.wing(0,-62,568,436,367)
  b(0,154,88,92,19,176,'wood')
  m.wing(0,192,185,87,364)
  b(0,244,76,81,12,152,'wood')
  for i in range(-3,4):b(i*11,251,75,10,5,145,'oak')
  if a>=3:m.arch(0,251,0,107,169)
  for s in (-1,1):
   m.wall(s*202,319,0,222,21,49)
   m.wall(s*305,210,0,21,224,49)
   for j in range(6):m.ball(s*(124+28*j),291,58,26,22,28,'green')
   if a==4:m.banner(s*124,168,361)
 elif n==7:
  h=130+a*48
  m.wall(0,-119,0,432,365,h)
  c(0,-124,h,152,45,'light',24)
  for i in range(24):
   t=i*pi/12
   b(151*cos(t),-124+151*sin(t),h+22,6,16,30,'wood',i*15)
  m.dome(0,-124,h+44,143)
  if a>=3:
   for j in range(5):m.window(j*79-158,67,h-64,28,40)
   for s in (-1,1):
    for j in range(4):b(s*220,-240+77*j,h*.68,9,27,64,'dark')
    m.banner(s*203,86,h-14)
   m.frieze(0,69,199,413)
  for i in range(-2,3):
   m.arch(i*85,134,0,85,121)
   m.window(i*79,65,136,35,52)
   if a>1:m.dome(i*85,100,127,41)
   b(i*85,100,124,85,91,9,'light')
  if a>=3:
   for s in (-1,1):
    for t in (-1,1):m.dome(s*163,-117+115*t,h,56)
   for y in range(165,325,51):
    for s in (-1,1):b(s*238,y,37,29,52,74,'light')
   for s in (-1,1):b(158*s,326,39,180,25,78,'light')
   for z,r,col in [(0,51,'stone'),(13,45,'water'),(23,10,'gold')]:c(0,234,z,r,14,col)
  for x,y in [(247,-242),(-247,-242),(246,75),(-246,75)][: [1,1,2,4][a-1]]:
   c(x,y,0,38,h+97,'light',12,21)
   c(x,y,h+94,34,19,'stone')
   c(x,y,h+113,20,78,'light')
   c(x,y,h+191,24,105,'lead' if a>1 else 'straw',12,1)
   c(x,y,h+294,3,17,'gold')
 elif n==11:
  c(-90,-40,0,181,505,'bda681',20,132)
  for j in range(16):
   r=184-j*3
   c(-90,-40,j*31,r,6,'blue' if a==4 and j%5==0 else 'stone',20,r)
  c(-90,-40,494,180,158,'tile' if a>1 else 'straw',32,3)
  for i in range(32):
   t=i*pi/16
   m.beam((-90+180*cos(t),-40+180*sin(t),494),(-90,-40,650),3,'brick' if a>1 else 'oak')
  for j in range(7):
   for i in range(10):
    t=i*pi/5
    b(-90+(182-3*j)*cos(t),-40+(182-3*j)*sin(t),34+j*31,5,21,19,'stone',i*36)
  m.wing(173,-30,195,225,171)
  for j in range(4):
   m.barrel(107+42*j,132,0)
   t=pi/4+j*pi/2
   def p(u,v):return (-90+u*cos(t)-v*sin(t),163,367+u*sin(t)+v*cos(t))
   for k in range(8):m.beam(p(42+k*34,-4),p(42+k*34,54),3,'wood')
   for k in (0,49):m.beam(p(0 if k==0 else 41,k),p(289,k),5,'wood')
   for k in range(5):m.beam(p(64,6+9*k),p(273,6+9*k),4.6,'white')
  m.beam((-90,68,367),(-90,194,367),16,'wood')
  m.ball(-90,191,367,28,19,28,'oak')
  m.window(-90,138,0,58,112)
 else:
  m.wing(0,-205,569,206,216)
  for i in range(-1,2):
   m.arch(169*i,-34,0,169,161)
   for j in range(11):b(i*169,10+j*22,11,125,20,18,'oak')
   for s in (-1,1):b(i*169+43*s,129,20,7,249,12,'wood')
  b(232,208,108,23,24,216,'wood')
  m.beam((232,208,117),(118,208,214),7,'oak')
  b(167,208,218,206,16,15,'wood');b(81,208,139,4,4,162,'iron')
  for j in range(4):m.barrel(-257+j*43,270,0)
  if a>2:m.banner(0,-91,205)
 return m

if __name__=='__main__':
 import bpy
 bpy.context.scene.unit_settings.scale_length=.01
 for n in range(1,18):
  for a in range(3 if n==17 else 1,5):
   if '--retouche' in sys.argv and n not in (6,7,11,16,17):continue
   name=f'OS_{n:02}_{a}'
   if (dest/(name+'.fbx')).exists() and '--force' not in sys.argv:continue
   bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete()
   m=make(n,a)
   me=bpy.data.meshes.new(name)
   idx={};faces=[];cols=[]
   for f,col in zip(m.f,m.c):
    q=list(dict.fromkeys(idx.setdefault(m.v[i],len(idx)) for i in f))
    if len(q)>=3:faces.append(q);cols.extend([*(x/255 for x in col),1.0]*len(q))
   me.from_pydata(list(idx),[],faces)
   layer=me.color_attributes.new(name='Color',type='BYTE_COLOR',domain='CORNER')
   layer.data.foreach_set('color_srgb',array('f',cols))
   ob=bpy.data.objects.new(name,me);bpy.context.collection.objects.link(ob)
   bpy.context.view_layer.objects.active=ob;ob.select_set(True)
   def triangles():return sum(len(p.vertices)-2 for p in ob.data.polygons)
   if triangles()>19800:
    mod=ob.modifiers.new('Budget','DECIMATE');mod.ratio=18900/triangles();mod.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=mod.name)
   if triangles()<5000:
    mod=ob.modifiers.new('Detail','SUBSURF');mod.subdivision_type='SIMPLE';mod.levels=1
    bpy.ops.object.modifier_apply(modifier=mod.name)
   print(name,triangles(),flush=True)
   bpy.ops.export_scene.fbx(filepath=str(dest/(name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',colors_type='SRGB')
   bpy.data.orphans_purge(do_recursive=True)

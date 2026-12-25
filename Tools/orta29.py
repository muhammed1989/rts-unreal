import numpy as np
from pathlib import Path
src=Path('SourceArt/Orta29')
raw=(src/'base.obj').read_text().splitlines()
a=np.array([[float(x) for x in l.split()[1:]] for l in raw if l.startswith('v ')])
for l in (src/'male.target').read_text().splitlines():
 if l and l[0].isdigit():
  i,*d=l.split();a[int(i)]+=np.array(d,float)
g={}
for l in raw:
 if l.startswith('g '): t=l.split()[1];g[t]=[]
 if l.startswith('f '):g[t].append([int(k.split('/')[0])-1 for k in l.split()[1:]])

import personnages as p
from math import sin,cos,pi,exp
from mathutils import Vector
from personnages import weight_pair as mix
p.OUT=src
red=(.53,.095,.073)
velvet=(.32,.048,.042)
brass=(.75,.54,.265)
felt=(.88,.793,.615)
black=(.11,.062,.041)
hide=(.29,.138,.072)
iron=(.323,.326,.344)
dark=(.14,.135,.13)
green=(.105,.195,.157)
def line(m,x,y,r,c,w,n=8):
 m.tube(x,y,[(0.,r),(1.,r)],c,w,n,0)
def head(m,soldier):
 # Head from CC0 MakeHuman, transform Y-up decimeters to Z-up meters
 indices={}
 for face in g['body']:
  if min(a[i,1] for i in face)<6.65:continue
  for i in face:
   if i in indices:continue
   x,y,z=a[i]
   u=abs(x)
   skin=np.array([.674,.431,.287])
   skin*=1-.19*exp(-((y-8.22)/.124)**2-((u-.3)/.22)**2)-.14*exp(-((y-7.22)/.27)**2)
   if y<7.64 and z>1.3 and u<.26 and y>7.44:skin*=np.array([.86,.64,.71])
   if y<7.42 or (.62<u<.72 and y<8.57 and z<1.28):skin*=.78
   w=mix('neck','head',min(1.,max(.01,(y-6.94)*2.5)))
   indices[i]=m.point((x*.102,(.55-z)*.102,1.606+(y-8.216)*.102),skin,w)
  b,c,d,e=[indices[i] for i in face]
  m.faces.extend([(b,c,d),(b,d,e)])
 for k in (-1,1):
  x=k*.030
  m.ellipsoid((x,-.077,1.606),(.013,.012,.012),(.67,.6,.51),'head',16,10)
  m.ellipsoid((x,-.0886,1.606),(.005,.0019,.0054),black,'head')
  m.ellipsoid((x-.001,-.0904,1.608),(.0011,.0006,.0011),felt,'head',7,5)
  m.tube((k*.009,-.104,1.617),(k*.055,-.084,1.622),[(0.,.002),(.52,.006),(1.,.001)],black,'head')
  for i in range(6):
   m.tube((0,-.116,1.556+i*.0018),(k*(.038+i*.001),-.095,1.53+i*.003),[(0.,.004),(.32,.006),(.7,.005),(1.,.0007)],(.14+i*.009,.077+i*.004,.04),'head',6)
  m.tube((k*.064,-.026,1.668),(k*.068,-.022,1.565),[(0.,.023),(.6,.015),(1.,.004)],black,'head')
 m.loft([(1.636,0,-.003,.086,.111),(1.651,0,-.003,.09,.113),(1.72,0,.001,.1,.112),(1.73,0,.002,.1,.11),(1.79,0,.018,.102,.107),(1.867,0,.067,.107,.099),(1.893,0,.078,.099,.085),(1.901,0,.085,.064,.061)],36,[brass,velvet,velvet,brass,felt,felt,felt,felt],'head',.026)
 m.loft([(1.397,0,.173,.119,.024),(1.42,0,.184,.128,.03),(1.66,0,.135,.091,.031),(1.82,0,.127,.1,.046),(1.882,0,.111,.098,.041)],24,[brass,felt,felt,felt,felt],'head',.124)
 for j in range(29):
  t=j*.109
  line(m,(.095*cos(t),-.115*sin(t),1.658),(.097*cos(t+.106),-.115*sin(t+.106),1.696),.0025,brass,'head',5)
 m.tube((0,-.121,1.637),(0,-.087,1.83),[(0.,.016),(.24,.009),(.7,.006),(.92,.018),(1.,.006)],brass,'head',12)
def coat(m,soldier):
 # Edge-to-edge cut of the open caftan, tailored waist and bias folds
 for inner in [True,False]:
  profiles=[(.49,.27,.198),(.501,.267,.195),(.526,.264,.19),(.615,.246,.179),(.736,.213,.162),(.827,.194,.143),(.945,.167,.129),(1.015,.158,.121),(1.08,.165,.124),(1.1,.173,.131),(1.15,.17,.126),(1.236,.195,.139),(1.31,.21,.141),(1.351,.212,.126),(1.403,.19,.103),(1.443,.098,.077),(1.47,.078,.062)]
  def drape(i,t):
   z,rx,ry=profiles[i]
   skirt=max(0,(1.-z)*2)
   if inner:
    z+=.17*skirt
    gap=0
   else:gap=.43+.42*skirt+.1*sin(z*9)
   h=t*(1-gap/pi)+gap-pi/2
   s=(1+.038*sin(12*h+z*2)+.024*sin(21*h-4*z)+.03*cos(z*49+4*h))*(.89-.098*skirt if inner else 1.+.256*skirt)
   return rx*cos(h)*s+skirt**2*(.009 if inner else .049),ry*sin(h)*s+.035*skirt**2-.006,z+skirt*.028*sin(h*3+.4)
  def dye(i,j,h):
   trim=not inner and (j in (0,1,62,63) or i in (0,1,15))
   col=brass if trim else green if inner else red
   return col, .91+.08*sin(4*h+i)+.09*sin(11*h-i*.2)+.045*sin(j*77+i*3)
  def weight(i):
   z=profiles[i][0]
   return mix('pelvis','spine',max(0.,min(1.,(z-.97)*7))) if z<1.12 else mix('spine','chest',min(1.,(z-1.12)*6))
  m.rings(profiles,64,dye,weight,drape,False,inner)
  if not inner:
   for j in (0,63):
    for i in range(len(profiles)-1):
     line(m,drape(i,j*2*pi/63),drape(i+1,j*2*pi/63),.004,brass,weight(i),7)
 # Embroidered lapels
 for k in (-1,1):
  for j in range(13):
   z=1.121+.021*j
   x=k*(.073+.008*sin(j*.36))
   y=-.123+.003*cos(j*.46)+max(0,z-1.32)*.37
   line(m,(x,y,z),(x+k*.011,y+.003,z+.009),.0025,brass,'chest',6)
   line(m,(x+k*.011,y+.003,z+.009),(x,y,z+.018),.0025,brass,'chest',6)
 # Sash and belt
 for j in range(8):
  z=.97+j*.016
  m.loft([(z,0,0,.176,.139),(z+.011,0,0,.18,.146),(z+.021,0,0,.17,.14)],32,hide if j<4 else (.625,.335,.106),mix('pelvis','spine',.37),.031)
 m.ellipsoid((.041,-.145,1.01),(.032,.009,.023),brass,'spine')
 for i in range(7):
  m.ellipsoid((0,-.13,1.129+.038*i),(.006,.006,.007),brass,'chest')
 for k in (-1,1):
  m.loft([(.878,k*.107,-.108,.049,.03),(.9,k*.107,-.11,.053,.035),(.964,k*.107,-.106,.054,.035),(.989,k*.107,-.106,.047,.032)],16,[black,hide,hide,black],'pelvis')
  m.ellipsoid((k*.107,-.149,.944),(.009,.005,.009),brass,'pelvis')
 line(m,(.167,-.067,1.047),(.317,.382,.43),.029,hide,'pelvis',14)
 line(m,(.167,-.067,1.047),(.131,-.138,1.155),.018,brass,'pelvis')
 line(m,(.121,-.126,1.01),(.216,-.008,1.087),.009,brass,'pelvis')

B=Vector((-.131,-.236,1.076))
D=Vector((.77,-.155,.619)).normalized()
def gun(m,soldier):
 def barrel(start,end,r,c,n=14):
  line(m,B+D*start,B+D*end,r,c,'hand_r',n)
 barrel(-.32,.68,.026,hide)
 m.tube(B-D*.41,B-D*.08,[(0.,(.053,.028)),(.1,(.056,.027)),(.86,(.034,.022)),(1.,.026)],hide,'hand_r',14)
 v=D.cross(Vector((0,1,0)))*.038
 line(m,B+v-D*.13,B+v+D*1.04,.017,iron,'hand_r',14)
 for j in [-.08,.067,.267,.56,.675,1.023]:
  line(m,B+v+D*j,B+v+D*(j+.014),.019,brass,'hand_r',14)
 line(m,B+v+D*1.04,B+v+D*1.042,.012,black,'hand_r',14)
 line(m,B-D*.09,B-D*.15+Vector((0,-.013,.064)),.009,brass,'hand_r')
def skeleton():
 specs=original()
 for k,side in [(-1,'r'),(1,'l')]:
  up,low,hand=[n+'_'+side for n in ('upperarm','lowerarm','hand')]
  shoulder=specs[up][0]
  elbow=(k*.253,-.046,1.145 if k<0 else 1.174)
  palm=B+D*(0 if k<0 else .372)
  wrist=palm+Vector((k*.044,.045,-.032))
  specs[up]=(shoulder,elbow,'chest')
  specs[low]=(elbow,wrist,up)
  specs[hand]=(wrist,palm,low)
 return specs
def garments(m,specs,soldier):
 for k,side in [(-1,'r'),(1,'l')]:
  up,low,hand=[n+'_'+side for n in ('upperarm','lowerarm','hand')]
  shoulder,elbow,_=specs[up]
  wrist,palm,_=specs[hand]
  m.tube(shoulder,elbow,[(-.12,.071),(.19,.084),(.48,.073),(.61,.08),(.67,.069),(.78,.077),(.9,.066),(1.05,.072),(1.14,.051)],red,[mix('chest',up,.66)]+[up]*6+[mix(up,low,.5),low],24,.092)
  m.tube(elbow,wrist,[(-.12,.055),(.11,.072),(.21,.068),(.28,.071),(.34,.056),(.65,.053),(.91,.042),(1.,.04)], [red,red,velvet,brass,iron,iron,brass,hide],low,22,.046)
  for j in [.42,.78,.85]:
   m.tube(elbow,wrist,[(j,.062-j*.018),(j+.027,.062-j*.018)],brass,low,18,0.)
  for j in range(3):
   t=.26-.126*j
   m.tube(shoulder,elbow,[(t-.256,.058+j*.004),(t-.14,.091),(t,.098),(t+.033,.098)], [dark,iron,iron,brass],up,22,0)
  m.tube(wrist,palm,[(-.3,.033),(.37,.04),(.92,.044),(1.11,.036)],p.SKIN,hand,14)
  for j in range(4):
   base=palm+D*(j-.5)*.018
   line(m,base+Vector((0,-.029,-.021)),base+Vector((-.014,-.032,.023)),.0103,p.SKIN,hand)
   line(m,base+Vector((-.014,-.032,.023)),base+Vector((-.023,-.01,.03)),.009,p.SKIN,hand)
  line(m,palm+Vector((.013,.024,-.009)),palm+D*.061+Vector((0,.027,.02)),.015,p.SKIN,hand)
  thigh,shin,foot=[n+'_'+side for n in ('thigh','calf','foot')]
  hip,knee,_=specs[thigh]
  ankle=specs[foot][0]
  m.tube(hip,knee,[(0.,.093),(.31,.094),(.56,.091),(.68,.09),(.82,.08),(.91,.081),(1.04,.062)],(.195,.161,.151),[mix('pelvis',thigh,.35)]+[thigh]*5+[mix(thigh,shin,.6)],24,.114)
  m.tube(knee,ankle,[(-.064,.07),(.01,.081),(.11,.084),(.14,.081),(.18,.065),(.29,.067),(.66,.042),(.75,.049),(.82,.041),(.89,.047),(1.06,.042)], [dark,dark,dark,brass,hide,hide,hide,hide,hide,hide,black],shin,22,.06)
  x=k*.117
  m.loft([(.004,x,-.061,.05,.135),(.019,x,-.061,.053,.137),(.048,x,-.061,.051,.134),(.066,x,-.038,.049,.10),(.086,x,-.016,.046,.067),(.13,x,.005,.044,.05)],24,[black,black,hide,hide,hide,hide],foot,.023)
original=p.bones
p.bones=skeleton
p.clothes,p.legs_and_arms,p.face,p.accessories,p.costume=coat,garments,head,gun,lambda m,s:None
p.equipement=lambda m,s:None
p.make('Orta29',True,limit=52000)

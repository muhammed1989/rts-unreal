"""Maritime Istanbul: fortifications, timber houses, shipping and civic buildings."""
from math import sin,cos,pi,sqrt
from pathlib import Path
import quartier as q
from quartier import box as b, lathe as l, face
import mahalle as m
q.ROOT=Path(__file__).parent/'Port'
q.ROOT.mkdir(exist_ok=True)
q.COLORS += [(120,92,76),(182,169,149),(180,111,68),(119,52,36),(74,90,103),(154,172,161),(128,99,63),(215,176,112)]
def model(name,fn,*args):
    q.begin(name)
    fn(*args)
    q.finish(name)

def terrace():
    r=15
    m.surface=m.Surface()
    m.plane([(-r,.025,-r),(-r,.025,r),(r,.025,r),(r,.025,-r)],7,7)
    for s in [-1,1]:
        for i in range(-15,15):
            b(11,i+.5,.018,r*s*.994,.98,.04,.16)
    q.model.add(m.surface,m.material('Forum_Pave',False))

def rod(c,a,z,r):
    # Beams and stays in three dimensions.
    import numpy as np
    a,z=np.array(a),np.array(z)
    axis=z-a
    u=np.cross(axis,(0,1,0) if abs(axis[0])+abs(axis[2])>.01 else (1,0,0))
    u=u/np.linalg.norm(u)
    v=np.cross(axis,u)/np.linalg.norm(axis)
    for p,t in [(u,v),(v,-u),(-u,-v),(-v,u)]:
        face(c,a+p*r,a+t*r,z+t*r,z+p*r)

def wall(tower):
    if tower:
        l(20,0,-.55,0,[(0,2.24),(1,2.13),(2,1.98),(6.07,1.98),(6.43,2.25),(6.82,2.25),(6.82,.001)],16)
        for y in [1.32,1.58,3.8,4.07,5.25,5.58]:
            l(22,0,y,0,[(0,2.015),(.14,2.015)],16)
        for i in range(16):
            a=i*pi/8
            b(12 if i%3 else 20,2.01*cos(a),6.64,2.01*sin(a),.44,.81,.54,a)
            if i%2==0:
                b(10,1.975*cos(a),4.71,1.975*sin(a),.086,.81,.159,a)
                b(3,2*cos(a),4.24,2*sin(a),.16,.11,.44,a)
        l(23,0,6.3,0,[(0,1.85),(.28,1.94),(2.57,.055)],16)
        l(2,0,8.85,0,[(0,.13),(.55,.015)])
        for i in range(8):
            a=i*pi/4
            rod(19,(1.93*cos(a),6.58,1.93*sin(a)),(0,8.91,0),.052)
        return
    b(12,0,1.89,0,3.015,4.86,1.68)
    for j in range(12):
        n=4 if j%2 else 3
        for i in range(n):
            c=22 if j in (3,8) else [20,11,12,20,20][(i+j*3)%5]
            b(c,3*(i+.5)/n-1.5,.15+.34*j,0,3/n-.021,.317,1.74)
    b(20,0,4.2,0,3,.23,1.94)
    for i in (-1,0,1):
        for s in (-1,1):b(20,i,4.65,.73*s,.65,.82,.41)
    b(19,0,.33,0,3,.6,1.88)
def arch():
    b(20,0,4.61,0,9,1.42,1.82)
    for s in (-1,1):
        for j in range(9):
            b(20 if j%3 else 22,3.86*s,.23+j*.448,0,1.25,.43,1.86)
        for i in range(11):
            a=i*pi/22
            b(11 if i%3 else 3,3.35*s*cos(a),2.35+1.79*sin(a),0,.55,.49,2.09)
        for j in range(-4,5):b(15,j,5.61,s*.78,.58,.68,.39)
        b(5,0,4.84,1.01*s,1.5,.87,.08)
        b(2,0,4.88,1.08*s,.47,.47,.11)
def boat(small):
    L=4.5 if small else 6.7
    w=L*.273
    def p(i,y,d,s):
        u=(i-8)/8
        return (u*L,y+u**4*.99,s*(.064+w*(1-u*u)*d))
    for j in range(16):
        for s in [-1,1]:
            for i,(y,d) in enumerate([(-.51,.52),(-.21,.69),(.19,.89),(.46,.96),(.69,1),(.78,1.02),(.99,1.03),(1.19,1.06)]):
                v,t=[(-.21,.69),(.19,.89),(.46,.96),(.69,1),(.78,1.02),(.99,1.03),(1.19,1.06),(1.29,1.09)][i]
                face([10,0,1,0,2,5,0,2][i],p(j,y,d,s),p(j+1,y,d,s),p(j+1,v,t,s),p(j,v,t,s))
            if j%2==0:rod(0,p(j,.9,1,s),p(j,1.48,1.05,s),.063)
        face(1,p(j,.91,1,-1),p(j,.91,1,1),p(j+1,.91,1,1),p(j+1,.91,1,-1))
    for x,h in ([(0,6.8)] if small else [(-2.28,7.27),(1.58,9.28)]):
        l(0,x,.88,0,[(0,.14),(h,.079)])
        for s in (-1,1):
            rod(10,(x,.89+h,0),(s*L*.87,1.48,0),.023)
            rod(10,(x,.81+h,0),(x,1.26,s*w*.77),.022)
        rod(1,(x-2.28,h*.53,0),(x+1.92,h+1.17,0),.088)
        def sail(u,v):
            return (x-2.16+u*3.89-.62*v, h*.52+u*(.48*h+1)-v*(h*.28+u*h*.39), .12+.72*sin(pi*v)*sin(pi*u))
        for i in range(10):
            for j in range(7):
                face((5 if small else 4) if i in (0,9) else 15 if i%2 else 3,sail(i/10,j/7),sail((i+1)/10,j/7),sail((i+1)/10,(j+1)/7),sail(i/10,(j+1)/7))
        face(4,(x,h+.91,0),(x+1.49,h+.82,.37),(x+1.27,h+.41,.29),(x,h+.43,0))
    for i in range(4):l(1,-L*.61+i*.54,1,.48,[(0,.22),(.47,.27),(.72,.22),(.72,.002)])
def pier():
    for i in range(10):
        b(1 if i%3 else 25,0,.91,-1.35+.3*i,2.86,.19,.28)
    for s in (-1,1):
        b(0,1.13*s,.7,0,.22,.33,3)
        for z in (-1.24,1.24):
            l(0,1.27*s,-.68,z,[(0,.16),(2.06,.15),(2.07,.001)],9)
            l(11,1.27*s,1.14,z,[(0,.175),(.09,.175)])
def quay():
    b(19,0,-1.76,0,3.01,3.48,3.02)
    for j in range(7):
        for i in range(3):b(20 if (i+j)%3 else 12,i-1,-.28-j*.46,0,.97,.43,3.09)
    b(11,0,0,0,3,.14,3.22)
    for z in (-1.24,1.24):
        l(10,0,.06,z,[(0,.14),(.32,.09),(.38,.17),(.45,.17),(.45,.001)])
def cargo():
    for x,z in [(-.68,.64),(.08,.64),(.44,-.64)]:
        l(1,x,.08,z,[(0,.31),(.42,.36),(.89,.31),(.89,.001)])
        for y in [.19,.61,.8]:l(10,x,y,z,[(0,.363),(.059,.363)])
    b(25,-.68,.49,-.54,.9,.88,.86)
    for x in [-1.04,-.35]:b(0,x,.49,-.54,.066,.92,.89)
def hammam():
    b(20,0,1.54,0,5.37,3,5.37)
    for s in [-1,1]:
        for i in range(-2,3):
            b(10,i,1.79,s*2.7,.53,1.4,.09)
            b(11,i,2.53,s*2.71,.69,.14,.15)
            b(1,i,1.79,s*2.76,.05,1.42,.09)
            b(22,s*2.73,1.49,i,.3,2.99,.23)
    b(3,0,3,0,5.74,.22,5.74)
    for x,z,r in [(0,0,1.92)]+[(s*1.95,t*1.95,.74) for s in (-1,1) for t in (-1,1)]:
        l(23,x,3.11,z,[(.97*r*sin(i*pi/20),max(.01,r*cos(i*pi/20))) for i in range(11)],20)
        l(2,x,3.11+r*.92,z,[(0,.079),(.33,.009)])
def stall():
    for x in (-1.12,1.12):
        for z in (-.79,.79):b(0,x,1.02,z,.09,2.08,.09)
    for j in range(9):b(3 if j%2 else 4,(j-4)*.29,2.06,0,.29,.12,2.22)
    b(1,0,.47,0,2.34,.83,1.38)
    for i in range(6):
        for j in range(3):l([7,6,8][j],(i-2.5)*.37,.91,(j-1)*.39,[(0,.16),(.18,.16),(.24,.01)],6)
for name,fn,args in [('Forum',terrace,()),('Courtine',wall,(False,)),('Bastion',wall,(True,)),('Seuil',arch,()),('Felouque',boat,(True,)),('Galere',boat,(False,)),('Ponton',pier,()),('Quai',quay,()),('Fret',cargo,()),('Bains',hammam,()),('Etal',stall,())]:
    model(name,fn,*args)
for i,name in enumerate(('MaisonRose','MaisonOcre','MaisonSaule','MaisonBleue')):
    q.begin(name)
    m.surface=m.Surface()
    m.house(i+4)
    q.model.add(m.surface,m.material(name+'_Tuiles',True))
    q.finish(name)

"""Monuments originaux pour les cinq sites de l'atlas. Unités en mètres."""
from math import sin, cos, pi, tau
from pathlib import Path
import quartier as q
from quartier import box as b, lathe as l, face
q.ROOT=Path(__file__).parent/'Cites'
q.ROOT.mkdir(exist_ok=True)
q.COLORS += [(170,154,134),(103,126,133),(52,68,82),(237,226,194),(84,72,61),(59,102,133)]

def base(w,d):
    for i,c in enumerate([16,12,11,15]):
        b(c,0,.09*i,0,w+.48-.15*i,.11,d+.48-.15*i)

def arch(x,y,z,a,w,h,c=15,glass=True):
    def block(u,v,t,dx,dy,dz,k):
        b(k,x+u*cos(a)-t*sin(a),y+v,z+u*sin(a)+t*cos(a),dx,dy,dz,a)
    r=w*.45
    if glass:
        block(0,h/2,.006,w*.86,h,.06,14)
        block(0,h/2,.045,.045,h,.04,11)
        block(0,h*.67,.045,w*.86,.047,.045,2)
    for s in (-1,1):
        block(s*r,h/2,.04,.13*w,h,.19,c)
        block(s*r,h,.04,.2*w,.09,.22,11)
    for i in range(10):
        t=pi*(i+.5)/10
        block(r*cos(t),h+r*sin(t),.037,.18*w,.17*w,.17,c if i%3 else 11)
        if glass:
            v=r*sin(t)
            block(.86*r*cos(t),h+v*.39,0,w*.13,v*.8,.055,14)

def drum(x,y,z,r,h,n):
    l(12,x,y,z,[(0,r),(.12,r*1.04),(.16,r),(h,r)],n*2)
    for i in range(n):
        a=tau*i/n
        arch(x-r*sin(a),y+.14,z+r*cos(a),a,r*4.25/n,h*.48)
    l(15,x,y+h,z,[(-.12,r),(-.08,r*1.06),(0,r*1.06),(.02,.001)],n*2)

def dome(x,y,z,r):
    l(13,x,y,z,[(r*.85*sin(i*pi/20),max(.003,r*cos(i*pi/20))) for i in range(11)],32)
    l(2,x,y+.83*r,z,[(0,.11),(.14,.08),(.17,.115),(.25,.07),(.55,.005)])
    l(14,x,y,z,[(-.12,r*1.03),(0,r*1.05),(.07,r)],32)

def istanbul():
    base(7.7,7.7)
    b(11,0,1.67,0,5.9,2.7,5.9)
    b(9,0,3.04,0,6.1,.22,6.1)
    for s in (-1,1):
        for i in range(-2,3):
            arch(i,1,2.95*s,0 if s==1 else pi,.85,1.15)
            arch(2.95*s,1,i,-s*pi/2,.85,1.15)
        for t in (-1,1):
            x,z=s*3.48,t*3.48
            l(15,x,0,z,[(0,.44),(1,.41),(1.6,.24),(5.5,.19),(5.8,.34),(6,.34),(6.03,.185),(7,.15)],16)
            l(14,x,7,z,[(0,.22),(1.23,.009)])
            for j in (1,5.8,6,6.96):
                r=.36 if j in (5.8,6) else .43 if j==1 else .185
                l(2,x,j,z,[(0,r),(.065,r)])
            dome(s*2.15,3.23,t*2.15,.88)
    drum(0,3.14,0,2.22,1.19,18)
    dome(0,4.35,0,2.31)
    for i in range(-2,3):
        arch(i,.33,3.77,0,.97,1.11,15,False)
        b(15,i,1.98,3.39,1,.17,.98)
        dome(i,2.09,3.4,.46)

def galata():
    base(5.3,5.3)
    drum(0,.32,0,2.29,3.18,13)
    drum(0,3.49,0,2.14,2.51,13)
    drum(0,6,0,2.33,1.48,18)
    l(14,0,7.45,0,[(0,2.69),(.2,2.62),(3.8,.04)],32)
    l(2,0,11.21,0,[(0,.13),(.44,.001)])
    for i in range(36):
        a=i*tau/36
        b(11,2.34*cos(a),5.78,2.34*sin(a),.44,.52,.17,a)
        b(16,2.51*cos(a),6.29,2.51*sin(a),.09,.51,.08,a)
    l(16,0,6.5,0,[(0,2.58),(.08,2.58),(.08,2.38)],36)

def rome():
    l(11,0,.12,0,[(0,3.35),(.21,3.35),(.21,.001)],48)
    for i in range(32):
        a=i*tau/32
        x,z=-sin(a),cos(a)
        for j in range(6):
            r=1.72+.22*j
            b(12 if j%2 else 11,x*r*1.21,.38+.225*j,z*r,.25,.24,.78,a+pi/2)
        for j in range(1+(i>4 and i<28)+(8<=i<=23)):
            h=.3+j*1.31
            arch(x*4.16,h,z*3.4,a,.8,.82,12 if (i+j)%3 else 15,False)
            b(11,x*4.13,h+1.23,z*3.39,.95,.18,.39,a)
            b(16,x*4.14,h,z*3.39,.94,.13,.42,a)

def roof(x,y,z,w,d,h,c):
    for s in (-1,1):
        p=[(x,y+h,z-d),(x,y+h,z+d),(x+s*w,y,z+d),(x+s*w,y,z-d)]
        face(c,*p)
        face(c,*p[::-1])
        for i in range(12):
            t=(i+.5)/12
            b(c,x+w*s*t,y+h*(1-t)-.087,z,w/12+.015,.18,2*d)
    b(11,x,y+h,z,.11,.11,d*2)

def athens():
    base(6.3,8.35)
    b(12,0,1.69,0,3.65,2.75,6.09)
    b(16,0,1.52,3.08,1.38,2.38,.13)
    for i in range(8):
        for j in range(11):
            if i in (0,7) or j in (0,10):
                l(15,(i-3.5)*.81,.32,(j-5)*.777,[(0,.34),(.12,.29),(.22,.255),(2.45,.205),(2.57,.31),(2.7,.32)],14)
    for y,c,w,h in [(3.1,11,6.45,.23),(3.34,15,6.53,.28),(3.56,11,6.77,.16)]:
        b(c,0,y,0,w,h,8.62)
    for s in (-1,1):
        for i in range(-7,8):
            b(14,i*.409,3.34,s*4.32,.19,.25,.08)
            b(15,i*.409,3.65+.95*(1-abs(i)/8),s*4.34,.4,.11,.2)
    roof(0,3.66,0,3.44,4.36,1.04,9)

def paris():
    base(6.65,8.22)
    b(12,0,2.06,0,4.5,3.5,7.7)
    roof(0,3.78,0,2.3,3.96,1.64,14)
    l(13,0,5,-.83,[(0,.5),(.92,.36),(1,.47),(3.63,.02)],8)
    for s in (-1,1):
        for j in range(-3,2):
            arch(s*2.26,.72,j,-s*pi/2,.74,2.13)
            for i in range(4):
                b(15,s*(3.08-.227*i),1.01+.29*i,j+.43,.33,1.46+i*.32,.24)
            l(12,s*3.08,1.71,j+.43,[(0,.19),(.72,.02)],6)
        x=s*2.13
        b(12,x,3.12,3,1.93,5.6,2.07)
        for y in (2.14,3.74,5.95):
            b(15,x,y,3,2.13,.14,2.27)
        for t in (-1,1):
            arch(x+t*.43,4,4.04,0,.67,1.29)
            arch(x+s*.97,4,3+t*.43,-s*pi/2,.68,1.3)
            b(15,x+t*.87,3.28,4.09,.23,5.94,.26)
        roof(x,6,3,.94,1,.53,14)
    for x in (-2.13,0,2.13):
        arch(x,.35,4.12,0,1.42,1.08)
    for i in range(24):
        a=i*pi/12
        for r,c in ((.89,15),(.69,17),(.46,14),(.24,2)):
            b(c,r*cos(a),2.88+r*sin(a),3.955,.26,.26,.15)
    b(17,0,2.88,3.95,.32,.32,.16)

for name,fn in zip(('GrandeCoupole','Galata','Amphitheatre','Parthenon','Cathedrale'),(istanbul,galata,rome,athens,paris)):
    q.begin(name)
    fn()
    q.finish(name)

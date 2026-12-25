"""Townhouse, dyer's workshop and double-roofed warehouse in metres."""
import mahalle as m
from mahalle import q,b,l,Surface,pi,cos,sin
def toit(x,y,z,w,d,h):
    # Tiled gables with a continuous ridge, overhanging eaves and wooden trusses.
    for s in (-1,1):
        m.plane([(x-s*w,y,z+s*d),(x-s*w,y+h,z),(x+s*w,y+h,z),(x+s*w,y,z+s*d)],w*.76,d*.37)
        b(0,x,y-.08,z+s*d,2*w,.16,.13)
        for j in range(10):
            t=(j+.5)/10
            b(1,x+s*(w-.12),y+t*h-.065,z+(1-t)*d,.17,.19,d*.12)
            b(1,x+s*(w-.12),y+t*h-.065,z-(1-t)*d,.17,.19,d*.12)
            b(11,x+s*(w-.25),y+t*h-.05,z,.12,h*.111,(1-t)*d*1.98)
        b(0,x+s*(w-.16),y+h*.49,z,.13,h,.13)
    for j in range(18):
        b(9,x-w+(j+.5)*w/9,y+h,z,w/9-.008,.151,.21)
for n,name in enumerate(('Mercier','Teinturerie','Entrepot')):
    q.begin(name)
    m.surface=Surface()
    h=[6.34,4.12,4.8][n]
    b(12,0,.13,0,5.63,.32,5.56)
    b(11,0,1.34,0,4.45,2.4,4.44)
    b([3,18,12][n],0,(h+2.4)*.5,0,5.02,h-2.4,4.94)
    for k in range(4):
        a=k*pi/2
        def t(c,x,y,z,w,H,d):b(c,x*cos(a)-z*sin(a),y,x*sin(a)+z*cos(a),w,H,d,a)
        for j in range(7):
            for i in range(6):
                t([11,12,11,3][(j*3+i)%4],(i-2.5)*.732,.424+j*.306,2.238,.712,.285,.06)
        for u in (-2.38,-1.23,0,1.23,2.38):
            t(0,u,(h+2.37)*.5,2.5,.104,h-2.37,.13)
            for i in range(3):t(1,u*.9,2.04+i*.12,2.28+i*.115,.15,.13,.23)
        for y in (2.38,2.54,h-.11):t(0,0,y,2.5,5.18,.114,.154)
        for j in range(2 if n==0 else 1):
            y=3.31+j*1.9
            for x in (-1.8,-.6,.6,1.8):
                t(0,x,y,2.544,.776,1.11,.1)
                t(10,x,y,2.609,.62,.94,.037)
                for dx in (-.17,0,.17):t(1,x+dx,y,2.64,.037,.97,.04)
                for dy in (-.29,.18,.38):t(1,x,y+dy,2.64,.64,.038,.045)
                t(3,x,y-.57,2.65,.88,.12,.27)
                if (int(x*5)+k+j)%3==0:
                    t(5,x+.38,y,2.74,.095,1.03,.31)
            if j:t(0,0,4.33,2.51,5.1,.17,.17)
        t(0,0,1.23,2.3,1.55,2.05,.17)
        for i in range(8):t(1,(i-3.5)*.166,1.2,2.407,.154,1.88,.07)
        for y in (.62,1.66):t(10,0,y,2.47,1.35,.098,.053)
        if k%2==0:
            for i in range(12):
                x=(i-5.5)*.351
                t([4,5,9][n] if i%2 else 15,x,2.2,2.59,.357,.08,.91)
                t([4,5,9][n] if i%2 else 15,x,2.09,3,.358,.21,.067)
            for s in (-1,1):t(1,s*2,.99,2.95,.104,2.07,.104)
    if n==2:
        for s in (-1,1):toit(0,h,1.41*s,2.88,1.41,1.01)
    else:toit(0,h,0,2.9,2.86,1.34)
    for x in ([-1.42,1.42] if n==1 else [-1.52]):
        b(11,x,h+.95,-1.55,.52,2.06,.53)
        b(3,x,h+1.93,-1.55,.66,.23,.69)
        for z in (-1.71,-1.39):l(9,x,h+2,z,[(0,.13),(.36,.097),(.41,.14)],10)
    m.finish(name,True)
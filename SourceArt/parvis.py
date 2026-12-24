"""Town hall forecourt, paving, fountain and gatehouses. Dimensions in metres."""
import quartier as q
from math import sin, cos, tau, pi
from random import Random

r=Random(72)
B,F,L=q.box,q.face,q.lathe
def arch(x,z):
    for i in range(13):
        a,b=i*pi/13+.006,(i+1)*pi/13-.006
        for d in (-.14,.14):
            pts=[(x+cos(t)*s,1.63+sin(t)*s,z+d) for t,s in ((a,.67),(a,.92),(b,.92),(b,.67))]
            F(11 if i%2 else 3,*pts)
        for s in (.67,.92):
            F(1,*[(x+cos(t)*s,1.63+sin(t)*s,z+d) for t,d in ((a,-.14),(a,.14),(b,.14),(b,-.14))])
    for u in (-.805,.805):
        L(11,x+u,-.28,z,[(0,.18),(.45,.17),(.5,.105),(1.72,.1),(1.81,.16),(1.91,.16)],10)
        B(3,x+u,1.62,z,.33,.13,.34)
    for i in range(11):
        u=(i-5)*.177
        h=2.58-(.42*(u/.95)**2)
        B(5 if i%2 else 4,x+u,(h+2.67)/2,z,.177,2.67-h,.2)
    B(0,x,2.605,z,1.97,.115,.75)
    for i in range(3):
        B(9,x,2.7+.084*i,z,2.03-.13*i,.087,.94-.15*i)
    for u in (-.76,0,.76):
        L(2,x+u,2.92,z,[(0,.052),(.11,.076),(.24,.006)],8)

def build():
    q.begin('Parvis')
    for i in range(-13,14):
        for j in range(11):
            x=i*.474+.237*(j%2)
            z=2.93+j*.345
            if abs(x)>5.6 and j>6 or abs(x)<3 and j<2: continue
            B(11 if r.random()<.93 else 1,x,-.095+r.uniform(0,.026),z,.46,.25,.334)
    for side in (-1,1):
        for j in range(2):
            arch(side*(2.78+1.62*j),5.08)
        for j in range(12):
            for h in range(4):
                B(11 if r.random()<.85 else 3,side*6.82,h*.24-.19,-4.88+j*.79+.16*(h%2),.38,.232,.778)
        for z in (-5.1,-1.9,1.3,4.52):
            B(11,side*6.82,.38,z,.64,1.56,.64)
            B(3,side*6.82,1.19,z,.75,.16,.75)
            B(9,side*6.82,1.33,z,.63,.14,.63)
        for x,z in [(5.48,5.02),(1.78,5.12)]:
            x*=side
            L(0,x,0,z,[(0,.115),(3.82,.068)],10)
            L(2,x,3.8,z,[(0,.09),(.12,.15),(.39,.012)])
            for j in range(9):
                def pt(k,y):
                    return (x+side*k*.118,y-.018*k+.036*cos(.98*k),z+.11*sin(k*.95))
                F(2 if j in (0,8) else 5,pt(j,3.72),pt(j+1,3.72),pt(j+1,3.07),pt(j,3.07))
        for i in range(7):
            x=side*r.uniform(4.5,6.1)
            z=r.uniform(5.35,6.1)
            L(r.choice((9,1,5)),x,0,z,[(0,.12),(.25,.195),(.46,.19),(.58,.095),(.64,.12),(.66,.09),(.54,.075)])
    q.finish("Parvis")

if __name__=="__main__":
    build()
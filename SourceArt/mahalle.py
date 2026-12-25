"""Istanbul. One textured mesh per house type, with a second material for the roof."""
from math import sin,cos,pi
from pathlib import Path
from random import Random
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
import quartier as q
from quartier import box as b, lathe as l
from terrain import Surface,png
q.ROOT=Path(__file__).parent/'Mahalle'
q.ROOT.mkdir(exist_ok=True)
q.COLORS += [(154,144,131),(192,198,181),(62,52,43),(248,233,200),(80,114,118),(63,88,103),(92,112,81)]
rng=Random(1473)

def material(name,tiles):
    # Rounded limestone setts or fired tiles with recessed joints.
    tex=Image.new('RGB',(512,512),(84,59,46) if tiles else (90,83,73))
    draw=ImageDraw.Draw(tex)
    dy,dx=(32,32) if tiles else (24,48)
    if not tiles:dy=32
    for j in range(0,512,dy):
        for i in range(-dx,512,dx):
            x=i+(dx//2 if (j//dy)%2 and not tiles else 0)
            h=rng.randint(-22,19)
            c=(161,81,48) if tiles else rng.choice([(164,148,125),(153,139,122),(151,141,132),(148,132,110)])
            draw.rounded_rectangle((x+1,j+1,x+dx-1,j+dy-1),3 if tiles else 6,
                fill=tuple(t+h for t in c),outline=tuple(t+h-17 for t in c),width=2)
            if tiles:
                draw.line((x+5,j+4,x+5,j+29),fill=(196+h,114+h,76+h),width=4)
                draw.line((x+29,j+3,x+29,j+29),fill=(102+h,48+h,25+h),width=4)
    rand=np.random.default_rng(42)
    a=np.asarray(tex,float)+rand.normal(0,8,(512,512,1))
    for k in [12,42,128]:
        v=Image.fromarray(np.uint8(rand.uniform(0,255,(k,k)))).resize((512,512),Image.Resampling.BICUBIC)
        a+=(np.asarray(v,float)[:,:,None]-128)*.09
    h=np.asarray(tex.convert('L').filter(ImageFilter.GaussianBlur(1.6)),float)
    gy,gx=np.gradient(h)
    v=np.stack([-gx,gy,np.full_like(gx,26)],axis=2)
    normals=np.uint8(127.5+127.5*v/np.linalg.norm(v,axis=2,keepdims=True))
    return q.model.material(name,.82,png(512,512,np.uint8(a.clip(0,255)).tobytes()),png(512,512,normals.tobytes()))

def finish(name,tiles):
    q.model.add(surface,material(name+'_Patine',tiles))
    q.finish(name)

def plane(points,w,h):
    ids=[surface.point(*p,u,v) for p,(u,v) in zip(points,[(0,0),(0,h),(w,h),(w,0)])]
    surface.cell(*ids)

for size,name in [] if __name__!='__main__' else [(11,'Dallage'),(9,'Place'),(2,'Passage')]:
    q.begin(name)
    surface=Surface()
    r=1.5*size
    plane([(-r,.023,-r),(-r,.023,r),(r,.023,r),(r,.023,-r)],size*.7,size*.7)
    for i in range(size*3):
        for s in (-1,1):
            o=i+.5-r
            b(12,o,.025,s*(r-.11),.985,.044,.21)
            b(12,s*(r-.11),.025,o,.21,.044,.985)
    finish(name,False)

def hip(x,y,z,r,h):
    for i in range(4):
        a=i*pi/2
        def p(u,v,t):
            return x+cos(a)*u-sin(a)*t,y+v,z+sin(a)*u+cos(a)*t
        plane([p(-r,0,r),p(-.18,h,.18),p(.18,h,.18),p(r,0,r)],r*.86,.78)
        for j in range(12):
            t=j/12
            b(9,*p(r*(1-t)+.18*t,t*h,r*(1-t)+.18*t),.23,.155,.23)
    b(9,x,y+h,z,.44,.12,.44)
    b(0,x,y-.065,z,r*2,.15,r*2)

def house(i):
    wall=[3,9,15,16,21,26,18,17][i]
    height=[4.95,4.35,5.75,4.99,3.98,6.45,4.62,5.42][i]
    b(12,0,.142,0,5.78,.26,5.78)
    b(11,0,1.27,0,4.54,2.24,4.54)
    b(wall,0,(height+2.25)*.5,0,5.04,height-2.25,5.04)
    for k in range(4):
        a=k*pi/2
        def trim(c,u,y,t,w,h,d):
            b(c,u*cos(a)-t*sin(a),y,u*sin(a)+t*cos(a),w,h,d,a)
        for j in range(6):
            for m in range(5):
                trim(rng.choice([11,12,11,3]),(m-2)*.89,.44+j*.32,2.272,.87,.30,.055)
        for v in [.33,2.22,2.42,height-.24,height-.11]:
            trim(0,0,v,2.51 if v>=2.2 else 2.31,5.16 if v>=2.2 else 4.7,.105,.15)
        for x in (-2.38,-1.23,1.23,2.38):
            trim(0,x,(height+2.25)*.5,2.546,.11,height-2.25,.12)
            for m in range(4):
                trim(1,x*.9,1.86+m*.095,2.31+m*.066,.13,.115,.22)
        for x in [-1.77,-.54,.54,1.77]:
            h=(height-2.45)*.68
            y=2.76+h*.5
            trim(0,x,y,2.54,.85,h+.15,.14)
            trim(17,x,y,2.621,.71,h,.028)
            for off in (-.19,0,.19):trim(1,x+off,y,2.66,.034,h,.04)
            for j in range(4):trim(1,x,y-h/2+h*j/4,2.66,.72,.034,.04)
            trim(3,x,y-h/2-.055,2.65,.91,.095,.23)
            if k%2==0:
                trim(1,x,2.81,2.73,.79,.19,.25)
                for j in range(4):trim(rng.choice([8,18,18,4]),x-.29+j*.18,2.96,2.72,.16,rng.uniform(.09,.24),.22)
        trim(0,0,1.14,2.33,1.26,1.8,.14)
        for j in range(6): trim(1,(j-2.5)*.177,1.1,2.42,.161,1.66,.09)
        for j in (.61,1.57): trim(10,0,j,2.48,1.11,.086,.055)
        trim(2,.31,1.07,2.5,.1,.13,.08)
        for s in (-1,1):
            trim(0,s*1.52,1.3,2.37,1.15,1.2,.09)
            trim(17,s*1.52,1.3,2.425,.96,1,.04)
            for j in range(-2,3):trim(1,s*1.52+j*.184,1.3,2.46,.052,1,.04)
        if k%2==0:
            for j in range(12):
                trim([4,5,8,7][i%4] if j%2 else 15,(j-5.5)*.37,2.07,2.62,.37,.09,.81)
                trim([4,5,8,7][i%4] if j%2 else 15,(j-5.5)*.37,1.98,3,.37,.19,.06)
            for s in (-1,1):
                trim(0,s*2.08,1.14,2.87,.083,1.79,.083)
                trim(1,s*1.52,.68,2.69,1.11,.79,.54)
                for j in range(6):
                    trim(rng.choice([7,6,8]),s*1.52+(j-2.5)*.157,1.13,2.7,.13,.13,.31)
    if i<4:hip(0,height,0,2.89,1.04+i*.12)
    elif i%2:
        hip(0,height,0,2.89,1.66)
        for s in (-1,1):
            b(1,0,2.61,2.83*s,3.49,.18,.67)
            b(0,0,3.29,3.1*s,3.49,.13,.09)
            for k in range(-7,8):b(1,.23*k,2.98,3.1*s,.071,.68,.069)
    else:
        hip(0,height,0,2.89,.29)
        for s in (-1,1):
            for k in range(13):
                b(11,s*2.65,height+.31,.42*(k-6),.2,.62,.34)
                b(11,.42*(k-6),height+.31,s*2.65,.34,.62,.2)
    for y,r,c in [(height+.78,.4,12),(height+1.62,.52,3),(height+1.8,.37,9)]:
        b(c,-1.34,y,-.92,r,1.62 if r==.4 else .18,r)
    for s in (-1,1):
        l(9,s*2.37,.27,2.35,[(0,.15),(.39,.27),(.51,.18),(.63,.12),(.69,.16)],10)

if __name__=='__main__':
    for i,name in enumerate(('Konak','Han','Yali','Lokanta')):
        q.begin(name)
        surface=Surface()
        house(i)
        finish(name,True)
    q.begin('Cesme')
    l(12,0,0,0,[(0,1.33),(.16,1.33),(.18,1.12),(.56,1.12),(.64,1.19),(.69,1.19),(.69,.99)],12)
    l(16,0,.62,0,[(0,1.05),(.01,.001)],24)
    l(3,0,.62,0,[(0,.31),(.6,.22),(.63,.57),(.78,.61),(.81,.17),(1.2,.13),(1.23,.32),(1.35,.27),(1.4,.01)])
    l(2,0,2,0,[(0,.09),(.22,.012)])
    q.finish('Cesme')

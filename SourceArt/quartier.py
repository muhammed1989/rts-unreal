"""Source des ajouts U2. Entrée : dossier SourceArt U1. Sortie : à côté du script."""
from pathlib import Path
from math import sin, cos, tau, sqrt
from random import Random
import io
import sys
import json
import struct
import numpy as np
from PIL import Image, ImageFilter
from terrain import Coast, Surface, png

ROOT = Path(__file__).parent
RAND = Random(1071)
# Chêne, frêne, laiton, toile écrue, garance, turquoise, fruits et céramique
COLORS = [(76,44,30),(137,86,47),(206,149,67),(232,209,161),(153,46,29),(25,91,92),
          (207,56,22),(242,146,25),(109,131,45),(160,86,51),(56,48,38),(190,162,122)]


def begin(name, source=None):
    global model, surface
    model = Coast()
    surface = Surface()
    if source:
        buf = (source/(name+'.glb')).read_bytes()
        n = struct.unpack_from('<I',buf,12)[0]
        model.doc = json.loads(buf[20:20+n])
        model.parts = model.doc['meshes'][0]['primitives']
        model.binary = bytearray(buf[n+28:])
        assert not any('normalTexture' in mat for mat in model.doc['materials']), 'Utiliser les sources U1'
        for mat in model.doc['materials']:
            kind = mat['name'].split('_')[-1]
            strength = {'Brick':2.8,'Paving':2.3,'Timber':1.65,'Stone':4.3,'Slate':3.1,
                        'Tile':3.2,'Lead':1.25,'Copper':1.1}.get(kind)
            if not strength:
                continue
            pbr = mat['pbrMetallicRoughness']
            img = model.doc['textures'][pbr['baseColorTexture']['index']]['source']
            view = model.doc['bufferViews'][model.doc['images'][img]['bufferView']]
            offset = view.get('byteOffset',0)
            pix = Image.open(io.BytesIO(model.binary[offset:offset+view['byteLength']])).convert('L')
            gray = np.asarray(pix.filter(ImageFilter.GaussianBlur(1.05)),float)/255
            h = gray + .25*np.asarray(pix,float)/255
            dy,dx = np.gradient(h)
            vec = np.stack([-strength*dx,strength*dy,np.ones_like(h)],axis=2)
            norm = np.uint8(127.5 + 127.5*vec/np.linalg.norm(vec,axis=2,keepdims=True))
            mat['normalTexture'] = model.tex(name+'_'+kind+'_Relief',png(*pix.size,norm.tobytes()))
            if kind in ('Lead','Copper'):
                pbr.update(roughnessFactor=.48,metallicFactor=.55)
            if kind=='Stone':
                pbr['baseColorFactor']=[.56,.57,.59,1.]
    model.doc['meshes'][0]['name']=name
    model.doc['nodes'][0]['name']=name


def finish(name):
    if surface.indices:
        raw = bytearray()
        for y in range(256):
            for x in range(64*len(COLORS)):
                i = x//64
                weave = sin(y*2.7)*.026+sin(x*2.3)*.035
                grain = .077*sin(x*.93+sin(y*.074))+.065*sin(x*.533+y*.031) if i<2 else weave
                light = RAND.uniform(.89,1.08)+grain+.055*sin(y*.147+x*.052)
                raw.extend(min(255,int(c*light)) for c in COLORS[i])
        model.add(surface,model.material(name+'_Ornement',.68,png(64*len(COLORS),256,raw)))
    (ROOT/(name+'.glb')).write_bytes(model.bytes())


def face(color, *pts):
    v = RAND.uniform(.02,.17)
    ids = [surface.point(*p,(color+u)/len(COLORS),v+t)
           for p,(u,t) in zip(pts,((.13,.77),(.87,.77),(.87,0),(.13,0)))]
    surface.cell(*ids)


def box(c,x,y,z,w,h,d,a=0):
    p=[(x+u*cos(a)-v*sin(a),y+b,z+u*sin(a)+v*cos(a))
       for b in (-h/2,h/2) for u,v in ((-w/2,-d/2),(-w/2,d/2),(w/2,d/2),(w/2,-d/2))]
    for i in range(4):
        j=(i+1)%4
        face(c,p[i],p[j],p[j+4],p[i+4])
    face(c,*p[4:])
    face(c,*reversed(p[:4]))


def lathe(c,x,y,z,profile,n=12):
    rings=[]
    for h,r in profile:
        rings.append([(x+r*cos(tau*i/n),y+h,z+r*sin(tau*i/n)) for i in range(n)])
    for lo,hi in zip(rings,rings[1:]):
        for i in range(n):
            face(c,lo[i],lo[i-1],hi[i-1],hi[i])


def fortress():
    for x,z,top,r,y in [(-7.001,2.09,11.392,1.92,9.88),(2.679,6.85,11.392,1.92,9.88),
                         (-2.555,-7.055,12.27,1.77,10.88),(7.206,-2.255,12.27,1.77,10.88),
                         (3.876,-1.434,16.205,1.53,15)]:
        lathe(2,x,top-.24,z,[(0,.16),(.27,.18),(.37,.078),(.51,.15),(.66,.09),(1.2,.009)])
        for dy,c in [(-.56,0),(-.38,11),(-.22,9)]:
            lathe(c,x,y+dy,z,[(0,r+.01),(.052,r+.16),(.133,r+.16),(.154,r+.03)],32)
        for i in range(24):
            a=tau*i/24
            for b,d,w in [(.73,.18,.21),(.905,.115,.15)]:
                box(11 if i%4 else 9,x+(r+.045)*cos(a),y-b,z+(r+.045)*sin(a),d*2,.21,w,a)
        if top<14:
            for yy in (1.55,1.84,4.11,4.38):
                lathe(9,x,yy,z,[(0,r+.016),(.025,r+.088),(.16,r+.088),(.19,r+.04)],32)


def bazaar():
    # Deux pans en chaînette et lambrequin festonné.
    for x in (-1.71,1.71):
        for z in (-.96,.96):
            box(0,x,1.18,z,.094,2.36,.096)
            for y in (.22,2.08,2.19,2.32):
                lathe(2,x,y,z,[(0,.086),(.045,.086)],8)
        box(0,x,2.52,0,.104,.98,.12)
        lathe(2,x,2.96,0,[(0,.08),(.09,.13),(.23,.009)])
    for z in (-.96,.96,0):
        box(1,0,2.91 if z==0 else 2.22,z,3.8,.084,.085)
    for i in range(32):
        x0=-1.87+i*3.74/32
        x1=x0+3.74/32
        def awning(x,t):
            z=t/6
            return (x,2.98-.74*abs(z)-.16*sin(abs(z)*3.14)+.041*sin(x*13.44)-.11*(1-(x/1.87)**2),z*1.14)
        c=3 if i//4%2 else 4
        for j in range(-6,6):
            face(c,awning(x0,j+1),awning(x1,j+1),awning(x1,j),awning(x0,j))
        for end in (-6,6):
            def flap(x,h):
                a,b,d=awning(x,end)
                return (a,b-h-.092*abs(sin((x+1.87)*tau*4/3.74)),d+.04*h)
            face(c,flap(x0,.19),flap(x1,.19),awning(x1,end),awning(x0,end))
            face(2,flap(x0,.222),flap(x1,.222),flap(x1,.19),flap(x0,.19))
    for x in (-1.36,-.37,.37,1.36):
        for z in (.19,.85):
            box(0,x,.41,z,.11,.82,.11)
    for j in range(5):
        box(1,0,.81,.11+.2*j,3.12,.08,.19)
    for j in range(4):
        box(1,0,.18+.167*j,.93,2.92,.148,.08)
    for i,x in enumerate((-1.12,-.38,.38,1.12)):
        for y,r in ((.85,.244),(.94,.33),(1,.33)):
            lathe(1,x,y,.61,[(0,r),(.063,r+.016)],14)
        for j in range(29):
            a=j*2.4
            r=.052*sqrt(j)
            lathe([7,6,8,7][i],x+cos(a)*r,1.133-r*.4,.61+sin(a)*r,
                  [(-.066,.022),(-.022,.066),(.035,.06),(.067,.009)],6)
    for i,(x,z) in enumerate([(-1.91,.73),(-2.01,.26),(1.68,1.34),(2.14,1.01),(1.37,1.52)]):
        h=RAND.uniform(.54,.91)
        lathe(5 if i==0 else 9,x,0,z,[(0,.124),(.34*h,.235),(.62*h,.226),(.85*h,.098),
              (.97*h,.094),(h,.129),(h+.045,.124),(h+.044,.077),(.7*h,.076)])
        lathe(3,x,.62*h,z,[(0,.23),(.047,.199)])
        lathe(10,x,.7*h,z,[(0,.081),(.004,.001)])


if __name__=='__main__':
    source=Path(sys.argv[1])
    for name in ('Keep','Hall','House','Barracks'):
        begin(name,source)
        if name=='Keep':
            fortress()
        finish(name)
    begin('Bazaar')
    bazaar()
    finish('Bazaar')

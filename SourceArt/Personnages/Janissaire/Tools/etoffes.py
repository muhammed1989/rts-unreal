"""Tuiles originales pour le tissage, les galons et les cuirs."""
from PIL import Image, ImageDraw
import numpy as np
from math import sin, cos, pi
from anatomie import ART

def weave():
    rng = np.random.default_rng(34)
    for name,base,thread in [
        ('Grenat','#821d2a',None), ('Petrole','#103e46','#986f3b'),
        ('Galon','#671523','#edba64'), ('Feutre','#f4e3bf',None),
        ('Safran','#c18325',None), ('Cuir','#68352a',None),
        ('Acier','#59606b',None), ('Lin','#3e3332',None)]:
        tile = Image.new('RGB',(512,512),base)
        pen=ImageDraw.Draw(tile)
        if thread:
            def stroke(xy,w=4):
                pen.line(xy,fill=thread,width=w,joint='curve')
            def leaf(a,b,r):
                x,y=a
                u,v=b
                L=np.hypot(u-x,v-y)
                stroke([(x+(u-x)*q+(v-y)*r/L*sin(pi*q)*s,
                         y+(v-y)*q-(u-x)*r/L*sin(pi*q)*s)
                        for s in (-1,1) for q in np.linspace((1-s)/2,(1+s)/2,21)],5)
            if name=='Galon':
                for y,w in [(12,15),(36,5),(476,5),(500,15)]:
                    stroke([(0,y),(512,y)],w)
                for k in (-1,1):
                    stroke([(x,256+k*169*cos(x*pi/256)) for x in range(513)],9)
                    for x in (0,256,512):
                        leaf((x,256),(x+91*k,256),28)
                        leaf((x,256),(x,256+124*k),30)
                        pen.ellipse((x-14,242,x+14,270),fill=thread)
            else:
                for x,y in [(256,256),(0,0),(512,0),(0,512),(512,512)]:
                    for k in (-1,1):
                        stroke([(x+k*134*(1-cos(t)),y-256*t/pi)
                                for t in np.linspace(0,pi,80)])
                        leaf((x,y),(x+46*k,y-101),14)
                        leaf((x+12*k,y-53),(x+113*k,y-102),16)
                        leaf((x+29*k,y-62),(x+84*k,y-13),15)
                        stroke([(x+k*(90+(84-10*t)*cos(t)),y+80+(84-10*t)*sin(t))
                                for t in np.linspace(0,6,100)])
                    leaf((x,y),(x,y-144),18)
                    pen.ellipse((x-10,y-10,x+10,y+10),fill=thread)
        y,x=np.indices((512,512))
        tone = rng.normal(1,.057,(512,512))+.055*np.sin(x*pi/2)*np.cos(y*pi/2)
        for n,d in ((8,.065),(32,.038),(128,.033)):
            # Interpolation périodique
            a=rng.normal(0,d,(n,n))
            i,j=x*n//512,y*n//512
            u,v=x*n/512-i,y*n/512-j
            tone += (1-v)*((1-u)*a[j,i]+u*a[j,(i+1)%n])+v*((1-u)*a[(j+1)%n,i]+u*a[(j+1)%n,(i+1)%n])
        data=np.asarray(tile)*tone[:,:,None]
        Image.fromarray(np.clip(data,0,255).astype('uint8')).save(ART/(name+'.png'))


    # Carnation en coordonnées frontales de la tête
    y,x=np.indices((768,512))
    x=abs(x/256-1)
    h=9.5-y/256
    def patch(x0,h0,w,d):
        return np.exp(-((x-x0)/w)**2-((h-h0)/d)**2)
    eyes=patch(.315,8.235,.198,.124)
    brow=patch(.286,8.37,.234,.18)
    beard=1/(1+np.exp((h-7.38-.63*x*x)*22))
    beard+=.56*patch(.51,7.58,.22,.21)
    beard*=np.clip((.945-x)*5,0,1)
    nose=patch(.126,7.86,.094,.116)
    lip=patch(0,7.51,.227,.075)
    cheeks=patch(.435,7.977,.21,.157)
    tone=1-.33*eyes-.17*brow-.23*beard-.2*nose+.08*cheeks-.14*lip
    tone+=rng.normal(0,.039+.065*beard,tone.shape)
    pixels=np.stack([181*tone-13*beard,117*tone-27*lip-8*cheeks,81*tone-10*lip],axis=-1)
    Image.fromarray(np.clip(pixels,0,255).astype('uint8')).save(ART/'Visage.png')

if __name__ == '__main__':
    weave()

"""Source d'art des pilotes. Python 3 + NumPy + Pillow, sans téléchargement."""
from pathlib import Path
import numpy as np
from PIL import Image

dest = Path(__file__).resolve().parents[1] / 'SourceArt' / 'Relief45'
dest.mkdir(exist_ok=True)
rng = np.random.default_rng(451453)
size = 1024
v,u = np.mgrid[:size,:size]/size

def bruit(nx, ny=None, x=u, y=v):
    ny = ny or nx
    tab = rng.standard_normal((ny, nx))
    X,Y = (x%1)*nx,(y%1)*ny
    i,j = X.astype(int),Y.astype(int)
    a,b = X-i,Y-j
    a,b = a*a*(3-2*a),b*b*(3-2*b)
    return ((1-a)*tab[j,i]+a*tab[j,(i+1)%nx])*(1-b)+b*((1-a)*tab[(j+1)%ny,i]+a*tab[(j+1)%ny,(i+1)%nx])

def ecrire(nom, h, pigment, rugosite, force):
    def save(suffix, val):
        Image.fromarray(np.uint8(np.clip(val*255+.5,0,255))).save(dest/(nom+suffix+'.png'))
    dx,dy = [(np.roll(h,1,k)-np.roll(h,-1,k))*force for k in (1,0)]
    normales = np.stack((dx,dy,np.ones_like(h)),axis=2)
    save('_N',.5+.5*normales/np.linalg.norm(normales,axis=2,keepdims=True))
    save('_D',pigment)
    save('_R',rugosite)

def sol():
    bandes = bruit(8)
    sable = bruit(65)
    grain = bruit(461)
    graviers = np.zeros_like(u)
    for x,y,r in rng.integers((0,0,2),(size,size,10),(2700,3)):
        d = np.arange(-r,r+1)
        ix = np.ix_((d+y)%size,(d+x)%size)
        galet = 1-((d[:,None]*rng.uniform(1,1.9))**2+d**2)/r**2
        graviers[ix] = np.maximum(graviers[ix],np.sqrt(np.clip(galet,0,1))*r/11)
    h = grain*.039+bruit(190)*.082+sable*.144+graviers*.7
    lum = .64+.054*bandes+.043*sable+.064*grain+.15*graviers+.05*bruit(168)
    ecrire('Limon',h,np.stack((lum+.017*sable,lum,lum-.028*bandes),2),.83+.064*grain-.13*graviers,1.22)

def roche():
    t = v+.023*bruit(3)+.008*bruit(12)+.001*bruit(51)
    veine = bruit(7,39,u,t)
    strate = bruit(14,150,u,t)
    brisure = np.maximum(0,1-np.abs(bruit(14,5,u+.009*strate,t))/.12)
    pores = bruit(435)
    joint = np.maximum(0,1-np.abs(veine+.086*strate)/.18)
    h = .46*veine+.09*strate+.07*bruit(140)+.034*pores-.34*joint-.15*brisure
    lum = .65+.072*veine+.046*strate-.135*joint-.12*brisure+.046*pores+.042*bruit(31)
    ecrire('Strates',h,np.stack((lum,lum-.029*veine,lum-.062*veine),2),.79-.09*veine+.04*pores,1.06)

def sculpter(nom, contour, niveaux, inclinaison, devers):
    # Une coupe polygonale, des retraits entre les bancs et des lèvres de rupture.
    points, uv, faces = [], [], []
    n = len(contour)*6
    profil = []
    for i,(x,y) in enumerate(contour):
        a,b = contour[(i+1)%len(contour)]
        for t in np.arange(6)/6:
            profil.append((x+(a-x)*t,y+(b-y)*t,rng.uniform(-.041,.041),rng.uniform(-.065,.065)))
    couches = []
    for i,(z,r) in enumerate(niveaux):
        if i:
            z0,r0 = niveaux[i-1]
            for t in np.arange(1,max(1,int((z-z0)*39)))/max(1,int((z-z0)*39)):
                couches.append((z0+(z-z0)*t,r0+(r-r0)*t))
        couches.append((z,r))
    for j,(z,r) in enumerate(couches):
        for i,(x,y,faille,ecart) in enumerate(profil):
            a = 2*np.pi*i/n
            delta = (.031*np.sin(9*a+3*z)+.039*np.sin(3*a+6*z)+faille+rng.normal(0,.011))
            radius = r*(1+delta)
            h = z+r*(inclinaison*x+devers*y+.023*np.sin(4*a+z)+.21*ecart)
            points.append((x*radius+.14*z,y*radius-.07*z,h))
            uv.append((i/n,z))
            if j:
                p=(j-1)*n+i
                q=(j-1)*n+(i+1)%n
                faces.extend([(p,q,p+n),(p+n,q,q+n)])
    for top in [0,1]:
        k=len(points)
        points.append((.14*top,-.07*top,1.016 if top else -.022))
        uv.append((.5,.5))
        start=top*(len(couches)-1)*n
        for i in range(n):
            a,b = start+i,start+(i+1)%n
            faces.append((a,b,k) if top else (b,a,k))
    # OBJ Z haut. Projection plane au sommet, raccord de texture à la couture.
    with (dest/(nom+'.obj')).open('w',encoding='ascii') as f:
        f.write('o '+nom+'\n')
        for x,y,z in points:
            f.write('v %.4f %.4f %.4f\n'%(x*125,y*106,z*300))
        for a,b in uv:
            f.write('vt %.5f %.5f\n'%(a,b))
        for j in range(len(couches)):
            f.write('vt 1 %.5f\n'%couches[j][0])
        base=len(uv)+len(couches)
        for x,y,z in points:
            f.write('vt %.5f %.5f\n'%(.5+x*.43,.5+y*.43))
        for ids in faces:
            cap=ids[2]>=len(points)-2
            seam=not cap and min(i%n for i in ids)==0 and max(i%n for i in ids)==n-1
            def tex(i):
                if cap:return base+i
                if seam and i%n==0:return len(uv)+i//n
                return i
            f.write('f '+' '.join('%d/%d'%(i+1,tex(i)+1) for i in ids)+'\n')

sculpter('Corniche',[(-1,-.38),(-.74,-.86),(.08,-1),(.26,-.77),(.86,-.83),(1,.22),(.47,.8),(-.69,.99),(-.95,.49)],
 [(0,1.09),(.22,.96),(.29,.83),(.31,.97),(.58,.93),(.64,.77),(.66,.88),(.86,.85),(.96,.72),(1,.54)],-.062,.039)
sculpter('Aiguille',[(-1,-.32),(-.6,-.83),(.27,-.94),(.88,-.39),(1,.42),(-.11,.96),(-.84,.49)],
 [(0,1.17),(.17,.91),(.28,.99),(.58,.78),(.78,.68),(.84,.47),(.87,.56),(.98,.34),(1,.16)],.093,-.061)
sculpter('Banc',[(-1,-.48),(-.47,-1),(.66,-.81),(1,-.47),(.94,.44),(.13,1),(-.78,.76)],
 [(0,1),(.26,1.06),(.47,.87),(.58,1),(.78,.97),(.94,.81),(1,.42)],.102,.074)
sol()
roche()

from atelier import *
from roles import *
from visage import anatomy,bork
import random, mathutils
from functools import lru_cache

for name,col in dict(Bleu='1a4f9c',Azur='3479b7',Nuit='162946',Argent='bac8d1',
                     Sombre='222734',Ocre='d49124',Ambre='a34e1f',Brique='813432',
                     Turc='0b7776',Sapin='204438',Miel='deaf64',Gris='6f7072',
                     Cendre='514547',Craie='ded3bb',Paille='ad7934',Rubis='a72831',
                     Blond='97612f',Alezan='753b26',Bai='4a2a22',Ardoise='353943',
                     Brume='989080',Bronze='ac7141',Poivre='544c48',Violet='512c4e').items():
    material(name,col,.64 if name in ('Argent','Bronze','Ardoise') else 0,.38 if name in ('Argent','Bronze','Ardoise') else .7)
palette={'OT':('Grenat','Turc','Petrole','Laiton'),'FR':('Bleu','Feutre','Nuit','Or'),'GE':('Ocre','Sombre','Ardoise','Argent')}

def tube(m,a,b,r,c,n=10):
    m.pipe([a,b],r,c,n)

def ring(m,z,rx,ry,h,c,y=0,x=0,n=28):
    m.loft([(x,y,z,rx,ry),(x,y,z+h,rx,ry)],c,n,cap=False)

def solid(m,points,d,c):
    start=len(m.v)
    for k in (-1,1):
        m.v.extend([(x,y+k*d/2,z) for x,y,z in points])
    l=len(points)
    ids=list(range(start,start+l))
    m.face(ids,c)
    m.face([i+l for i in reversed(ids)],c)
    for a,b in zip(ids,ids[1:]+ids[:1]):
        m.face([a,a+l,b+l,b],c)

def mark(m,c,x,y,z,s,col):
    # Emblèmes du Seuil, tulipe, étoile à quatre rais, double chevron
    if c=='OT':
        parts=[[(-.84,.69),(-.32,.34),(0,1),(.32,.34),(.84,.69),(.46,-.25),(0,-.52),(-.46,-.25)],
               [(-.09,-.25),(.09,-.25),(.09,-1),(-.09,-1)]]
    elif c=='FR':
        parts=[[(0,1),(.25,.25),(.88,0),(.25,-.25),(0,-1),(-.25,-.25),(-.88,0),(-.25,.25)]]
    else:
        parts=[[(-.87,h), (0,h+.57),(.87,h),(.87,h-.37),(0,h+.15),(-.87,h-.37)] for h in (.28,-.45)]
    for p in parts: solid(m,[(x+u*s,y,z+v*s) for u,v in reversed(p)],.006,col)

@lru_cache(None)
def head_template(stache):
    m=Piece('Tete')
    anatomy(m,stache)
    return m

def face(m,a):
    h=head_template(a.stache)
    w=.947+.026*(a.seed%5)
    length=.93+.025*((a.seed//2)%6)
    for x,y,z in h.v:
        m.v.append((x*w*(1+a.jaw*max(0,1.59-z)),y,1.61+(z-1.61)*length))
    m.faces+=h.faces
    m.uv+=h.uv
    m.mats.extend(a.hair if x=='Cheveux' else 'Peau' if a.female and x=='Visage' else x for x in h.mats)
    if a.beard:
        z=1.441-.024*(a.seed%3)
        m.loft([(0,-.063,z,.014,.011),(0,-.066,z+.03,.045,.032),
                (0,-.062,1.509,.061,.05),(0,-.057,1.531,.067,.048)],
               a.hair,32,fold=.043)
        for k in (-1,1):
            m.pipe([(k*.061,-.03,1.588),(k*.059,-.058,1.547),(k*.042,-.075,1.515)],
                   [.013,.019,.022],a.hair)
    if a.female:
        m.oval((0,-.105,1.534),(.019,.004,.004),'Levre')
        for k in (-1,1):
            for i in range(9):
                m.oval((k*(.075+.005*cos(i*3)),-.009+i*.004,1.598-i*.02),(.017,.019,.021),'Bai',9,6)
    if a.seed%3==0:
        for k in [-1,1]:m.oval((k*.074,-.016,1.555),(.005,.005,.009),'Or',9,6)

class Unit:
    def __init__(self,row):
        self.__dict__.update(row)
        self.seed=int(self.id[2:])*7+list(CIV).index(self.civ)*13
        self.rider=self.famille=='cav'
        self.civil=self.famille in ('civ','mer','foi') or self.coupe in ('artisan','mineur')
        self.female=self.coupe=='femme'
        self.elite=self.coupe in ('chef','noble','janissaire','fusilier','prelat')
        self.heavy=self.coupe in ('lourd','noble','pavois') or self.nom=='Cavalier noir'
        self.rank=min(4,self.age+(1 if self.heavy else 0))
        self.base,self.alt,self.deep,self.trim=palette[self.civ]
        if self.elite and self.age>=3:self.trim='Or'
        self.cloth=self.base if self.seed%4!=0 else self.deep
        if self.civil:self.cloth=['Sapin','Cuir','Feutre','Lin','Miel','Cendre'][self.seed%6]
        if self.coupe in ('religieux','prelat'):self.cloth='Ivoire' if self.civ!='FR' else 'Noyer'
        if self.nom=='Cavalier noir':self.cloth=self.base='Sombre'
        self.hair=['Cheveux','Reflet','Bai','Poivre','Blond' if self.civ!='OT' else 'Cheveux'][self.seed%5]
        self.stache=not self.female and (self.civ=='OT' or self.seed%4 in (0,1))
        self.beard=not self.female and (self.coupe in ('religieux','prelat','marchand') or self.seed%5==1)
        self.jaw=(self.seed%7-3)*.52
        self.height=1 if self.rider else (.942 if self.female else .967+.011*(self.seed%7))
        self.width=.947+.025*((self.seed//3)%6) if not self.rider else 1
        self.horse=('Caparacon' if self.heavy or self.elite else 'Selle') if self.rider else None

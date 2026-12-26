"""Une étude de silhouette originale par peuple et par âge. Utilise l’atelier du Seuil."""
from peuples import peuples, ROOT
import sys
sys.path.insert(0,str(ROOT.parent/'Armees'/'Tools'))
import produire as p, tenues, armes, monture
from commun import *
from peuples import ROOT
p.ROOT=ROOT
for folder in ('Planches','GLB'): (ROOT/folder).mkdir(exist_ok=True)
original=tenues.coiffure
def coiffure(m,a):
    h=a.hat
    metal='Cuir' if a.age==1 else ('Acier' if a.age>=3 else a.deep)
    g=a.trim
    if h in ('turban','capuche','sallet','visiere','bonnet','voile'):
        original(m,a)
        if h=='voile':
            m.loft([(0,-.013,1.455,.1,.112),(0,-.019,1.505,.094,.111),(0,-.025,1.555,.086,.102)],a.deep,36,fold=.033)
            ring(m,1.548,.09,.107,.008,a.alt,-.026)
        if h=='bonnet':
            for j in range(3):
                for i in range(16):
                    u=i*tau/16
                    m.pipe([(.19*sin(u),-.15*cos(u),1.01-j*.019),(.237*sin(u),-.183*cos(u),.69-j*.019)],.0045,a.alt if i%2 else a.deep,6)
        return
    m.loft([(0,0,1.632,.097,.116),(0,.004,1.697,.102,.117),(0,.013,1.756,.073,.082),(0,.01,1.792,.013,.018)],metal,32)
    ring(m,1.648,.104,.121,.015,g)
    if h in ('nasal','crete'):
        tube(m,(0,-.132,1.56),(0,-.117,1.674),.01,g)
        for k in (-1,1):
            m.pipe([(k*.094,0,1.658),(k*.089,-.035,1.563),(k*.074,-.068,1.515)],[(.036,.01),(.032,.01),(.012,.008)],metal)
        if h=='crete':
            for j in range(23):
                t=-.85+1.93*j/22
                m.pipe([(0,.13*sin(t),1.647+.145*cos(t)),(0,.255*sin(t),1.647+.24*cos(t))],[.012,.02],a.base if j%5 else a.alt)
    if h=='fourrure':
        m.loft([(0,0,1.633,.102,.125),(0,0,1.663,.127,.144),(0,0,1.698,.12,.143),(0,0,1.718,.108,.122)],'Bai' if a.age<3 else 'Brume',40,fold=.04)
        m.loft([(0,0,1.69,.105,.122),(0,.005,1.752,.082,.084),(0,.025,1.825,.012,.014)],a.base)
        m.oval((0,.025,1.823),(.021,.022,.023),g)
        if a.age>=3: tenues.plume(m,a,0,.026,1.828,.65)
    if h in ('kabuto','disque'):
        r=.148 if h=='kabuto' else .203
        m.loft([(0,0,1.65,r,r+.012),(0,0,1.662,r,r+.012),(0,.012,1.754,.089,.092),(0,.012,1.81,.018,.02)],a.deep if a.age>1 else 'Paille',40)
        ring(m,1.649,r+.001,r+.013,.009,g)
        for j in range(a.age):
            m.grid(28,1,lambda t,v: ((.116+.009*j)*sin(1.11+t*4.06),-(.126+.012*j)*cos(1.11+t*4.06),1.651-.037*j-.04*v),a.base if j%2 else metal,loop=False)
        if h=='kabuto':
            for k in (-1,1):
                m.pipe([(0,-.154,1.68),(.07*k,-.152,1.712),(.137*k,-.13,1.805)],[(.014,.016),(.013,.023),(.002,.003)],g)
        else:
            m.oval((0,.012,1.815),(.023,.026,.026),a.alt)
            m.pipe([(0,.012,1.825),(0,.152,1.747),(0,.24,1.55)],[.016,.031,.009],a.base)
p.coiffure=coiffure
def emblem(m,c,x,y,z,s,col):
    # Alternance de rayons et pétales en relief, nombre et inclinaison propres à chaque corps.
    n=3+idx%6
    m.oval((x,y-.003,z),(.23*s,.009,.23*s),col,16,6)
    for k in range(n):
        angle=tau*k/n+.18*(idx//6)
        def pt(r,t):return (x+s*(r*sin(angle)+t*cos(angle)),y-.004,z+s*(r*cos(angle)-t*sin(angle)))
        solid(m,[pt(.18,0),pt(.48,-.15),pt(.95,0),pt(.53,.16)],.008,col)
def style(c):
    global idx
    d=peuples[c]
    idx=d['serie']
    t=[]
    for j,h in enumerate(d['teintes']):
        name=c.upper()+'_'+str(j)
        if name not in M:material(name,h)
        t.append(name)
    palette[d['cut']]=(*t,d['metal'])
    for mod in (tenues,armes,monture):
        mod.mark=mark if c in ('ot','fr','hr') else emblem
def make(c,age,w,code,kind='inf',cut=None,seed=0):
    d=peuples[c]
    coupe=cut or ('archer' if w in ('arc','long') else 'leger' if age==1 else 'garde' if age==2 else 'lourd' if age==3 else 'noble')
    if c=='ot' and age>=3 and not cut:coupe='janissaire'
    if d['hat']=='capuche' and w=='long':coupe='archer'
    if d['hat']=='bonnet' and not cut:coupe='plume'
    if d['hat'] in ('turban','voile') and coupe=='lourd':coupe='chef'
    a=Unit(dict(civ=d['cut'],nom=d['corps'],famille=kind,objet=w,coupe=coupe,id='AT'+str(71+idx*11+seed),age=age,code=code))
    a.hat=d['hat']
    if '_dame_' in code:
        a.female=True
        a.stache=False
        a.beard=False
        a.jaw=-.48
        if not a.rider:a.height=.94
        a.hair='Bai' if c!='ma' else 'Cheveux'
    if kind!='civ':a.cloth=a.base
    if kind=='civ':a.hat='simple'
    if c=='ma':
        for name,col in [('Terre','80442d'),('Terre2','623520')]:
            if name not in M:material(name,col)
        a.hair='Cheveux'
    ob=p.soldier(a)
    for slot in ob.material_slots:
        if c=='ma' and slot.name in ('Peau','Visage','Barbe','Levre'):slot.material=M['Terre' if slot.name in ('Peau','Visage') else 'Terre2']
        if slot.name=='Petrole' and c!='ot':slot.material=M[a.deep]
    return a,ob
if __name__=='__main__':
    p.setup()
    for c,d in peuples.items():
        style(c)
        for age,w in enumerate(d['armes'],1):
            code=c.upper()+'_A'+str(age)
            target=ROOT/'GLB'/(code+'.glb')
            if target.exists() and (ROOT/'Planches'/(code+'.png')).exists():continue
            a,ob=make(c,age,w,code)
            p.export(ob,target)
            p.snap([ob],code)
            p.remove(ob)
            print('TERMINE',code,flush=True)

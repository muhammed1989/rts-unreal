from atelier import *
from anatomie import groups, pts, joint
import numpy as np

def anatomy(m):
    material('Visage')
    # Même morphologie adulte que le prototype U29. Mains ouvertes de la base.
    def extract(mask,transform,skin):
        mapping={}
        for f in groups['body']:
            if all(mask[i] for i in f):
                for i in f:
                    if i not in mapping:
                        mapping[i]=len(m.v)
                        m.v.append(tuple(transform(*pts[i])))
                mat=skin(*pts[f].mean(axis=0))
                uv=[(.5+copysign(min(.49,.5*abs(pts[i,0])+.42*max(0,1.08-pts[i,2])),pts[i,0]),(pts[i,1]-6.5)/3) for i in f] if mat=='Visage' else None
                m.face([mapping[i] for i in f],mat,uv)
    def face(x,h,z):
        if h>7.72 and z<.39: return 'Cheveux'
        return 'Visage'
    extract(pts[:,1]>6.82,lambda x,h,z:(.106*x,(.55-z)*.102,1.606+(h-8.216)*.102),face)
    for k in (-1,1):
        wrist=joint('hand')
        src=V(joint('finger-3-1')-wrist).normalized()
        target=V((.65,-.10,-.756)).normalized()
        rot=src.rotation_difference(target)
        def hand(x,y,z):
            v=rot@V(np.array([x*k,y,z])-wrist)*.095
            if v.x<0: v.y*=.57
            return k*(.578+v.x),-.046+v.y,.987+v.z
        extract((pts[:,0]*k>3.9)&(pts[:,2]>1.61),hand,lambda *p:'Peau')
        x=k*.031
        m.oval((x,-.077,1.606),(.013,.012,.012),'Ivoire',24,14)
        m.oval((x,-.088,1.606),(.0057,.002,.0059),'Reflet')
        m.oval((x,-.0897,1.606),(.003,.0009,.0035),'Encre')
        m.oval((x-.0016,-.0906,1.608),(.001,.0005,.001),'Ivoire',8,5)
        m.pipe([(k*a,-b,c) for a,b,c in [(.008,.102,1.616),(.023,.103,1.621),(.039,.097,1.623),(.053,.085,1.619)]],
               [.003,.0056,.005,.0009],'Cheveux')
        m.oval((k*.066,-.018,1.618),(.009,.027,.049),'Cheveux')
        m.pipe([(k*.068,-.037,1.636),(k*.069,-.04,1.607),(k*.066,-.039,1.567)],
               [.014,.009,.004],'Cheveux')
        for q in range(10):
            z=1.55+q*.00136
            m.pipe([(k*.0000,-.116,z),(k*.008,-.115,z-.001),(k*.016,-.113,z-.005),(k*.026,-.107,z-.011),
                    (k*.038,-.1,z-.015),(k*.046,-.094,z-.012+q*.0002),
                    (k*(.052+.0006*q),-.089,z-.009+q*.0006)],
                   [.0025,.004,.0045,.004,.003,.0016,.0003],'Reflet' if q in (2,6) else 'Cheveux',7)

def bork(m):
    # Bonnet incliné et pan de feutre plissé
    m.loft([(0,y,z,w,d) for z,y,w,d in [(1.665,0,.088,.112),(1.744,.009,.097,.113),
            (1.796,.018,.098,.112),(1.832,.036,.101,.109),(1.845,.052,.1,.101),
            (1.853,.057,.091,.092),(1.86,.061,.073,.064),(1.861,.064,.026,.032)]],
            'Feutre',64,(4,2),.008)
    m.loft([(0,y,z,w,d) for z,y,w,d in [(1.38,.191,.116,.016),(1.388,.19,.12,.021),
            (1.42,.182,.113,.028),(1.49,.157,.101,.034),(1.61,.14,.092,.032),
            (1.72,.133,.096,.04),(1.8,.112,.099,.063),(1.833,.093,.092,.064),
            (1.849,.072,.075,.062)]],'Feutre',64,(3,4),.065)
    m.loft([(0,0,1.633,.089,.115),(0,.003,1.693,.096,.118),(0,.006,1.742,.098,.118)],
           'Galon',96,(7,1),cap=False)
    for z,a,b,y in [(1.633,.089,.115,0),(1.741,.098,.118,.006)]:
        m.loft([(0,y,z+q,a+r,b+r) for q,r in [(-.004,0),(0,.002),(.004,0)]],'Laiton',64,cap=False)
    m.pipe([(0,-.119,1.642),(0,-.122,1.677),(0,-.119,1.714),(0,-.11,1.751),
            (0,-.092,1.805),(0,-.085,1.82),(0,-.079,1.832)],
           [.005,.014,.006,.005,.007,.015,.003],'Laiton',20)
    m.oval((0,-.132,1.677),(.009,.005,.014),'Or')
    m.oval((0,-.136,1.677),(.005,.003,.008),'Grenat')

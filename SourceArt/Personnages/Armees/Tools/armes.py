from commun import *
from objets import fusil

def arms(m,a):
    w=a.objet
    L=V((-.331,-.29,1.005))
    R=V((.309,-.215,.955))
    if w in ('pique','hallebarde','banniere','lance','harpon','rame','crosse','torche','long','arc'):
        L=V((-.414,-.274,1.145))
    if w in ('fusil','arbalete','espadon'):
        L=V((-.209,-.301,1.077))
        R=V((.169,-.351,1.229))
    if a.rider:
        R=V((.246,-.386,1.013))
        L=V((-.391,-.263,1.183))
    if w in ('boulet','panier','livre','bombe'):
        L=V((-.154,-.292,1.059))
        R=V((.154,-.292,1.059))
    if w=='tambour':
        L=V((-.296,-.348,1.169))
        R=V((.296,-.348,1.169))
    for k,H in [(-1,L),(1,R)]:
        A=V((k*.185,0,1.368))
        E=V((k*(.313 if a.rider or abs(H.x)>.32 else .274),-.038,1.108))
        if w=='tambour':E.x=k*.345
        axis=(E-A).normalized()
        m.oval(A,(.084,.097,.086),a.cloth,16,10)
        m.pipe([A.lerp(E,f) for f in (0,.16,.29,.45,.5,.65,.82,.92,1,1.042)],
               [.077,.092,.088,.08,.087,.078,.084,.076,.079,.065],a.alt if a.coupe=='plume' else a.cloth,20)
        if a.coupe=='plume' or (a.civ=='GE' and a.elite):
            for i in range(-2,3):
                d=V((k*.092*cos(i*.664),.092*sin(i*.664),0))
                m.pipe([A+axis*.02,A.lerp(E,.56)+d,E-.04*axis],[.011,.03,.014],a.base if i%2 else a.alt)
        m.oval(E,(.072,.075,.071),a.cloth)
        wrist=E.lerp(H,.846)
        m.pipe([E,E.lerp(H,.21),E.lerp(H,.56),wrist,H],[.068,.069,.056,.043,.039],
               'Acier' if a.rank>=3 and not a.civil else a.base if a.civil else 'Cuir',16)
        for f,r in [(.09,.073),(.78,.049)]:
            tube(m,E.lerp(H,f),E.lerp(H,f+.066),r,a.trim if a.rank>=3 else a.alt,16)
        if not a.civil and (a.heavy or a.elite or a.coupe in ('garde','fusilier')):
            for j in range(min(4,a.rank)):
                d=.048*j
                col='Acier' if a.rank>=2 else 'Cuir'
                m.pipe([A+axis*(d-.058),A+axis*(d-.026),A+axis*(d+.026)],
                       [.077,.111-j*.002,.114-j*.003],col,20)
                tube(m,A+axis*(d+.026),A+axis*(d+.036),.115-j*.003,a.trim,20)
        skin='Bai' if a.heavy else 'Peau'
        m.oval(H,(.049,.045,.052),skin)
        for j in range(4):
            m.oval(H+V((.009*k,-.031,.028-.019*j)),(.038,.021,.012),skin,10,6)
        m.oval(H+V((-.034*k,-.017,.02)),(.021,.022,.031),skin,10,6)
    return L,R

def weapon(m,a,P,Q):
    w=a.objet
    g=a.trim
    metal='Argent'
    def rod(x,y,r=.016,c='Noyer'):
        tube(m,P+V(x),P+V(y),r,c,12)
    def plate(pts,col=metal,d=.019,y=0):
        solid(m,[tuple(P+V((x,y,z))) for x,z in pts],d,col)
    if w in ('pique','hallebarde','banniere','lance','harpon','rame','crosse','torche','ecouvillon','longuevue'):
        z=.86 if w in ('banniere','pique','lance','hallebarde') else .696
        low=-.923 if w not in ('torche','longuevue') else -.162
        rod((0,0,low),(0,0,z),.023 if w=='lance' else .016,'Bronze' if w=='longuevue' else 'Noyer')
        for f in (.083,z-.075,low+.02):rod((0,0,f),(0,0,f+.044),.021 if w!='lance' else .03,g)
        if w in ('pique','hallebarde','lance','harpon','banniere'):
            m.pipe([P+V((0,0,z+i)) for i in (-.02,.051,.23)],[.018,.044,.001],metal,8)
        if w=='hallebarde':
            plate([(-.151,.714),(-.079,.774),(.113,.829),(.015,.855),(-.074,.859),(-.139,.94)],'Acier',.034)
            plate([(-.151,.714),(-.122,.751),(-.121,.91),(-.139,.94),(-.161,.826)],metal,.035)
        elif w=='harpon':
            for k in (-1,1):
                m.pipe([P+V((k*x,0,h)) for x,h in [(0,.563),(.066,.641),(.069,.846)]],[.014,.011,.002],metal)
        elif w=='rame':
            m.pipe([P+V((0,0,h)) for h in (-.962,-.89,-.62,-.54)],[(.019,.067),(.023,.077),(.022,.061),(.014,.019)],'Paille')
        elif w in ('banniere','lance'):
            width=.577 if w=='banniere' else .324
            height=.641 if w=='banniere' else .156
            def flag(t,j):
                return P+V((-width*t,.058*sin(10*t+j*.22),.81-j*height/8-.081*t+.022*cos(t*9)))
            m.grid(22,8,flag,a.base,(2,2),False)
            for j in (0,8):m.pipe([flag(i/22,j) for i in range(23)],.009,g,6)
            if w=='banniere':mark(m,a.civ,P.x-.276,P.y-.066,P.z+.44,.147,a.alt)
        elif w=='crosse':
            m.pipe([P+V((.069*cos(t),0,z+.062+.079*sin(t))) for t in [i*.24 for i in range(25)]],.013,g)
            rod((-.084,0,z+.062),(.084,0,z+.062),.01,g)
            rod((0,0,z-.07),(0,0,z+.194),.011,g)
        elif w=='torche':
            m.pipe([P+V((0,0,z+h)) for h in (-.169,-.046,0)],[.026,.061,.047],'Ombre')
            for k in (-1,1):
                m.pipe([P+V((k*.018,0,z-.022)),P+V((k*.013,0,z+.041)),P+V((k*.049,0,z+.129))],[.038,.036,.001],'Safran' if k<0 else 'Ambre')
        elif w=='ecouvillon':rod((0,0,.57),(0,0,.738),.068,'Lin')
        elif w=='longuevue':rod((0,0,.514),(0,0,.711),.042,g)
    elif w in ('epee','sabre','espadon','lame'):
        length={'epee':.79,'sabre':.733,'espadon':1.024,'lame':.473}[w]
        up=V((-.27,-.28,.92)) if w!='espadon' else (Q-P).normalized()
        start=.383 if w=='espadon' else .115
        rod(-up*.161,up*start,.019,'Cuir')
        m.oval(P-up*.156,(.029,.03,.034),g)
        cross=V((up.z,0,-up.x))*(.165 if w=='espadon' else .114)
        rod(up*start-cross,up*start+cross,.014,g)
        m.pipe([P+up*(start+length*t)+V((-.169*t*t if w=='sabre' else 0,0,0)) for t in (0,.22,.52,.79,.93,1)],
               [(.011,.043),(.012,.036),(.01,.033),(.009,.028),(.006,.019),(.001,.001)],metal,6)
    elif w in ('hache','cognée','pic','maillet','marteau','masse','outils','treuil','faucille'):
        rod((0,0,-.262),(0,0,.504),.02)
        if w=='pic':
            m.pipe([P+V((x,0,.481-2*x*x)) for x in (-.24,-.14,0,.14,.24)],[.003,.027,.039,.027,.003],'Acier')
        elif w=='faucille':
            m.pipe([P+V((-.14+.148*cos(i*.21),0,.473+.149*sin(i*.21))) for i in range(19)],
                   [.021]*15+[.019,.014,.009,.001],metal)
        elif w in ('hache','cognée'):
            plate([(-.199,.285),(-.079,.403),(.061,.423),(.065,.503),(-.132,.536),(-.203,.582),(-.234,.43)],'Acier',.049)
            plate([(-.199,.285),(-.162,.332),(-.175,.542),(-.203,.582),(-.234,.43)],metal,.05)
        elif w=='masse':
            for i in range(6):
                m.oval(P+V((.046*cos(i*pi/3),.046*sin(i*pi/3),.472)),(.034,.034,.093),g,9,6)
        else:
            rod((-.135,0,.443),(.103,0,.443),.073,'Paille' if w=='maillet' else 'Acier')
            if w=='treuil':
                for i in range(4):rod((-.09+i*.042,0,.443),(-.06+i*.042,0,.443),.08,'Miel')
    elif w in ('arc','long','arbalete','fusil'):
        if w in ('arc','long'):
            length=.749 if w=='long' else .593
            def bend(i):return P+V((-.244*i*i,-.169*i*i+.023*cos(i*pi*3)-.021,length*i))
            m.pipe([bend(i/12) for i in range(-12,13)],[.01+.009*(1-abs(i)/12) for i in range(-12,13)],'Noyer')
            tube(m,bend(-1),bend(1),.0025,'Feutre')
            for i in [-9,-3,2,8]:tube(m,bend(i/12),bend((i+1)/12),.018,g)
            m.pipe([(.148,.118,.886),(.29,.145,1.446)],[.061,.074],'Cuir',16)
            for i in range(6):
                x=.282+.043*cos(i)
                tube(m,(x,.135,1.42),(x+.065,.143,1.667+.038*sin(i)),.006,'Paille')
                m.oval((x+.056,.144,1.628+.04*sin(i)),(.014,.012,.046),a.alt,8,5)
        else:
            d=(Q-P).normalized() if not a.rider else V((-.481,-.31,.818))
            if w=='fusil':
                origin=P+d*.059
                body=gun()
                offset=len(m.v)
                rot=V((1,0,0)).rotation_difference(d)
                m.v.extend([tuple(origin+rot@V(v)*(.63 if a.rider else 1)) for v in body.v])
                m.faces.extend([tuple(i+offset for i in f) for f in body.faces])
                m.mats+=body.mats
                m.uv+=body.uv
            else:
                tube(m,P-d*.19,P+d*.72,.034,'Noyer')
                top=P+d*.647
                cross=V((-d.z,-.54,d.x)).normalized()
                pts=[top+cross*t*.409-d*.183*t*t for t in [i*.125 for i in range(-8,9)]]
                m.pipe(pts,.021,'Acier')
                m.pipe([pts[0],P+.192*d,pts[-1]],.004,'Feutre')
                tube(m,P+d*.177+V((0,-.043,0)),top+V((0,-.043,0)),.006,'Paille')
    elif w=='tambour':
        m.loft([(0,-.304,z,r,r) for z,r in [(.799,.193),(.814,.217),(1.051,.216),(1.074,.209)]],a.base,32)
        m.oval((0,-.304,1.074),(.209,.208,.016),'Feutre',32,6)
        for i in range(20):
            t=i*pi/10
            tube(m,(.22*sin(t),-.304-.22*cos(t),.824),(.22*sin(t+.265),-.304-.22*cos(t+.265),1.054),.006,g)
        for k,H in [(-1,P),(1,Q)]:tube(m,H,(k*.06,-.406,1.101),.012,'Paille')
    elif w in ('bombe','boulet'):
        m.oval((0,-.292,1.066),(.122,.122,.122),'Ardoise',24,14)
        if w=='bombe': m.pipe([(0,-.292,1.166),(0,-.292,1.237),(.054,-.281,1.274)],.014,'Paille')
    elif w=='livre':
        for y,h,co in [(-.289,.069,'Feutre'),(-.33,.012,'Bai'),(-.25,.012,'Bai')]:
            solid(m,[(-.136,y,.952),(.136,y,.952),(.136,y,1.251),(-.136,y,1.251)],h,co)
        mark(m,a.civ,0,-.341,1.101,.073,g)
    elif w=='panier':
        for j in range(11):ring(m,.91+.019*j,.146+.003*j,.115+.002*j,.02,'Paille' if j%2 else 'Miel',-.31,0,20)
        m.oval((0,-.316,1.112),(.168,.126,.041),'Paille')
        for i in range(6):m.oval((.095*cos(i),-.306+.067*sin(i),1.14),(.045,.044,.047),'Grenat')
    elif w in ('fronde','corde'):
        for j in range(1 if w=='fronde' else 4):
            m.pipe([P+V((.117*sin(i*pi/12),j*.018,.245*cos(i*pi/12)-.226)) for i in range(25)],.01,'Paille')
        m.oval(P+V((0,0,-.46)),(.046,.025,.039),'Cuir')
    else: raise ValueError(w)
    if a.coupe=='pavois' or (w in ('epee','sabre','masse','pique') and not a.rider):
        if a.coupe=='pavois':
            x=.527
            solid(m,[(x+dx,-.247,z) for dx,z in [(-.204,.161),(.204,.161),(.237,1.208),(0,1.337),(-.237,1.208)]],.067,a.base)
            mark(m,a.civ,x,-.292,.853,.171,g)
            for k in (-1,1):tube(m,(x+k*.201,-.292,.169),(x+k*.232,-.292,1.201),.012,g)
        else:
            m.oval((Q.x,Q.y-.057,Q.z),(.243,.056,.259),g,24,10)
            m.oval((Q.x,Q.y-.079,Q.z),(.222,.046,.237),a.base,24,10)
            mark(m,a.civ,Q.x,Q.y-.13,Q.z,.152,a.alt if a.civ!='OT' else g)

@lru_cache(None)
def gun():
    import objets
    return objets.fusil(False)

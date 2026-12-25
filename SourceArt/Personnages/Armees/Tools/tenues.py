from commun import *

def plume(m,a,x,y,z,scale=1):
    for i in range(-2,3):
        m.pipe([(x+scale*(.038*i*t+.028*sin(3*t)),y+scale*.22*t*t,z+scale*(.2+.026*i)*sin(t*2.7)) for t in (0,.23,.49,.68,.91,1.1)],
               [.005,.014,.028,.029,.02,.002],a.alt if i%2 else a.base,8)

def coiffure(m,a):
    c=a.civ
    g=a.trim
    t=a.coupe
    if t in ('janissaire','fusilier') and c=='OT':
        bork(m)
        if a.nom in ('Solak','Yeniçeri ağası'): plume(m,a,.06,0,1.754,.8)
        return
    if t=='prelat':
        m.loft([(0,0,1.638,.092,.116),(0,.008,1.725,.103,.119),(0,0,1.823,.082,.061),(0,0,1.898,.004,.042)],'Feutre',24)
        ring(m,1.644,.1,.12,.028,g)
        tube(m,(0,-.123,1.657),(0,-.05,1.875),.014,g)
        return
    if t=='femme':
        m.loft([(0,.026,1.38,.141,.073),(0,.05,1.52,.118,.074),(0,.026,1.64,.104,.102),(0,.008,1.716,.085,.092),(0,.014,1.742,.028,.045)],'Feutre',36,fold=.036)
        ring(m,1.659,.103,.112,.029,a.base)
        return
    if t=='paysan' and a.objet=='faucille':
        m.loft([(0,0,1.666,.19,.196),(0,0,1.672,.19,.194),(0,0,1.673,.102,.127),(0,0,1.76,.083,.086),(0,0,1.769,.05,.058)],'Paille',36,fold=.018)
        ring(m,1.676,.105,.127,.024,a.base)
        return
    if c=='OT' and (not a.heavy or t=='noble') and t not in ('mineur','plume','pisteur'):
        h=.07+.012*a.age+(.043 if a.elite else 0)
        m.loft([(0,0,1.64,.09,.11),(0,0,1.713,.088,.103),(0,0,1.676+h,.056,.067)],a.base,32)
        for i in range(4+int(a.elite)):
            m.pipe([(.093*sin(j*pi/16),-.108*cos(j*pi/16),1.656+i*.017+.018*sin(j*pi/16+i*.82)) for j in range(33)],
                   .018+.004*a.elite,'Feutre' if t!='marin' and i!=1 else a.alt,9)
        if a.elite or t=='marchand':
            m.oval((0,-.129,1.7),(.019,.011,.029),g)
            m.oval((0,-.14,1.702),(.012,.006,.014),a.deep)
            plume(m,a,.04,-.029,1.743,.77)
        return
    if t in ('chasseur','pisteur','archer','religieux'):
        hue=a.cloth if t=='religieux' else a.deep
        m.loft([(0,.026,1.36,.222,.13),(0,.021,1.402,.18,.112),(0,.039,1.544,.104,.083),
                (0,.028,1.64,.099,.098),(0,.02,1.708,.094,.108),(0,.039,1.748,.068,.071),(0,.086,1.753,.022,.035)],hue,32,fold=.026)
        m.pipe([(.087*sin(i*pi/16),-.05-.05*cos(i*pi/16),1.565+.153*cos(i*pi/16)) for i in range(-11,12)],.015,hue)
        if t=='archer':plume(m,a,.076,0,1.685,.51)
        return
    if a.civil or t in ('plume','musicien','leger') or (c=='GE' and t=='chef'):
        w=.165 if t=='plume' else .115
        m.loft([(0,0,1.642,.094,.115),(0,.002,1.679,.099,.117),(-.022,0,1.699,w,.138),(-.032,0,1.733,w*.89,.129),(-.043,0,1.753,w*.45,.072)],a.base,32,fold=.036)
        ring(m,1.647,.101,.121,.023,a.alt)
        if t in ('plume','musicien','chef') or a.objet=='banniere':
            plume(m,a,.072,-.016,1.697,1.17 if t=='plume' else .73)
        return
    col='Acier' if a.rank>=2 else 'Cuir'
    h=.11+.025*a.rank
    if c=='OT': h+=.052
    m.loft([(0,0,1.631,.098,.118),(0,.001,1.671,.102,.122),(0,.013,1.734,.081,.099),
            (0,.02,1.641+h,.013 if c=='OT' else .044,.048)],col,32)
    ring(m,1.635,.103,.123,.014,g)
    if c=='GE':
        m.loft([(0,.016,1.624,.159,.18),(0,.015,1.632,.16,.18),(0,0,1.658,.105,.126)],col,32,cap=False)
    if a.heavy and a.age>=3 and c!='OT':
        m.loft([(0,0,1.484,.072,.113),(0,-.009,1.554,.096,.137),(0,-.004,1.594,.102,.135)],col,24,cap=False)
        for i in range(-3,4):
            x=i*.016
            tube(m,(x,-.15+abs(x)*.29,1.539),(x,-.149+abs(x)*.29,1.578),.0035,'Encre',6)
        ring(m,1.594,.099,.137,.007,g)
    else:
        for k in (-1,1):
            m.pipe([(k*.085,0,1.658),(k*.084,-.016,1.59),(k*.078,-.044,1.528)],[.024,.021,.009],col)
        tube(m,(0,-.12,1.654),(0,-.116,1.587),.008,g)
    if a.nom in ('Chevalier royal','Chevalier impérial','Sipahi','Garde du Saray'):
        ring(m,1.686,.112,.129,.027,'Or')
        for i in range(8):
            x,y=.104*sin(i*pi/4),-.124*cos(i*pi/4)
            m.pipe([(x,y,1.699),(x,y,1.735),(x,y,1.77)],[.017,.014,.002],'Or',8)
        plume(m,a,0,.026,1.631+h,1.12)
    elif a.elite or a.objet=='banniere' or (a.heavy and a.age==4):
        plume(m,a,0,.026,1.631+h,.93)

def torso(m,a):
    c=a.civ
    g=a.trim
    long=a.female or a.famille=='foi' or a.coupe=='marchand'
    floor=.89 if a.rider else .14 if long else .36 if c=='OT' else .6
    floor+=0 if a.rider else .02*(a.seed%4)
    w=.213 if a.rider else .306 if long else .278 if c=='OT' else .248
    main='Petrole' if c=='OT' and a.elite else a.cloth
    def cut(t,j):
        z,rx,ry=[(floor,w,w*.73),(floor+.028,w-.003,w*.72),((floor+.96)/2,w*.82,w*.64),
                 (.944,.176,.138),(1.021,.17,.134),(1.115,.182,.145),(1.232,.208,.153),
                 (1.309,.212,.149),(1.391,.19,.116),(1.438,.107,.087),(1.47,.077,.074)][j]
        ang=t*tau
        f=1+(.019+.036*max(0,1-z))*(sin(ang*13+z*2)+.55*cos(7*ang-z*6)+.45*sin(19*ang-z*13))
        return (rx*f*sin(ang),-ry*f*cos(ang),z+.012*sin(5*ang+.4)*max(0,1.2-z))
    m.grid(56,10,cut,main,(7,5),cap=True)
    for n in range(1+int(a.age>=3)):
        def hem(t,j):
            x,y,z=cut(t,0)
            return x*1.013,y*1.013,z+.013+n*.028+j*.014
        m.grid(56,1,hem,g if n else a.alt,(20,1))
    if c=='OT' and not a.civil:
        def coat(t,j):
            x,y,z=cut(.092+t*.816,j)
            return (x*1.078,y*1.077,z-.026*(j<2))
        m.grid(60,9,coat,a.base,(6,5),False)
        for k in (0,1):
            m.pipe([coat(k,j) for j in range(10)],.008,g if a.rank>=2 else a.alt)
    if a.civil or a.coupe in ('archer','musicien','plume'):
        for k in ([-1,1] if a.famille=='foi' else [1]):
            m.pipe([(k*.134,-.091,1.417),(k*.062,-.155,1.297),(-k*.018,-.157,1.2),
                    (-k*.122,-.123,1.024)],[(.012,.025)]*4,a.base if a.civil else 'Cuir',12)
        if a.civil:
            m.loft([(0,-.006,1.345,.226,.143),(0,0,1.406,.191,.132),(0,0,1.464,.096,.093)],a.base,32,fold=.032,cap=False)
    elif a.heavy or a.coupe in ('chef','garde','fusilier') or (a.age>=3 and c!='OT'):
        metal='Acier' if a.rank>=3 else 'Cuir'
        m.loft([(0,0,1.038,.183,.156),(0,0,1.092,.194,.161),(0,-.009,1.201,.215,.169),
                (0,-.011,1.283,.227,.173),(0,0,1.358,.218,.153),(0,0,1.401,.144,.115)],metal,34)
        for j in range(a.rank):
            ring(m,1.057+j*.033,.194+.006*j,.165+.006*j,.012, g if j==0 else 'Ardoise',-.006)
        if c!='OT' or a.heavy:
            solid(m,[(-.086,-.191,1.376),(-.075,-.191,1.207),(0,-.191,1.166),(.075,-.191,1.207),(.086,-.191,1.376)],.016,a.base)
            mark(m,c,0,-.203,1.281,.071,a.alt if c=='GE' else g)
    if a.famille=='foi':
        for k in (-1,1):
            m.pipe([(k*.07,-.071,1.463),(k*.083,-.163,1.292),(k*.083,-.159,1.051),(k*.085,-.156,.737),(k*.085,-.212,.363)],[(.009,.033)]*5,'Violet' if c=='GE' else a.base,10)
    for n in range(a.age):
        ring(m,1.012+n*.012,.187,.153,.015,a.alt if c!='OT' else 'Safran')
    m.loft([(0,0,.955,.177,.144),(0,0,.962,.19,.153),(0,0,1.015,.19,.154),(0,0,1.023,.18,.14)],'Cuir',32)
    m.oval((0,-.158,.99),(.035,.009,.026),g)
    m.oval((0,-.167,.99),(.023,.006,.015),'Ombre')
    if a.age>=2:
        m.oval((.135,-.114,.923),(.059,.038,.071),'Cuir')
        m.oval((.135,-.152,.924),(.01,.006,.01),g,9,6)
    if a.age>=3 and not a.rider and not a.civil:
        m.pipe([(-.163,-.092,1.035),(-.185,-.053,.894),(-.252,.104,.585)],[.019,.025,.02],'Ombre')
        tube(m,(-.163,-.092,1.035),(-.159,-.139,1.135),.015,g)
    if a.coupe=='plume':
        for k in (-1,1):
            for i in range(-2,3):
                x=k*.115+.04*i
                m.pipe([(x*.92,-.096,.666),(x,-.121,.564),(x,-.092,.437)],[.018,.032,.014],a.base if i%2 else a.alt)
    if a.age==4:
        ring(m,1.43,.123,.111,.043,a.base)
        ring(m,1.47,.126,.112,.008,g)
    if a.civil:
        if a.objet in ('pic','marteau','outils','panier','cognée'):
            def apron(t,j):
                z=1.023-.065*j
                angle=(t-.5)*1.46
                growth=(1.03-z)*(.207 if long or c=='OT' else .225)
                return ((.21+growth)*sin(angle),-(.167+growth*.85)*cos(angle),z)
            m.grid(20,6,apron,'Feutre' if a.female else 'Cuir',(2,2),False,reverse=True)
        if a.age>=3:
            m.oval((-.116,-.116,.937),(.052,.038,.062),'Bai')
    if a.elite and not a.civil and not a.rider:
        m.loft([(0,.183,.493,.303,.076),(0,.164,.883,.212,.045),(0,.155,1.298,.215,.052),(0,.087,1.418,.173,.06)],a.deep,36,fold=.044)

def legs(m,a,k):
    if a.rider:
        m.pipe([(k*.081,0,.939),(k*.215,-.04,.933),(k*.327,-.166,.831),(k*.412,-.237,.68)],[.11,.124,.117,.094],'Lin',20)
        m.pipe([(k*.412,-.237,.703),(k*.442,-.211,.596),(k*.448,-.142,.408),(k*.449,-.15,.297)],[.09,.079,.055,.049],'Cuir',18)
        m.oval((k*.45,-.21,.299),(.065,.14,.054),'Cuir')
        m.oval((k*.451,-.211,.265),(.069,.145,.024),'Ombre')
        m.pipe([(k*.375,-.24,.243),(k*.527,-.24,.243),(k*.517,-.233,.356),(k*.481,-.217,.439),(k*.39,-.11,.802)],.012,'Bronze')
        if a.heavy:m.oval((k*.423,-.29,.681),(.097,.066,.094),'Acier')
        return
    x=.123*k
    y=.043*k
    m.pipe([(x*.67,0,.951),(x*.86,0,.779),(x,y,.551),(x,y,.439),(x,y,.352),(x,y,.32)],
            [.088,.099,.094,.098,.077,.058],a.deep if a.coupe=='plume' else 'Lin',20)
    m.loft([(x,y,z,w,d) for z,w,d in [(.041,.048,.061),(.084,.049,.063),(.126,.044,.054),
             (.156,.057,.063),(.173,.046,.054),(.261,.065,.074),(.341,.069,.081),(.362,.078,.085),(.379,.073,.081)]],
           'Acier' if a.heavy and a.age>=3 else 'Cuir',20,fold=.021)
    ring(m,.354,.08,.087,.022,a.trim if a.heavy else 'Ombre',y,x,18)
    m.loft([(x,y+v,z,r,d) for z,v,r,d in [(0,-.061,.062,.141),(.024,-.062,.062,.14),(.05,-.062,.061,.137),
            (.079,-.027,.058,.103),(.11,0,.046,.062)]],'Cuir',20)
    ring(m,0,.064,.143,.021,'Ombre',y-.061,x,20)

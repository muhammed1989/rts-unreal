from atelier import *

def habit(m):
    # Coupe du caftan. Les plis s'ouvrent en éventail à partir de la ceinture.
    rows=[(.307,.314,.213),(.316,.313,.213),(.34,.31,.211),(.39,.301,.204),
          (.45,.29,.198),(.52,.28,.192),(.59,.265,.182),(.65,.25,.176),(.72,.235,.169),
          (.78,.221,.162),(.835,.206,.158),(.88,.193,.154),(.94,.177,.142),
          (.995,.169,.138),(1.04,.17,.138),(1.08,.177,.14),(1.12,.18,.141),
          (1.17,.195,.144),(1.22,.209,.154),(1.27,.218,.154),(1.32,.219,.149),
          (1.36,.213,.13),(1.391,.209,.111),(1.416,.182,.098),
          (1.438,.133,.085),(1.452,.092,.073),(1.468,.081,.071)]
    def cut(t,j,inner=False):
        z,w,d=rows[j]
        flare=max(0,(1-z)/.695)
        gap=.4+.41*flare+.054*sin(z*11)
        h=t*tau if inner else gap+t*(tau-gap*2)
        f=1+(.022+.046*flare)*(sin(13*h+z*2.7)+.42*cos(24*h-z*6)+.6*sin(8*h-z*4))
        f+=.021*cos(5*h+z*49)+.01*sin(4*h-z*97)
        lift=flare*flare*(.019*sin(5*h)+.028*cos(h))
        if inner:
            f*=.89-(.08+.235*min(1,1.3*(1-cos(h))))*flare
            lift+=.235*flare*flare
        return V((w*f*sin(h),-d*f*cos(h)+flare*flare*(.009 if inner else .044)-.006,z+lift))
    m.grid(112,len(rows)-1,lambda t,j:cut(t,j,True),'Petrole',(8,6),cap=False)
    m.grid(128,len(rows)-1,cut,'Grenat',(7,6),False)
    for k in (0,1):
        def lapel(t,j):
            v=cut(k+(1-2*k)*t*.024,j)
            v.y-=.003
            v.x+=(2*k-1)*.001
            return v
        m.grid(6,len(rows)-1,lapel,'Galon',(1,19),False,reverse=bool(k))
        for t in (0,1):
            m.pipe([lapel(t,j) for j in range(len(rows))],.003 if not t else .0018,'Laiton',8)
    def hem(t,j):
        v=cut(t,0)
        return (v.x*1.012,v.y*1.012,v.z+j*.006)
    m.grid(128,5,hem,'Galon',(34,1),False)
    m.pipe([cut(i/128,0) for i in range(129)],.0037,'Laiton',7)
    for z in [1.124,1.173,1.222,1.271,1.32,1.369]:
        y=-.15+.81*(z-1.24)**2
        if z>1.34:y+=.015
        m.pipe([(-.023,y,z),(0,y-.004,z),(.023,y,z)],.0024,'Bruni')
        m.oval((0,y-.005,z),(.008,.006,.008),'Laiton')
    m.loft([(0,.01,1.396,.109,.106),(0,.018,1.45,.095,.102),(0,.018,1.498,.081,.09)],
           'Petrole',48,(5,1),cap=False)
    m.loft([(0,.018,1.493,.082,.091),(0,.018,1.499,.082,.091)],'Laiton',48,cap=False)
    # Large ceinture enroulée sous le manteau
    for i in range(7):
        def sash(t,j):
            a=t*tau
            q=[.0,.007,.008,.0][j]
            return ((.172+q)*sin(a),-.006-(.143+q)*cos(a),
                    .955+.017*i+.009*j+.021*sin(a+i*.43)+.003*cos(a*7+i*.6))
        m.grid(64,3,sash,'Safran',(4,1))
    m.loft([(0,-.006,z,w,d) for z,w,d in [(.922,.178,.152),(.927,.185,.157),
            (.982,.184,.157),(.988,.18,.15)]],'Cuir',64,(7,1),cap=False)
    for z in (.931,.978):
        m.loft([(0,-.006,z,.186,.158),(0,-.006,z+.002,.186,.158)],'Bruni',64,cap=False)
    m.pipe([(-.026,-.166,.93),(.032,-.166,.93),(.038,-.166,.935),(.038,-.166,.972),
            (.032,-.166,.979),(-.026,-.166,.979),(-.031,-.166,.972),(-.031,-.166,.935),
            (-.026,-.166,.93)],.0045,'Laiton')
    m.pipe([(-.031,-.172,.955),(.014,-.172,.955)],.003,'Or')
    for i in range(3): m.oval((-.05-i*.014,-.158+i*.004,.955),(.003,.003,.003),'Ombre',8,5)

def limbs(m,k):
    upper=V((k*.18,0,1.375))
    wrist=V((k*.578,-.046,.987))
    elbow=V((k*.379,-.015,1.178))
    along=(wrist-upper).normalized()
    def sleeve(t,j):
        d,r=[(-.056,.08),(-.017,.098),(.038,.093),(.078,.082),(.109,.087),
             (.131,.075),(.155,.082),(.187,.077),(.211,.084),(.234,.075),
             (.249,.091),(.268,.086),(.289,.087),(.31,.084),(.324,.078)][j]
        a=t*tau
        r*=1+.065*sin(a*8+j*.8)+.055*cos(a*5-j*.51)
        return upper+d*along+V((0,1,0))*cos(a)*r+along.cross(V((0,1,0)))*sin(a)*r
    m.oval(upper,(.094,.096,.088),'Grenat',24,14)
    m.grid(40,14,sleeve,'Grenat',(3,3),cap=True)
    axis=(wrist-elbow).normalized()
    def band(start,items,mat,repeat=(3,1)):
        m.pipe([start+axis*d for d,r in items],[r for d,r in items],mat,36,repeat)
    band(elbow,[(.019,.104),(.039,.104),(.049,.094)],'Galon',(14,1))
    band(elbow,[(.04,.066),(.07,.063),(.139,.055),(.216,.046),(.271,.037)],'Acier')
    for d,r in [(.057,.066),(.071,.064),(.232,.045),(.25,.043)]:
        band(elbow,[(d,r-.002),(d+.003,r),(d+.006,r-.002)],'Laiton')
    band(elbow,[(.257,.04),(.28,.039)],'Cuir')
    for j in range(4):
        # Écailles ouvertes sous le bras
        def shield(t,h):
            a=(t-.5)*3.95
            f=(.092+.007*j)+[-.027,.007,.011,.008][h]
            d=.169-j*.048+[ -.071,-.051,-.017,0][h]-.039*(2*t-1)**2
            return upper+along*d+V((.703*k,0,.711))*cos(a)*f+V((0,1,0))*sin(a)*f
        m.grid(32,3,shield,'Acier',(2,1),False,reverse=k>0)
        m.pipe([shield(i/32,3) for i in range(33)],.0036,'Laiton',7)
        for t in (.055,.945):
            m.oval(shield(t,2),(.005,.005,.005),'Or',10,6)
    x=k*.136
    def leg(z,w,d,y=0):
        return (x*(1-1.11*max(0,z-.406)),y,z,w,d)
    m.loft([leg(z,r,r*1.09) for z,r in [(.325,.063),(.347,.067),(.363,.088),(.385,.082),
            (.4,.103),(.451,.101),(.475,.095),(.511,.105),(.57,.099),(.68,.089),(.831,.077),(.91,.067)]],
           'Lin',48,(3,4),.048)
    m.loft([leg(z,w,d,y) for z,w,d,y in [(0,.057,.137,-.064),(.009,.061,.142,-.064),
           (.021,.061,.142,-.064),(.029,.059,.139,-.064)]],'Ombre',40)
    m.loft([leg(z,w,d,y) for z,w,d,y in [(.025,.056,.136,-.064),(.047,.058,.137,-.064),
            (.062,.054,.123,-.058),(.076,.053,.092,-.033),(.107,.048,.062,-.01),
            (.132,.05,.058,0),(.143,.056,.063,0),(.158,.049,.058,0),
            (.17,.054,.059,0),(.184,.051,.056,0),(.237,.06,.062,0),(.31,.069,.077,0),
            (.35,.069,.077,0)]],'Cuir',48,(3,3),.011)
    m.loft([leg(z,w,w+.008) for z,w in [(.265,.066),(.274,.072),(.341,.078),(.346,.078),(.353,.071)]],
           'Cuir',42,(4,1),.012,False)
    for z,r in [(.274,.073),(.344,.079)]:
        m.loft([leg(z,r,r+.009),leg(z+.004,r,r+.009)],'Bruni',42,cap=False)

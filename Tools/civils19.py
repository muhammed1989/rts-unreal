"""Original U19 civilian and mounted assets, with editable Blender sources."""
import json
from math import cos, sin, pi
from pathlib import Path
from random import Random
import struct
import sys

import bpy

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "SourceArt" / "Civils"
OUT.mkdir(exist_ok=True)
sys.path.insert(0, str(ROOT / "SourceArt"))

import quartier as q
from personnages import Sculpt, SKIN, WARM, DARK, HAIR, TEAL, CREAM, GOLD, PATINA, STEEL, LEATHER

ROOT_WEIGHT = "root"
ALEZAN = (.37, .218, .151)
FLANC = (.46, .282, .196)
CHATAIN = (.44, .242, .142)
POINTS = (.23, .125, .091)
SABOT = (.16, .15, .143)
LIN = (.78, .68, .47)


def new_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0


def box(m, centre, ext, c):
    x,y,z = centre
    a,b,d = (v*.5 for v in ext)
    i = len(m.vertices)
    for k,j,l in [(-a,-b,-d),(a,-b,-d),(a,b,-d),(-a,b,-d),
                  (-a,-b,d),(a,-b,d),(a,b,d),(-a,b,d)]:
        m.point((x+k,y+j,z+l),c,ROOT_WEIGHT)
    for a,b,c,d in ((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)):
        m.faces.extend(((i+a,i+b,i+c),(i+a,i+c,i+d)))


def tube(m, a,b, radius, color, sides=9):
    m.tube(a,b,[(0.,radius), (1.,radius*.87)],color,ROOT_WEIGHT,sides,.025)


def ell(m, c, scale, color, sides=15, rings=9):
    m.ellipsoid(c,scale,color,ROOT_WEIGHT,sides,rings)


def corps_cheval(m):
    # Sections du poitrail, du ventre et de la croupe, dans le sens avant-arriere.
    rows = [(-.62,1.203,.134,.235),(-.49,1.19,.233,.296),(-.28,1.179,.298,.336),
            (-.02,1.155,.300,.344),(.26,1.157,.279,.302),(.54,1.179,.304,.306),
            (.74,1.196,.272,.261),(.88,1.194,.164,.198),(.94,1.202,.059,.131)]
    def shape(i, a):
        y,z,rx,rz = rows[i]
        return rx*cos(a)*(1+.035*sin(a*3+i*.7)), y, z-rz*sin(a)
    def shades(i,j,a):
        ton = max(0.,-.75*sin(a))
        return (tuple(A+(B-A)*ton for A,B in zip(ALEZAN,FLANC)), .91+.080*sin(a*3+i*.75)+.045*cos(6*a-i))
    m.rings(rows,24,shades,lambda i:ROOT_WEIGHT,shape)
    m.loft([(1.14,0,-.498,.159,.235),(1.28,0,-.537,.202,.253),
            (1.42,0,-.586,.185,.217),(1.58,0,-.681,.130,.169),
            (1.72,0,-.783,.109,.138),(1.842,0,-.926,.097,.083),
            (1.917,0,-.982,.085,.076)],22,
           [POINTS,ALEZAN,FLANC,ALEZAN,CHATAIN,CHATAIN,FLANC],ROOT_WEIGHT,.032)
    m.tube((0,-.91,1.875),(0,-1.286,1.601),
           [(0.,(.103,.109)),(.18,(.106,.108)),(.39,(.091,.089)),(.64,(.074,.070)),
            (.84,(.088,.068)),(1.,(.064,.046))],
           [ALEZAN,FLANC,CHATAIN,ALEZAN,POINTS,POINTS],ROOT_WEIGHT,18)
    ell(m,(0,-1.240,1.598),(.078,.066,.059),POINTS,13,7)
    for side in (-1,1):
        m.tube((side*.065,-.921,1.90),(side*.077,-.998,2.074),
               [(0.,(.034,.031)),(.35,(.025,.032)),(.72,(.016,.019)),(1.,(.004,.006))],
               [CHATAIN,FLANC,POINTS,POINTS],ROOT_WEIGHT,8)
        ell(m,(side*.102,-1.004,1.826),(.013,.031,.023),CHATAIN,11,6)
        ell(m,(side*.113,-1.016,1.830),(.007,.013,.009),DARK,9,5)
        ell(m,(side*.075,-1.253,1.630),(.006,.022,.010),DARK,9,5)
        tube(m,(side*.083,-1.264,1.581),(side*.057,-1.217,1.563),.003,POINTS,6)
        tube(m,(side*.089,-1.174,1.69),(side*.094,-1.066,1.838),.012,LEATHER)
        tube(m,(side*.091,-1.190,1.664),(side*.089,-1.168,1.754),.008,GOLD)
        tube(m,(side*.089,-1.146,1.727),(side*.021,-1.148,1.749),.011,LEATHER)

    # Jambes: epaules, canons, jarrets, boulets et sabots.
    for side in (-1,1):
        for avant in (True,False):
            x = side*(.18 if avant else .21)
            if avant:
                points = [(1.26,x,-.456,.121,.157),(.997,x,-.437,.102,.107),(.729,x,-.456,.058,.063),
                          (.595,x,-.491,.035,.038),(.314,x,-.511,.028,.029),(.177,x,-.542,.036,.048),
                          (.10,x,-.572,.033,.049)]
            else:
                points = [(1.21,x,.556,.142,.192),(.976,x,.456,.136,.146),(.776,x,.373,.072,.089),
                          (.576,x,.620,.053,.077),(.476,x,.695,.032,.039),(.233,x,.612,.029,.045),
                          (.108,x,.559,.034,.052)]
            if side > 0:
                points = [(z,x,y + (.165 if avant else -.14)*(1-z/1.26),rx,ry) for z,x,y,rx,ry in points]
            m.loft(points[::-1],15,[POINTS,POINTS,ALEZAN,CHATAIN,FLANC,CHATAIN,ALEZAN],ROOT_WEIGHT,.041)
            _,hx,hy,_,_=points[-1]
            m.loft([(.001,hx,hy-.026,.055,.076),(.046,hx,hy-.023,.056,.076),
                    (.106,hx,hy,.045,.055),(.12,hx,hy,.037,.045)],14,[SABOT,SABOT,POINTS,POINTS],ROOT_WEIGHT,.027)

    m.tube((0,.776,1.342),(.08,1.116,.335),[(0.,.083),(.19,.084),(.38,.067),(.63,.057),(.89,.049),(1.,.017)],
           [HAIR,POINTS,POINTS,HAIR,POINTS,HAIR],ROOT_WEIGHT,13,.09)
    for i in range(10):
        p=i/9
        y=-.943+.514*p
        z=1.957-.53*p
        m.tube((.01,y,z),(.105+.018*sin(p*pi),y+.113,z-.146),
               [(0.,(.028,.057)),(.62,(.024,.039)),(1.,(.005,.007))],
               [POINTS,HAIR,POINTS],ROOT_WEIGHT,8)


def cavalier(m):
    corps_cheval(m)
    m.loft([(1.28,0,.056,.299,.378),(1.395,0,.054,.313,.376),
            (1.491,0,.055,.248,.365),(1.544,0,.073,.193,.292)],20,
           [LEATHER,TEAL,GOLD,TEAL],ROOT_WEIGHT,.048)
    m.loft([(1.483,0,.055,.17,.205),(1.553,0,.068,.174,.21),(1.609,0,.09,.122,.167)],20,
           [LEATHER,POINTS,LEATHER],ROOT_WEIGHT,.044)
    for side in (-1,1):
        ell(m,(side*.261,.322,1.26),(.087,.132,.206),LEATHER,14,7)
        tube(m,(side*.193,-.208,1.532),(side*.341,-.173,1.075),.024,LEATHER)
        m.tube((side*.093,.085,1.572),(side*.344,-.246,1.338),
               [(0.,.086),(.42,.086),(.76,.071),(1.,.058)],[TEAL,TEAL,STEEL,LEATHER],ROOT_WEIGHT,14,.061)
        m.tube((side*.344,-.24,1.337),(side*.332,-.11,1.075),
               [(0.,.061),(.49,.048),(1.,.041)],[LEATHER,POINTS,LEATHER],ROOT_WEIGHT,13,.052)
        ell(m,(side*.339,-.16,1.056),(.055,.107,.041),POINTS,12,7)
        tube(m,(side*.365,-.206,1.108),(side*.365,-.018,1.014),.012,GOLD)
        tube(m,(side*.091,-1.166,1.729),(side*.168,-.361,1.781),.010,LEATHER,7)
    m.loft([(1.534,0,.075,.142,.109),(1.649,0,.077,.152,.108),(1.719,0,.06,.147,.113),
            (1.805,0,.045,.151,.117),(1.878,0,.017,.183,.127),(1.959,0,-.001,.187,.109),
            (2.018,0,-.008,.144,.089),(2.056,0,-.011,.060,.062)],25,
           [TEAL,GOLD,TEAL,TEAL,PATINA,PATINA,TEAL,GOLD],ROOT_WEIGHT,.057,.12)
    m.loft([(1.741,0,.053,.156,.118),(1.758,0,.053,.159,.12),(1.791,0,.051,.157,.119)],23,
           [DARK,LEATHER,GOLD],ROOT_WEIGHT,.034)
    for side in (-1,1):
        a=(side*.156,-.009,1.979)
        b=(side*(.282 if side < 0 else .206),-.063,1.794)
        c=(side*(.276 if side < 0 else .163),-.350,1.788 if side > 0 else 1.795)
        m.tube(a,b,[(0.,.076),(.37,.082),(.78,.059),(1.,.052)],[GOLD,STEEL,TEAL,LEATHER],ROOT_WEIGHT,14,.061)
        m.tube(b,c,[(0.,.052),(.40,.048),(.79,.036),(1.,.028)],[TEAL,TEAL,LEATHER,SKIN],ROOT_WEIGHT,11,.066)
        ell(m,c,(.040,.041,.031),SKIN,10,6)
    ell(m,(0,-.022,2.065),(.049,.047,.067),WARM,13,6)
    m.loft([(2.073,0,-.038,.033,.041),(2.104,0,-.038,.054,.058),(2.132,0,-.032,.065,.060),
            (2.167,0,-.021,.073,.067),(2.194,0,-.014,.074,.068),(2.232,0,-.010,.061,.059)],21,
           [HAIR,WARM,SKIN,SKIN,SKIN,WARM],ROOT_WEIGHT,.024)
    ell(m,(0,-.089,2.157),(.016,.021,.022),SKIN,12,7)
    for side in (-1,1):
        ell(m,(side*.031,-.084,2.175),(.013,.007,.005),WARM,9,5)
        ell(m,(side*.030,-.091,2.176),(.004,.0015,.003),DARK,7,4)
        ell(m,(side*.019,-.082,2.137),(.022,.007,.007),HAIR,10,5)
    m.loft([(2.187,0,-.009,.095,.086),(2.219,0,-.007,.102,.091),(2.251,0,-.003,.099,.091),
            (2.292,0,.006,.087,.079),(2.335,0,.015,.063,.054),(2.386,0,.019,.016,.018)],26,
           [DARK,GOLD,CREAM,LIN,CREAM,GOLD],ROOT_WEIGHT,.085)
    tube(m,(-.278,-.38,1.305),(-.284,-.587,2.744),.016,LEATHER)
    m.tube((-.284,-.587,2.713),(-.288,-.623,2.943),[(0.,.015),(.42,(.030,.009)),(.74,(.020,.006)),(1.,.002)],
           [PATINA,STEEL,STEEL,STEEL],ROOT_WEIGHT,9)


def sheep(m):
    WOOL=(.86,.788,.645)
    BEIGE=(.68,.584,.434)
    HEAD=(.27,.232,.202)
    ell(m,(0,.075,.60),(.288,.466,.312),WOOL,21,14)
    ell(m,(0,-.267,.64),(.228,.233,.278),WOOL,17,10)
    rng=Random(1453)
    for j in range(6):
        y=-.288+j*.143
        for i in range(8):
            angle=2*pi*(i+.22*j)/8
            x=.24*cos(angle)
            z=.615+.235*sin(angle)
            ell(m,(x,y,z),(.077+rng.random()*.025,.093,.076),WOOL if i%3 else BEIGE,8,5)
    m.tube((0,-.274,.661),(0,-.574,.733),[(0.,.171),(.39,.133),(.71,.093),(1.,.071)],
           [WOOL,BEIGE,HEAD,HEAD],ROOT_WEIGHT,15)
    ell(m,(0,-.570,.70),(.106,.133,.107),HEAD,16,8)
    ell(m,(0,-.665,.65),(.080,.067,.053),HEAD,13,8)
    for s in (-1,1):
        ell(m,(s*.100,-.545,.767),(.074,.042,.026),BEIGE,10,6)
        ell(m,(s*.096,-.607,.740),(.012,.009,.011),DARK,9,5)
        for y in (-.259,.374):
            x=s*.150
            m.loft([(.002,x,y,.041,.057),(.064,x,y,.042,.053),(.164,x,y+.012,.027,.039),
                    (.286,x,y+.019,.039,.045),(.465,x,y,.071,.074)],12,
                   [DARK,HEAD,BEIGE,BEIGE,WOOL],ROOT_WEIGHT,.042)
    ell(m,(0,.485,.553),(.066,.080,.079),WOOL,11,8)


def export_sculpture(name, fn):
    new_scene()
    m=Sculpt()
    fn(m)
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(m.vertices,[],m.faces)
    assert not mesh.validate(), name
    mesh.update()
    actor=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(actor)
    palette=mesh.color_attributes.new(name="COLOR_0",type="FLOAT_COLOR",domain="POINT")
    palette.data.foreach_set("color",[v for c in m.colors for v in c])
    mesh.color_attributes.active_color_index=0
    material=bpy.data.materials.new(name+"_Pigments")
    material.use_nodes=True
    nodes=material.node_tree.nodes
    shader=nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value=.71
    node=nodes.new("ShaderNodeVertexColor")
    node.layer_name="COLOR_0"
    material.node_tree.links.new(node.outputs["Color"],shader.inputs["Base Color"])
    mesh.materials.append(material)
    for polygon in mesh.polygons:
        polygon.use_smooth=True
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(name+".blend")))
    bpy.ops.export_scene.gltf(filepath=str(OUT/(name+".glb")),export_format="GLB",
                              export_yup=True,export_animations=False)


def konak():
    q.ROOT=OUT
    q.COLORS += [(202,183,149),(178,161,137),(141,119,96),(207,189,147),(126,156,147),
                 (147,70,43),(179,91,55),(99,64,49),(124,64,49),(209,119,67),(74,81,69)]
    q.begin("KonakCivil")
    b=q.box
    b(13,0,.11,0,11.67,.22,10.06)
    rng=Random(1478)
    for k in range(16):
        for i in range(18):
            x=(i-8.5)*.608+(.13 if k%2 else 0)
            z=(k-7.5)*.600
            b(rng.choice((11,12,13,14)),x,.224,z,.595,.046,.587)
    def wing(x,z,w,d,h):
        b(13,x,.95,z,w,1.48,d)
        b(3,x,(h+1.493)/2,z,w+.14,h-1.493,d+.14)
        for yy in (1.55,1.69,h-.17):
            b(0,x,yy,z,w+.22,.094,d+.22)
        for side in (-1,1):
            front=z+side*(d+.15)*.5
            for i in range(max(2,round(w/.61))):
                a=x-w/2+.24+i*(w-.48)/max(1,round(w/.61)-1)
                b(0,a,2.70,front,.077,h-1.59,.099)
            for i in range(max(2,int(w/1.25))):
                a=x-w/2+.59+i*(w-1.18)/max(1,int(w/1.25)-1)
                b(0,a,2.83,front+side*.014,.53,.87,.10)
                b(16,a,2.84,front+side*.071,.41,.69,.041)
                b(2,a,2.84,front+side*.094,.039,.68,.039)
                b(2,a,2.89,front+side*.096,.40,.043,.039)
            for j in range(3):
                for i in range(max(2,int(w/.61))):
                    b(rng.choice((12,13,14)),x-w/2+.303+i*.605,.36+j*.36,z+side*d*.503,.594,.345,.056)
        for side in (-1,1):
            edge=x+side*(w+.15)/2
            for i in range(max(2,round(d/.62))):
                a=z-d/2+.21+i*(d-.42)/max(1,round(d/.62)-1)
                b(0,edge,2.70,a,.089,h-1.59,.081)
        # Roof tiles follow four sloped panels; no domes.
        X,Z=w*.5+.35,d*.5+.39
        rise=.97 if w<4.2 else 1.47
        ridge=max(.24,(X-Z)*.68)
        def panel(A,B,C,D):
            def xyz(u,v):
                return tuple((a*(1-u)+b*u)*(1-v)+(d*(1-u)+c*u)*v for a,b,c,d in zip(A,B,C,D))
            n=max(3,round(sum((a-bb)**2 for a,bb in zip(A,B))**.5/.39))
            for j in range(6):
                v0,v1=j/6,(j+1)/6
                for i in range(n):
                    u0,u1=i/n,(i+1)/n
                    q.face(rng.choice((17,17,18,19,20,21)),xyz(u0,v0),xyz(u1,v0),xyz(u1,v1),xyz(u0,v1))
        e=h
        for s in (-1,1):
            panel((x-X,e,z+s*Z),(x+X,e,z+s*Z),(x+ridge,e+rise,z),(x-ridge,e+rise,z))
            panel((x+s*X,e,z-Z),(x+s*X,e,z+Z),(x+s*ridge,e+rise+.005,z+.02),(x+s*ridge,e+rise+.005,z-.02))
        b(0,x,e-.05,z,w+.67,.115,d+.76)
        b(20,x,e+rise+.024,z,2*ridge+.23,.12,.19)
    wing(0,-2.63,9.25,3.54,4.52)
    wing(-4.41,1.03,2.50,5.02,3.85)
    wing(4.41,1.03,2.50,5.02,3.85)
    # Cour ouverte et galerie en bois cote meridional.
    for k in (-3,-2,-1,0,1,2,3):
        x=k*.89
        b(0,x,1.225,-.13,.14,2.13,.14)
        b(12,x,.25,-.13,.33,.31,.33)
        b(0,x,2.24,-.13,.25,.18,.23)
    b(1,0,2.25,-.35,6.45,.16,.78)
    for i in range(20):
        x=-3.13+i*.33
        q.face(rng.choice((17,18,19,21)),(x,2.32,.19),(x+.322,2.32,.19),
               (x+.322,2.62,-.69),(x,2.62,-.69))
    b(1,0,1.37,-.852,1.51,2.18,.15)
    for i in range(8):
        b(0,-.647+i*.185,1.37,-.753,.020,1.92,.025)
    b(2,.37,1.26,-.744,.091,.081,.05)
    for x in (-5.06,5.06):
        b(13,x,.64,4.27,1.44,.83,.33)
        b(0,x,1.08,4.27,1.48,.10,.41)
    for x in (-3.82,3.82):
        b(0,x,1.51,4.31,.27,2.55,.29)
        b(12,x,.36,4.31,.43,.32,.45)
    b(0,0,2.78,4.31,7.90,.20,.31)
    for i in range(44):
        x=-3.98+i*.183
        b(rng.choice((17,18,20,21)),x,2.91,4.31,.172,.12,.68)
    for x in (-1.88,1.88):
        q.lathe(13,x,.24,1.55,[(0,.34),(.12,.38),(.42,.385),(.48,.44),(.53,.43)],14)
        for i in range(6):
            a=2*pi*i/6
            q.lathe(8,x+.13*cos(a),.73,1.55+.13*sin(a),[(0,.10),(.14,.16),(.32,.021)],8)
    q.finish("KonakCivil")
    new_scene()
    bpy.ops.import_scene.gltf(filepath=str(OUT/"KonakCivil.glb"))
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"KonakCivil.blend"))


def verify(name):
    data=(OUT/(name+".glb")).read_bytes()
    signature,version,count,size,tag=struct.unpack_from("<4sIIII",data)
    assert (signature,version,count,tag)==(b"glTF",2,len(data),0x4e4f534a)
    doc=json.loads(data[20:20+size])
    assert len(doc["meshes"])==1 and doc["materials"] and not doc.get("skins")
    primitives=doc["meshes"][0]["primitives"]
    assert primitives and all(p["mode"]==4 if "mode" in p else True for p in primitives)
    tris=sum(doc["accessors"][p["indices"]]["count"]//3 for p in primitives)
    assert 400<tris<20000, (name,tris)
    positions=[doc["accessors"][p["attributes"]["POSITION"]] for p in primitives]
    mn=[min(a["min"][i] for a in positions) for i in range(3)]
    mx=[max(a["max"][i] for a in positions) for i in range(3)]
    assert -.01<=mn[1]<.3 and all(a<b for a,b in zip(mn,mx))
    print(name,tris,"triangles; glTF bounds X/Y/Z",mn,mx,flush=True)


if __name__=="__main__":
    export_sculpture("Sipahi",cavalier)
    export_sculpture("Mouton",sheep)
    konak()
    for name in ("Sipahi","KonakCivil","Mouton"):
        verify(name)

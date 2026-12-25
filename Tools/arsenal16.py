"""U16 source models. Run with the project's Blender Python available."""
import ast
import json
from math import cos, pi, sin, sqrt
from pathlib import Path
import struct
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "SourceArt" / "Arsenal"
OUT.mkdir(exist_ok=True)
sys.path.insert(0, str(ROOT / "SourceArt"))
import quartier as q

q.ROOT = OUT
q.COLORS += [(96, 59, 39), (168, 109, 65), (62, 112, 111), (118, 45, 37),
             (198, 180, 139), (223, 195, 141), (111, 102, 82), (63, 66, 66)]
b, face, l = q.box, q.face, q.lathe


def beam(tone, start, end, size, sides=5):
    a, z = np.array(start), np.array(end)
    d = z - a
    up = np.array((0, 1, 0) if abs(d[1]) < .9 * np.linalg.norm(d) else (1, 0, 0))
    u = np.cross(d, up)
    u /= np.linalg.norm(u)
    v = np.cross(d / np.linalg.norm(d), u)
    ring = [size * (u * cos(i * 2 * pi / sides) + v * sin(i * 2 * pi / sides)) for i in range(sides)]
    for i, p in enumerate(ring):
        r = ring[(i + 1) % sides]
        face(tone, a + r, a + p, z + p, z + r)


def profile(x, level):
    u = x / 6.85
    ends = abs(u) ** 4
    width = max(.035, (1.84 - .26 * max(0, u)) * (1 - abs(u) ** 2.45) ** .68)
    heights = (-.69, -.48, -.21, .03, .31, .55, .81, 1.03, 1.18, 1.28)
    widths = (.11, .38, .62, .78, .94, 1., 1.035, 1.02, .99, .98)
    sheer = (.62 + .26 * min(0, -u)) * ends
    return heights[level] + sheer, width * widths[level]


def galley():
    stations = [-6.85 + 13.7 * i / 32 for i in range(33)]
    for i, (x, y) in enumerate(zip(stations, stations[1:])):
        for s in (-1, 1):
            for j in range(9):
                z, w = profile(x, j)
                t, r = profile(y, j)
                v, m = profile(x, j + 1)
                k, n = profile(y, j + 1)
                palette = [0, 12, 0, 12, 1, 15, 13, 14, 2]
                tone = 13 if j in (4, 6) and i % 7 == 4 else palette[j]
                face(tone, (x,z,s*w), (y,t,s*r), (y,k,s*n), (x,v,s*m))
            if i % 2 == 0 and 1 < i < 30:
                h, width = profile(x, 8)
                b(0, x, h+.085, s*width*.94, .082, .41, .079)
        for j in range(-4, 5):
            zh, w = profile(x, 7)
            th, k = profile(y, 7)
            t0, t1 = (j-.48)/4.5, (j+.48)/4.5
            face((1,13,1,17,1)[(j + i*3) % 5], (x,zh,t0*w), (x,zh,t1*w), (y,th,t1*k), (y,th,t0*k))

    for x in (-6.83,6.83):
        points = [(x,*profile(x,i)) for i in range(10)]
        for a,k in zip(points,points[1:]):
            face(0, (a[0],a[1],-a[2]), a, k, (k[0],k[1],-k[2]))
    beam(12,(-6.48,-.52,0),(-6.87,1.92,0),.15)
    beam(2,(6.52,.23,0),(7.13,1.72,0),.094)
    beam(12,(6.19,.41,0),(6.92,1.64,0),.14)
    b(0,-6.13,.37,0,.60,1.41,.16,.04)
    for i in range(10):
        x = -4.78 + i * .95
        _, width = profile(x,7)
        b(13,x,1.18,0,.25,.13,width*1.71)
        for s in (-1,1):
            b(12,x,1.28,s*width,.27,.15,.19)
            tip = (x-.75,-.10,s*(width+2.01))
            beam(17,(x+.51,1.42,s*.53),tip,.030)
            pad = (x-.98,-.19,s*(width+2.40))
            face(13,(tip[0]-.10,tip[1],tip[2]),(tip[0]+.10,tip[1],tip[2]),
                 (pad[0]+.075,pad[1],pad[2]),(pad[0]-.181,pad[1],pad[2]))

    for x, height, size in [(-2.51,6.6,.81),(1.43,8.35,1.)]:
        l(12,x,1.02,0,[(0,.14),(.21,.13),(height-1.09,.079),(height-1.03,.024)],10)
        for end in (-5.85,5.84):
            beam(10,(x,height-.22,0),(end,1.38,0),.017,4)
        for s in (-1,1):
            beam(10,(x,height-.29,0),(x-.32,1.16,s*1.51),.019,4)
        beam(13,(x-3.04*size,height*.69,.041),(x+2.21*size,height+.46,.041),.062,6)
        def canvas(u,v):
            width = (1-v)*u+v*(.027+.66*u)
            dx = x+size*(-2.97+5.08*width)-v*.83
            dy = (1-v)*(height*.69+u*(height*.31+.46))+v*(height*.27+.15*u)
            belly = sin(pi*v)*sin(pi*u)
            dz = .09+.74*size*belly+.032*sin(9*pi*u)*belly
            return dx,dy,dz
        for i in range(20):
            for j in range(12):
                u0,u1,v0,v1 = i/20,(i+1)/20,j/12,(j+1)/12
                tone = 15 if j==11 or i in (0,19) else 17 if i in (5,10,15) else 3 if (i//5+j)%3 else 16
                face(tone, canvas(u0,v0),canvas(u1,v0),canvas(u1,v1),canvas(u0,v1))
        l(2,x,height-.02,0,[(0,.08),(.20,.052),(.28,.019)],8)
        for j in range(6):
            def flag(u,v):
                return x-.04-u*1.3, height+.09-v*.45*(1-u*.6)-u*.14, .04+sin(u*8.6)*.18
            a,c = j/6,(j+1)/6
            face(4,flag(a,0),flag(c,0),flag(c,1),flag(a,1))

    for s in (-1,1):
        for x in (-5.85,5.65):
            b(13,x,1.52,s*.48,1.05,.10,.08)
            for u in (-.43,.42):
                b(2,x+u,1.31,s*.48,.087,.48,.07)
    for i in range(4):
        x=-5.06+.29*i
        z=(-1)**i*.58
        l(13,x,1.12,z,[(0,.145),(.26,.177),(.43,.146),(.44,.008)],8)
        for h in (.06,.30):
            l(10,x,1.12+h,z,[(0,.179),(.039,.179)],8)


def shipyard():
    # Land half behind the quay; a timber pier reaches towards positive Z.
    for x in range(-4,5):
        for z in range(-4,1):
            b(18 if (x + z)%3 else 11,x*.92,.081,z*.82,.907,.161,.805)
    for z in range(17):
        p=.08+z*.245
        b((13,1,12,17)[z%4],.94,.13,p,2.77,.16,.237)
    for x in (-.22,2.12):
        b(12,x,-.03,2.18,.24,.25,4.52)
        for z in (.14,1.61,3.54,4.12):
            l(0,x,-1.05,z,[(0,.141),(1.61,.12),(1.62,.014)],9)
            l(17,x,.33,z,[(0,.14),(.12,.14)],9)
    for x in (-3.46,-.57):
        for z in (-3.62,-1.94,-.24):
            b(0,x,1.33,z,.21,2.53,.21)
            b(18,x,.21,z,.36,.33,.36)
            beam(12,(x,2.31,z),(x+(-.46 if x> -1 else .46),1.85,z),.053)
        b(1,x,2.48,-1.93,.19,.17,3.85)
    for j in range(22):
        z=-3.90+j*.179
        for s in (-1,1):
            ridge=(-2.01,3.27,z)
            beam(13,ridge,(-2.01+s*1.67,2.52,z),.061)
            for k in range(4):
                t=k/4
                u=(k+1)/4
                tone=(15,4,15,12)[(j+2*k)%4]
                face(tone,(-2.01+s*1.73*t,3.31-.78*t,z),
                     (-2.01+s*1.73*t,3.31-.78*t,z+.172),
                     (-2.01+s*1.73*u,3.31-.78*u,z+.172),
                     (-2.01+s*1.73*u,3.31-.78*u,z))
    for j in range(7):
        z=-2.83+j*.56
        u=(j-3)/3
        width=.68*(1-.64*u*u)
        for s in (-1,1):
            beam(13,(2.21,.36,z),(2.21+s*width*.73,.61,z),.059)
            beam(17,(2.21+s*width*.73,.61,z),(2.21+s*width,.99,z),.061)
            beam(12,(2.21+s*.49,-.02,z),(2.21+s*.19,.49,z),.054)
    beam(0,(2.21,.36,-3.22),(2.21,.36,.76),.07)
    for x,z in [(-3.,-2.95),(-2.76,-.91),(-1.33,-2.61),(-1.65,-1.28),(-.21,-.54)]:
        b(13,x,.45,z,.48,.54,.42)
        for t in (-.15,.15):
            b(12,x+t,.47,z-.22,.052,.54,.058)
    for x in (.47,1.19):
        b(0,x,.51,-1.11,.16,.82,.16)
    beam(13,(.39,.82,-1.11),(1.24,.82,-1.11),.102,9)
    beam(2,(1.24,.82,-1.11),(1.24,1.07,-1.25),.025)


def statique(name, fn):
    q.begin(name)
    fn()
    q.finish(name)
    raw = (OUT / (name+".glb")).read_bytes()
    signature, version, length, size, tag = struct.unpack_from("<4sIIII",raw)
    assert (signature,version,length,tag)==(b"glTF",2,len(raw),0x4e4f534a)
    doc = json.loads(raw[20:20+size])
    assert len(doc["meshes"])==1 and doc["materials"]
    prim, = doc["meshes"][0]["primitives"]
    pos = doc["accessors"][prim["attributes"]["POSITION"]]
    tris = doc["accessors"][prim["indices"]]["count"]//3
    assert 400 <= tris <= 8000 and not doc.get("skins")
    print(name, tris, "triangles; bounds X/Y/Z", pos["min"], pos["max"], flush=True)


def visage(m, soldier):
    from personnages import SKIN, WARM, HAIR, DARK, LIP, weight_pair
    m.loft([(1.402,0,-.001,.056,.052),(1.465,0,-.004,.044,.044),(1.514,0,-.021,.048,.045)],
           15,[WARM,SKIN,SKIN],[weight_pair("chest","neck",.58),"neck",weight_pair("neck","head",.82)])
    rows = [(1.49,.033,.049,-.038),(1.508,.046,.054,-.034),(1.528,.061,.059,-.029),
            (1.547,.068,.061,-.024),(1.563,.072,.062,-.017),(1.579,.078,.062,-.017),
            (1.592,.079,.062,-.012),(1.605,.077,.061,-.010),(1.617,.074,.068,-.015),
            (1.639,.075,.069,-.009),(1.661,.074,.070,-.005),(1.689,.065,.060,.003),
            (1.716,.045,.043,.004)]
    def expen(value,centre,spread):
        from math import exp
        return exp(-((value-centre)/spread)**2)
    def traits(x,z):
        nose = .036*expen(x,0,.017)*expen(z,1.569,.019)+.017*expen(x,0,.010)*expen(z,1.591,.034)
        cheek = .010*expen(abs(x),.055,.019)*expen(z,1.572,.022)
        sockets = .012*expen(abs(x),.035,.019)*expen(z,1.603,.012)
        lips = .006*expen(x,0,.030)*expen(z,1.535,.008)
        return nose+cheek+lips-sockets
    def vertex(i,a):
        z,w,h,d=rows[i]
        x=w*cos(a)
        front=max(0.,-sin(a))
        return x,d+h*sin(a)-traits(x,z)*front**5,z
    def color(i,j,a):
        x,y,z = vertex(i,a)
        front=max(0.,-sin(a))
        tone = WARM if z < 1.529 else SKIN
        if front > .65 and 1.539 < z < 1.563 and .012 < abs(x) < .029:
            tone=(.30,.189,.138)
        warm=expen(abs(x),.056,.022)*expen(z,1.574,.023)*front*.063
        return (tone[0]+warm,tone[1]-warm*.15,tone[2]), .92+.12*i/len(rows)+.043*sin(6.7*j+2.2*i)
    m.rings(rows,32,color,lambda i:"head",vertex)
    m.loft([(1.475,0,-.037,.028,.034),(1.499,0,-.037,.051,.056),(1.52,0,-.03,.061,.061),
            (1.538,0,-.023,.060,.063)],18,[HAIR,HAIR,HAIR,(.37,.237,.17)],"head",.061,.12)
    m.ellipsoid((0,-.087,1.535),(.026,.005,.0035),LIP,"head",12,5)
    for side in (-1,1):
        m.ellipsoid((side*.079,-.004,1.588),(.012,.017,.024),WARM,"head",10,6)
        m.ellipsoid((side*.088,-.013,1.591),(.006,.009,.014),LIP,"head",8,5)
        m.ellipsoid((side*.031,-.066,1.604),(.014,.006,.007),(.64,.59,.48),"head",10,6)
        m.ellipsoid((side*.031,-.0718,1.604),(.005,.0018,.005),(.20,.135,.086),"head",8,5)
        m.ellipsoid((side*.031,-.0733,1.604),(.0024,.0009,.003),DARK,"head",7,4)
        m.tube((side*.017,-.071,1.605),(side*.044,-.066,1.604),[(0,.0017),(.45,.0031),(1,.0011)],WARM,"head",6)
        m.tube((side*.018,-.077,1.618),(side*.050,-.065,1.62),[(0,.0020),(.38,.0042),(1,.0011)],HAIR,"head",7)
        m.ellipsoid((side*.012,-.094,1.557),(.006,.0044,.0037),(.40,.235,.17),"head",8,5)


def soldat():
    # Use the existing Orta equipment and bind pose, without running its old exports.
    import personnages as p
    source = ROOT / "Tools" / "habits.py"
    tree = ast.parse(source.read_text(encoding="utf-8-sig"), filename=str(source))
    tree.body = [node for node in tree.body if not (isinstance(node, ast.Expr)
                 and isinstance(node.value, ast.Call) and isinstance(node.value.func, ast.Name)
                 and node.value.func.id == "make")]
    exec(compile(tree, str(source), "exec"), {"__file__": str(source)})
    p.face = visage
    p.OUT = OUT
    p.make("JanissaireOrta", True)


if __name__ == "__main__":
    statique("GalereAmirale", galley)
    statique("ChantierNaval", shipyard)
    soldat()

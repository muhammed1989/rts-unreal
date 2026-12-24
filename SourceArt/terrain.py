"""Generate the test coast for Unreal. Run with Python 3, no dependencies.

glTF 2.0, metres, Y up. The flat building and deployment area is at Y = 0.
The exported file is self-contained and deterministic.
"""
from array import array
from json import dumps, loads
from math import cos, sin, sqrt, hypot, exp, floor, tau, isfinite
from pathlib import Path
from random import Random
from struct import pack, unpack_from
from time import perf_counter
from zlib import crc32, compress, decompress

SEA = -5.4
W, H = 1440, 1920
WORLD_W = 75.0
LIMIT = 12_000_000
BUILDINGS = ((11, -6, 8, 7.5), (-9, -7, 6.5, 5.5), (-19, 6, 3.5, 3.5), (-17, -6, 3, 3))
# x1, z1, x2, z2, half-width of the central paving
ROADS = ((1, 21, 1, -22, 1.65), (1, -22, -9, -52, 1.05),
         (1, 21, 4, 33, 1.35), (4, 33, -2, 52, 1.19),
         (-23, 1, 1, 1.25, 1.38), (1, 1.25, 10.8, 3.6, 1.41),
         (10.8, 3.6, 11, .33, 1.54), (-9, 1, -9, -2.04, 1.2),
         (-17.3, 1, -17.3, -3.2, .88), (-23, 1, -25, 6, .96),
         (-25, 6, -23.8, 11.6, .84), (-23.8, 11.6, -16.9, 11.5, .82),
         (-16.9, 11.5, -12.1, 10.4, .94), (-12.1, 10.4, 1, 10, .97),
         (-19, 11.6, -19, 9.2, 1.13), (-25, 6, -51, 10, .71),
         (-14.2, 10.6, -10.6, 25.8, .57), (-10.6, 25.8, 3.3, 30, .58))
LANES = [(x,z,b-x,d-z,1/((b-x)**2+(d-z)**2),r) for x,z,b,d,r in ROADS]


def clamp(v):
    return min(1., max(0., v))


def smooth(v):
    if v <= 0: return 0.
    if v >= 1: return 1.
    return v*v*(3.-2.*v)


def channel(v):
    return max(0, min(255, int(v)))


def lip(z):
    return 21.64+.62*sin(z*.36+.71)+.31*sin(z*1.29)+.24*sin(z*2.7)+.12*sin(z*5.13)


def elevation(x, z):
    # The closest terrain triangles around the village have zero height too.
    margin = smooth(max((-24.4-x)/14., (abs(z)-22.)/18.))
    return margin*(1.78+.68*sin(x*.32+z*.094)+.49*cos(z*.64)+.25*sin(x*.82-z*.26))


def road(x, z):
    best = 99.
    for a,b,dx,dz,inv,r in LANES:
        f = clamp(((x-a)*dx+(z-b)*dz)*inv)
        best = min(best, hypot(x-a-f*dx,z-b-f*dz)-r)
    return best


def foundation(x, z):
    return min(hypot(max(abs(x-a)-rx+.85,0.),max(abs(z-b)-rz+.85,0.))-.85
               for a,b,rx,rz in BUILDINGS)


def field(w,h,nx,ny,value):
    """Expand a coarse lattice with continuous first derivatives."""
    columns = []
    for i in range(w):
        x = i*nx/w
        columns.append((int(x),smooth(x-int(x))))
    rows = [[value(i,j) for i in range(nx+1)] for j in range(ny+1)]
    buf = array('f')
    for j in range(h):
        y = j*ny/h
        lo,hi = rows[int(y)],rows[int(y)+1]
        f = smooth(y-int(y))
        row = [a+(b-a)*f for a,b in zip(lo,hi)]
        buf.extend([row[k]+(row[k+1]-row[k])*u for k,u in columns])
    return buf


def noise(w,h,nx,ny,seed):
    rng = Random(seed)
    return field(w,h,nx,ny,lambda i,j: rng.random()-.5)


def png(w,h,raw):
    def chunk(tag, data):
        return pack('>I',len(data))+tag+data+pack('>I',crc32(tag+data))
    scan = bytearray()
    for j in range(h):
        line = raw[3*w*j:3*w*(j+1)]
        scan.append(1)
        scan.extend(line[:3])
        scan.extend((a-b)&255 for a,b in zip(line[3:],line))
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',pack('>IIBBBBB',w,h,8,2,0,0,0))+
            chunk(b'IDAT',compress(scan,7))+chunk(b'IEND',b''))


def relief(w,h,height,power):
    # Positive green points along increasing texture V in glTF.
    raw = bytearray()
    for j in range(h):
        for i in range(w):
            p = j*w+i
            x = (height[p-(i>0)]-height[p+(i<w-1)])*power
            y = (height[p-w*(j>0)]-height[p+w*(j<h-1)])*power
            s = 127./sqrt(1.+x*x+y*y)
            raw.extend((round(128+s*x),round(128+s*y),round(128+s)))
    return png(w,h,raw)


def meadow():
    rng = Random(1071)
    macro = noise(W,H,17,22,10)
    clump = noise(W,H,79,103,7)
    fleck = noise(W,H,285,380,2)
    road_dist = field(W,H,225,300,lambda i,j: road(i/3.-50,j/3.-50))
    pad_dist = field(W,H,180,240,lambda i,j: foundation(i/2.4-50,j/2.4-50))
    raw = bytearray(W*H*3)
    bumps = bytearray((W//2)*(H//2))
    tile = [rng.random() for _ in range(4096)]
    for j in range(H):
        z = j*100/H-50.
        coast = lip(z)
        row_wobble = .078*sin(z*.97)
        for i in range(W):
            p = j*W+i
            x = i*WORLD_W/W-50.
            a,b,c = macro[p],clump[p],fleck[p]
            grain = rng.random()-.5
            edge = road_dist[p]+.37*b+.19*c+.072*grain
            wall = pad_dist[p]
            drill = max(0.,x-11.8,-x+1.,z-16.,5.-z)
            dry = max(smooth(1.-edge*.48),smooth(1.-wall*.37),
                      .79*smooth(1.-drill*.38),smooth((x-coast+2.35)*.47))
            dry = smooth(dry+.39*a+.36*b+.23*c+.22*grain)
            sun = a*.46+b*.32+c*.29+grain*.25
            r = 116+sun*137
            g = 130+sun*87
            blue = 69+sun*62
            dirt = a*26+b*21+c*21+grain*21
            r += (186+dirt-r)*dry
            g += (135+dirt-g)*dry
            blue += (86+dirt*.78-blue)*dry
            bump = 123+grain*13+c*12
            if edge<.72 or wall<.91:
                # Staggered blocks. Wear depends on whole stones as well as local grit.
                v = (z+.083*sin(x*.72)+c*.014)/.321
                line = floor(v)
                u = (x+row_wobble+c*.017)/.453+.471*(line%2)+tile[line&4095]*.32
                slab = tile[(line*251+floor(u)*73)&4095]
                seam = min(abs((u+.5)%1.-.5)*1.32,abs((v+.5)%1.-.5))
                bevel = smooth((seam-.007)*10.)
                broken = (.48-slab)*.71+.21*b+.13*c
                coverage = max(smooth((.29-edge+broken)*1.64),
                               .83*smooth((.48-wall+broken)*1.51))
                if coverage:
                    val = 116+slab*37+bevel*23+a*13+c*12+grain*23
                    r += (val-r)*coverage
                    g += (val-7.-g)*coverage
                    blue += (val-18.-blue)*coverage
                    bump += (bevel*29.+slab*11.-27.)*coverage
            if edge<.43:
                track = max(0.,1.-abs(edge+.522+.092*b)*7.)*(.093+.048*c)
                r,g,blue = r*(1.-track),g*(1.-track),blue*(1.-track)
            shade = 1.-.32*smooth((.85-wall)*.92)
            if x>coast-1.6:
                fade = smooth((x-coast+1.61)*.71)
                r += (126+dirt-r)*fade
                g += (114+dirt-g)*fade
                blue += (91+dirt-blue)*fade
            raw[3*p:3*p+3] = bytes((channel(r*shade),channel(g*shade),channel(blue*shade)))
            if not (i&1 or j&1):
                bumps[(j//2)*(W//2)+i//2] = channel(bump)
    return png(W,H,raw),relief(W//2,H//2,bumps,.009)

def ocean():
    w,h = 480,1440
    rng = Random(400)
    raw = bytearray()
    bumps = bytearray()
    swell = noise(w,h,47,119,33)
    fine = noise(w,h,195,512,34)
    for j in range(h):
        z = j*100/h-50
        front = lip(z)+1.08+.22*sin(z*1.93)
        path = .37*sin(z*.49)+.13*sin(z*2.7)
        for i in range(w):
            x = 18+i*32/w
            a = swell[j*w+i]
            b = fine[j*w+i]
            d = x-front
            wave = (sin(12.4*z+x*6.4+5.1*a)+.68*sin(17.3*z-4.3*x+6*b)+
                    .51*sin(27.5*z+x+path*7.+b*4.)+.24*sin(x*24.+z*39.))
            depth = smooth((d+path+1.23*a)/12.)
            foam = smooth((1.37-abs(d-.23+path*1.2+a*.66))*1.12+b*.95)*.89
            foam += .31*smooth((.53-abs(d-2.1+path+a))*2.+b)
            light = wave*3.1+a*13+b*8+max(0.,wave-1.42)**2*39
            r = 38-depth*24+light
            g = 143-depth*72+light
            blue = 134-depth*37+light
            f = min(.91,foam*(.75+.39*rng.random()))
            raw.extend((channel(r+(218-r)*f),channel(g+(242-g)*f),channel(blue+(239-blue)*f)))
            bumps.append(channel(124+wave*11.+a*24+b*12))
    return png(w,h,raw),relief(w,h,bumps,.006)


def limestone():
    w,h = 512,256
    rng = Random(748)
    low = noise(w,h,15,23,11)
    crag = noise(w,h,66,79,8)
    grit = noise(w,h,189,142,1)
    raw = bytearray()
    bumps = bytearray()
    for j in range(h):
        for i in range(w):
            k = j*w+i
            a,b,c = low[k],crag[k],grit[k]
            layer = j*.054+.56*sin(i*.026)+.46*a+.22*b
            crack = min(1.,abs(layer-round(layer))*12.3)
            cleft = min(1.,abs(((i*.018+j*.003+b*.092+a*.141+.5)%1.)-.5)*18.)
            val = 104+39*a+34*b+31*c+26*(rng.random()-.5)+23*crack+17*cleft
            raw.extend((channel(val+6),channel(val-2),channel(val-18)))
            bumps.append(channel(91+34*a+35*b+11*c+25*crack+17*cleft))
    return png(w,h,raw),relief(w,h,bumps,.014)


def blades():
    rng = Random(717)
    raw = bytearray()
    for j in range(64):
        for i in range(128):
            golden = i/127.
            t = j/63.
            light = .51+.76*t+rng.random()*.131
            raw.extend((channel((82+118*golden)*light),channel((106+62*golden)*light),
                        channel((46+51*golden)*light)))
    return png(128,64,raw)


def cross(a,b,c):
    x,y,z = b[0]-a[0],b[1]-a[1],b[2]-a[2]
    u,v,w = c[0]-a[0],c[1]-a[1],c[2]-a[2]
    return (y*w-z*v,z*u-x*w,x*v-y*u)


class Surface:
    def __init__(self):
        self.vertices = []
        self.indices = []
        self.normals = []

    def point(self,x,y,z,u,v):
        self.vertices.append((x,y,z,u,v))
        self.normals.append([0.,0.,0.])
        return len(self.vertices)-1

    def tri(self,a,b,c):
        vec = cross(self.vertices[a],self.vertices[b],self.vertices[c])
        if sum(v*v for v in vec)<1e-18:
            return
        self.indices.extend((a,b,c))
        for k in (a,b,c):
            for i in range(3):
                self.normals[k][i] += vec[i]

    def cell(self,a,b,c,d):
        self.tri(a,b,c)
        self.tri(c,d,a)


def land():
    s = Surface()
    nx,nz = 84,200
    for j in range(nz+1):
        z = j*100/nz-50
        end = lip(z)
        for i in range(nx+1):
            x = -50+(end+50)*i/nx
            a = s.point(x,elevation(x,z),z,(x+50)/75.,(z+50)/100.)
            if j and i:
                s.cell(a-nx-2,a-1,a,a-nx-1)
    return s


def sea():
    s = Surface()
    nx,nz = 58,168
    for j in range(nz+1):
        z = j*100/nz-50.
        for i in range(nx+1):
            x = 18+32*i/nx
            y = SEA+.044*sin(x*1.76+z*2.3)+.037*sin(z*1.42-x*.61)+.012*cos(x*3.2+z)
            a = s.point(x,y,z,i/nx,j/nz)
            if j and i:
                s.cell(a-nx-2,a-1,a,a-nx-1)
    return s


def cliff():
    s = Surface()
    rng = Random(123)
    levels = ((0,0),(.21,.17),(.51,.28),(.97,.15),(1.72,.53),(2.2,.43),
              (2.43,.27),(2.81,.59),(3.75,.67),(4.65,.938),(5.66,1.43),(7.81,2.4),(10.,3.7))
    n = len(levels)
    for j in range(201):
        z = j*.5-50
        for i,(drop,ledge) in enumerate(levels):
            x = lip(z)+ledge
            y = elevation(lip(z),z)-drop
            if i:
                x += (.25*sin(2.2*z+.4*i)+rng.uniform(-.135,.19))*min(1.,drop)
                y += min(drop,.93)*(.15*sin(z*.94)+rng.uniform(-.11,.11))
            a = s.point(x,y,z,z*.077,-y*.116)
            if i and j:
                s.cell(a-n-1,a-1,a,a-n)
    return s


def boulder(s,rng,x,y,z,rx,ry,rz):
    angle = rng.random()*tau
    c,sn = cos(angle),sin(angle)
    skew = rng.uniform(-.28,.28)
    sides = rng.randrange(6,10)
    r = [rng.uniform(.77,1.14) for i in range(sides)]
    base = len(s.vertices)
    for j,(scale,h) in enumerate(((.86,-.38),(1.,.17),(.76,.74),(.43,.91))):
        for i in range(sides):
            a = tau*i/sides
            radius = r[i]*scale*rng.uniform(.91,1.08)
            dx = rx*(cos(a)*radius+h*skew)
            dz = rz*sin(a)*radius
            dy = ry*(h+rng.uniform(-.088,.076)+.119*cos(a))
            u = .081*dx+.046*dz+.062*dy
            v = .091*dz-.107*dy
            s.point(x+dx*c-dz*sn,y+dy,z+dx*sn+dz*c,u+.3,v+.5)
        if j:
            for i in range(sides):
                k = base+j*sides+i
                prev = base+j*sides+(i-1)%sides
                s.cell(prev-sides,prev,k,k-sides)
    top = s.point(x+skew*rx*c,y+ry,z+skew*rx*sn,.3,.393)
    last = base+3*sides
    for i in range(sides):
        s.tri(top,last+(i+1)%sides,last+i)


def outcrops():
    s = Surface()
    rng = Random(1218)
    for group in range(49):
        z = rng.uniform(-46.6,46.6)
        x = lip(z)+rng.uniform(.61,4.5)
        for j in range(rng.randrange(3,8)):
            r = rng.uniform(.26,1.31) if j else rng.uniform(.95,1.97)
            boulder(s,rng,x+rng.uniform(-1.6,1.6),SEA-r*.351,z+rng.uniform(-1.,1.),r,r*rng.uniform(.54,1.63),r*.78)
    for j in range(102):
        z = rng.uniform(-49.,49.)
        x = lip(z)-rng.uniform(.08,.84)
        if foundation(x,z)>1.17:
            r = rng.uniform(.089,.49)
            boulder(s,rng,x,elevation(x,z)-.06,z,r,r*.75,r*.932)
    for j in range(57):
        x,z = rng.uniform(-47.5,17.),rng.uniform(-47.,47.)
        if foundation(x,z)<4. or road(x,z)<4. or (-23<x<15 and -18<z<20):
            continue
        for i in range(3):
            r = rng.uniform(.32,1.31)
            xx,zz = x+rng.uniform(-.9,.9),z+rng.uniform(-.94,.97)
            boulder(s,rng,xx,elevation(xx,zz)-.18*r,zz,r,r*.861,r*.74)
    return s


def grasses():
    s = Surface()
    rng = Random(12343)
    patches = 0
    for _ in range(5700):
        x,z = rng.uniform(-48.,20.),rng.uniform(-49.,49.)
        d = road(x,z)
        if d<.72 or foundation(x,z)<.71 or (.1<x<12 and 5.<z<17):
            continue
        if d>2.65 and rng.random()>.35:
            continue
        if x>lip(z)-.17:
            continue
        patches += 1
        gold = rng.uniform(.12,.87)
        wide = rng.uniform(.085,.293)
        for i in range(rng.randrange(6,11)):
            a = rng.random()*tau
            cx = x+wide*rng.uniform(-1.,1.)
            cz = z+wide*rng.uniform(-1.,1.)
            base = elevation(cx,cz)-.028
            h = rng.uniform(.118,.364)
            w = h*rng.uniform(.065,.141)
            dx,dz = w*cos(a),w*sin(a)
            u = gold+rng.uniform(-.084,.084)
            k = s.point(cx-dx,base,cz-dz,u-.023,.03)
            s.point(cx+dx,base,cz+dz,u+.023,.03)
            s.point(cx+.041+h*sin(a)*.35,base+h,cz-h*cos(a)*.37,u,.97)
            s.tri(k,k+1,k+2)
        if patches>=1530:
            break
    return s

class Coast:
    def __init__(self):
        self.binary = bytearray()
        self.parts = []
        self.doc = {"asset":{"version":"2.0","generator":"Les Royaumes du Seuil | coast"},
                    "scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0,"name":"Coast"}],
                    "meshes":[{"name":"Coast","primitives":self.parts}],
                    "materials":[],"textures":[],"images":[],"accessors":[],"bufferViews":[]}

    def append(self,key,entry):
        self.doc[key].append(entry)
        return len(self.doc[key])-1

    def view(self,data,target=0):
        self.binary.extend(bytes(-len(self.binary)%4))
        v = {"buffer":0,"byteOffset":len(self.binary),"byteLength":len(data)}
        if target: v["target"] = target
        self.binary.extend(data)
        return self.append("bufferViews",v)

    def tex(self,name,image):
        i = self.append("images",{"name":name,"mimeType":"image/png","bufferView":self.view(image)})
        return {"index":self.append("textures",{"source":i})}

    def material(self,name,rough,image,normal=None):
        mat = {"name":name,"doubleSided":True,"pbrMetallicRoughness":{
            "metallicFactor":0.,"roughnessFactor":rough,"baseColorTexture":self.tex(name+"_Base",image)}}
        if normal:
            mat["normalTexture"] = self.tex(name+"_Normal",normal)
        return self.append("materials",mat)

    def accessor(self,raw,ctype,dims,fmt,**extras):
        return self.append("accessors",{"bufferView":self.view(pack('<'+str(len(raw))+fmt,*raw),
            34963 if dims==1 else 34962),"componentType":ctype,"type":"SCALAR" if dims==1 else "VEC"+str(dims),
            "count":len(raw)//dims,**extras})

    def add(self,s,material):
        xyz,normal,uv = [],[],[]
        assert len(s.vertices)<65535
        for (x,y,z,u,v),(a,b,c) in zip(s.vertices,s.normals):
            xyz.extend((x,y,z))
            uv.extend((u,v))
            mag = sqrt(a*a+b*b+c*c)
            normal.extend((a/mag,b/mag,c/mag))
        attrs = {"POSITION":self.accessor(xyz,5126,3,'f',min=[min(xyz[i::3]) for i in range(3)],
                                          max=[max(xyz[i::3]) for i in range(3)]),
                 "NORMAL":self.accessor(normal,5126,3,'f'),"TEXCOORD_0":self.accessor(uv,5126,2,'f')}
        self.parts.append({"material":material,"attributes":attrs,
                           "indices":self.accessor(s.indices,5123,1,'H')})
        print(self.doc['materials'][material]['name'],len(s.indices)//3,'triangles',
              'cumulative bytes',len(self.binary),flush=True)

    def bytes(self):
        self.binary.extend(bytes(-len(self.binary)%4))
        self.doc["buffers"] = [{"byteLength":len(self.binary)}]
        js = dumps(self.doc,separators=(',',':'),allow_nan=False).encode()
        js += b' '*(-len(js)%4)
        return (pack('<4sIII4s',b'glTF',2,28+len(js)+len(self.binary),len(js),b'JSON')+
                js+pack('<I4s',len(self.binary),b'BIN\0')+self.binary)


def check(data):
    tag,version,size,n,jtag = unpack_from('<4sIII4s',data)
    assert tag==b'glTF' and version==2 and size==len(data) and jtag==b'JSON'
    assert size<=LIMIT, f"{size:,} bytes exceed limit"
    doc = loads(data[20:20+n])
    binary = data[28+n:]
    assert len(binary)==doc['buffers'][0]['byteLength']
    def block(k):
        v = doc['bufferViews'][k]
        a,b = v['byteOffset'],v['byteLength']
        assert a%4==0 and a+b<=len(binary)
        return binary[a:a+b]
    for img in doc['images']:
        p = block(img['bufferView'])
        assert p[:8]==b'\x89PNG\r\n\x1a\n'
        w,h = unpack_from('>2I',p,16)
        n = unpack_from('>I',p,33)[0]
        assert len(decompress(p[41:41+n]))==h*(3*w+1)
    def get(k):
        acc = doc['accessors'][k]
        width = {'VEC3':3,'VEC2':2,'SCALAR':1}[acc['type']]
        fmt = 'H' if acc['componentType']==5123 else 'f'
        return unpack_from('<'+str(acc['count']*width)+fmt,block(acc['bufferView']))
    for i,p in enumerate(doc['meshes'][0]['primitives']):
        v = get(p['attributes']['POSITION'])
        normals = get(p['attributes']['NORMAL'])
        tex = get(p['attributes']['TEXCOORD_0'])
        idx = get(p['indices'])
        assert len(idx)%3==0 and max(idx)<len(v)//3
        assert len(v)==len(normals) and len(tex)*3==len(v)*2
        assert all(isfinite(x) for x in v+normals+tex)
        assert all(abs(a*a+b*b+c*c-1)<.00001 for a,b,c in zip(normals[::3],normals[1::3],normals[2::3]))
        if i==0:
            for x,y,z in zip(v[::3],v[1::3],v[2::3]):
                if foundation(x,z)<=0 or (1<=x<=11 and 6<=z<=16):
                    assert y==0
    print('Verified:',len(data),'bytes,',len(doc['images']),'embedded PNG textures',flush=True)


def build():
    start = perf_counter()
    scene = Coast()
    scene.add(land(),scene.material('MeadowAndStreets',.91,*meadow()))
    scene.add(sea(),scene.material('Strait',.294,*ocean()))
    rock = scene.material('WeatheredLimestone',.84,*limestone())
    scene.add(cliff(),rock)
    scene.add(outcrops(),rock)
    scene.add(grasses(),scene.material('WildGrass',.94,blades()))
    out = scene.bytes()
    check(out)
    path = Path(__file__).with_name('Coast.glb')
    path.write_bytes(out)
    assert path.read_bytes()==out
    print('Generated',path,'in',round(perf_counter()-start,1),'s')


if __name__ == '__main__':
    build()

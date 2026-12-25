
"""Regenerate the deterministic city atlas and validate walkable starts."""
import csv
import math
from collections import Counter, deque
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "Content" / "Vallees"
WIDTH, HEIGHT = 112, 84
STARTS = ((12, 42), (99, 42))
ROWS = [
    ("Vallee.csv", "Vall\u00e9e des Cypr\u00e8s", "vallee", 3.9, 18),
    ("Plateaux.csv", "Hauts Plateaux", "plateaux", -12.3, 60),
    ("Salines.csv", "Delta des Salines", "salines", 8.8, 21),
    ("Istanbul.csv", "Istanbul", "istanbul", 10., 29),
    ("Rome.csv", "Rome", "rome", -4., 58),
    ("Athenes.csv", "Ath\u00e8nes", "athenes", -7., 27),
    ("Paris.csv", "Paris", "paris", 0., 56),
]
SITES = [
    (3, 76, 48, "GrandeCoupole"), (3, 69, 23, "Galata"), (3, 74, 57, "Hippodrome"),
    (4, 69, 45, "Amphitheatre"), (5, 66, 35, "Parthenon"),
    (6, 57, 42, "Cathedrale"),
]
PROMENADES = {
    3: [(89, 48)],
    4: [(66, 37), (43, 55)],
    5: [(40, 63), (55, 39)],
    6: [(65, 32), (46, 53)],
}
HEADERS = ("x", "y", "sol", "hauteur_cm")


def smooth(t):
    t = min(1., max(0., t))
    return t * t * (3. - 2. * t)


def bulge(x, y, h, k, dx, dy):
    return math.exp(-((x - h) / dx) ** 2 - ((y - k) / dy) ** 2)


def distance(x, y, line):
    best = math.inf
    for (a, b), (c, d) in zip(line, line[1:]):
        u, v = c - a, d - b
        t = min(1., max(0., ((x - a) * u + (y - b) * v) / (u * u + v * v)))
        best = min(best, (x - a - t * u) ** 2 + (y - b - t * v) ** 2)
    return math.sqrt(best)


def scenery(number, x, y):
    """Signed distance to water and local hills, before player routes."""
    if number == 0:
        wet = abs(x - 55 - 5.2 * math.sin(y * .095 + .24) - 2.1 * math.cos(y * .16)) - 3.6
        hills = [(21, 7, 16, 13, 1400), (88, 14, 17, 15, 1230), (30, 82, 20, 12, 1110), (92, 75, 16, 13, 1700)]
    elif number == 1:
        wet = abs(x - 56 - 4.9 * math.sin(.095 * y - .7)) - 2.5
        hills = [(24, 2, 24, 20, 1850), (4, 70, 23, 16, 1750), (100, 79, 29, 21, 2070),
                 (108, 8, 17, 15, 1950), (75, 5, 18, 12, 1570)]
    elif number == 2:
        arm1 = 42 + 5.1 * math.sin(y * .084 - .6) - .09 * (y - 42)
        arm2 = 71 + 6.7 * math.sin(y * .074 + 1.1) + .14 * (y - 42)
        wet = min(abs(x - arm1), abs(x - arm2)) - 2.8 - y * .025
        hills = [(5, 2, 25, 16, 550), (107, 77, 16, 15, 810), (107, 2, 13, 12, 660)]
    elif number == 3:
        # West bank of the Bosphorus abuts the peninsula; Galata is north of the Golden Horn.
        strait = distance(x, y, [(91,-8),(98,13),(95,33),(92,48),(94,60),(100,74),(105,91)]) - (8.5 + 2.4 * math.sin(.077 * y))
        horn = distance(x, y, [(25,13),(35,18),(43,25),(53,30),(64,32),(73,34),(92,40)]) - (3.4 + .025 * x)
        marmara = 75.0 - y - 4.0 * math.sin((x - 7) * .074) - 1.3 * math.cos(x * .19)
        wet = min(strait, horn, marmara)
        hills = [(20, 12, 19, 13, 1440), (53, 12, 13, 11, 1040), (67, 22, 8, 8, 1020),
                 (55, 56, 23, 12, 850), (72, 49, 13, 11, 1100), (107, 21, 14, 17, 1790),
                 (104, 57, 14, 11, 970)]
    elif number == 4:
        wet = distance(x, y, [(44, -6), (50, 16), (58, 25), (56, 41), (47, 53), (55, 65), (65, 72), (64, 92)]) - 3.15
        hills = [(16, 14, 19, 9, 950), (85, 15, 26, 18, 1190), (68, 36, 7, 7, 580),
                 (79, 48, 9, 10, 720), (90, 62, 18, 13, 1100), (19, 72, 22, 14, 1250)]
    elif number == 5:
        coast = 72.0 - y + 6.6 * math.sin(x * .088) + 2.2 * math.cos(x * .21)
        harbour = distance(x, y, [(32, 85), (31, 74), (31, 67), (36, 62)]) - 4.8
        brook = distance(x, y, [(52, -7), (50, 18), (58, 37), (48, 60), (53, 78)]) - 1.85
        wet = min(coast, harbour, brook)
        hills = [(29, 17, 16, 15, 1380), (68, 34, 11, 10, 1310), (91, 13, 19, 12, 1850),
                 (106, 57, 17, 10, 1730), (9, 62, 12, 8, 1050)]
    else:
        centre = [(46, -9), (50, 17), (56, 32), (57, 41), (55, 55), (48, 63), (43, 83), (45, 93)]
        branch_a = [(56, 32), (51, 37), (52, 48), (55, 55)]
        branch_b = [(56, 32), (62, 38), (62, 47), (55, 55)]
        if 35 < y < 53:
            wet = min(distance(x, y, branch_a), distance(x, y, branch_b)) - 2.15
        else:
            wet = distance(x, y, centre) - 3.5
        hills = [(23, 11, 20, 12, 1030), (88, 16, 20, 13, 790), (22, 76, 19, 13, 1100),
                 (82, 73, 21, 11, 870)]
    z = 188 + 64 * math.cos(.15 * x + .13 * y) + 52 * math.sin(.22 * y - .06 * x)
    z += sum(amp * bulge(x, y, a, b, rx, ry) for a, b, rx, ry, amp in hills)
    return wet, z


def neighbours(p):
    x, y = p
    return ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))


def reach(grid, origin):
    visited = {origin: 0}
    queue = deque([origin])
    while queue:
        p = queue.popleft()
        for q in neighbours(p):
            if q not in visited and q in grid and grid[q][0] in (0, 3):
                visited[q] = visited[p] + 1
                queue.append(q)
    return visited


def places(number):
    return [(x, y) for i, x, y, _ in SITES if i == number]


# Origin of the south-east facing blocks is their north-west corner.
QUARTIERS=[(3,71,43,11,"Dallage",0),(3,60,42,9,"Place",0),(3,69,46,2,"Passage",0)]
for i,(x,y) in enumerate([(60,42),(62,42),(65,42),(67,42),(60,45),(67,44),
                          (60,48),(63,49),(65,49),(67,49),(71,43),(73,43),
                          (76,43),(79,43),(71,48),(71,51),(73,51),(77,51),
                          (80,51),(80,48),(80,45)]):
    QUARTIERS.append((3,x,y,2,("Konak","Han","Yali","Lokanta")[i%4],(i%4)*90))
QUARTIERS.extend([(3,64,46,1,"Cesme",0),(3,74,49,1,"Cesme",0)])

def emprise(x, y, demi_x, demi_y):
    return {(x + i, y + j) for i in range(-demi_x, demi_x + 1) for j in range(-demi_y, demi_y + 1)}


SOCLES_ISTANBUL = {(76,48): (2,2,620), (69,23): (1,1,920), (74,57): (2,4,430)}
PALAIS = emprise(79,54,1,1)
GARDES = {(x,y) for x in range(77,81) for y in range(58,60)}
ISSUES = {(78,60),(79,60),(78,61),(79,61)} | {(x,y) for x in range(74,81) for y in (51,52)} | {(77,y) for y in range(51,60)}
RESERVES = PALAIS | GARDES | set().union(*(emprise(x,y,u,v) for (x,y),(u,v,_) in SOCLES_ISTANBUL.items()))


def cote_ville(x,y):
    # The seven-hill landscape is compressed to this playable peninsula.
    buttes = [(48,49,6,7,130),(49,59,7,5,170),(55,45,7,5,195),(58,57,7,6,195),
              (65,46,6,6,240),(68,57,7,6,185),(76,48,8,7,435)]
    altitude = 195 + sum(z * bulge(x,y,a,b,u,v) for a,b,u,v,z in buttes)
    return round(195 + (altitude-195) * smooth((67-y)/7))


PROMENADES_HISTORIQUES = [
    (3, 61, 47, 68, 47),
    (3, 64, 42, 64, 45),
    (3, 62.15, 44, 62.15, 48),
    (3, 66, 45.55, 66, 48),
    (3, 63, 48, 68, 48),
    (3, 71, 46, 79, 46),
    (3, 73.75, 45, 73.75, 48),
    (3, 75, 50, 80, 50),
    (3, 78, 45, 78, 49.5),
    (3, 79.18, 49, 79.18, 53),
    (3, 76.1, 50.35, 76.1, 53),
    (3, 60, 44.1, 65, 44.1),
    (3, 43, 47, 59, 47),
    (3, 47, 38, 66, 38),
    (3, 45, 41, 58, 41),
    (3, 43, 51, 60, 51),
    (3, 58, 58, 74, 58),
    (3, 46, 59, 58, 59),
    (3, 62, 54, 76, 54),
    (3, 72, 53, 80, 53),
    (3, 46, 67, 56, 67),
    (3, 58, 67, 65, 67),
    (3, 67, 67, 76, 67),
    (3, 76, 65, 76, 67),
    (3, 50, 65, 50, 67),
    (3, 51, 54, 55, 54),
    (3, 74, 62, 79, 62),
    (3, 68, 59, 80, 59),
]
DESTINATIONS = {(62, 47), (70, 47), (79, 47), (76, 67), (41, 58)}
ENTREES = [(52,37),(68,37),(50,66),(63,66),(76,66),(42,47),(42,58),(82,47),(82,58)]


def cellules_promenees(trajets):
    return {(int(x + i * (u - x) / 100 + .5), int(y + i * (v - y) / 100 + .5))
            for _, x, y, u, v in trajets for i in range(101)}


def degager_trajets(trajets, obstacles):
    resultat = []
    for carte,x,y,u,v in trajets:
        points = [(x+i*(u-x)/100,y+i*(v-y)/100) for i in range(101)]
        debut = None
        for i,p in enumerate(points + [None]):
            if p is not None and (int(p[0]+.5),int(p[1]+.5)) not in obstacles:
                if debut is None:
                    debut = p
            elif debut is not None:
                fin = points[i-1]
                if math.dist(debut,fin) >= .6:
                    resultat.append((carte,*[round(t,4) for t in (*debut,*fin)]))
                debut = None
    return resultat


def desserte(free, origin):
    parents = {origin: None}
    queue = deque([origin])
    while queue:
        p = queue.popleft()
        for q in neighbours(p):
            if q in free and q not in parents:
                parents[q] = p
                queue.append(q)
    return parents


def allees(free):
    paths = []
    promenades = [((43,47),(51,48)), ((53,58),(60,57)),
                  ((65,52),(73,54)), ((74,55),(79,59))]
    for origin, target in promenades:
        if origin not in free or target not in free:
            continue
        parents = desserte(free, origin)
        if target not in parents:
            continue
        steps = [target]
        while steps[-1] != origin:
            steps.append(parents[steps[-1]])
        steps.reverse()
        if len(steps) > 24:
            continue
        turns = [steps[0]]
        for a,b,c in zip(steps, steps[1:], steps[2:]):
            if (b[0]-a[0], b[1]-a[1]) != (c[0]-b[0], c[1]-b[1]):
                turns.append(b)
        turns.append(steps[-1])
        for a,b in zip(turns, turns[1:]):
            if a != b:
                paths.append((3,*a,*b))
    return paths


def capitale():
    from random import Random
    rand=Random(1453)
    lots=[(3,x,y,10,'Forum',0) for x in range(42,82,10) for y in range(37,67,10)]
    busy=set()
    def lot(x,y,kind,size=1,angle=0):
        footprint={(a,b) for a in range(x,x+size) for b in range(y,y+size)}
        assert not busy.intersection(footprint),(x,y,kind)
        busy.update(footprint)
        lots.append((3,x,y,size,kind,angle))
    for _,x,y,size,name,angle in QUARTIERS[3:]:
        lot(x,y,name,size,angle)
    # Continuous crenellated walls. The arches are traversable.
    for y in [37,66]:
        for x in range(42,83):
            gates=(50,63,76) if y==66 else (52,68)
            if any(abs(x-g)<=1 for g in gates):
                if x in gates:lots.append((3,x,y,1,'Seuil',0))
                continue
            tower=x in [42,82,57,72] or any(abs(x-g)==2 for g in gates)
            lot(x,y,'Bastion' if tower else 'Courtine')
    for x in [42,82]:
        for y in range(38,66):
            if min(abs(y-47),abs(y-58))<=1:
                if y in [47,58]:lots.append((3,x,y,1,'Seuil',90))
                continue
            lot(x,y,'Bastion' if y in [41,45,49,54,56,60,64] else 'Courtine',1,90)
    for x,y in [(51,42),(57,53),(70,60),(46,61),(74,39),(62,39)]:
        lot(x,y,'Bains',2)
    facades=['MaisonRose','MaisonOcre','MaisonSaule','MaisonBleue','Konak','Han','Yali','Lokanta']
    for y in [39,42,44,49,52,55,60,63]:
        for x in [44,46,49,53,55,58,60,64,66,69,72,74,78,80]:
            if (59<=x<=68 and 42<=y<=50) or (x>=69 and y in [42,44,49,52]):continue
            if any((x+i,y+j) in busy for i in range(-1,2) for j in range(2)):continue
            if rand.random()<.08:continue
            lot(x,y,rand.choice(facades),2,90*rand.randrange(4))
    for x,y in [(45,54),(48,42),(64,56),(74,61),(52,56),(59,62),(68,42)]:
        if (x,y) not in busy:lot(x,y,'Cesme')
    for y in [57,64,39,45,50]:
        for x in [44,47,54,58,60,65,68,72,78,80]:
            if y in (45,50) and x>=58:continue
            if (x,y) not in busy and rand.random()<.6:lot(x,y,'Etal',1,90*rand.randrange(2))
    for x in range(42,83):
        lots.append((3,x,67,1,'Quai',0))
        if x%4==0 and x not in (76,80):lot(x,65,'Fret')
    for x in [46,55,65,74,80]:
        for y in range(68,73 if x%2 else 72):
            lots.append((3,x,y,1,'Ponton',0))
    for x,y,kind,angle in [(50,70,'Galere',0),(60,71,'Galere',8),(70,70,'Felouque',-12),
                           (77,70,'Felouque',10),(56,76,'Felouque',-21),(73,77,'Galere',18)]:
        lots.append((3,x,y,1,kind,angle))
    def empreinte_lot(ligne):
        _,x,y,n,_,_ = ligne
        return {(x+i,y+j) for i in range(n) for j in range(n)}

    lots = [lot for lot in lots if lot[4] in ("Forum","Quai","Ponton","Galere","Felouque")
            or not (empreinte_lot(lot) & (RESERVES | ISSUES))]
    busy = set().union(*(empreinte_lot(lot) for lot in lots if lot[4] != "Forum"))
    anciennes_rues = degager_trajets(PROMENADES_HISTORIQUES, RESERVES)
    reserved = cellules_promenees(anciennes_rues) | DESTINATIONS | RESERVES | ISSUES
    for a,b in ENTREES:
        reserved.update((x,y) for x in range(a-2,a+3) for y in range(b-2,b+3))
    sites = RESERVES
    interior = {(x,y) for x in range(43,82) for y in range(38,66)}
    free = interior - busy - sites
    courtyards = [(47,44),(51,51),(56,47),(59,59),(67,59),(72,62),
                  (77,58),(78,63),(70,42),(79,41),(46,62),(61,56)]
    jardins = set()
    for a,b in courtyards:
        candidates = sorted((p for p in free-reserved-jardins
                             if abs(p[0]-a)+abs(p[1]-b)<=2
                             and 44<=p[0]<=80 and 39<=p[1]<=64),
                            key=lambda p: (abs(p[0]-a)+abs(p[1]-b),p))
        if candidates:
            x,y = candidates[0]
            jardins.add((x,y))
            lots.append((3,x,y,1,"Jardin",0))
    reserved |= jardins

    # Preserve the old street network and fill vacant parcels from the edges inward.
    start = (43,47)
    prior = set(desserte(free, start))
    candidates = [(x,y) for x,y in sorted(free) if x<=80 and y<=64]
    rand.shuffle(candidates)
    added = 0
    for x,y in candidates:
        footprint = {(x+i,y+j) for i in range(2) for j in range(2)}
        if not footprint <= free or footprint & reserved:
            continue
        previous = prior - footprint
        after = free - footprint
        if not previous <= desserte(after,start).keys():
            continue
        lot(x,y,rand.choice(facades),2,90*rand.randrange(4))
        free, prior = after, previous
        added += 1
        if added >= 24:
            break

    trajets = anciennes_rues + allees(free-jardins)
    print("Istanbul", len(lots), "entries,", added, "new houses,", len(jardins), "gardens,", len(trajets), "walks")
    # Terraced settlement on the northern bank, clear of the tower's footprint.
    for j,(x,y) in enumerate([(62,20),(65,21),(65,24),(68,18),(71,18),(73,21),(76,22),(73,24),(76,25),(79,23)]):
        lots.append((3,x,y,2,("Konak","Han","Yali")[j%3],(j%4)*90))
    return lots, trajets


QUARTIERS, TRAJETS = capitale()


def urbaniser(number,grid,forbidden):
    blocks=set()
    for n,x,y,size,name,angle in QUARTIERS:
        if n!=number:continue
        if name in ('Ponton','Felouque','Galere','Seuil','Jardin'):continue
        if y<30:
            level=grid[x,y][1]
            for p in ((x,y),(x+1,y),(x,y+1),(x+1,y+1)):
                assert p not in forbidden and grid[p][0]!=1, p
                grid[p]=(2,level)
                forbidden.add(p)
            continue
        paving=name in ('Forum','Quai')
        base = cote_ville(x + (size-1)/2,y + (size-1)/2)
        for a in range(x,x+size):
            for b in range(y,y+size):
                p=a,b
                if paving:
                    if p in forbidden:continue
                    grid[p]=(0,195 if name == "Quai" else cote_ville(a,b))
                    forbidden.add(p)
                else:
                    if a==82:forbidden.add(p)
                    assert p in forbidden and (grid[p][0]==0 or a==82) and p not in blocks,p
                    blocks.add(p)
                    grid[p]=(2,base)
    if blocks:
        for x,y in list(forbidden):
            for a,b in neighbours((x,y)):
                kind,z=grid[a,b]
                if (a,b) not in forbidden and kind!=1:
                    grid[a,b]=(0,cote_ville(a,b))
        for x in range(42,83):
            for y in range(68,84):grid[x,y]=(1,-130)
        for y in range(68,84):
            for x in range(83,89):
                if y>76 or x<86:grid[x,y]=(1,-130)
        for y in range(38,66):
            if grid[82,y][0]!=2:
                grid[82,y]=(0,cote_ville(82,y))
                forbidden.add((82,y))
        for p in PALAIS | GARDES:
            grid[p] = (0, 495 if p in PALAIS else cote_ville(*p))
            forbidden.add(p)
        reachable=reach(grid,STARTS[0])
        assert all(p in reachable for p in forbidden if grid[p][0]==0),[p for p in forbidden if grid[p][0]==0 and p not in reachable][:9]
        assert DESTINATIONS <= reachable.keys()
        assert cellules_promenees(TRAJETS) <= reachable.keys()
        assert cellules_promenees(TRAJETS) <= {p for p in forbidden if grid[p][0] == 0}
        print('Istanbul',len(blocks),'occupied, all streets connected')

def generate(number, amplitude, other_crossing, libre=False):
    sites = [] if libre else places(number)
    marches = [] if libre else PROMENADES.get(number, [])
    grid = {}
    for y in range(HEIGHT):
        for x in range(WIDTH):
            wet, z = scenery(number, x, y)
            start = min(math.hypot(x - a, y - b) for a, b in STARTS)
            road = abs(y - 42. - amplitude * math.sin((x - 12) * math.pi / 87))
            centre_road = 12 <= x <= 99
            poi = min((math.hypot(x - a, y - b) for a, b in sites + marches), default=100.)
            if centre_road:
                z = 175. + (z - 175.) * smooth((road - 2.15) / 4.8)
            z = 170. + (z - 170.) * smooth((start - 8.2) / 5.2)
            z = 195. + (z - 195.) * smooth((poi - 2.2) / 4.1)
            z = -130. + (z + 130.) * smooth((wet + .28) / 4.6)
            kind = 0
            if wet < 0:
                main = centre_road and road < (3.8 if number == 6 else 2.5)
                second = abs(y - other_crossing) < 1.7 and 27 <= x <= 95
                kind, z = (3, -73.) if main or second else (1, -130. + 76. * max(-2.0, wet))
            elif z > (760. if number in (1, 3, 5) else 680.):
                kind = 2
            elif start > 16.0 and poi > 4.5 and wet >= 1.25 and (not centre_road or road > 3.4):
                patch = .52 * math.sin(.17 * x + .25 * y) + .32 * math.cos(.36 * y - .19 * x) + .22 * math.sin(x * 13.16 + y * 7.89)
                if patch > .65:
                    kind = 4
            if min(abs(x-a) + abs(y-b) for a,b in STARTS) <= 12:
                kind, z = 0, 170.
            grid[x, y] = (kind, round(z))

    forbidden = set()
    for x, y in sites:
        default = (1, 1, 295 if number == 5 else 195)
        demi_x, demi_y, base_z = SOCLES_ISTANBUL.get((x,y), default) if number == 3 else default
        for p in emprise(x,y,demi_x,demi_y):
            grid[p] = (2, base_z)
            forbidden.add(p)

    if number==3 and not libre:
        for x in range(58,83):
            for y in range(15,29):
                kind,z=grid[x,y]
                if (x,y) in forbidden or kind in (1,3):continue
                dist=math.hypot((x-69)*.56, y-23)
                grid[x,y]=(kind,round(max(z,920-150*max(0,dist-1))))
    if not libre: urbaniser(number,grid,forbidden)
    for x, y in marches:
        kind, z = grid[x, y]
        grid[x, y] = (0, max(88, z))
        forbidden.add((x, y))

    for (bx, by), side in zip(STARTS, (1, -1)):
        for kind, dx, dy in [(4, 6, -3), (5, 2, 6), (6, -4, 6), (7, -4, -6)]:
            for a, b in [(0, 0), (0, 1), (1, 0), (1, 1)]:
                p = (bx + (dx+a)*side, by + dy+b)
                grid[p] = (kind, 170)

    # Central sites are contested by both camps and avoid the road itself.
    accessible = reach(grid, STARTS[0])
    candidates = [p for p, d in accessible.items()
                  if 34 <= p[0] <= 77 and 17 <= p[1] <= 65 and p not in forbidden
                  and grid[p][0] == 0 and grid[p][1] > 45
                  and abs(p[1] - 42. - amplitude * math.sin((p[0] - 12) * math.pi / 87)) > 2]
    targets = [(6, 45, 35), (7, 67, 53), (5, 64, 32), (4, 43, 53)]
    for kind, x, y in targets:
        room = {p for p in candidates if all(q not in forbidden for q in neighbours(p))}
        for p in sorted(room, key=lambda p: ((p[0]-x)**2 + (p[1]-y)**2, p)):
            q = next((q for q in neighbours(p) if q in room and grid[q][0] == 0), None)
            if q is None or grid[p][0] != 0:
                continue
            for node in (p, q):
                grid[node] = (kind, grid[node][1])
            break
        else:
            raise RuntimeError(f"No central resource on map {number}: {kind}")
    return grid


def verify(number, grid):
    assert set(k for k, z in grid.values()) == set(range(8))
    reports = []
    for origin in STARTS:
        d = reach(grid, origin)
        assert all(b in d for b in STARTS)
        assert all(p in d for p in PROMENADES.get(number, [])), (number, origin, PROMENADES.get(number))
        assert any(grid[p][0] == 3 for p in d)
        assert all(grid[x, y] == (0, 170) for x, y in grid if math.hypot(x-origin[0], y-origin[1]) <= 5)
        for x, y in places(number):
            sx, sy, _ = SOCLES_ISTANBUL.get((x,y),(1,1,0)) if number == 3 else (1,1,0)
            socle = emprise(x,y,sx,sy)
            assert all(grid[p][0] == 2 for p in socle)
            assert len({grid[p][1] for p in socle}) == 1
            assert any(q in d for p in socle for q in neighbours(p)), (number, x, y)
        economy = []
        for kind in range(4, 8):
            local = {(x, y) for (x, y), (k, z) in grid.items() if k == kind
                     and abs(x-origin[0]) + abs(y-origin[1]) <= 16}
            paths = [d[q]+1 for p in local for q in neighbours(p) if q in d]
            assert paths and len(local) == 4 and max(min(d[q] for q in neighbours(p) if q in d) for p in local) <= 12, (number, origin, kind, paths, local)
            economy.append(min(paths))
        reports.append(economy)
    assert reports[0] == reports[1], (number, reports)
    return reach(grid, STARTS[0])[STARTS[1]], reports[0]


def save(name, header, rows):
    with (OUT / name).open("w", encoding="utf-8", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(header)
        writer.writerows(rows)


def main():
    from sys import argv
    istanbul_only = '--istanbul-only' in argv
    maps = []
    for number, (filename, name, aspect, amplitude, crossing) in enumerate(ROWS):
        grid = generate(number, amplitude, crossing)
        steps, economy = verify(number, grid)
        print(f"{filename}: base={steps}, resources={economy}, terrain={dict(sorted(Counter(k for k,z in grid.values()).items()))}")
        maps.append((filename, grid))
        if number >= 3:
            virgin = generate(number, amplitude, crossing, True)
            assert STARTS[1] in reach(virgin, STARTS[0])
            maps.append(("Libre"+filename, virgin))
    for filename, grid in maps:
        if istanbul_only and filename not in ('Istanbul.csv','LibreIstanbul.csv'):
            continue
        save(filename, HEADERS, ((x, y, *grid[x, y]) for y in range(HEIGHT) for x in range(WIDTH)))
    save("Quartiers.csv", ("carte","x","y","taille","modele","angle"), QUARTIERS)
    save("Promenades.csv", ("carte","x1","y1","x2","y2"), TRAJETS)
    if not istanbul_only:
        save("Atlas.csv", ("fichier", "nom", "paysage"), (row[:3] for row in ROWS))
    save("Sites.csv", ("carte", "x", "y", "modele"), SITES)


if __name__ == "__main__":
    main()

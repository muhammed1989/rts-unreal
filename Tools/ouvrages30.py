"""Onze ouvrages ottomans. Repère local en cm, cour ouverte côté +Y."""
from math import sin, cos, pi, degrees


def construire(m, n, a):
    if not 1 <= a <= 4:
        raise ValueError(a)
    box, cyl, beam, roof = m.box, m.cyl, m.beam, m.roof
    bois = 'wood' if a == 1 else 'dark'
    pierre = 'light' if a == 4 else 'stone'
    pilier = bois if a < 3 else pierre
    bande = 'blue' if a == 4 else 'oak' if a < 3 else 'light'
    toit = 118 - 12*a

    def frise(x, y, z, w, d):
        box(x, y, z, w+9, d+9, 17, bande)
        for k in (-1, 1):
            box(x, y, z+11*k, w+14, d+14, 5, pilier)
        if a == 4:
            for j in range(int(w//32)):
                box(x-w/2+17+32*j, y+d/2+5, z, 7, 3, 10, 'white')

    def corps(x, y, z, w, d, h, baies=0):
        # Pans de bois et contreventements des premiers âges.
        if a < 3:
            box(x, y, z+h/2, w, d, h, 'oak' if a == 1 else 'plaster')
            for k in (-1, 1):
                for l in (-1, 1):
                    box(x+k*w/2, y+l*d/2, z+h/2, 14, 14, h, bois)
                for j in range(3):
                    beam((x+k*w/2, y-d/2+j*d/3, z+9),
                         (x+k*w/2, y-d/2+(j+1)*d/3, z+h-9), 6, bois)
                    box(x+k*w/2, y-d/2+j*d/3, z+h/2, 11, 12, h, bois)
            box(x, y, z+6, w+14, d+14, 14, bois)
        else:
            m.wall(x, y, z, w, d, h)
        frise(x, y, z+h-16, w, d)
        for j in range(baies):
            xx = x+w*((j+.5)/baies-.5)
            m.window(xx, y+d/2+2, z+h*.16, min(49, w/baies*.52), h*.54)
            if a < 3 and j:
                box(xx-w/baies/2, y+d/2, z+h/2, 12, 14, h, bois)

    def porte(x, y, z, w, h):
        box(x, y, z+h*.43, w, 9, h*.86, 'dark')
        for j in range(7):
            box(x+w*((j+.5)/7-.5), y+6, z+h*.42, w/7-2, 6, h*.84, 'wood')
        for k in (1, 3):
            box(x, y+10, z+h*.2*k, w, 4, 8, 'iron')
        if a >= 3:
            m.arch(x, y+13, z, w+22, h, 22)
        else:
            for k in (-1, 1):
                box(x+k*w/2, y+9, z+h/2, 13, 16, h, bois)
            box(x, y+10, z+h*.9, w+32, 21, 17, bois)

    def galerie(x, y, z, w, d, h, nb):
        # Portique ouvert, jambages, sablières et mur de fond.
        box(x, y-d/2, z+h/2, w, 17, h, 'wood' if a == 1 else pierre)
        box(x, y, z+h-5, w+13, d+14, 15, bois)
        frise(x, y, z+h-21, w, d)
        for j in range(nb+1):
            xx = x-w/2+j*w/nb
            for yy in (y-d/2, y+d/2):
                box(xx, yy, z+h/2, 17, 18, h, pilier)
                box(xx, yy, z+12, 25, 26, 24, pierre)
                box(xx, yy, z+h-37, 27, 24, 11, pilier)
            if a >= 3 and j < nb:
                m.arch(xx+w/(2*nb), y+d/2, z, w/nb, h-26, 20)
            elif a < 3:
                for k in (-1, 1):
                    if 0 <= j+k <= nb:
                        beam((xx, y+d/2, z+h-76), (xx+k*41, y+d/2, z+h-19), 6, bois)

    def escalier(x, y, w, h, longueur, nb=7):
        for j in range(nb):
            hh = h*(nb-j)/nb
            box(x, y+(j+.5)*longueur/nb, hh/2, w, longueur/nb+1, hh, pilier)

    def cloture(p, q, nb, h=78):
        x, y = p
        u, v = q
        for j in range(nb+1):
            box(x+(u-x)*j/nb, y+(v-y)*j/nb, h/2, 16, 16, h, pilier)
        if a >= 3:
            box((x+u)/2, (y+v)/2, h*.34, abs(x-u)+6, abs(y-v)+6, h*.68, pierre)
        for z in (.33, .77):
            beam((x, y, h*z), (u, v, h*z), 5, bande)

    def fanion(x, y, z):
        cyl(x, y, z, 4, 146, 'wood', 8)
        m.ball(x, y, z+148, 6, 6, 8, 'gold')
        for j in range(7):
            box(x+6+10*j, y+5*sin(j), z+114+4*cos(j), 11, 6, 46-2*j, 'white' if n == 15 else 'red')

    def buches(x, y, quantite):
        for j in range(quantite):
            for i in range(quantite-j):
                xx = x+(i-(quantite-j-1)/2)*30
                z = 15+j*26
                beam((xx, y-94, z), (xx, y+94, z), 15, 'wood' if i%2 else 'dark')
                beam((xx, y+93, z), (xx, y+98, z), 12, 'oak')

    def treuil(x, y, z):
        for k in (-1, 1):
            beam((x+44*k, y, z), (x+44*k, y, z+174), 9, bois)
            beam((x+44*k, y-71, z), (x+44*k, y, z+129), 7, 'wood')
        beam((x-59, y, z+146), (x+59, y, z+146), 13, 'iron')
        beam((x, y-61, z+117), (x, y+98, z+196), 8, 'oak')
        beam((x, y+93, z+193), (x, y+93, z+65), 2.8, 'oak')
        cyl(x, y+93, z+31, 24, 36, 'dark', 10, 30)
        cyl(x, y+93, z+60, 31, 5, 'iron', 10)

    def canon(x, y, z, t, e):
        # Affût orientable, tourillons, renforts, bouche et âme.
        def p(l, r=0, h=0):
            return (x+e*(l*sin(t)+r*cos(t)), y+e*(l*cos(t)-r*sin(t)), z+e*(h+l*.09))
        box(x, y, z-e*35, 90*e, 114*e, 29*e, 'dark', -degrees(t))
        for k in (-1, 1):
            box(*p(0, 29*k, -19), 14*e, 101*e, 52*e, 'wood', -degrees(t))
            for l in (-36, 36):
                m.tube(p(l, 36*k, -34), p(l, 47*k, -34), 21*e, 'iron')
        m.tube(p(-58), p(99), 24*e, 'gold' if a == 4 else 'iron')
        for l in (-58, -37, 24, 86):
            m.tube(p(l), p(l+9), 29*e, 'dark' if a < 3 else 'oak')
        m.tube(p(98), p(101), 18*e, 'black')

    if n in (3, 4, 5):
        h = 163+9*a
        galerie(0, -193, 0, 620, 238, h, 5 if n == 5 else 4)
        if n == 4:
            galerie(0, -193, h, 620, 238, 137, 5)
            cloture((-334, 321), (-60, 321), 4)
            cloture((65, 321), (334, 321), 4)
            escalier(-207, -61, 110, h, 151)
            for k in (-1, 1):
                beam((-207+57*k, -62, h+51), (-207+57*k, 90, 50), 5, bois)
                box(-207+57*k, 90, 25, 9, 9, 50, bois)
            for j in range(3):
                y = 16+106*j
                beam((298, y, 0), (282, y, 124), 6, bois)
                beam((253, y, 0), (282, y, 110), 6, bois)
                for k, c in enumerate(('wood','straw','red','white','red')):
                    beam((285-k*5, y, 97), (278-k*5, y, 97), 48-k*10, c)
                for l in range(3):
                    beam((-47+l*68, y-43, 3), (-47+l*68, y+16, 3), 2, 'oak')
            for x in (-274, -143, 0, 143, 274):
                box(x, -72, h+29, 13, 16, 56, bois)
            box(0, -69, h+54, 621, 11, 9, bois)
            if a >= 2:
                fanion(298, 307, 74)
            if a == 4:
                m.banner(-305, -47, h+117)
            roof(0, -193, h+137, 677, 303, toit)
        elif n == 3:
            corps(0, -193, h, 620, 238, 131, 7)
            roof(0, -193, h+131, 670, 280, toit)
            corps(-233, 86, 0, 166, 339, h+42, 1)
            roof(-233, 86, h+42, 211, 389, toit*.74)
            m.wall(316, 91, 0, 35, 442, 113)
            for k in (-1, 1):
                m.wall(202*k, 300, 0, 249, 39, 124)
                roof(202*k, 300, 124, 261, 78, 35)
                m.banner(107*k, 329, 138)
            if a >= 2:
                m.arch(0, 300, 0, 170, 192, 49)
                roof(0, 300, 192, 219, 97, 51)
            else:
                cloture((-73, 300), (73, 300), 8, 118)
            # Grand chaudron de la garnison, trépied et râtelier de lances.
            for k in (-1, 1):
                beam((89+k*55, 74, 0), (89+k*32, 74, 89), 6, 'iron')
            cyl(89, 74, 25, 31, 59, 'dark', 20, 54)
            cyl(89, 74, 81, 57, 8, 'gold', 20)
            cyl(89, 74, 89, 49, 2, 'black')
            for j in range(6):
                beam((-121, 21+j*30, 0), (-138, 21+j*30, 147), 3, 'oak')
                cyl(-138, 21+j*30, 147, 6, 22, 'iron', 6, 0)
            m.barrel(246, 204, 0)
        else:
            corps(0, -193, h, 620, 238, 86, 6)
            roof(0, -193, h+86, 673, 306, toit)
            corps(249, 48, 0, 132, 235, h, 1)
            roof(249, 48, h, 192, 279, toit*.69)
            for j in range(5):
                x = -248+j*124
                box(x, -107, 39, 101, 12, 73, 'wood')
                for k in (-1, 1):
                    box(x, -99, 40+k*26, 102, 6, 7, 'dark')
                if j%2 == 0:
                    m.ball(x, -140, 107, 27, 44, 37, 'dark')
                    beam((x, -109, 112), (x, -72, 93), 17, 'wood')
                    for k in (-1, 1):
                        cyl(x+10*k, -117, 129, 6, 18, 'dark', 6, 1)
            cloture((-322, -65), (-322, 310), 5)
            for k in (-1, 1):
                cloture((k*78, 310), (k*322, 310), 3)
            cloture((322, 178), (322, 310), 2)
            box(-252, 144, 30, 76, 182, 59, bois)
            box(-252, 144, 60, 63, 168, 4, 'water')
            for x in (161, 225):
                cyl(x, 236, 0, 30, 62, 'straw')
                cyl(x, 236, 29, 31, 6, bois)
            if a >= 3:
                m.banner(173, -48, h+12)

    elif n in (6, 9, 12):
        # Les ateliers partagent le portique, mais pas leur outillage.
        galerie(-104, -105, 0, 381, 344, 210, 3)
        if n == 12 and a < 4:
            galerie(-104, -105, 210, 381, 344, 147, 3)
            for z in (245, 281):
                box(-104, 71, z, 394, 10, 9, bois)
        else:
            corps(-104, -105, 210, 381, 344, 147, 4)
        roof(-104, -105, 357, 445, 411, toit+22)
        box(-96, -71, 48, 221, 80, 14, 'oak')
        for x in (-184, -12):
            box(x, -71, 23, 16, 69, 46, bois)
        if n == 12:
            galerie(213, -115, 0, 181, 283, 181, 1)
            roof(213, -115, 181, 230, 316, 63)
            buches(-246, 216, 5)
            buches(242, 188, 4)
            for x in (-74, 58):
                for k in (-1, 1):
                    beam((x+44*k, 194, 0), (x-29*k, 194, 82), 8, bois)
            beam((-132, 194, 68), (128, 194, 68), 22, 'wood')
            for j in range(7):
                box(-7, 283, 5+j*9, 216, 44, 8, 'oak' if j%2 else 'wood')
            for j in range(5):
                box(186+j*21, -152, 71, 16, 92, 142, 'oak' if j%2 else 'wood')
        else:
            x = 181
            cyl(x, -154, 0, 105, 138, 'brick', 8, 77)
            cyl(x, -154, 138, 77, 103, 'brick', 8, 36)
            box(x, -154, 362, 71, 71, 264, 'brick' if a < 3 else pierre)
            for z in (257, 396, 481):
                box(x, -154, z, 85, 85, 16, 'iron' if a < 4 else 'blue')
            box(x, -154, 494, 54, 54, 4, 'black')
            m.arch(x, -61, 0, 119, 122, 33)
            box(x, -52, 48, 81, 11, 92, 'black')
            for j in range(-2, 3):
                cyl(x+j*13, -40, 6, 11, 43+30*cos(j*2), 'red', 7, 1)
                cyl(x+j*13, -31, 5, 8, 28+16*cos(j*2), 'gold', 7, 1)
            if n == 6:
                treuil(258, 96, 0)
                canon(-51, 185, 53, -.37, 1)
                for j in range(3):
                    for i in range(3-j):
                        m.ball(-262+i*26+j*13, 261, 13+j*23, 13, 13, 13, 'iron')
                for j in range(3):
                    m.barrel(-252, 107+j*46, 0)
            else:
                galerie(207, -4, 0, 203, 202, 201, 1)
                roof(207, -4, 201, 251, 241, 53)
                cyl(-113, 197, 0, 39, 61, 'wood', 12)
                box(-113, 197, 74, 44, 38, 28, 'iron')
                box(-113, 197, 89, 84, 48, 12, 'iron')
                beam((-172, 197, 84), (-144, 197, 84), 9, 'iron')
                box(160, 221, 24, 132, 81, 48, bois)
                for j in range(5):
                    box(110+j*25, 221, 56, 20, 77, 15, 'iron')
                m.barrel(-273, 146, 0)
                m.barrel(-246, 240, 0)

    elif n == 8:
        # Médersa en L, tour d'observation et sphère armillaire.
        for x, y, w, d, b in ((0,-196,601,216,6), (-190,89,217,339,2)):
            galerie(x, y, 0, w, d, 184, b)
            corps(x, y, 184, w, d, 159, b)
            roof(x, y, 343, w+51, d+51, toit)
        corps(-186, -182, 329, 188, 174, 225, 2)
        box(-186, -182, 559, 231, 220, 21, pierre)
        cyl(-186, -182, 566, 49, 39, 'gold', 16, 21)
        for t in (0, pi/3, 2*pi/3):
            for j in range(20):
                def anneau(u):
                    return (-186+78*cos(u)*cos(t), -182+78*cos(u)*sin(t), 676+78*sin(u))
                beam(anneau(j*pi/10), anneau((j+1)*pi/10), 4, 'gold')
        m.ball(-186, -182, 676, 26, 26, 26, 'gold')
        beam((-234,-182,596), (-138,-182,756), 4, 'gold')
        cyl(85, 136, 0, 80, 32, pierre, 12)
        cyl(85, 136, 32, 69, 4, 'water', 12)
        cyl(85, 136, 36, 16, 54, pierre, 12, 9)
        cyl(85, 136, 90, 14, 14, pierre, 12, 37)
        for x, y in ((-44,269), (260,214), (260,32)):
            box(x, y, 18, 88, 88, 36, pierre)
            m.ball(x, y, 51, 38, 36, 34, 'green')
            if a >= 2:
                cyl(x, y, 59, 24, 106, 'green', 9, 2)

    elif n == 13:
        # Galerie de mine, chevalement et voie étroite.
        x = -115
        for k in (-1, 1):
            m.wall(x+146*k, -86, 0, 89, 341, 255)
            box(x+66*k, 86, 8, 11, 525, 16, 'iron')
        for j in range(12):
            box(x, -156+j*43, 4, 188, 15, 8, 'dark')
        box(x, -247, 126, 223, 19, 252, 'black')
        m.arch(x, 41, 0, 259, 245, 87)
        box(x, -88, 255, 397, 368, 31, pierre)
        frise(x, -88, 256, 397, 368)
        treuil(x, -32, 272)
        corps(177, -124, 0, 203, 283, 265, 1)
        corps(177, -124, 265, 203, 283, 183, 2)
        roof(177, -124, 448, 265, 329, toit)
        corps(191, 129, 0, 188, 203, 141, 0)
        porte(191, 232, 0, 88, 128)
        roof(191, 129, 141, 237, 247, toit*.74)
        for k in (-1, 1):
            for y in (103, 189):
                beam((x+54*k,y,33), (x+77*k,y,33), 19, 'iron')
        box(x, 146, 71, 121, 142, 59, 'dark')
        for z in (53, 89):
            box(x, 146, z, 129, 149, 7, 'iron')
        for j in range(9):
            m.ball(x+32*(j%3-1), 146+39*(j//3-1), 101+12*cos(j), 23, 21, 19, 'gold' if j%3 else 'stone')
        for j in range(10):
            m.ball(169+69*cos(j*2), 294+31*sin(j), 19+7*cos(j), 24, 24, 23, 'gold' if j%2 else 'stone')

    elif n == 15:
        m.wall(0, 0, 0, 263, 263, 293)
        porte(0, 133, 0, 114, 215)
        corps(0, 0, 293, 235, 235, 342, 1)
        for k in (-1, 1):
            box(k*120, 0, 469, 9, 34, 128, 'black')
            for l in (-1, 1):
                beam((k*112, l*112, 550), (k*151, l*151, 645), 13, bois)
        box(0, 0, 646, 327, 327, 28, bois)
        for k in (-1, 1):
            for j in range(6):
                p = -150+60*j
                for x,y in ((p,k*150),(k*150,p)):
                    box(x,y,705,12,12,97,bois)
                    if j in (0,5):
                        box(x,y,766,19,19,216,bois)
            for z in (668, 743, 861):
                box(0,k*150,z,312,17,14,bois)
                box(k*150,0,z,17,312,14,bois)
        if a == 1:
            box(0, 0, 757, 283, 283, 210, 'wood')
            m.window(0, 146, 701, 52, 117)
        roof(0, 0, 873, 398, 398, 233)
        fanion(0, 0, 1092)
        if a == 4:
            for x in (-148, 148):
                m.banner(x, 166, 741)

    elif n == 16:
        h = 146+28*a
        for k in (-1, 1):
            m.wall(k*286, 0, 0, 54, 575, h)
            m.wall(k*173, 286, 0, 223, 57, h)
            m.wall(0, k*286, h-33, 569, 63, 39)
            for j in range(9):
                t = -240+j*60
                box(k*286,t,h+28,49,32,55,pilier)
                box(t,k*286,h+28,32,49,55,pilier)
        m.wall(0, -286, 0, 569, 53, h)
        porte(0, 297, 0, 132, h-21)
        corps(0, -148, 0, 357, 211, h+77, 4)
        corps(0, -148, h+77, 283, 179, 137, 3)
        if a < 3:
            roof(0, -148, h+214, 342, 241, toit)
            roof(0, 286, h+55, 379, 130, 62)
        else:
            m.dome(0, -148, h+214, 113)
        for k in (-1,1):
            for l in (-1,1):
                x,y = k*274,l*274
                z = h+(158 if l<0 else 69)
                if a<3:
                    corps(x,y,0,124,124,z,1)
                    if l<0:
                        roof(x,y,z,159,159,97)
                    continue
                cyl(x,y,0,82,z,pierre,12,74)
                for zz in (24,h-12,z-22):
                    cyl(x,y,zz,81,12,bande,12)
                for j in range(8):
                    t = j*pi/4
                    box(x+71*sin(t),y+71*cos(t),z-61,13,9,47,'black',-45*j)
                    box(x+69*sin(t),y+69*cos(t),z+14,28,21,31,pierre,-45*j)
                if l<0:
                    m.dome(x,y,z,72)
                elif a==4:
                    cyl(x,y,z,83,159,'lead',16,3)
                    cyl(x,y,z+157,4,34,'gold',8,1)
        if a>=3:
            m.banner(107,322,h-14)
            m.banner(-107,322,h-14)

    elif n == 17:
        # Batterie circulaire. Les deux premiers âges sont des extrapolations.
        h = 340+48*a
        cyl(0,0,0,332,125,pierre,32,301)
        cyl(0,0,125,301,h-125,pierre,32,287)
        for i in range(1, int(h/47)):
            z = i*47
            r = 334-z*.25 if z<125 else 303-14*(z-125)/(h-125)
            cyl(0,0,z,r,5,'light' if i%2 else 'stone',32)
        for j in range(12):
            t = j*pi/6
            def radial(r,z):
                return (r*sin(t), r*cos(t), z)
            for rang in range(2 if a==4 else 1):
                z = h-158-rang*195
                box(*radial(296,z), 45,19,71,'black',-j*30)
                for k in (-1,1):
                    box(298*sin(t)+27*k*cos(t),298*cos(t)-27*k*sin(t),z,9,17,82,pierre,-j*30)
                box(*radial(298,z+41),61,21,12,'light',-j*30)
                m.tube(radial(278,z-11),radial(351,z-7),16,'iron')
                m.tube(radial(341,z-8),radial(351,z-7),19,'oak')
                m.tube(radial(350,z-7),radial(354,z-7),12,'black')
        cyl(0,0,h-51,303,29,bande,32)
        cyl(0,0,h-22,315,24,pierre,32)
        cyl(0,0,h+2,285,4,'wood' if a<4 else 'stone',32)
        for j in range(32):
            t = j*pi/16
            x,y = 299*sin(t),299*cos(t)
            box(x,y,h+34,61,41,66,pilier,-11.25*j)
            if a<4 or j%2==0:
                box(x,y,h+81,56,41,36,pilier,-11.25*j)
            if a<4 and j%2==0:
                box(x,y,h+56,13,48,119,'dark',-11.25*j)
        canon(0,-12,h+101,0,1.81)
        for x in (-184,184):
            for y in (-83,-15,53):
                m.barrel(x,y,h+6)
        for j in range(3):
            for k in range(3-j):
                m.ball(-182+35*k+j*17,129,h+23+30*j,17,17,17,'iron')
        fanion(91,-254,h+94)
    else:
        raise ValueError(n)

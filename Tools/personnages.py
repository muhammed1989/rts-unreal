from collections import Counter
import json
import math
from pathlib import Path
import struct

import bpy
from mathutils import Vector

OUT = Path(__file__).resolve().parents[1] / "SourceArt" / "Hommes"
OUT.mkdir(parents=True, exist_ok=True)
PI = math.pi

SKIN = (.64, .41, .29)
WARM = (.56, .32, .23)
LIP = (.42, .20, .16)
DARK = (.16, .10, .079)
HAIR = (.17, .109, .077)
STEEL = (.45, .49, .49)
MAIL = (.37, .40, .39)
PATINA = (.22, .26, .26)
TEAL = (.073, .37, .36)
TEAL_D = (.056, .28, .26)
GOLD = (.67, .48, .24)
CREAM = (.78, .73, .58)
LINEN = (.69, .65, .49)
LEATHER = (.35, .218, .135)
APRON = (.41, .25, .143)
WOOD = (.36, .23, .128)
SOLE = (.155, .117, .092)


def srgb(value):
    v = min(1., max(0., value))
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


def bones():
    specs = {
        "root": ((0, 0, 0), (0, 0, .22), None),
        "pelvis": ((0, 0, .89), (0, 0, 1.02), "root"),
        "spine": ((0, 0, 1.02), (0, 0, 1.23), "pelvis"),
        "chest": ((0, 0, 1.23), (0, -.006, 1.43), "spine"),
        "neck": ((0, -.006, 1.43), (0, -.017, 1.53), "chest"),
        "head": ((0, -.017, 1.53), (0, -.012, 1.73), "neck"),
    }
    for side, sign in (("l", 1), ("r", -1)):
        shoulder = (sign * .190, -.002, 1.395)
        elbow = (sign * .262, -.004, 1.165)
        wrist = (sign * .296, -.144, 1.023)
        hand = (sign * .303, -.184, .978)
        hip = (sign * .095, .005, .937)
        knee = (sign * .111, -.009, .494)
        ankle = (sign * .117, .008, .119)
        toe = (sign * .117, -.126, .056)
        segments = [
            ("upperarm", shoulder, elbow, "chest"),
            ("lowerarm", elbow, wrist, "upperarm_" + side),
            ("hand", wrist, hand, "lowerarm_" + side),
            ("thigh", hip, knee, "pelvis"),
            ("calf", knee, ankle, "thigh_" + side),
            ("foot", ankle, toe, "calf_" + side),
        ]
        for name, start, end, parent in segments:
            specs[name + "_" + side] = start, end, parent
    return specs


class Sculpt:
    def __init__(self):
        self.vertices = []
        self.faces = []
        self.colors = []
        self.weights = []

    def point(self, xyz, color, weights, shade=1.):
        self.vertices.append(tuple(xyz))
        self.colors.append(tuple(srgb(c * shade) for c in color) + (1.,))
        self.weights.append({weights: 1.} if isinstance(weights, str) else weights)
        return len(self.vertices) - 1

    def rings(self, sections, count, color_fn, weights_fn, components, close=True, wrap=True):
        base = len(self.vertices)
        for i in range(len(sections)):
            for j in range(count):
                a = 2 * PI * j / (count if wrap else count - 1)
                position = components(i, a)
                c, light = color_fn(i, j, a)
                self.point(position, c, weights_fn(i), light)
        for i in range(len(sections) - 1):
            for j in range(count if wrap else count - 1):
                a = base + i * count + j
                b = base + i * count + (j + 1) % count
                c = b + count
                d = a + count
                self.faces.extend(((a, b, d), (b, c, d)))
        if close:
            last = base + (len(sections) - 1) * count
            for j in range(1, count - 1):
                self.faces.extend(((base, base + j + 1, base + j), (last, last + j, last + j + 1)))

    def loft(self, rings, sides, color, weights, folds=0., checker=0.):
        def position(i, a):
            z, x, y, rx, ry = rings[i]
            drape = 1. + folds * (.61 * math.sin(5 * a + i * .29) + .39 * math.cos(8 * a - i * .84))
            return x + rx * math.cos(a) * drape, y + ry * math.sin(a) * drape, z

        def shade(i, j, a):
            detail = .043 * math.sin(j * 2.6 + i * 1.87) + .035 * math.sin(a * 5 + i * .70)
            weave = checker * (.57 * (-1 if (j + i) % 2 else 1) + .43 * math.sin(j * 5.5 - i * 6.4))
            return color if isinstance(color[0], float) else color[i], 1. + detail + weave

        self.rings(rings, sides, shade, lambda i: weights if isinstance(weights, (str, dict)) else weights[i], position)

    def ellipsoid(self, centre, scale, color, weights, sides=12, latitude=8):
        sides = max(6, sides - 2)
        latitude = max(3, latitude - 2)
        def position(i, a):
            t = -PI * .5 + PI * (i + .05) / (latitude + .1)
            return (centre[0] + scale[0] * math.cos(t) * math.cos(a),
                    centre[1] + scale[1] * math.cos(t) * math.sin(a),
                    centre[2] + scale[2] * math.sin(t))
        self.rings(range(latitude + 1), sides,
                   lambda i, j, a: (color, .92 + .10 * i / latitude + .047 * math.sin(3 * a + i)),
                   lambda i: weights, position)

    def tube(self, a, b, radii, colors, weights, sides=10, folds=.03):
        a, b = Vector(a), Vector(b)
        axis = (b - a).normalized()
        normal = axis.cross(Vector((0., 1., 0.))).normalized()
        if normal.length < .1:
            normal = axis.cross(Vector((1., 0., 0.))).normalized()
        tangent = axis.cross(normal)
        def position(i, angle):
            t, radius = radii[i]
            rx, ry = (radius, radius) if isinstance(radius, (float, int)) else radius
            waviness = 1. + folds * (math.sin(angle * 5. + i) + .42 * math.cos(angle * 3. - i))
            return a.lerp(b, t) + waviness * (normal * rx * math.cos(angle) + tangent * ry * math.sin(angle))

        self.rings(radii, sides,
                   lambda i, j, angle: (colors if isinstance(colors[0], float) else colors[i],
                                        1. + .085 * math.sin(j * 1.79 + i * 2.7)),
                   lambda i: weights if isinstance(weights, (str, dict)) else weights[i], position)

    def plate(self, points, thickness, colors, weight):
        first = len(self.vertices)
        count = len(points)
        for y in (0., thickness):
            for x, depth, z in points:
                self.point((x, depth + y, z), colors[0] if y == 0 else colors[1], weight)
        for j in range(1, count - 1):
            self.faces.extend(((first, first + j, first + j + 1),
                               (first + count, first + count + j + 1, first + count + j)))
        for j in range(count):
            a = first + j
            b = first + (j + 1) % count
            self.faces.extend(((b, a, a + count), (b, a + count, b + count)))


def weight_pair(a, b, t):
    return {a: 1. - t, b: t}


def clothes(m, soldier):
    lower, upper = "pelvis", "spine"
    cloth = TEAL if soldier else LINEN
    profile = [(0.925, 0, .004, .149, .105), (1.016, 0, .003, .144, .102),
               (1.075, 0, .005, .150, .102), (1.145, 0, .004, .158, .109),
               (1.223, 0, -.008, .180, .114), (1.283, 0, -.012, .192, .114),
               (1.347, 0, -.008, .196, .103), (1.391, 0, .001, .154, .082),
               (1.427, 0, -.004, .073, .056)]
    weights = [lower, weight_pair(lower, upper, .33), weight_pair(lower, upper, .74), upper,
               weight_pair(upper, "chest", .37), weight_pair(upper, "chest", .79), "chest", "chest", "chest"]
    m.loft(profile, 26, cloth, weights, .055 if soldier else .11)
    skirt = [(.788, 0, -.005, .181, .126), (.806, 0, -.004, .180, .125),
             (.854, 0, .004, .176, .119), (.914, 0, .002, .167, .118),
             (.985, 0, .002, .154, .109), (1.041, 0, .001, .146, .105)]
    m.loft(skirt, 28, [MAIL, MAIL, PATINA, MAIL, TEAL_D, TEAL_D] if soldier else cloth,
           ["pelvis"] * 4 + [weight_pair("pelvis", "spine", .2), weight_pair("pelvis", "spine", .44)], .075, .15 if soldier else .02)
    belt = [(1.025, 0, .001, .153, .115), (1.032, 0, .001, .157, .118),
            (1.069, 0, .001, .154, .117), (1.076, 0, .001, .151, .114)]
    m.loft(belt, 22, [DARK, LEATHER, LEATHER, DARK], weight_pair("pelvis", "spine", .54), .018)
    buckle_weight = weight_pair("pelvis", "spine", .54)
    m.ellipsoid((.035, -.123, 1.05), (.032, .007, .022), GOLD if soldier else STEEL, buckle_weight, 10, 4)
    m.ellipsoid((.035, -.13, 1.05), (.021, .003, .012), DARK, buckle_weight, 8, 4)
    if soldier:
        m.loft([(1.394, 0, 0, .102, .066), (1.414, 0, -.006, .090, .062), (1.433, 0, -.007, .064, .052)],
               20, [TEAL_D, GOLD, GOLD], "chest", .035)
        for x in (-.122, .122):
            m.tube((x * .66, -.076, 1.37), (x, -.109, 1.157), [(0., .004), (1., .004)], GOLD,
                   [ "chest", weight_pair("chest", "spine", .64)], 6)
        for i in range(5):
            z = 1.124 + i * .04
            m.ellipsoid((0, -.114, z), (.012, .005, .007), GOLD, weight_pair("spine", "chest", .3 + .14 * i), 8, 3)
    else:
        def apron(i, a):
            z, width, depth = [(.716, .152, .131), (.745, .148, .134), (.859, .138, .143),
                               (.978, .130, .128), (1.081, .119, .123), (1.223, .092, .127)][i]
            t = (a / PI) - 1
            return width * t, -depth + .039 * t * t + .008 * math.sin(t * 15 + i), z + .009 * math.cos(t * 8 + i)

        m.rings(range(6), 20, lambda i, j, a: (APRON, .97 + .08 * math.sin(j * .85 + i * .34)),
                lambda i: weights[min(5, i)], apron, close=False, wrap=False)
        for x in (-.074, .074):
            m.tube((x * .79, -.067, 1.407), (x, -.122, 1.205), [(0., .008), (1., .008)],
                   APRON, ["chest", weight_pair("spine", "chest", .6)], 6)
        m.plate([(.029, -.150, .921), (.121, -.139, .924), (.113, -.142, .845),
                 (.041, -.151, .843)], .007, (LEATHER, APRON), "pelvis")


def legs_and_arms(m, specs, soldier):
    for side, sign in (("l", 1), ("r", -1)):
        thigh, calf, foot = (part + "_" + side for part in ("thigh", "calf", "foot"))
        upper, lower, hand = (part + "_" + side for part in ("upperarm", "lowerarm", "hand"))
        hip, knee, _ = specs[thigh]
        _, ankle, _ = specs[calf]
        shoulder, elbow, _ = specs[upper]
        _, wrist, _ = specs[lower]
        _, fingers, _ = specs[hand]
        trousers = (.29, .30, .27) if soldier else (.31, .29, .22)
        m.tube(hip, knee, [(0., (.084, .087)), (.18, (.080, .080)), (.40, (.092, .089)),
                           (.69, (.083, .079)), (.875, (.058, .057)), (1.04, (.053, .059))],
               trousers, [weight_pair("pelvis", thigh, .52), thigh, thigh, thigh, thigh, weight_pair(thigh, calf, .54)], 16, .095)
        m.tube(knee, ankle, [(-.03, (.053, .056)), (.20, (.067, .055)), (.45, (.057, .045)),
                            (.64, (.047, .041)), (.98, (.042, .042)), (1.03, (.044, .044))],
               [trousers, trousers, LEATHER, LEATHER, LEATHER, DARK],
               [weight_pair(thigh, calf, .49), calf, calf, calf, weight_pair(calf, foot, .52), foot], 15, .076)
        for i in range(3):
            z = .238 + i * .045
            x = sign * .115
            m.loft([(z, x, .001, .052, .049), (z + .009, x, .001, .055, .052)],
                   13, DARK if soldier else LEATHER, calf, .048)
        x = sign * .117
        m.loft([(.004, x, -.048, .050, .105), (.018, x, -.052, .053, .110), (.042, x, -.054, .052, .107),
                (.069, x, -.034, .047, .092), (.098, x, -.011, .044, .059), (.135, x, .003, .044, .050)],
               18, [SOLE, SOLE, LEATHER, LEATHER, LEATHER, DARK], foot, .047)
        sleeve = MAIL if soldier else LINEN
        m.tube(shoulder, elbow, [(-.095, .056), (.10, .074), (.31, .067), (.57, .058), (.82, .054), (1.035, .055)],
               sleeve, [weight_pair("chest", upper, .48), upper, upper, upper, upper, weight_pair(upper, lower, .50)],
               17, .083)
        m.tube(elbow, wrist, [(-.052, .054), (.14, .055), (.38, .049), (.59, .043), (.80, .037), (1.011, .030)],
               [sleeve, sleeve, STEEL if soldier else LINEN, LEATHER if soldier else LINEN, LEATHER if soldier else SKIN, SKIN],
               [weight_pair(upper, lower, .55), lower, lower, lower, lower, weight_pair(lower, hand, .49)], 15, .093)
        if soldier:
            for t in (.43, .71):
                m.tube(elbow, wrist, [(t, .044), (t + .047, .045)], GOLD, lower, 13)
        m.tube(wrist, fingers, [(-.065, .030), (.21, (.036, .029)), (.54, (.039, .030)), (.91, (.034, .028)),
                                (1.12, (.019, .025))], SKIN, [weight_pair(lower, hand, .50), hand, hand, hand, hand], 13)
        for i in range(4):
            m.ellipsoid((fingers[0] + sign * .013, fingers[1] - .010 - .013 * i, fingers[2] + .016 - .009 * i),
                        (.022 - .002 * i, .009, .011), SKIN, hand, 8, 4)
        m.ellipsoid((fingers[0] - sign * .024, fingers[1] - .018, fingers[2] + .029), (.019, .012, .023), WARM, hand, 6, 4)


def face(m, soldier):
    m.loft([(1.403, 0, -.001, .055, .050), (1.453, 0, -.008, .046, .044),
            (1.481, 0, -.015, .048, .047), (1.532, 0, -.014, .053, .043)], 18, [WARM, SKIN, SKIN, WARM],
           [weight_pair("chest", "neck", .66), "neck", "neck", weight_pair("neck", "head", .74)])
    profile = [(1.489, 0, -.039, .037, .048), (1.515, 0, -.046, .052, .053),
               (1.547, 0, -.027, .067, .061), (1.575, 0, -.017, .077, .073),
               (1.598, 0, -.014, .080, .070), (1.62, 0, -.006, .076, .071),
               (1.650, 0, -.002, .075, .074), (1.68, 0, .004, .064, .067),
               (1.716, 0, .005, .042, .047)]
    m.loft(profile, 26, [WARM, WARM, SKIN, SKIN, SKIN, SKIN, SKIN, SKIN, SKIN], "head", .028)
    m.loft([(1.481, 0, -.047, .025, .039), (1.496, 0, -.044, .049, .053),
            (1.515, 0, -.035, .060, .070), (1.539, 0, -.027, .065, .066),
            (1.550, 0, -.019, .059, .059)], 22,
           [HAIR, HAIR, HAIR, HAIR, WARM], "head", .105, .11)
    m.ellipsoid((0, -.092, 1.588), (.015, .021, .033), SKIN, "head", 8, 6)
    m.ellipsoid((0, -.111, 1.569), (.019, .016, .014), SKIN, "head", 7, 5)
    m.ellipsoid((0, -.094, 1.535), (.026, .009, .0048), LIP, "head", 10, 5)
    for sign in (-1, 1):
        m.ellipsoid((sign * .082, -.006, 1.586), (.014, .021, .027), WARM, "head", 10, 6)
        m.ellipsoid((sign * .088, -.026, 1.589), (.006, .004, .014), LIP, "head", 8, 5)
        m.ellipsoid((sign * .034, -.082, 1.606), (.023, .009, .013), WARM, "head", 7, 5)
        m.ellipsoid((sign * .034, -.090, 1.607), (.014, .0035, .006), (.69, .65, .55), "head", 9, 6)
        m.ellipsoid((sign * .032, -.093, 1.607), (.0053, .0016, .0053), DARK, "head", 8, 5)
        m.ellipsoid((sign * .034, -.087, 1.621), (.022, .004, .004), HAIR, "head", 9, 4)
        m.ellipsoid((sign * .017, -.107, 1.561), (.0067, .005, .0048), WARM, "head", 8, 4)
        m.ellipsoid((sign * .015, -.101, 1.547), (.020, .008, .007), HAIR, "head", 9, 5)
    if soldier:
        m.loft([(1.597, 0, .002, .084, .080), (1.627, 0, .003, .094, .090),
                (1.678, 0, .009, .100, .094), (1.719, 0, .008, .083, .079),
                (1.762, 0, .012, .051, .054), (1.804, 0, .012, .017, .019),
                (1.829, 0, .011, .005, .005)], 22, [MAIL, MAIL, PATINA, STEEL, STEEL, STEEL, GOLD], "head", .018)
        for stitch in range(3):
            def wrapping(i, a):
                radial = .105 + .006 * math.sin(a * 3. + .3 * stitch) + .003 * math.cos(a * 8.)
                z = 1.646 + .018 * stitch + .013 * math.sin(a + stitch * .55)
                phase = (i - 1.5) * .010
                return ((radial + .005 * math.sin(i * PI / 3)) * math.cos(a),
                        .001 + (radial * .93 + .006 * math.sin(i * PI / 3)) * math.sin(a), z + phase)
            m.rings(range(4), 14, lambda i, j, a: (CREAM, .88 + .089 * i + .068 * math.cos(7 * a + stitch)),
                    lambda i: "head", wrapping, close=False)
        m.tube((0, -.097, 1.706), (0, -.107, 1.602), [(0., .010), (1., .006)], STEEL, "head", 7)
    else:
        m.loft([(1.617, 0, .007, .087, .079), (1.638, 0, .006, .096, .087),
                (1.654, 0, .004, .099, .091), (1.673, 0, .009, .094, .086),
                (1.701, 0, .013, .081, .073), (1.734, 0, .022, .078, .071),
                (1.748, 0, .025, .052, .048)], 23, [HAIR, LEATHER, LINEN, LEATHER, APRON, APRON, LEATHER], "head", .105)
        m.ellipsoid((0, -.078, 1.66), (.087, .053, .013), LEATHER, "head", 18, 5)


def accessories(m, soldier):
    if soldier:
        m.tube((-.316, -.183, .175), (-.318, -.215, 2.036),
               [(0., .014), (.07, .018), (.38, .016), (.50, .019), (.85, .013), (1., .012)],
               [STEEL, WOOD, WOOD, LEATHER, WOOD, STEEL], "hand_r", 10)
        m.tube((-.318, -.215, 2.0), (-.320, -.230, 2.268),
               [(0., (.013, .013)), (.17, (.018, .013)), (.51, (.037, .010)), (.74, (.025, .007)),
                (1., (.001, .001))], [PATINA, PATINA, STEEL, STEEL, STEEL], "hand_r", 8, .0)
        centre = Vector((.297, -.273, 1.048))
        axis = Vector((.16, -1.0, .025)).normalized()
        m.tube(centre, centre + axis * .066, [(0., (.209, .230)), (.11, (.223, .243)), (.31, (.222, .240)),
                                               (.48, (.203, .219)), (.72, (.152, .162)), (1., (.033, .035))],
               [WOOD, GOLD, PATINA, TEAL_D, TEAL, TEAL_D], "hand_l", 24, .022)
        m.ellipsoid((.308, -.351, 1.049), (.062, .041, .063), STEEL, "hand_l", 10, 6)
        for j in range(8):
            a = 2 * PI * j / 8
            m.ellipsoid((.303 + .197 * math.cos(a), -.296 + .033 * math.cos(a), 1.047 + .215 * math.sin(a)),
                        (.011, .008, .011), GOLD, "hand_l", 5, 3)
    else:
        m.tube((-.33, -.184, .586), (-.310, -.205, 1.130),
               [(0., .022), (.22, .016), (.62, .017), (1., .022)], [DARK, WOOD, WOOD, WOOD], "hand_r", 12, .039)
        blade = [(-.326, -.219, 1.111), (-.391, -.223, 1.129), (-.457, -.228, 1.139),
                 (-.484, -.234, 1.095), (-.492, -.238, 1.051), (-.474, -.234, 1.008),
                 (-.417, -.226, 1.032), (-.367, -.222, 1.055), (-.319, -.216, 1.066)]
        m.plate(blade, .020, (STEEL, PATINA), "hand_r")
        m.tube((-.305, -.212, 1.059), (-.306, -.214, 1.115), [(0., .030), (1., .032)], PATINA, "hand_r", 10)
        m.tube((-.455, -.233, 1.136), (-.473, -.238, 1.010),
               [(0., .004), (.35, .006), (.64, .006), (1., .004)], (.57, .59, .58), "hand_r", 6)


def equipement(m, soldier):
    def cord(a,b,r,c,bone="chest"):
        m.tube(a,b,[(0.,r),(1.,r)],c,bone,5)
    for s,side in ((1,"l"),(-1,"r")):
        x=.117*s
        for z,r in ((.19,.058),(.38,.074)):
            m.loft([(z,x,0,r,r),(z+.012,x,0,r+.003,r+.003),(z+.021,x,0,r,r)],8,
                   [DARK,STEEL if soldier else LEATHER,DARK],"calf_"+side)
        if soldier:
            for i in range(3):
                z=1.293+i*.036
                x=s*(.207-i*.007)
                m.loft([(z,x,0,.097,.117),(z+.01,x,0,.098,.118),(z+.055,x,0,.072,.089)],
                       9,[GOLD,MAIL,STEEL],"upperarm_"+side)
        else:
            cord((.145*s,-.072,1.395),(.084*s,-.135,1.12),.018,LEATHER)
            cord((.145*s,-.072,1.395),(.105*s,.131,1.38),.019,LEATHER)
            cord((.105*s,.131,1.38),(.106*s,.228,1.18),.015,DARK)
            m.ellipsoid((.121*s,-.117,1.254),(.022,.012,.024),GOLD,"chest",6,4)
    if soldier:
        for i in range(4):
            z=1.09+.065*i
            r=.167+i*.008
            m.loft([(z,0,0,r,.136),(z+.009,0,0,r+.002,.137),(z+.066,0,0,r-.005,.127)],
                   12,[PATINA,GOLD if i==3 else STEEL,MAIL],"chest")
        for i in range(8):
            a=PI*i/4
            def point(r,t):
                x=r*math.cos(t)
                return (.307+x,-.348+.16*x+.18*r,1.049+r*math.sin(t))
            for s in (-1,1):
                cord(point(.065,a+.28*s),point(.168,a),.008,GOLD,"hand_l")
        m.loft([(1.701,0,0,.09,.09),(1.77,0,0,.066,.066),(1.817,0,0,.019,.019),
                (1.865,0,0,.004,.004)],16,[MAIL,STEEL,GOLD,GOLD],"head")
    else:
        m.loft([(1.035,0,.154,.118,.054),(1.085,0,.162,.148,.086),(1.291,0,.158,.15,.09),
                (1.338,0,.153,.127,.073)],14,[DARK,LEATHER,APRON,LEATHER],"chest",.045)
        cord((-.175,.17,1.337),(.175,.17,1.337),.062,LINEN)
        for x in (-.11,.11):
            cord((x-.013,.17,1.337),(x+.013,.17,1.337),.066,LEATHER)
        m.loft([(1.353,0,-.013,.143,.126),(1.39,0,-.005,.161,.131),
                (1.432,0,0,.13,.115),(1.47,0,0,.098,.093)],19,[TEAL_D,TEAL,TEAL_D,TEAL],"chest",.075)
        cord((-.164,-.084,.874),(-.21,-.076,1.117),.017,WOOD,"pelvis")
        cord((-.258,-.076,1.11),(-.15,-.076,1.11),.033,STEEL,"pelvis")


def costume(m,soldier):
    # Three-quarter surcoat flares over the thighs and follows the pelvis.
    def hem(i,a):
        t=a+PI/2
        t=t*.91+.28
        r=[.223,.22,.21,.188,.166,.167][i]
        return r*math.sin(t),-.79*r*math.cos(t),[.65,.673,.70,.84,.99,1.05][i]+(.035*math.cos(4*t)+.06*math.cos(t))*(1-i/5)
    def shade(i,j,a):
        return (GOLD if i==1 or j==0 else TEAL if soldier else (.29,.18,.12)),.92+.135*math.sin(9*a+i*.69)
    m.rings(range(6),24,shade,lambda i:'pelvis',hem,close=False,wrap=False)
    m.loft([(1.005,0,0,.172,.137),(1.024,0,0,.177,.14),(1.041,0,0,.17,.138),(1.058,0,0,.174,.134),(1.081,0,0,.16,.13)],
            20,[TEAL_D,TEAL,GOLD,TEAL,TEAL_D],"pelvis",.04)
    if soldier:
        # Spread the mantle across the back, leaving the arms free.
        def mantle(i,a):
            t=a/PI-1
            return t*[.245,.24,.222,.21,.196,.12][i],.133+.078*(1-i/5)-.079*t*t+.016*math.cos(13*t+i*.25),[.73,.76,.8,1.08,1.37,1.445][i]+.041*t*t
        m.rings(range(6),19,lambda i,j,a:(GOLD if i==1 else TEAL_D if i==0 else TEAL,1+.18*math.cos(6*a)),
                lambda i:["pelvis","pelvis","pelvis","spine","chest","chest"][i],mantle,close=False,wrap=False)
        for side in (-1,1):
            m.ellipsoid((side*.115,-.11,1.363),(.029,.016,.03),GOLD,"chest",9,5)
            m.tube((side*.093,-.012,1.65),(side*.075,-.065,1.51),
                   [(0.,.03),(.4,.033),(1.,.017)],[MAIL,STEEL,GOLD],"head",9)
        for i in range(3):
            m.tube((0,0,1.79),(.012*i,.075+i*.015,1.96-i*.019),
                   [(0.,.012),(.67,.023),(1.,.004)],[GOLD,TEAL,TEAL_D],"head",7)
    else:
        for i in range(4):
            def fold(k,a):
                r=.105+.01*math.sin(PI*k/3)-.003*i
                return r*math.cos(a),r*math.sin(a)+.008,1.642+.022*i+.011*k+.016*math.sin(a+i*.76)
            m.rings(range(4),20,lambda k,j,a:(CREAM,.8+.065*k+.038*math.sin(5*a)),lambda k:"head",fold,close=False)
        m.loft([(1.70,0,.008,.088,.091),(1.745,0,.009,.071,.074),(1.77,0,.009,.033,.031)],16,[TEAL_D,TEAL,TEAL_D],"head",.07)
        m.ellipsoid((.142,-.081,.991),(.075,.054,.083),LEATHER,"pelvis",11,6)
        for side in (-1,1):
            m.tube((side*.16,-.071,1.363),(side*.085,-.136,1.165),
                   [(0.,.017),(.52,.018),(1.,.012)],[LEATHER,APRON,LEATHER],"chest",7)


def make(name, soldier, limit=10500):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    specs = bones()
    model = Sculpt()
    clothes(model, soldier)
    legs_and_arms(model, specs, soldier)
    face(model, soldier)
    accessories(model, soldier)
    equipement(model, soldier)
    costume(model,soldier)

    armature = bpy.data.armatures.new(name + "_Armature")
    rig = bpy.data.objects.new("Armature", armature)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    for bone, (start, end, parent) in specs.items():
        joint = armature.edit_bones.new(bone)
        joint.head, joint.tail = start, end
        if parent:
            joint.parent = armature.edit_bones[parent]
            joint.use_connect = (joint.head - joint.parent.tail).length < .00001
    bpy.ops.object.mode_set(mode="OBJECT")

    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(model.vertices, [], model.faces)
    assert not mesh.validate(), "Invalid mesh connectivity"
    mesh.update()
    assert 5000 <= len(mesh.polygons) <= limit, (name, len(mesh.polygons))
    actor = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(actor)
    actor.parent = rig
    skin = actor.modifiers.new("Skin", "ARMATURE")
    skin.object = rig

    groups = {bone: actor.vertex_groups.new(name=bone) for bone in specs}
    for i, weights in enumerate(model.weights):
        assert abs(sum(weights.values()) - 1.) < .00001
        for bone, w in weights.items():
            if w > 0.:
                groups[bone].add([i], w, "REPLACE")

    palette = mesh.color_attributes.new(name="COLOR_0", type="FLOAT_COLOR", domain="POINT")
    palette.data.foreach_set("color", [v for color in model.colors for v in color])
    mesh.color_attributes.active_color_index = 0
    for polygon in mesh.polygons:
        polygon.use_smooth = True

    material = bpy.data.materials.new(name + "_Pigments")
    material.use_nodes = True
    nodes = material.node_tree.nodes
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = .73
    vertex_color = nodes.new("ShaderNodeVertexColor")
    vertex_color.layer_name = "COLOR_0"
    material.node_tree.links.new(vertex_color.outputs["Color"], shader.inputs["Base Color"])
    mesh.materials.append(material)

    bpy.ops.object.select_all(action="DESELECT")
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / (name + ".blend")))
    glb = OUT / (name + ".glb")
    bpy.ops.export_scene.gltf(filepath=str(glb), export_format="GLB", export_yup=True,
                             export_animations=False, export_skins=True, export_all_influences=False)
    validate(glb, specs, len(mesh.polygons))


def validate(path, specs, triangles):
    with path.open("rb") as f:
        signature, version, _ = struct.unpack("<4sII", f.read(12))
        size, tag = struct.unpack("<II", f.read(8))
        assert signature == b"glTF" and version == 2 and tag == 0x4E4F534A
        info = json.loads(f.read(size))
        size, tag = struct.unpack("<II", f.read(8))
        assert tag == 0x004E4942
        buffer = f.read(size)
    assert len(info["meshes"]) == len(info["skins"]) == len(info["materials"]) == 1
    assert not info.get("animations")
    names = {info["nodes"][i]["name"] for i in info["skins"][0]["joints"]}
    assert names == set(specs), (names, set(specs))
    prim, = info["meshes"][0]["primitives"]
    assert info["accessors"][prim["indices"]]["count"] == triangles * 3
    attrs = prim["attributes"]
    assert {"POSITION", "NORMAL", "COLOR_0", "JOINTS_0", "WEIGHTS_0"} <= attrs.keys()

    def vectors(name, form):
        acc = info["accessors"][attrs[name]]
        view = info["bufferViews"][acc["bufferView"]]
        start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        unpack = struct.Struct(form)
        stride = view.get("byteStride", unpack.size)
        return (unpack.unpack_from(buffer, start + i * stride) for i in range(acc["count"]))

    weight_acc = info["accessors"][attrs["WEIGHTS_0"]]
    joint_acc = info["accessors"][attrs["JOINTS_0"]]
    weight_format, weight_scale = {5126: ("<4f", 1.), 5123: ("<4H", 65535.), 5121: ("<4B", 255.)}[weight_acc["componentType"]]
    joint_format = {5123: "<4H", 5121: "<4B"}[joint_acc["componentType"]]
    influenced = Counter()
    for weights, joints in zip(vectors("WEIGHTS_0", weight_format), vectors("JOINTS_0", joint_format), strict=True):
        assert abs(sum(weights) / weight_scale - 1.) < .008
        for weight, joint in zip(weights, joints):
            if weight > 0:
                assert 0 <= joint < len(names)
                influenced[info["nodes"][info["skins"][0]["joints"][joint]]["name"]] += 1
    assert set(influenced) == names - {"root"}
    position = info["accessors"][attrs["POSITION"]]
    assert 0 <= position["min"][1] < .02 and 1.7 < position["max"][1] < 2.35
    print(path.name, triangles, "triangles", len(names), "joints", position["min"], position["max"], "GLB validated", flush=True)


if __name__ == "__main__":
    make("Sentinelle", True)
    make("Batelier", False)

"""Additional rigged infantry and civilian. Run with the project's Blender Python."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Saved/Blender'))
import porteurs as atelier
from personnages import make, GOLD, DARK, TEAL, CREAM, LINEN, LEATHER, PATINA, STEEL
from math import sin,cos,pi
def finitions(m,militaire):
    atelier.coat(m,militaire)
    if militaire:
        # White felt börk, brass plume socket, folded cloth tail.
        m.loft([(1.65,0,0,.108,.103),(1.69,0,0,.116,.112),(1.71,0,.005,.111,.11),
                (1.84,0,.038,.105,.106),(1.92,0,.068,.11,.102),(1.947,0,.08,.102,.091),
                (1.956,0,.08,.014,.014)],24,[DARK,GOLD,CREAM,LINEN,CREAM,CREAM,LINEN],"head",.045)
        m.loft([(1.39,0,.192,.094,.018),(1.44,0,.197,.101,.027),(1.61,0,.149,.092,.03),
                (1.75,0,.142,.094,.042),(1.89,0,.135,.099,.048),(1.935,0,.127,.096,.033)],20,
                [GOLD,CREAM,LINEN,CREAM,CREAM,CREAM],"head",.08)
        m.tube((0,-.116,1.67),(0,-.085,1.88),[(0,.018),(.67,.013),(.92,.024),(1,.008)],GOLD,"head",10)
        for s in (-1,1):
            side="upperarm_l" if s>0 else "upperarm_r"
            for j in range(3):
                x=s*(.22+j*.018)
                z=1.365-j*.047
                m.loft([(z-.056,x,0,.101,.139),(z-.042,x,0,.103,.14),(z+.026,x,0,.082,.11),
                    (z+.04,x,0,.051,.089)],16,[GOLD,PATINA,STEEL,PATINA],side)
        for j in range(12):
            t=j*pi/6
            m.ellipsoid((.31+.193*cos(t),-.307,1.046+.193*sin(t)),(.015,.021,.015),GOLD,"hand_l",7,4)
    else:
        # Broad woven sun hat with band and stitched brim.
        m.loft([(1.68,0,.01,.115,.11),(1.687,0,.01,.235,.207),(1.703,0,.01,.24,.21),
            (1.734,0,.01,.16,.135),(1.757,0,.01,.118,.112),(1.774,0,.01,.117,.11),
            (1.848,0,.01,.098,.096),(1.86,0,.01,.01,.01)],26,
            [LEATHER,LEATHER,GOLD,LINEN,TEAL,DARK,GOLD,LINEN],"head",.047)
        for j in range(4):
            r=.141+.024*j
            z=1.747-j*.013
            m.loft([(z,0,.01,r,r*.9),(z+.004,0,.01,r,r*.9)],24,LEATHER,"head")
    for j in range(4):
        z=.891+.019*j
        m.loft([(z,0,0,.222,.18),(z+.014,0,0,.221,.18),(z+.019,0,0,.213,.17)],24,
               [DARK,(.55,.105,.058) if militaire else TEAL,GOLD],"pelvis",.038)
# Preserve the triangle budget by simplifying round seams and small studs.
sculpt=atelier.p.Sculpt
loft,ball=sculpt.loft,sculpt.ellipsoid
def small_loft(self,rings,sides,*args,**kw):
    return loft(self,rings,min(sides,14),*args,**kw)
def bead(self,centre,scale,color,weights,sides=12,latitude=8):
    return ball(self,centre,scale,color,weights,min(sides,7),min(latitude,5))
sculpt.loft=small_loft
sculpt.ellipsoid=bead
atelier.p.costume=finitions
make('Orta',True)
make('Maraicher',False)
"""Blender variants of the U10 rigs. Keep the same bind pose for the animation driver."""
import personnages as p
from personnages import GOLD, HAIR, DARK, TEAL, TEAL_D, LINEN, STEEL, PATINA, LEATHER, CREAM, PI
import math
base=p.accessories
def arms(m,soldier):
    if soldier:
        # Curved kilij with flared tip, quillons and horn grip.
        m.tube((-.313,-.18,.81),(-.316,-.202,1.125),[(0.,.037),(.12,.021),(.89,.02),(1.,.026)],[GOLD,DARK,LEATHER,GOLD],"hand_r",9)
        m.tube((-.33,-.33,1.09),(-.31,-.081,1.09),[(0.,.026),(.5,.015),(1.,.026)],GOLD,"hand_r",8)
        m.loft([(1.1,-.314,-.21,.012,.024),(1.41,-.347,-.36,.009,.023),
                (1.66,-.352,-.55,.007,.029),(1.79,-.355,-.70,.009,.039),(1.91,-.36,-.87,.002,.003)],
                8,[PATINA,STEEL,STEEL,(.78,.79,.78),STEEL],"hand_r")
        m.tube((.295,-.24,1.03),(.31,-.35,1.04),[(0.,.22),(.27,.26),(.35,.25),(.71,.18),(1.,.042)],
               [LEATHER,GOLD,PATINA,TEAL,GOLD],"hand_l",24)
        m.ellipsoid((.31,-.367,1.046),(.069,.045,.069),GOLD,"hand_l",10,5)
    else:
        base(m,False)
        # Rattan basket on the left forearm with dyed bundles.
        m.loft([(.59,.362,-.189,.137,.109),(.63,.362,-.189,.158,.136),(.86,.362,-.189,.193,.162),
                (.89,.362,-.189,.201,.16)],16,[LEATHER,GOLD,LEATHER,GOLD],"hand_l",.04,.12)
        for z in (.64,.713,.78,.85):
            r=.158+(z-.63)*.16
            m.loft([(z,.362,-.189,r+.004,r-.016),(z+.015,.362,-.189,r+.005,r-.016)],13,LEATHER,"hand_l")
        for i,col in enumerate((TEAL,LINEN,(.54,.18,.11))):
            m.ellipsoid((.27+i*.09,-.19,.899),(.065,.119,.052),col,"hand_l",8,5)
        for s in (-1,1):
            m.tube((.36+s*.156,-.19,.83),(.311,-.185,.989),[(0.,.014),(1.,.014)],LEATHER,"hand_l",7)
old=p.costume
def coat(m,soldier):
    if soldier:
        old(m,True)
        m.loft([(1.364,0,.01,.183,.134),(1.382,0,.01,.19,.139),(1.407,0,0,.17,.127),(1.46,0,.01,.099,.085)],
               17,[GOLD,TEAL_D,TEAL,TEAL_D],"chest",.081)
        for s in (-1,1):
            m.loft([(.12,s*.115,.001,.068,.072),(.26,s*.115,.001,.066,.067),(.422,s*.115,.001,.084,.085),
                    (.44,s*.115,.001,.078,.079)],10,[DARK,LEATHER,DARK,GOLD],"calf_l" if s>0 else "calf_r")
    else:
        m.loft([(.607,0,0,.225,.184),(.646,0,0,.223,.181),(.74,0,0,.213,.171),(.96,0,0,.179,.14),
                (1.05,0,0,.163,.136)],26,[TEAL_D,GOLD,TEAL,TEAL_D,LEATHER],"pelvis",.105)
        m.loft([(1.624,0,.006,.097,.097),(1.665,0,.006,.119,.11),(1.69,0,.006,.116,.111),
                (1.759,0,.006,.096,.095),(1.804,0,.006,.056,.056)],19,[TEAL_D,LINEN,CREAM,TEAL,TEAL_D],"head",.07)
        m.loft([(1.33,0,0,.182,.14),(1.394,0,0,.189,.132),(1.426,0,.003,.128,.116),
                (1.457,0,.003,.105,.093)],19,[TEAL_D,TEAL,GOLD,TEAL_D],"chest",.076)
p.accessories=arms
p.costume=coat
if __name__=="__main__":
    p.make("Sabreur",True)
    p.make("Tisserand",False)

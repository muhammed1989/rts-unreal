from commun import *
from collections import Counter

@lru_cache(None)
def source():
    meshes=[]
    with bpy.data.libraries.load(str(ART/'Garde.blend')) as (src,dst):
        dst.objects=['Barde','Chanfrein']
    for obj in dst.objects:
        mesh=obj.data
        cols=mesh.color_attributes['Patine'].data
        points=[(-v.co.x*.01,-v.co.y*.01+.0,v.co.z*.01) for v in mesh.vertices]
        faces=[]
        for f in mesh.polygons:
            r,g,b,_=cols[f.vertices[0]].color
            typ='Acier' if b>r*1.04 else 'Laiton' if g>r*.38 else 'Grenat' if b>g else 'Cheveux' if r<.035 else 'Cuir' if r<.09 else 'Bai'
            if g>r:typ='Turc'
            faces.append((list(f.vertices),typ))
        meshes.append((points,faces))
    return meshes

def horse(c,age,heavy):
    m=Piece('Caparacon' if heavy else 'Selle')
    base,alt,deep,gold=palette[c]
    coat={'FR':'Brume','GE':'Bai','OT':'Alezan'}[c]
    if heavy:coat={'FR':'Bai','GE':'Sombre','OT':'Bai'}[c]
    for coords,faces in source():
        start=len(m.v)
        m.v.extend(coords)
        for ids,mat in faces:
            col={'Grenat':base,'Turc':alt,'Bai':coat,'Laiton':gold if age>=3 or heavy else 'Bronze',
                 'Acier':('Acier' if heavy and age>=3 else deep if heavy else coat)}.get(mat,mat)
            m.face([i+start for i in ids],col,[(coords[i][1]*3,coords[i][2]*3) for i in ids])
    for k in (-1,1):
        for rear in (True,False):
            y=(.692 if rear else -.505)+.065*k
            x=.205*k
            profile=[(0,1.27,.155),(.005,1.118,.163),(-.081,.91,.118),(-.104,.844,.104),(.028,.622,.073),(.101,.54,.066),(.099,.487,.061),(.07,.274,.038),(.066,.191,.054),(.016,.092,.053)] if rear else [
                     (0,1.28,.136),(.018,1.139,.143),(.054,.964,.109),(.055,.784,.074),
                     (.015,.61,.062),(-.011,.559,.067),(.012,.471,.046),(.044,.229,.038),(.048,.175,.057),(.011,.096,.054)]
            m.pipe([(x,y+dy,z) for dy,z,r in profile],[(r*1.1,r*.95) for dy,z,r in profile],coat,18)
            m.loft([(x,y+dy,z,w,w*1.25) for dy,z,w in [(-.019,0,.071),(-.022,.025,.073),(-.014,.078,.064),(.01,.12,.052)]],'Ombre',18)
            if age>=2:ring(m,.146,.059,.067,.041,'Feutre' if k<0 else deep,y+.038,x,16)
            if heavy:
                for j in range(age):
                    ring(m,.31+j*.058,.054,.06,.044,'Bronze' if j==0 else 'Acier',y+(.075 if rear else .026),x,16)
        m.pipe([(k*.112,-1.318,1.571),(k*.223,-.876,1.392),(k*.308,-.524,1.542),(k*.246,-.266,1.769)],.009,'Cuir')
        if age>=2:
            m.oval((k*.354,.609,1.225),(.044,.263,.236),base,22,12)
            m.oval((k*.391,.609,1.225),(.014,.108,.107),gold)
            m.oval((k*.406,.609,1.225),(.01,.073,.073),alt)
    for i in range(-4,5):
        m.pipe([(.011*i,.91,1.471),(.02*i,1.047,1.341),(.017*i,1.114,1.029),(.015*i,1.16,.691),(.018*i+.083,1.214,.423+.034*cos(i))],
               [.024,.038,.033,.026,.004],'Cheveux' if i%2 else 'Reflet',8)
    for j in range(age):
        m.oval((0,-.912,1.166+j*.067),(.033,.016,.034),gold if j%2==0 else alt)
    return m.finish()

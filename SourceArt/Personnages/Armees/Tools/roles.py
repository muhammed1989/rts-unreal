"""Registre visuel. Le niveau d'entrée est un choix de production du Seuil."""
from pathlib import Path
import csv
ROOT=Path(__file__).resolve().parents[1]
CIV={'OT':'Ottomans','FR':'Français','GE':'Germains'}
# âge, famille, équipement, coupe, nom par peuple. Un tiret réserve une ligne aux autres peuples.
table="""
1 civ faucille paysan Villageois|Villageois|Villageois
1 civ panier femme Villageoise|Villageoise|Villageoise
1 civ cognée paysan Bûcheron|Bûcheron|Bûcheron
1 civ pic mineur Mineur|Mineur|Mineur
1 civ marteau artisan Bâtisseur|Charpentier|Bâtisseur
1 mer harpon marin Pêcheur|Pêcheur|Pêcheur
1 mer rame marin Marin de transport|Batelier|Batelier du Rhin
1 inf epee garde Yaya|Épéiste|Épéiste
1 inf pique leger Mızrakçı|Piquier|Porte-lance
1 cav lame pisteur İzci|Éclaireur|Éclaireur
1 inf arc chasseur Avcı|Chasseur|Chasseur
1 inf hache leger Baltacı|Franc-hache|Hache des marches
1 inf fronde pisteur Sapanlı|Frondeur|Frondeur
1 inf torche pisteur Gözcü|Guetteur|Guetteur
1 cav epee chef Gazi|Sergent à cheval|Reître des marches
1 cav banniere chef Bey|Seigneur du gué|Margrave
1 foi crosse prelat -|-|Prélat
2 civ livre marchand Marchand de caravane|Marchand de drap|Marchand hanséatique
2 mer corde marin Matelot de galère|Matelot de galère|Matelot de galère
2 inf sabre leger Azap|Sergent de pied|Fantassin des villes
2 inf pique garde Azap lancier|Lancier des communes|Piquier des villes
2 tir arc archer Azap archer|Archer du val|Archer des marches
2 tir long archer Arc du Bosphore|Arc des landes|Arc des landes
2 tir arbalete leger Arbalétrier de marche|Arbalétrier de levée|Arbalétrier de marche
2 inf banniere garde Sancaktar|Porte-oriflamme|Porte-bannière
2 cav long archer Akıncı|Archer monté|Archer monté
2 cav sabre leger Cavalier léger|Cavalier léger|Cavalier léger
2 cav lance garde Timarlı sipahi|Éperon du Val|Chevalier des marches
2 cav masse chef Subaşı|Bailli monté|Burgrave
2 cav tambour musicien Mehter|Tambour monté|Timbalier
2 inf epee pavois -|Garde au pavois|Pavois du Rhin
1 cav arc pisteur Atlı Okçu|-|-
3 inf masse lourd Yaya cuirassé|Homme d’armes|Homme d’armes
3 inf hallebarde lourd Piquier cuirassé|Vouge royale|Hallebardier impérial
3 tir long garde Kemankeş du palais|Franc-archer|Archer de la garde
3 tir arbalete pavois Arbalétrier|Arbalétrier au pavois|Arbalétrier au pavois
3 inf sabre janissaire Janissaire de mêlée|-|-
3 tir fusil janissaire Yeniçeri tireur|-|-
3 siege ecouvillon artisan Topçu|Servant du fauconneau|Servant du fauconneau
3 siege maillet artisan Servant du bélier|Servant du bélier|Servant du bélier
3 siege treuil mineur Servant de catapulte|Servant de catapulte|Servant de catapulte
3 inf tambour musicien Mehter à pied|Tambour d’ordonnance|Tambour de marche
3 cav arc garde Akıncı vétéran|Éclaireur du roi|Éclaireur impérial
3 cav lance lourd Sipahi|Chevalier royal|Chevalier impérial
3 cav pique garde Lancier monté|Lancier monté|Lancier monté
3 cav epee lourd Sipahi de la Porte|Courrier cuirassé|Courrier cuirassé
3 cav banniere noble Beylerbeyi|Connétable|Prince-électeur
3 foi livre religieux Imam|Moine|Frère hospitalier
3 inf masse noble Agha des janissaires|Capitaine royal|Capitaine des villes
3 inf espadon plume -|Maître d’épée|Lansquenet
3 mer torche marin Timonier du brûlot|Timonier du brûlot|Timonier du brûlot
4 tir arc janissaire Solak|Archer de la maison royale|Archer du palais
4 inf pique lourd Mızrakçı de la Porte|Piquier de la cour|Piquier du palais
4 tir fusil fusilier Fusilier janissaire|Arquebusier|Arquebusier impérial
4 inf epee janissaire Yeniçeri ağası|Prévôt des gardes|Oberst
4 siege bombe mineur Humbaracı|Grenadier|Grenadier
4 siege outils artisan Cebeci|Armurier du roi|Armurier impérial
4 cav hache plume Deli|Chevau-léger|Reître à la hache
4 cav lance noble Garde du Saray|Garde cuirassé|Garde cuirassé
4 cav pique lourd Sipahi lourd|-|-
4 cav sabre noble Silahdar|Écuyer du roi|Écuyer impérial
4 cav masse noble Pacha|Maréchal de France|Feldmarschall
4 cav fusil lourd -|Pistolier monté|Cavalier noir
4 siege ecouvillon garde Servant du Balyemez|-|-
4 siege boulet garde Bombardier du Şahi|Canonnier royal|Servant de couleuvrine
4 mer longuevue chef Capitaine du galion|Capitaine de caraque|Capitaine de caraque
"""
roles=[]
for line in table.strip().splitlines():
    age,kind,arm,style,labels=line.split(' ',4)
    for c,label in zip(CIV,labels.split('|'),strict=True):
        if label=='-':continue
        roles.append(dict(civ=c,nom=label,debut=int(age),famille=kind,objet=arm,coupe=style))
for c in CIV:
    for i,r in enumerate([r for r in roles if r['civ']==c],1):
        r['id']=f'{c}{i:02}'
def roster(c,age):
    return [dict(r,age=age,code=f"{r['id']}_A{age}") for r in roles if r['civ']==c and r['debut']<=age]
if __name__=='__main__':
    for c in CIV:
        print(c,[len(roster(c,i)) for i in range(1,5)])
        print(' '.join(r['id']+' '+r['nom'] for r in roster(c,4)))

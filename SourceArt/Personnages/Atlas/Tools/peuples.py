"""Fiches de création du Seuil, indépendantes des entrées du répertoire historique."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
# clé, famille de coupe, coiffe, drap, parement, ombre, garniture, équipement par âge, civilisation, compagnie originale
tables="""ab OT voile 155b53 e6c991 132932 Laiton pique arc sabre banniere|Dynastie abbasside|Veilleurs du canal
ch OT disque 9f3030 f7bb51 2c313d Or pique arbalete hallebarde fusil|Chinois|Archers des terrasses
de OT turban 237468 f39a30 19304a Or hache sabre masse banniere|Sultanat de Delhi|Cour de la mousson
en FR capuche 97273c e1d7b4 422338 Argent epee long long hallebarde|Anglais|Garde des haies
fr FR visiere 1a4f9c e9e1c9 162946 Or pique epee arbalete espadon|Français|Compagnie du gué
hr GE sallet d49124 242832 353943 Argent hache masse espadon fusil|Saint-Empire romain germanique|Lames des marches
ma OT voile b5602e f2c963 293553 Bronze pique fronde epee fusil|Maliens|Guetteurs du fleuve
mo OT fourrure 276590 ebd396 2e3852 Argent arc sabre arc banniere|Mongols|Messagers du ciel
ot OT turban 8d2536 178b86 103f47 Laiton pique arc sabre fusil|Ottomans|Sentinelles du détroit
ru GE fourrure 347257 f0bb62 4c2432 Laiton hache arc masse fusil|Rus’|Compagnons des pins
by FR crete 693868 e8b16b 32264a Or pique sabre hache banniere|Byzantins|Vigiles du porphyre
ja OT kabuto 243961 e0b460 912c2c Laiton sabre long pique fusil|Japonais|Maison des brumes
ay OT turban 967229 89ccc8 243d46 Argent sabre pique arc masse|Ayyoubides|Sentes du désert
je FR visiere 3983a9 f4e7c7 29325e Or torche epee banniere arbalete|Jeanne d’Arc|Escorte des clochers
od GE visiere 313b44 f4c352 5c2134 Or pique arc espadon hallebarde|Ordre du Dragon|Compagnie du brasier
zx OT disque 31726a f6dead 5c2c4a Or pique arbalete sabre bombe|Héritage de Zhu Xi|Maison du pinceau
hl FR capuche 752441 e2ac66 272c3e Laiton pique long masse fusil|Maison de Lancastre|Gardes de la ronce
kt FR sallet ded1ac b73330 322733 Argent pique epee arbalete espadon|Templiers|Frères du passage
gol OT fourrure ad7324 f7d786 3b3938 Or arc sabre pique masse|Horde d’or|Flèches de l’aube
mac GE nasal 5e3680 edc15e 213557 Bronze pique hache hallebarde banniere|Dynastie macédonienne|Garde des mosaïques
sen OT kabuto 953438 ddcd94 262e3b Argent pique masse long fusil|Daimyo de l’époque Sengoku|Serment de la grue
tug OT turban 20526e e0c365 204237 Or epee arc pique banniere|Dynastie des Tughlûq|Rang des jardins
jin OT fourrure 66402f e4af59 23465e Bronze pique arc arbalete espadon|Dynastie Jin|Lames de la passe
sco GE bonnet 264d50 e7a654 28335c Argent pique long hache espadon|Écossais|Garde des lochs
vik GE nasal 274971 e1ca94 893835 Bronze hache epee pique arbalete|Vikings|Marins des écueils"""
peuples={}
for i,line in enumerate(tables.splitlines()):
 a,nom,corps=line.split('|')
 c,cut,hat,cloth,alt,deep,trim,*gear=a.split()
 peuples[c]=dict(nom=nom,corps=corps,cut=cut,hat=hat,teintes=[cloth,alt,deep],metal=trim,armes=gear,serie=i)

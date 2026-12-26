// Propositions du Seuil. Largeur de saillie, pente, travées et parements varient ensemble.
const peuples={
ab:['terrasse','e1c18c','3d8381','794835',.46,3,'arcade','Cours de brique et faïence verte'],
ay:['terrasse','d7b17e','97754a','674137',.57,4,'rempart','Gros appareil ocre et bandeaux contrastés'],
by:['romain','e1c49b','aa5233','734535',.55,3,'brique','Briques alternées et coupoles basses'],
mac:['romain','c5b094','526878','60392b',.72,4,'bois','Ardoise, bois gravé et arcades de pierre'],
ch:['courbe','e4cda2','466669','8a3324',.55,4,'claire','Pannes vermillon et tuiles vernissées'],
zx:['courbe','efe0c5','41766a','593630',.66,3,'lanterne','Pavillons clairs à lanternes doubles'],
jin:['courbe','c3a584','ac763b','503429',.78,4,'rempart','Couvertures ambrées et bois sombre'],
ja:['irimoya','e4d8c6','3e5061','553427',.67,4,'claire','Enduit clair et pignons croisés'],
sen:['irimoya','c3b39a','383e49','753021',.79,3,'rempart','Bois laqué et soubassement taluté'],
de:['bulbe','edc99d','327974','834834',.68,3,'arcade','Pavillons à colonnades et grès rose'],
tug:['bulbe','c18c69','c2a073','553730',.56,4,'rempart','Talus de grès et couronnements crénelés'],
en:['pignon','daccac','875337','4b3023',1.04,4,'croix','Colombages serrés et bâtières en terre cuite'],
hl:['pignon','bb8e75','66433c','412e29',1.18,3,'brique','Manoirs de brique, souches jumelles'],
fr:['croupe','ead6b4','435a73','694031',1.13,3,'lucarne','Ardoises, lucarnes et tourelles'],
je:['croupe','e7cca1','587b8b','583a2b',1.28,4,'croix','Toitures élancées et croix de charpente'],
hr:['pignon','e9d8b8','96472c','543126',1.32,3,'croix','Pignons à croix de bois et tuile rouge'],
od:['pignon','bcae96','354653','473028',1.23,4,'rempart','Tours carrées et couronnes de laiton'],
kt:['romain','e4c794','b29a78','744631',.65,4,'rempart','Cours fortifiées et calcaire pâle'],
ma:['banco','c57a4c','b69759','563526',.78,3,'toron','Contreforts en terre et torons de bois'],
mo:['yourte','e4d5b9','c49565','714632',.56,3,'treillis','Feutre écru, treillis et sangles bleues'],
gol:['yourte','d6b788','965735','493123',.74,4,'rempart','Tentes hautes ceinturées de bois'],
ot:['ottoman','e9d4af','b65332','64402e',.70,3,'encorbellement','Croupes de tuile et coupoles de plomb'],
ru:['izba','c69a66','517165','69412d',1.17,4,'rondin','Madriers entrecroisés et bulbes de cuivre'],
sco:['pignon','b8afa0','5c626d','584032',1.25,3,'degre','Pignons à redents en pierre grise'],
vik:['halle','b68b5d','76452f','462c23',1.32,4,'faitage','Nefs de bois et faîtières sculptées']
};
// Composition, destination, signe distinctif des monuments.
const plans={};
for(const line of `
capitale capital-town-center
forum town-center
logis house
maison farmhouse
hameau village
grange granary
nef longhouse
manoir manor
camp ger
chasse hunting-cabin
moulin mill
bois lumber-camp
mine mining-camp
fosse pit-mine
champ farm
oliviers olive-grove
eau fishpond
citerne cistern
betail cattle-ranch stockyard
paturage pasture grassland
marche market
fete matsuri
pierres ovoo relic-ovoo
bassin sacred-grove
runes saga-pillars
quai dock harbor
aqua aqueduct
forge blacksmith forge varangian-arsenal
atelier siege-workshop machine-workshop
tir archery-range
caserne barracks
mercenaires mercenary-house varangian-warcamp
ecole military-school mustering-hall
ecurie stable war-stable
domaine hojo-clan-daimyo-estate oda-clan-daimyo-estate takeda-clan-daimyo-estate
mosquee mosque
abbaye monastery
college university madrasa house-of-wisdom
pagode pagoda
sanctuaire shinto-shrine buddhist-temple
tente prayer-tent golden-tent
tour outpost fortified-outpost toll-outpost tower-house
mur stone-wall
portail stone-wall-gate
bastion stone-wall-tower
pieux palisade fortified-palisade-wall danevirke
barriere palisade-gate fortified-palisade-gate danevirke-gate
fort keep fortress wooden-fortress varangian-stronghold tughlaqabad-fort
donjon castle
cathedrale cathedral-of-st-thomas regnitz-cathedral kongens-d-r-cathedral notre-dame
eglise abbey-of-kings abbey-of-the-isles aachen-chapel dreki-stave-church
basilique cathedral-of-divine-wisdom cathedral-of-the-tsar abbey-of-the-trinity
grandeMosquee azure-mosque great-mosque prayer-hall-of-uqba dome-of-the-faith
palais great-palace-of-agra great-palace-of-flensburg guardian-of-scotland burgrave-palace elzbach-palace istanbul-imperial-palace kings-palace palace-of-swabia palace-of-the-sultan wynguard-palace meinwerk-palace red-palace
imperial enclave-of-the-emperor imperial-palace tokugawa-shrine dragon-pavilion
stupa monument-of-the-great-khan the-white-stupa
campRoyal kurultai khaganate-palace steppe-redoubt
portes barbican-of-the-sun great-wall-bastion great-wall-gatehouse snowdoun-gate the-golden-gate spasskaya-tower
citadelle baugr-fort berkshire-palace castle-of-the-crow compound-of-the-defender dhun-eideann fort-of-the-huntress kremlin lancaster-castle rikets-nyckel-castle sea-gate-castle the-white-tower valdemar-castle
arsenal high-armory college-of-artillery foreign-engineering-company mehmed-imperial-armory tanegashima-gunsmith
comptoir chamber-of-commerce guild-hall high-trade-house saharan-trade-network sultanhani-trade-network
cour council-hall griot-bara konungr-hall mountain-hall ryokan
aqueduc cistern-of-the-first-hill
academie hisar-academy house-of-learning imperial-academy kings-college mount-lu-academy palatine-school royal-institute twin-minaret-medrese zhu-xis-library
haras school-of-cavalry great-pasture grand-fulani-corral
garnison farimba-garrison koka-township
temple gullinn-temple shaolin-monastery temple-of-equality temple-of-the-sun
horloge astronomical-clocktower istanbul-observatory
vigie golden-horn-tower jiangnan-tower three-loch-lookout tower-of-skye tower-of-victory
pyramide flower-pagoda pagoda-forest
jardin meditation-gardens spirit-way deer-stones stone-of-destiny sword-hunt-statue the-silver-tree
ile floating-gate
piste imperial-hippodrome
carriere mansa-quarry
vignoble grand-winery sake-brewery kura-storehouse
`.trim().split('\n')){
 const [plan,...ids]=line.split(' ');for(const id of ids)plans[id]=plan
}
const planches={'capital-town-center':1,'town-center':1,house:2,barracks:3,'archery-range':4,stable:5,'siege-workshop':6,mosque:7,university:8,madrasa:8,blacksmith:9,market:10,mill:11,'lumber-camp':12,'mining-camp':13,dock:14,outpost:15,keep:16};
if(typeof module!=='undefined')module.exports={peuples,plans,planches};

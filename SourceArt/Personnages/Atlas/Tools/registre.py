"""Répertoire documentaire. Une entrée par famille et par civilisation, sans statistique de jeu."""
from peuples import *
import json, csv, re, collections
def read(k):return json.loads((ROOT/'Recherche'/(k+'.json')).read_text('utf8'))
fr=read('locales_fr')
ages=['Âge sombre','Âge féodal','Âge des châteaux','Âge impérial']
roman=['','I','II','III','IV']
sources=['https://ageofempires.fandom.com/wiki/'+n+'_Age_(Age_of_Empires_IV)' for n in ('Dark','Feudal','Castle','Imperial')]+['https://www.ageofempires.com/civilizations/','https://github.com/aoe4world/data','https://data.aoe4world.com/']
builds=['capital-town-center house mill farm lumber-camp mining-camp barracks dock outpost palisade palisade-gate','town-center market archery-range stable blacksmith stone-wall stone-wall-gate stone-wall-tower','siege-workshop monastery keep','university wonder']
troops=['villager scout fishing-boat transport-ship spearman','trader trade-ship horseman archer battering-ram siege-tower galley demolition-ship hulk','man-at-arms crossbowman knight monk springald mangonel counterweight-trebuchet','handcannoneer bombard warship']
ref={k:i+1 for line in (builds,troops) for i,s in enumerate(line) for k in s.split()}
collect=collections.defaultdict(list)
labels={'wonder':'Merveille','keshik':'Kheshig','hirdman':'Hirdman','demilancer':'Demi-lancier','gilded-man-at-arms':'Homme d’armes doré','sk-ne-crossbowmen':'Arbalétriers de Skåne','musofadi-gunner':'Artilleuse musofadi','town-center':'Forum supplémentaire','cattle':'Bovin','royal-culverin':'Couleuvrine royale','vanguard-scout':'Éclaireur d’avant-garde','pilgrim':'Pèlerin'}
for t in ['buildings','units']:
    for x in read(t+'_all')['data']:
        k=x['baseId']
        for c in x['civs']:collect[c,t,k].append(x)
        labels.setdefault(k,(fr[t].get(k,{}).get('name') or fr[t].get(x['id'],{}).get('name') or x['name']).replace('\xa0',' ').replace("'",'’'))
# Les pages comportent des entrées que le fichier technique ne distingue pas.
extras={}
for c,k,a,f,n in [
 ('ab','siege-tower',1,'Siège','Construction sur le terrain. Fiche de l’âge I.'),
 ('ay','siege-tower',1,'Siège','Construction sur le terrain. Fiche de l’âge I.'),
 ('kt','pilgrim',2,'Économie','Escorte après la recherche de passage sûr au forum. Guide officiel des Templiers.'),
 ('ma','cattle',1,'Économie','Élevage malien. Le ranch apparaît à l’âge II.'),
 ('ma','vanguard-scout',1,'Éclaireurs','Forme initiale de l’éclaireur malien selon la fiche I.'),
 ('fr','royal-culverin',4,'Siège','École d’artillerie selon la fiche IV. Présence à contrôler selon la version.'),
 ('je','royal-culverin',4,'Siège','École d’artillerie selon la fiche IV. Présence à contrôler selon la version.')]:
    extras[c,k]=(a,f,n)
alias={'monastery':'Monastère / mosquée / tente de prière','university':'Université / médersa','knight':'Chevalier / lancier de cavalerie','monk':'Moine / imam / chaman','galley':'Navire archer','demolition-ship':'Navire incendiaire','hulk':'Navire à espringale','bombard':'Bombarde ou artillerie de remplacement'}
notes={
'capital-town-center':'Présent au départ en partie standard. Construction initiale en mode Nomade.',
'town-center':'Forum additionnel. Le forum initial est compté séparément.',
'transport-ship':'Les fiches I et II le mentionnent. Classé en I selon la fiche sombre. Vérifier la version.',
'battering-ram':'Construction de campagne après Ingénierie de siège. Atelier possible plus tard.',
'siege-tower':'Construction de campagne après Ingénierie de siège.',
'house-of-wisdom':'Progression par ailes de la Maison de la sagesse.',
'golden-tent':'Les améliorations de cette tente font progresser les âges.',
'fortress':'Forteresse templière. Le choix de l’ordre se fait à la transition.',
'landscape-preservation':'Collecte du bois sans camp. Cette règle ne crée pas de bâtiment.',
'runestones':'Gravure liée aux victoires militaires.',
'granary':'Dynastie Song.','pagoda':'Dynastie Yuan.','village':'Dynastie Tang.',
'fire-lancer':'Dynastie Yuan.','akinji':'Débloquer le système Akindji.',
'royal-cannon':'École d’artillerie.','royal-ribauldequin':'École d’artillerie.',
'katana-bannerman':'Rang du forum requis. Accès précoce selon la fiche I.',
'uma-bannerman':'Rang du forum requis.','yumi-bannerman':'Rang du forum requis.',
'buddhist-temple':'Temple de l’Égalité.','shinto-shrine':'Porte flottante.',
'shinto-priest':'Voie shinto.','buddhist-monk':'Voie bouddhiste.',
'shaolin-monk':'Monastère Shaolin.','imperial-guard':'Protecteurs dynastiques.','yuan-raider':'Protecteurs dynastiques.',
'king':'Abbaye des rois.','shinobi':'Commune de Kôka.',
'atabeg':'Voie de la Maison de la sagesse.','dervish':'Accès normal à la mosquée à l’âge III. Arrivée anticipée possible par aile.',
'bedouin-skirmisher':'Offre du bazar des Ayyoubides.','bedouin-swordsman':'Offre du bazar des Ayyoubides.',
'earls-guard':'Recrutement en caserne. Les garnisons suivent une règle distincte.',
'war-junk':'Classée avec les navires à espringale de la fiche II. Rang III dans les données.',
'kharash':'Accès conditionnel de la Horde selon la fiche I. Rang II dans les données.',
'cheirosiphon':'Sur le terrain dès II selon la fiche féodale pour les Byzantins.',
'khan':'Chef de départ.','militia-halberdier':'Mobilisation de milice.',
'temple-of-equality':'Voie bouddhiste.','floating-gate':'Voie shinto.',
'manor':'Centre de dépôt et de population.','relic-ovoo':'Nécessite une relique.',
'amir-warrior':'Gouverneur du fort de Tughlaqabad.','sk-ne-crossbowmen':'Recrutement au camp de tir.','torguud':'Escorte du khan.',
'black-rider':'Ajout du registre technique.','khans-hunter':'Accès lié à la progression mongole.',
'longhouse':'Annexes au I, ferme ou ruches. Options au II, pâturage et métier à tisser ou forge.', 'sacred-grove':'La Völur consacre une relique.', 'longship':'Navire archer qui sert aussi au transport.', 'shield-maiden':'Lance de jet. Accès par la grande halle Konungr.', 'fishpond':'Vivier écossais.','toll-outpost':'Variante du poste avancé.',
'warrior-scout':'Évolution de l’éclaireur malien.','sultans-elite-tower-elephant':'Palais du sultan.',
'venetian-trader':'Voie vénitienne.','venetian-galley':'Voie vénitienne.'}
spec={
'ot':'L’école militaire ouvre dès l’âge I. Le sipahi occupe la place du cavalier léger. Les janissaires arrivent au III et la grande bombarde au IV.',
'fr':'Le chevalier royal arrive dès le II. Distinguer les canons de l’atelier des pièces royales de l’École d’artillerie.',
'hr':'Le prélat est disponible dès le départ. Les hommes d’armes précèdent les lansquenets. Pour le Seuil, cette fiche sert de repère aux Germains.',
'ab':'La Maison de la sagesse reçoit des ailes successives. Les fantassins peuvent construire des engins de campagne dès le I.',
'ay':'La Maison de la sagesse offre des choix d’ailes. Certaines troupes arrivent par ces choix ou par le bazar.',
'by':'L’oliveraie remplace la ferme. Les contrats et les comptoirs déterminent les mercenaires accessibles. Ils ne sont pas tous recrutables ensemble.',
'ch':'Les monuments d’un même palier peuvent être combinés pour changer de dynastie. Un âge atteint ne suffit pas toujours.',
'zx':'La progression des dynasties conditionne les bâtiments. Le garde du palais apparaît plus tôt que dans la fiche chinoise.',
'de':'La mosquée et l’érudit arrivent au I. Le pilleur ghazi assure la cavalerie légère. Les éléphants de combat arrivent au III.',
'en':'L’homme d’armes apparaît au I et le lancier au II. L’arc long remplace l’arc ordinaire.',
'gol':'Le ger centralise les dépôts. La tente dorée commande les changements d’âge et l’écurie est disponible au I.',
'hl':'Les manoirs servent aussi de dépôts. Distinguer la garde en garnison du recrutement en caserne.',
'ja':'La maison de ferme associe logement et moulin. La forge sert aussi au dépôt minier. Au III, le choix religieux détermine les prêtres.',
'je':'Les formes de Jeanne dépendent de son expérience. Les chiffres indiquent ici des niveaux de référence. Les itinéraires de progression sont alternatifs.',
'jin':'Consulter la prairie, l’écurie de guerre et l’atelier de machines dès le II. Les fantassins à zhanma apparaissent au IV.',
'kt':'La capitainerie remplace le port. Le bois se collecte sans camp. À chaque transition, les commanderies ouvrent des choix de troupes distincts.',
'ma':'La mine à ciel ouvert accompagne les dépôts. Le donso remplace le lancier. Les bovins précèdent le ranch.',
'mac':'La citadelle varègue remplace la caserne. L’arsenal varègue réunit les recherches militaires. Les renforts dépendent du camp de guerre.',
'mo':'Le ger rassemble les dépôts et le pâturage fournit les moutons. Ni maisons ni remparts de pierre. L’écurie ouvre au I.',
'od':'Le villageois et les troupes dorées constituent des variantes propres à cet ordre. Le prélat arrive au III.',
'ru':'La cabane de chasse remplace le moulin. Les palissades renforcées précèdent les défenses de pierre conditionnelles.',
'sco':'La maison-tour abrite le bétail. Le hall de rassemblement permet des levées et le piquier tient la place du lancier.',
'sen':'Le Matsuri soutient les échanges. Les domaines Oda, Hojo et Takeda déterminent les levées disponibles.',
'tug':'Les éléphants de trait servent de dépôts mobiles. Les forts et leurs gouverneurs ouvrent des voies de recrutement distinctes.',
'vik':'La maison longue assure le logement. Les piliers accompagnent les sagas. Distinguer les navires nordiques des classes navales communes.'}
def famille(k,x,b):
    s=' '.join(x['displayClasses']).lower()
    if b:
        if k in ('house-of-wisdom','golden-tent','fortress'):return 'Progression'
        if k in ('landscape-preservation','runestones'):return 'Mécanique'
        if 'age ' in s and 'landmark' in s:return 'Monument'
        if 'wonder' in s:return 'Merveille'
        if k in ('dock','harbor'):return 'Port'
        if 'defensive' in s or k in ('danevirke','danevirke-gate','tower-house'):return 'Défense'
        if 'technology' in s or 'religious' in s or k in ('forge','mosque','monastery','sacred-grove'):return 'Savoir et culte'
        if 'military' in s or k in ('military-school','mercenary-house','varangian-stronghold','varangian-warcamp'):return 'Armée'
        return 'Économie'
    if k.startswith('jeanne-darc') or k in ('king','khan','batu-khan','daimyo','lord-of-lancaster'):return 'Commandement'
    if 'mixed' in s or k.endswith('-levy'):return 'Contingents'
    if 'ship' in s or 'dock' in x['producedBy']:return 'Marine'
    if k in ('scout','warrior-scout','hippodrome-scout'):return 'Éclaireurs'
    if 'worker' in s or 'economic' in s or k in ('highland-cattle','cattle','imperial-official','emissary','yatai'):return 'Économie'
    if 'religious' in s or 'monk' in s:return 'Culte'
    if 'siege' in s:return 'Siège'
    if 'elephant' in s:return 'Éléphants'
    if 'cavalry' in s or 'camel' in s:return 'Cavalerie'
    if 'ranged' in s or 'gunpowder' in s:return 'Tireurs'
    return 'Infanterie'
def normal(c,k,x,f,a,sites):
    note=notes.get(k,'')
    if f=='Monument':
        level=re.search('Age (IV|III|II)',x['displayClasses'][0])
        a=roman.index(level[1]) if level else min(4,a+1)
        note=('Chantier au '+roman[a-1]+' pour atteindre le '+roman[a]+'. '+note).rstrip()
    if k in ('fishing-boat','lodya-fishing-boat','fishing-knarr','transport-ship','lodya-transport-ship','house-of-wisdom','scholar','katana-bannerman','kharash'):a=1
    if k in ('town-center','granary','war-junk','bedouin-swordsman','atabeg','amir-warrior') or k.startswith('hippodrome-'):a=2
    if k in ('pagoda','dervish','earls-guard','sk-ne-crossbowmen','mansa-javelineer','mansa-musofadi-warrior','relic-ovoo'):a=3
    if k in ('royal-cannon','royal-ribauldequin','sultans-elite-tower-elephant'):a=4
    if k.startswith('mansa-') and c=='ma' and 'farimba-garrison' in sites:note='Garnison de Farimba et choix d’amélioration.'
    if c=='vik' and k.startswith('danevirke'):a=3;note='Amélioration des palissades au III par recherche ou par le château de Valdemar.'
    if c=='mo' and k=='trader':a=2
    if c in ('ab','ay') and k=='battering-ram':a=1;note='Assemblage par les troupes dès le I.'
    if k=='cheirosiphon':
        if c=='by':a=2
        else:note='Rang de l’atelier. Accès de campagne à vérifier.'
    if c=='ch' and k in ('zhuge-nu','grenadier'):note='Dynastie '+('Song.' if k=='zhuge-nu' else 'Ming.')
    if c=='hl' and k=='handcannoneer':note='Importations bourguignonnes au King’s College pour l’accès au III.'
    if c=='ru' and k.startswith('stone-wall'):note='Nécessite la tour Spasskaïa.'
    if c=='ja' and k in ('ozutsu','ribauldequin'):note='Forgeron d’armes de Tanegashima.'
    if c=='sen' and (k.endswith('-levy') or k=='daimyo'):a=max(2,a);note='Domaine de clan requis.'
    if c=='sen' and k=='ozutsu':note='Recherche au domaine Oda. Dépend du soutien du clan.'
    if c=='zx' and k in ('imperial-guard','yuan-raider'):note='Protecteurs dynastiques à la bibliothèque de Zhu Xi.'
    if c=='kt' and k in 'chevalier-confrere condottiero genitour genoese-crossbowman hospitaller-knight serjeant szlachta-cavalry teutonic-knight'.split():note='Choix de commanderie requis.'
    if c=='by' and 'mercenary-house' in sites:note='Mercenaire selon le contrat ou les échanges disponibles.'
    if 'foreign-engineering-company' in sites:a=4;note='Recrutement par la Société d’ingénierie étrangère.'
    if c=='je' and k.startswith('jeanne-darc'):note='Niveau '+str(a)+' du personnage, lié à l’expérience.'
    if c=='tug' and k in ('healer-elephant','imam'):note='Voie du Dôme de la foi au II. Mosquée au III.'
    if c=='mac' and k=='varangian-warcamp':note='Fiche sombre au I. Le guide officiel présente le camp au II.'
    if c=='gol' and k=='relic-ovoo':note='Requiert une relique. Âge indicatif.'
    if c in ('ch','zx') and k=='village' and c=='zx':note='Bâtiment dynastique.'
    return a,note

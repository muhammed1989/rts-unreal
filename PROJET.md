# Les Royaumes du Seuil

## U52 · La tour de Galata et les sept collines

**Campagne 1453.** Le site local (69,23) reçoit une tour en maçonnerie à galerie ouverte, avec toiture nervurée et épi de faîtage. La construction visuelle passe par `Galata52.inl` comme les autres monuments de campagne. L'ancien fichier du monument reste intact. Le profil temporaire de campagne utilise un soleil à 31°, un appoint froid réduit, une perspective aérienne et une brume à partir de 235 m et un contraste de 1,052. L’exposition reste fixe et la netteté conserve la valeur du projet. Les rues en creux autour du site sont raccordées au relief visuel sans modifier les coûts de déplacement.

**Escarmouches Istanbul et Istanbul · Le Bosphore.** Lancer une nouvelle partie. Le salon propose Immense. Entre les continents, le transport se construit au chantier naval dès l’âge II. Approcher le bateau de la rive, sélectionner les troupes, faire un clic droit sur la coque. Vérifier le nombre de passagers avant de donner au navire un ordre sur l’eau puis sur la plage adverse. La conquête se joue sur les halles. Le mode Marches conserve sa victoire aux points.

Voir [le rapport des cartes](RAPPORT_MAPS.md) pour les essais et la compatibilité des sauvegardes.

## U51 · Istanbul en escarmouche

Les variantes 3 et 7 utilisent les côtes d’Atlas42.inl et les ponts de Rives44.inl. Le salon propose Immense à la sélection. Les anciennes sauvegardes et la campagne gardent leurs cartes. Voir [le rapport des cartes](RAPPORT_MAPS.md) pour les mesures, les limites et le contrôle de navigation.

## U26 · Cavalerie et uniformes
Branche u26/cavalerie. Windows dans Builds/U26/Windows. Les rangs II, III et IV de l’écurie ont des coûts, vitesses et statistiques distincts. La garde du Saray se recrute à l’écurie, le janissaire au Saray. Le chevalier royal français et l’éclaireur gardent leurs propres règles. Galop.h génère les montures articulées et les triangles des vignettes. Uniforme26.h contient les portraits, le manteau et les accessoires du janissaire. Références visuelles fournies par le joueur, géométrie locale.
Contrôle avec -EssaiRTS -Arsenal24 -Focus24=Stable et -Peuple=0, 1 ou 2. Vérifier RTS_CAV26 et RTS_LOT24. -Campagne -Revue26 place les unités en ligne pour les captures. Ces placements ne changent pas les départs normaux.

## U25 · Dépôts et moulin
Lancer Builds/U25/Windows/RoyaumesDuSeuil.exe. Le joueur dépose sur le pourtour du centre, avec calcul du trajet et prise en compte des places déjà ciblées. Le moulin conserve son accès existant. Tests RTS_DEPOT25 sur quatre côtés, quatre coins et obstacle en mouvement. -EssaiRTS -Campagne -Moulin25 pour le menu, ajouter -Chantier25 pour la file. -Berger19 pour le curseur décalé.

## U24 · Demeures et recrutement
Sur u24/saray, lancer Builds/U24/Windows/RoyaumesDuSeuil.exe avec le répertoire Windows complet.
Les maisons ottomanes suivent le camp, du bois au colombage puis à deux versions de la maison à encorbellement. Les deux derniers modèles partagent les mêmes cotes. La campagne utilise l’âge IV. Le Saray est une interprétation de Topkapı d’après les références fournies, distincte du monument impérial.
Caserne pour épéistes, fauconneaux et acier. Écurie dès II pour les cavaliers. Après la caserne, Saray ottoman, château français ou fort germain dès III pour l’élite et la catapulte, bombardier dès IV. La clé interne Keep reste commune. Files militaires partagées comme avant.
Test -EssaiRTS -Arsenal24 avec -Peuple=0, 1 ou 2. Le test place les bâtiments sur la carte et fournit les ressources, puis exerce la vraie file de recrutement. RTS_LOT24 valide les prérequis, six recrutements, une pierre et, chez les Ottomans, un tir de fusil. -Focus24=House ou Keep et -Facade24 pour les captures. Les essais ne font pas partie des départs normaux.

## U22Ville · Rues et quais de Constantinople

L’export de comparaison `Builds/U22Ville/Windows/RoyaumesDuSeuil.exe` correspond au commit `acc9168`, avant les changements de caméra U23. Ouvrir Campagne, puis Constantinople 1453. F6 donne la vue générale. F5 parcourt les repères dont le port. F3 masque ou rétablit l’interface.

Les galeries et auvents prolongent les maisons existantes avec le même repère de façade dans `VieQuartier.h`. Le décor procédural de `VieUrbaine.inl` ajoute dallage, étals, potences, caisses et tonneaux. Les passants, vendeurs et dockers sont animés dans `Frontiere.cpp`. Ces ajouts et le roulis des navires sont purement visuels. Les caisses suspendues sont fixes.

Validation sur Windows, Unreal 5.9. Compilation et export réussis. Les deux tests de campagne PortVue et Garnison donnent `RTS_TEST 1`, 51 civils dont 23 supplémentaires et 180 cases pavées. Après une saturation mémoire avec plusieurs instances simultanées, vérifier une seule vue à la fois. Les captures locales sont dans `Saved/Rues22PortVue.png`, `Saved/Rues22Garnison.png` et `Saved/Quai22PortVue.gif` avec des réglages graphiques réduits. Pas de mesure de performance sur cette version.

## U22 · Charpentes et artillerie
Lancer Builds/U22/Windows/RoyaumesDuSeuil.exe ou Assaut.cmd. Conserver le dossier Windows entier.
En solo hors siège, halles, maisons et casernes suivent l’âge du camp. Bois et bardeaux, puis colombages et tuiles en relief, modèles propres aux peuples à partir du III et ornements impériaux au IV. Les autres bâtiments gardent leur apparence. Source/Seuil/Charpente.h et Sahi.inl sont des géométries originales sans collision. Aucun changement de coût ni de puissance.
Captures Unreal avec -EssaiRTS -Vallee=0 -SansHUD -Hameau22 et -Avance=0/420/975/2150 (une valeur par lancement), ou -Assaut21 -Batterie22 pour le Şahi. Les captures avec Avance utilisent le joueur automatique.

## U21 · Assaut de Constantinople, sélection et récolte basse

Branche `u21/berger`. Conserver le dossier Windows complet et lancer `Builds/U21/Windows/RoyaumesDuSeuil.exe`.

Pour la variante de combat, ouvrir `Builds/U21/Windows/Assaut.cmd` ou lancer le jeu avec `-Assaut21`. Cette variante ajoute des renforts et leur capacité de population. Elle ne modifie pas le départ économique de la campagne normale. F4 bascule la caméra vers le front occidental, F3 affiche ou masque l’interface. Les effets de poudre, de pierre et les boulets en 3D suivent les tirs réels de la simulation.

Le bombardier ottoman s’appelle Şahi. Construire une caserne puis un fort et atteindre l’âge IV. Le fort assure la production. L’icône dans la caserne redirige l’ordre vers le fort. Les autres civilisations conservent le nom Bombardier. Test -EssaiRTS -Campagne -Sahi21 pour la construction et le recrutement. -Transport21 montre la corbeille du villageois. Le test RTS_VIANDE21 vérifie le transport puis la remise.

Le clic gauche sur le corps d’une unité mobile alliée a priorité sur une ressource. La sélection par rectangle reste disponible. Viser le mouton puis faire un clic droit avec un villageois pour le conduire et récolter les vivres. Le ruban et la clochette indiquent l’appartenance au camp. Un tintement synthétisé est émis à la prise par le joueur et respecte F9. Cinq portions sur une peau représentent les 120 vivres. Chaque tranche récoltée de 24 vivres retire une portion. La cueillette et la viande utilisent une pose agenouillée interpolée sur le squelette existant.

Vues de contrôle avec -EssaiRTS -Campagne. -Clic21 teste les coordonnées projetées du personnage et du mouton puis ordonne un déplacement. Lancer sans -nosound pour vérifier le journal RTS_SON sonnaille. -Viande20 et -Baies21 exposent le taux de flexion dans RTS_GENOU. -Laine20 montre le ruban. Aucun nouvel asset externe.

## U20 · Cavaliers et troupeaux

Branche `u20/troupeaux`. Démarrer `Builds/U20/Windows/RoyaumesDuSeuil.exe` en conservant le dossier Windows complet.

Un soldat ou un villageois à six cases ou moins peut rallier un mouton sauvage. Les centres et moulins attirent également les animaux. Le collier turquoise ou rouge indique le camp. Clic gauche sur un mouton allié vivant puis clic droit sur une case libre, une halle ou un moulin. Un villageois envoyé par clic droit sur le mouton le conduit au dépôt de vivres le plus proche. Après l’abattage, les travailleurs prélèvent la viande par trajets de 24 vivres. La réserve est de 120 par bête. Le moulin se construit via la palette du villageois pour 85 bois.

La simulation tient un indice stable par bête. Les réserves se déplacent avec elle. Le dépôt de nourriture est choisi par distance sur la grille. Les rendus procéduraux originaux Galop.h, Laine.h et Nature.inl remplacent les maillages fixes du cheval et du mouton et détaillent les ressources. Silhouette.h ajuste le pas de l’infanterie existante. Les anciennes vignettes de cavalier et de maison restent utilisées pour le cavalier et le moulin.

Tests de campagne RTS_GUIDE20, RTS_MOULIN20, RTS_GROUPE19 et RTS_DEPOT19. Avec -EssaiRTS -Campagne, vues -Galop20 -SeriePas, -Laine20, -Viande20 et -Moulin20. Les 61 captures de galop vont des images 85 à 145. Pas d’import de ressources externes.

## U19 · Village et récolte

Branche `u19/batisseurs`. Lancer `Builds/U19/Windows/RoyaumesDuSeuil.exe` en conservant le dossier Windows complet.

Sélectionner un ou plusieurs villageois, survoler une ressource puis faire un clic droit. Les travailleurs répartissent les dépôts sur cinq places devant le porche. Quand une réserve est épuisée, ils cherchent la même ressource dans un rayon de 14 cases autour de la précédente. Sans relève, un message signale la disponibilité du villageois. Le clic droit du centre sur une réserve définit le ralliement des recrues. Quatre moutons de 120 vivres près du village, également près du rival en partie libre.

Le chantier du joueur attend son bâtisseur. Lui donner un autre ordre annule et rembourse ses chantiers. Une maison près d’une autre s’aligne à deux cases de centre à centre, y compris si la première est encore en file. Progression sur le producteur et sur le chantier.

Modèles originaux Blender dans SourceArt/Civils. Tools/civils19.py, Tools/import19.py et Tools/portraits19.py génèrent les modèles, les importent et rendent les vignettes. Le sipahi reste un maillage statique. Inspiration pour les moutons près du centre [Empire Wars](https://www.ageofempires.com/news/empire-wars-has-come-to-age-of-empires-iv/).

Tests de campagne avec -EssaiRTS -Campagne. RTS_DEPOT19 suit six dépôts après transition entre deux moutons. RTS_GROUPE19 suit quatre travailleurs sur une même cible jusqu’à 360 vivres. RTS_TRAVAIL couvre le déplacement avant construction, l’annulation remboursée et les maisons mitoyennes. Captures via -Retour19, -Centre19, -Travaux19, -Maisons19, -Berger19 et -Sipahi19.

## U18 · Double enceinte et production

Branche `u18/theodose-double`. Lancer `Builds/U18/Windows/RoyaumesDuSeuil.exe` et conserver tout le dossier Windows. Campagne → Constantinople 1453 → F7. U17 reste disponible.

- Le front ouest associe un fossé sec, un muret bas, un premier mur et une enceinte plus haute. Les tours quadrangulaires sont décalées. Les parements alternent pierre et brique. Les trois images du producteur et [cette étude de Tufts](https://dl.tufts.edu/downloads/79408857f?filename=z603r889n.pdf#page=57) guident les proportions. La géométrie est originale et adaptée à la grille. Le muret bas est décoratif, le relief affecte le coût du trajet. Les deux enceintes principales sont destructibles indépendamment. Les murs maritimes restent simples.
- Avec les bombardiers, viser le mur bas puis redonner un ordre sur le grand mur à travers la brèche. Une destruction extérieure seule ne déverrouille plus le palais. Les rues et le terre-plein sont dégagés sur le trajet d’assaut central. L’essai de traversée isole le déplacement avec une percée simulée, l’essai de siège utilise des tirs réels de la simulation.
- Les recrues cherchent une place libre du côté de la caméra en priorité, à quatre cases pour le centre et trois pour la caserne. Si ce côté est encombré, recherche de proximité habituelle. Les files de construction, de recrutement, de recherche et de marine affichent progression, durée restante et nombre en attente. Un indicateur sur le terrain suit aussi le bâtiment en chantier.
- Essais Windows avec `-EssaiRTS -Campagne` et selon la vue `-Murs18 -SansHUD -Traverse`, `-Tours18 -SansHUD`, `-Production18`, `-Caserne18` ou `-Front17`. Les deux premières vues utilisent une caméra d’inspection. Les vues de production utilisent la caméra de partie.

Essais U18 • Le villageois sort à quatre cases et le garde à trois. Les deux sont visibles sur les captures RecrueU18 et InfanterieU18. Les composantes de marche et de travail du cycle d’animation sont initialisées à zéro. Progressions simultanées maison et villageois, puis janissaire en caserne. Le siège vérifie 48 sections extérieures, le grand mur intact après la première percée, puis 16 tirs sur la section intérieure, la prise du palais et cinq parcours de rue. Les 21 simulations libres sont passées avant la dernière correction visuelle des poses.

## U17 · Ports, garnison et sons

Branche `u17/garnison`. Garder tout `Builds/U17/Windows` et lancer RoyaumesDuSeuil.exe. Le siège se lance dans Campagne → Constantinople 1453. Les parties libres gardent leur départ de fondation.

- F8 rejoint le chantier ottoman, N parcourt les navires. Une galère et une felouque attendent dans la baie sud. Le chantier byzantin est au port méridional de la ville. Les gardes tiennent les quartiers jusqu’à la brèche. Les arbalétriers surveillent les murs.
- Ctrl et un chiffre de 0 à 9 mémorisent la sélection courante, y compris les groupes mixtes. Le chiffre seul rappelle les survivants, deux pressions recentrent. Les deux touches Ctrl et les chiffres du pavé numérique sont acceptés. Les groupes sont propres à la partie.
- F9 active ou coupe le son en jeu. Ambiance du village, ordres et effets sur les événements de la partie. Les voix turques sont réservées aux Ottomans. Les répliques et les alertes sont une sélection de la banque Godot. Tous les événements du jeu Godot n’ont pas leur équivalent dans Unreal.
- Sources sonores locales du producteur dans MonRTS/assets/audio et MonRTS/data/sancak.json. La banque Sancak et les fichiers Sancak_2_TR n’ont pas de licence de redistribution publique documentée. Ne pas publier l’export privé avec ces sons. Les échantillons générés dans Content/SonsPrives sont ignorés par Git. Pour les reconstituer sur ce PC, lancer `python Tools/sons17.py` avec miniaudio installé dans Saved/AudioTools. Les WAV sont extraits sans rééchantillonnage et les MP3 décodés en mono PCM16 48 kHz.
- Essais Windows avec `-EssaiRTS -Campagne` et les options `-Groupes -Ecoute`, `-Ports17`, `-Ville17` et `-Front17`. Les évènements clavier sont injectés dans le contrôleur Unreal.

Contrôle U17 dans l’export Windows • rappel des huit unités après Ctrl + 1, 68 arbalétriers et 16 soldats en ville, trois lancements sur les deux chantiers, cinq trajets dans les quartiers, brèche en 16 coups et victoire simulée. La lecture audio est confirmée par le mixeur pour l’ambiance, deux répliques et le canon. Utiliser -seconds=7 pour cet essai, le mode benchmark coupe le son.

## U16 · Arsenal et groupes

Branche `u16/arsenal`. Lancer `Builds/U16/Windows/RoyaumesDuSeuil.exe` en conservant le dossier Windows complet. U15 reste séparé.

- Campagne → Constantinople 1453. Aucun bateau offert devant la ville. Les gardes réagissent à la proximité d’une menace. Les arbalétriers surveillent les remparts. Un boulet de bombardier voyage quatre pas de simulation (0,8 s à vitesse normale) avant les dégâts. La trajectoire est dessinée dans le HUD et suit la cible, sans collision physique.
- Les cartes passent de 192 × 144 à 224 × 168. Une baie au sud du camp rejoint Marmara. Sélectionner un villageois, choisir le chantier à partir de l’âge II et viser une case littorale turquoise. F8 cadre la baie en campagne. Prévoir 130 bois et 30 pierre. Le chantier sélectionné ouvre une file navale commune. La felouque demande 65 bois et 20 or, la galère 105 bois et 45 or à partir de l’âge III. Libérer le chenal entre les lancements.
- Double clic sur une unité pour réunir son type dans un rayon de 12 cases. Ctrl + chiffre mémorise la sélection, le chiffre la rappelle, deux frappes successives recentrent la vue. Pavé numérique accepté. Les boutons affichent le numéro et l’effectif vivant.
- Modèles originaux dans SourceArt/Arsenal. Scripts Tools/arsenal16.py, Tools/import16.py et Tools/portraits16.py. La galère et le chantier sont statiques, le janissaire utilise le squelette à 18 os. Les autres troupes conservent leurs visages. Le rendu reste stylisé.
- [Comparaison des civilisations et des dynasties](CIVILISATIONS.md). Les fiches de préparation montrent les risques liés au jeu de chaque peuple.
- Vérification reproductible avec -EssaiRTS -Campagne et selon la vue -Arsenal, -Amiral, -Percee -Boulet, -Ortas ou -Groupes. Les tests appellent la simulation et les fonctions de sélection directement. Les captures utilisent l’export hors écran. Les commandes souris et clavier restent à vérifier à la main.

Résultats U16 sur Windows • 21 simulations sur sept cartes avec âge IV, foire et issue de partie. En campagne, accès au Bosphore et à la Corne, 16 tirs pour une brèche avec une pièce isolée, riposte, victoire après destruction du palais. Sélection de six janissaires et deux bombardiers. Captures dans Saved/*U16.png.

## U15 · Les ateliers de Constantinople

Branche u15/relief. Lancer `Builds/U15/Windows/RoyaumesDuSeuil.exe` avec tout le dossier Windows. Campagne → Constantinople 1453. H recentre le camp, F6 montre la ville et la molette rapproche la vue. La partie libre conserve la fondation manuelle. U14 reste dans son propre dossier.

- Deux nouveaux personnages Blender originaux avec 18 articulations. Le maraîcher alterne avec les autres villageois, le janissaire ottoman porte la coiffe d’orta, le sabre, les épaulières et le bouclier. Mouvements de tête, pas et flexion du buste ajustés. Les gestes restent procéduraux. Le cavalier et les pièces de siège conservent leurs modèles.
- Trois nouvelles variantes de maison, mercerie, teinturerie et entrepôt. Implantation déterministe sur 133 parcelles existantes, également disponible sur des maisons ottomanes construites en jeu. Les noms décrivent les silhouettes, sans nouvelle fonction économique. Onze cours plantées, conifères étagés, sol et lisières plus contrastés. Six trajets restent accessibles. Aucune modification du combat, du placement logique ni de l’économie.
- Sources originales dans SourceArt/Hommes et SourceArt/Mahalle. Régénérer avec python Tools/habits.py (bpy et scripts du projet) et python SourceArt/comptoirs.py. Tools/ateliers15.py importe les GLB dans /Game/SeuilU2/Ateliers. Escarmouche.ps1 -Exporter -Tester reconstruit le jeu. Les modèles Unreal importés et les images de Saved sont locaux.
- Références de lisibilité et d'ambiance fournies par le joueur, voir les deux liens U14. Captures dans Saved/*R15.png. Options de test -EssaiRTS -Campagne puis -Escorte, -CentreVille, -Faubourg, -Lisiere ou -Percee -Traverse. -Ortas, -Metiers et -Bosquet utilisent des cadrages rapprochés spéciaux, -SansHUD masque les commandes. Aucun photomontage.
- Contrôles automatisés de la simulation U15 sur sept terrains et trois peuples. Le démarrage de l’éditeur pour l’import a émis des messages génériques LogAutomationTest « Condition failed » avant l’exécution du script. Import validé par ATELIERS_OK et contrôle du chargement en jeu.

## U14 · Le camp devant les murs

Lancer `Builds/U14/Windows/RoyaumesDuSeuil.exe` en conservant le dossier Windows entier. Branche locale u14/camp.

- Partie libre. Choisir le site ou valider avec Entrée. Quatre villageois et un éclaireur. Sélectionner la halle, cliquer sur Villageois, puis donner un clic droit sur les baies pour affecter les recrues. La file illustrée accepte quatre ordres dans la limite de population.
- Sélectionner un villageois pour ouvrir les bâtiments. Le survol affiche coûts, conditions et durée. Cliquer sur la vignette puis sur le terrain. Le cadre coloré indique si le centre du lot est disponible. Clic droit pour annuler. B reste une alternative. Un seul dépôt affiche sa réserve. L’épée indique une attaque au clic droit.
- Campagne → Constantinople 1453. H recentre le camp, F7 le front, F6 la ville. Carte de 192 × 144 cases, départ à 49 colonnes du mur au niveau de la brèche. Les arbalétriers ripostent à 12 cases, les bombardiers visent le mur à 11. Une courtine intacte de 320 PV demande 16 coups de 20. Les remparts suivent sept décrochements supplémentaires. Trente maisons ajoutées. Le tracé reste stylisé sur grille et les sites asiatiques restent décoratifs.
- Vérification Windows automatisée. 21 duels sur 7 terrains et 3 peuples au quatrième âge avec fin de partie. Brèche, riposte, assaut victorieux et expiration du siège. Cinq trajets de cavalier, six accès topologiques et test du ralliement. Captures hors écran dans Saved/*E14.png. Le survol et les ordres de démonstration sont programmés. Pour reproduire les scènes, utiliser -EssaiRTS -Campagne puis -FileDemo -Apercu, -PlanDemo, -Ouvriers -Apercu, -DepotSeul ou -Percee -Viseur avec -PhotoRTS=chemin_absolu.png.
- Références de conception fournies par le joueur. https://www.youtube.com/watch?v=1w-gEiR6MaQ (2 min 23, 2 min 26 et 15 min 55), https://www.youtube.com/watch?v=KioKge3DK6E (5 min 12 et 5 min 29). https://www.ageofempires.com/news/age-of-empires-iv-tips-to-help-you-get-started/ pour le ralliement. Les douze portraits proviennent des modèles du projet rendus avec Tools/portraits.py et Blender. Plusieurs actions partagent une image. Aucune image vidéo ou satellite intégrée.

## U13 · Théodose

Lancer `Builds/U13/Windows/RoyaumesDuSeuil.exe`. Campagne → Constantinople 1453. Au départ, sélectionner les deux bombardiers, puis clic droit sur une courtine de la muraille occidentale. Portée 11 cases contre les murs, 40 dégâts par tir, 16 pas de simulation entre tirs. Une courtine de 320 PV demande huit boulets, une tour de 540 PV en demande quatorze. La garnison se tient désormais au sud du palais, près de l’Hippodrome. F5 parcourt les repères. F6 cadre les deux rives en campagne. Molette pour le dézoom stratégique.

Les sept cartes sont étendues au chargement de 112 × 84 à 168 × 126 cases. Le noyau des données locales est décalé de (+28,+21). Le terrain périphérique prolonge eaux et collines et ajoute des ressources. Partie libre garde les gués. En campagne le détroit et la Corne d’Or sont ouverts, Galata est au nord, la péninsule possède plusieurs hauteurs. Le palais se trouve désormais au sud-est de Sainte-Sophie. Le noyau regroupe 96 maisons et boutiques, dont dix sur les terrasses de Galata. L’extension terrestre occidentale suit une enceinte oblique jusqu’à Marmara (Theodose.inl). Elle ajoute le palais des Blachernes, une colonne sur la Mésè et une évocation de l’aqueduc de Valens (Valens.inl). Sur la rive asiatique, Asie.inl crée Chrysopolis et Chalcédoine, chacune avec 32 bâtiments. Jardins.inl ajoute les parterres. Les terrasses, jardins et remparts suivent les vues et plans fournis par le producteur. Les cartes de plusieurs époques servent de repères de situation, sans reproduire leurs images. Les quartiers asiatiques n'ont pas de simulation économique autonome et il n'y a pas de débarquement.

Sainte-Sophie et l’Hippodrome sont des géométries procédurales originales (FByzance). Repères historiques consultés : [Smarthistory](https://smarthistory.org/hagia-sophia-istanbul/), [Hippodrome](https://www.thebyzantinelegacy.com/hippodrome), [obélisque](https://www.thebyzantinelegacy.com/theodosius-obelisk). Distances condensées pour la jouabilité. Les proportions, les défenses et les quartiers restent stylisés. Aucun modèle importé depuis ces références.

Contrôles U13 sur l’export Windows : 21 duels à l’âge IV et 7 défaites par inactivité sur les cartes libres. En campagne, 215 segments et tours, 34 maisons supplémentaires à l’ouest (194 maisons et boutiques avec les deux rives), itinéraires navals vers la Corne d’Or et le nord du détroit, canon immobile pendant huit tirs, victoire par assaut et défaite au terme des 4 500 pas. Cinq trajets de l’éclaireur vérifiés sur une copie sans dégâts ennemis. Lancement par le menu et sélection d’un navire par entrée clavier automatisée. Captures dans Saved : Rives20, Tribunes20, Valens20, GrandAngle20, Garnison20, Chrysopolis20 et Percee20. Vues de contrôle prises dans le jeu, avec des cadrages dédiés pour les panoramas. Pas de chronométrage manuel d’une partie complète ni de relevé topographique à échelle réelle.

## U12 · Brèches et bataille de Marmara

Lancer `Builds/U12/Windows/RoyaumesDuSeuil.exe` puis **Campagne → Constantinople 1453 → Lancer le siège**. Commandez deux bombardiers et six janissaires devant la muraille occidentale. Percez une courtine, puis détruisez le palais au sud de la grande coupole. H rejoint la base arrière. Les défenseurs gardent le palais et lancent des sorties. Il s’agit d’une évocation libre avec des modèles existants pour la garnison, pas d’une restitution archéologique.

**Partie libre** charge le relief et les ressources sans quartiers, flotte ni monuments. Cliquez près du départ ou appuyez sur Entrée pour fonder la première halle et démarrer la simulation. Chaque camp dispose de quatre villageois et d’un cavalier. Les unités et bâtiments ennemis sont masqués hors de portée des alliés (12 cases pour le cavalier, 6 pour les autres). La géographie reste visible. Aucun mode réseau dans cet export.

**Marine et siège** N ou le bouton **Navire suivant** parcourt les trois navires alliés. Le clic gauche sélectionne aussi un navire. Clic droit sur l’eau pour naviguer, sur un ennemi pour le viser ou sur une tour ou une courtine pour la bombarder. Les navires tirent automatiquement sur les navires ennemis proches quand ils sont au repos. Chaque navire coulé rapporte 55 or au camp adverse. Le groupe G reste réservé à l’armée terrestre.

Un clic droit sur un mur avec un soldat ou un bombardier déclenche aussi un siège depuis la terre. La maçonnerie s’affaisse et la case devient franchissable à zéro PV. Les tours et courtines sont neutres. Les portes restent ouvertes. Les navires ne transportent pas de troupes et ne sont pas remplaçables. Les six unités sont réparties entre les deux camps sur la mer de Marmara, hors limite de population et hors score de contrôle terrestre.

Les 24 maisons supplémentaires portent le total à 92. Douze jardins et de nouveaux passages complètent la trame des rues. Le tracé reste fondé sur la grille. Les règles navales et les résistances sont dans `Content/Rules/Marine.csv`, les trajectoires navales dans `Source/Seuil/Marine.cpp` et les emprises urbaines dans `Tools/atlas_villes.py`.

Contrôles U12 sur export Windows : la campagne expire après 15 minutes (4 500 pas) si le palais tient. Victoire vérifiée par percée à l’ouest et assaut, défaite par expiration, 111 sections ou tours, navigation, bombardement et traversée de la brèche par le cavalier, navire adverse coulé et cinq trajets urbains. Partie libre : fondation par Entrée, découverte puis masquage de l’adversaire, 21 duels terminés à l’âge IV (7 terrains × 3 peuples). Entrées clavier automatisées et captures dans Saved (Mission14, Rempart14, Mer14, Fondation14). Le terrain reste visible même hors de portée. Pas de test réseau ni de partie complète manuelle.

## U11 · Istanbul, les murailles et le port

Lancer `Builds/U11Port/Windows/RoyaumesDuSeuil.exe`, puis **Campagne → Constantinople 1453 → Lancer le siège**. Commandez deux bombardiers et six janissaires devant la muraille occidentale. Percez une courtine, puis détruisez le palais au sud de la grande coupole. H rejoint la base arrière. Les défenseurs gardent le palais et lancent des sorties. Il s’agit d’une évocation libre avec des modèles existants pour la garnison, pas d’une restitution archéologique.

**Partie libre** charge le relief et les ressources sans quartiers, flotte ni monuments. Cliquez près du départ ou appuyez sur Entrée pour fonder la première halle et démarrer la simulation. Chaque camp dispose de quatre villageois et d’un cavalier. Les unités et bâtiments ennemis sont masqués hors de portée des alliés (12 cases pour le cavalier, 6 pour les autres). La géographie reste visible. Aucun mode réseau dans cet export.

**Marine et siège** F5 parcourt la coupole, Galata, le marché, le port, la porte maritime, la porte occidentale et l’avenue des bains. H revient au village et E à l’éclaireur.

L’enceinte mesure 41 × 30 cases sur une carte de 112 × 84. Les courtines et les 32 tours bloquent le déplacement. Neuf portes, dont trois vers le quai, restent ouvertes. Les places et les rues restent non constructibles. Le quartier compte 68 maisons et boutiques de huit types, six bains, sept fontaines et quatorze étals. Le port de Marmara offre une promenade de 41 cases, cinq pontons et six voiliers. Les navires restent à quai, les remparts sont neutres et permanents, les 28 passants sont décoratifs. Le plan est une interprétation originale pour la stratégie.

Les nouveaux personnages sont un sabreur (9 748 triangles) et un tisserand (8 450 triangles). Ils alternent avec les modèles U10 et reprennent le même squelette de 18 os. Les bâtiments partagent les mêmes maillages en mémoire, avec un acteur distinct pour conserver les matériaux importés. Les arbres portent des grappes de feuilles et les courants de l’eau suivent deux échelles de turbulence.

Contrôles U11Port. Les 21 duels automatisés sur les sept cartes atteignent l’âge IV et se terminent. Les sept tests de joueur inactif se soldent par une défaite. Le cavalier rejoint les cinq destinations, dont le quai et la sortie ouest. Parcours clavier F5, H et E vérifié. Test hors écran de 200 images avec 160 unités ajoutées près du village, 79,95 images/s pendant cette exécution. Captures dans `Saved/*11b.png`. Les rues suivent une grille régulière et les navires ne sont pas pilotables.

## U10 · Istanbul, les deux quartiers

Ouvrir `Builds/U10Istanbul/Windows/RoyaumesDuSeuil.exe` ou `Fluide.cmd`. Sélectionner **Partie libre**, **Istanbul** et lancer. F5 visite le quartier de la coupole, Galata, puis la place du marché à l’ouest. Dézoomer pour voir les deux quartiers et la rue qui les relie. H revient au village, E sélectionne le cavalier.

Les 21 maisons et boutiques et les deux fontaines occupent 86 cases. Les trottoirs et les chaussées sont libres pour les unités. Le jeu refuse les constructions sur les zones pavées. Le tracé se trouve dans `Tools/atlas_villes.py` qui produit les cases d’obstacle et `Content/Vallees/Quartiers.csv` ensemble. Les bâtiments urbains sont des décors neutres, les maisons bâties par le joueur ottoman utilisent aussi deux des nouveaux modèles.

Douze passants décoratifs suivent les trajets de `Content/Vallees/Promenades.csv`. Le générateur vérifie que chaque trajet reste sur les cases pavées praticables. Ils ne consomment pas de population et ne participent pas aux combats.

Les modèles Blender Batelier (8 524 triangles) et Sentinelle (9 884 triangles) conservent les 18 os et le pilote de mouvement. Les ouvriers et l’infanterie portent des vêtements superposés. Les arbres utilisent moins de sommets par bouquet. Les teintes du sol suivent la pente et l’humidité. Les remous perturbent les UV de l’eau.

Validation sur le paquet Windows U10Istanbul. Les 21 duels sur 7 cartes atteignent l’âge IV et se terminent, les sept joueurs inactifs perdent. Le cavalier atteint (62,47), (70,47) et (79,47) dans la même partie. F5, H et E testés par commandes clavier automatisées. Captures 1600 × 900 dans `Saved/*10b.png`. Test de charge hors écran sur 200 images avec 160 unités ajoutées, 80,81 images/s dans cette exécution. Compilation Unreal et validation de la scène historique réussies. Les façades se répètent et les passants suivent des parcours décoratifs sans évitement des troupes.

## U9 · Les cités du Seuil

Lancer `Builds/U9Villes/Windows/RoyaumesDuSeuil.exe` ou `Fluide.cmd` dans le même dossier. Dans **Partie libre**, sélectionner le peuple et la carte, puis **Lancer la partie**. E centre le cavalier, H revient à la cité. Sur les quatre cartes urbaines, F5 passe d’un monument à l’autre. Les losanges dorés de la mini-carte indiquent ces monuments neutres. Leur emprise de 3 × 3 cases bloque les déplacements et la construction.

La touche T dans la préparation alterne deux règles. Dans **Marches**, chaque seconde, chacun des trois secteurs du tiers central donne un point au camp qui y a le plus de soldats vivants, éclaireur compris. Les égalités locales ne rapportent rien. Au bout de 15 minutes de simulation, le score le plus élevé gagne. Si le score est à égalité, la partie continue jusqu’à la première seconde qui départage les camps. **Conquête** désactive le score et le temps limite. Dans les deux modes, détruire la halle adverse donne une victoire immédiate.

Les sept cartes font 112 × 84 cases. Le générateur `Tools/atlas_villes.py` produit les CSV de terrain, les sites et l’atlas. Les pentes ralentissent la marche et pénalisent les itinéraires abrupts. Les deux camps ont des ressources initiales à même distance. Les gisements hors du village obligent à choisir quels passages tenir.

- Istanbul comprend la Corne d’Or, le Bosphore, la mer de Marmara, Galata et la grande coupole.
- Rome oppose les deux rives du Tibre et ses collines autour de l’amphithéâtre.
- Athènes associe les hauteurs du temple et la baie du Pirée.
- Paris place la cathédrale sur une île entre les bras de la Seine.

Les tracés et les monuments sont des interprétations pour l’escarmouche. Les quartiers historiques ne sont pas reconstitués rue par rue. Les villageois portent un paquetage et un marteau, les lanciers des épaulières et un bouclier étoilé. Les variantes d’infanterie partagent encore le même squelette et la même silhouette de base. U9 inclut les indicateurs de récolte et le mouvement des ouvriers d’U8b.

Contrôles U9 sur l’export Win64 Development en 1600 × 900. Les 21 duels automatisés (7 cartes × 3 peuples) atteignent l’âge IV et activent la foire, 5 fins anticipées et 16 départages à 15 minutes. Durées de 8 min 22 à 15 min à vitesse normale. Sept défaites en cas d’inactivité. Les tests de simulation couvrent aussi le départage après égalité et la désactivation du score en conquête. Parcours clavier automatisé sur Istanbul, F5, H et E vérifiés. Captures dans `Saved/*V9.png`. Test de charge hors écran sur 200 images avec 160 unités ajoutées, 71,58 images/s mesurées pendant cette exécution. Le test ne mesure pas une partie complète en fenêtre. Compilation éditeur et jeu réussie, avertissements de conversion flottante dans le HUD. Le test historique `python Tools/validate.py` valide séparément 73 instances et quatre caméras.

Les règles de placement espacent les constructions de 3 à 5 cases. Les bâtiments bloquent toujours leur case centrale dans le calcul des chemins. Le bord du terrain peut être visible au grand dézoom. La répétition du motif de l’eau et les silhouettes communes aux unités spéciales restent perceptibles.

## U8a · Conseil économique

Premier passage de nuit terminé le 25 décembre. Lancer `Builds/U8a/Windows/RoyaumesDuSeuil.exe`. U8 conservé. J, le bouton Aide ou un clic sur l’âge ouvre le conseil. Les stocks, coûts, bâtiments manquants et délais viennent des règles et des files du joueur. Les conseils varient selon le peuple et l’âge. Au quatrième âge, le monument puis le bombardier remplacent le prochain âge. Aucune modification des coûts ni des ordres automatiques.

Vérifié dans l’export sur les trois cartes et les quatre âges (Saved/Conseil8a0.png à Conseil8a3.png). Les douze combinaisons peuple et âge passent le contrôle des coûts, les neuf duels atteignent l’âge IV et se terminent. Les clics Lancer et Placer n’ont pas été testés manuellement. Second passage restant pour la marche et la lisibilité des ressources sur trois cartes, puis arrêter la programmation.

## U8 · Éclaireur et paysages

La version Windows se lance avec `Builds/U8/Windows/RoyaumesDuSeuil.exe`. Garder le dossier Windows complet avec son mode Fluide. U7 est conservé. Pour reconstruire, utiliser `./Escarmouche.ps1 -Exporter -Tester`. Les changements du graphe des matériaux exigent de rejouer Tools/rivage.py depuis Unreal si M_Courant est déjà présent.

- Les deux camps commencent avec quatre villageois et un éclaireur à cheval. E sélectionne et cadre le cavalier initial. Clic droit pour explorer. L’éclaireur occupe une place et réutilise le cavalier existant. Le terrain est visible dès le début, sans brouillard de guerre.
- Les villageois parcourent deux cases planes en six pas au lieu de huit à vitesse normale. Les positions affichées sont interpolées entre deux états de simulation. Les décalages de formation restent visuels. L’interpolation ajoute jusqu’à un pas de décalage et les croisements de groupes restent possibles.
- La fiche avant le départ indique les priorités par peuple. Les ressources et âges restent définis dans Content/Rules. Les trois peuples conservent leurs coûts et leurs bonus propres.
- Les arbres sont générés avec des branches, des couronnes irrégulières et des ombres. Les textures de terre sont échantillonnées à plusieurs échelles. Les ondulations de la rivière sont visuelles et les zones de gué restent les seules traversées. Aucun changement de taille des cartes.
- Branche locale u8/eclaireur. Pour la suite nocturne, conserver la branche et le dernier export fonctionnel. Priorités courtes convenues pour la nuit du 25 décembre 2026, aide économique par âge puis vérification de la marche et des ressources. Pas de nouvelle planification au-delà du matin.

Validation U8 dans l’export Windows. Les neuf duels atteignent l’âge IV, activent la foire et se terminent. Les trois simulations inactives sont perdues. Pilotage confirme une sélection avec E. Test à 160 gardes animés hors combat en 1600 × 900 sur 200 images, U7 à 34,97 i/s et U8 à 77,09 puis 75,22 i/s. Captures dans Saved/Patrouille8.png, Rives8.png, Fiche8.png, Foret8.png et extrait de marche Course8.gif. La caméra de diagnostic Suivi peut traverser les arbres ou le relief en gros plan. Le journal signale des avertissements de matériaux Nanite sur certains bâtiments existants.

## U7 · Navigation et accueil

Ouvrir `Builds/U7/Windows/RoyaumesDuSeuil.exe`, puis **Partie libre** pour choisir son peuple et sa carte ou **Partie rapide** pour entrer directement en jeu. Garder le dossier Windows complet. U6 est conservé. Pour reconstruire et tester, lancer `./Escarmouche.ps1 -Exporter -Tester`.

- Déplacer la vue avec ZQSD, WASD, les flèches, les bords de la fenêtre ou en glissant avec le bouton du milieu. Maj accélère le clavier. La molette zoome vers le pointeur. H ou Début recentre la cité.
- Glisser sur la mini-carte à droite pour se déplacer. M la masque. Un clic droit donne un ordre aux unités sélectionnées sur le terrain ou la mini-carte. F sélectionne les villageois et G l’armée. Le bouton des villageois libres les sélectionne et cadre le premier.
- Le panneau des ressources indique les stocks et les villageois affectés. Sélectionner une unité pour les actions contextuelles. B ouvre les trois catégories du catalogue. Survoler pour lire les conditions. Échap ferme les panneaux ou annule la sélection. Espace suspend le jeu.
- Les villageois apparaissent devant le parvis et avancent de 0,25 case par pas sur terrain plat au lieu de 0,20. L’IA respecte les trajets en cours et engage plus tôt les réserves en fin de partie.
- Le relief et les ressources alimentent le fond de mini-carte de 512 × 384 pixels. La sortie 3D demande un rendu à 100 %, sans profondeur de champ. Les gués sont repérés par des galets. Le coût graphique peut varier par rapport aux mesures U6.
- Contrôles de régression disponibles avec `-Pilotage` (touches injectées dans le contrôleur depuis l’accueil) et `-EssaiRTS -Navigation` (limites, recentrage, panneaux). Examiner RTS_INPUT et RTS_NAV dans les journaux. Les essais hors écran ne valident pas la sensation de la souris physique.

Validation Windows U7 en 1920 × 1080. Les neuf duels des trois cartes atteignent l’âge IV, activent la foire et se terminent. Le scénario Pilotage passe de l’accueil à la partie puis déplace la caméra avec D et Z, masque la carte, sélectionne les quatre villageois et revient au centre avec H. Captures dans Saved/Ouverture7.png, Conseil7.png, Rives7.png et Depart7.png.

## U6 · Personnages articulés

Lancer `Builds/U6/Windows/RoyaumesDuSeuil.exe` en gardant le dossier Windows complet. U5 est conservé séparément. Pour reconstruire, utiliser `./Escarmouche.ps1 -Exporter -Tester`. Les sources Blender et GLB sont dans SourceArt/Hommes. Les deux GLB suffisent pour la reconstruction avec Unreal. Pour les régénérer, lancer Tools/personnages.py avec bpy 5.3.1 puis relancer Tools/armatures.py depuis Unreal.

- Artisan et Fantassin utilisent chacun 18 os. Le cycle dépend du chemin parcouru, de la récolte et du délai entre les attaques. Les couleurs de livrée différencient les camps. Le modèle du fantassin est commun aux gardes des trois civilisations, y compris les variantes GuardB et GuardC. La cavalerie garde la déformation U5. Les canons gardent leur recul.
- Les unités en superposition sont réparties en rangs visuels et suivent la hauteur interpolée du sol. Le ciblage à la souris suit les acteurs affichés. Les cases de combat ne changent pas. Il peut rester des croisements, du glissement et des décalages sur les fortes pentes. Les pieds ne sont pas verrouillés par cinématique inverse.
- Une seule passe de mise à jour des os par pose, un matériau par corps et une pose sur deux par image au-delà de 85 pions. Grille du terrain passée de 6 à 4 subdivisions par côté, avec moins de brins d’herbe. Aucune réduction forcée de la résolution d’écran.
- Pour suivre un garde au gué, ajouter `-EssaiRTS -Vallee=0 -Peuple=0 -Suivi -Pion=19 -Avance=1920 -SansHUD`. Pour le test de charge, lancer avec `-ChargeRTS -SansHUD -RenderOffscreen -windowed -ResX=1600 -ResY=900 -nosound` puis lire RTS_PERF dans le journal.

Le lanceur alternatif `Builds/U6/Windows/Fluide.cmd` réduit la qualité de l’éclairage indirect, des reflets, des ombres et du post-traitement. Comparaison sur RTX 2070 SUPER en 1600 × 900 hors écran, 160 gardes animés, 200 images sans IA ni combat. U5 à 36,56 i/s, U6 à 36,85 i/s et U6 Fluide à 43,97 puis 44,11 i/s. Les neuf duels automatiques ont atteint l’âge IV, activé la foire et terminé sur un résultat. Captures locales dans Saved, dont Escorte6.png, Gue6.gif, PasFinal6.gif et VilleFinal6.png.

## U5 · Terres vivantes

Le titre est **Les Royaumes du Seuil**. Lancer `Builds/U5/Windows/RoyaumesDuSeuil.exe`. Garder le dossier Windows complet. U4 est conservé séparément. Les commandes et les données de partie décrites en U4 s’appliquent toujours.

- Le terrain utilise une surface continue, des dégradés de sol et des berges calculées par intersection avec le plan d’eau. Les quatre tables de carte restent identiques. Les ombres portées des bâtiments, des arbres et des petites armées sont dynamiques. Le terrain reçoit les ombres sans en projeter sur ses propres berges.
- Les entrées des centres et monuments reçoivent un parvis avec arcades, murets et pavés. Ce décor est sans collision. Les constructions et leurs emprises logiques restent celles d’U4.
- L’animation de marche, les gestes de récolte et l’impulsion d’attaque sont calculés dans le matériau à partir de la distance parcourue et des actions. Les personnages n’ont pas de squelette articulé. Les mouvements de groupe peuvent encore produire des glissements ou des croisements, et les accessoires suivent des déformations approximatives. Au-dessus de 85 pions, une pose sur deux est mise à jour par image et les unités mobiles cessent de projeter des ombres.
- Sur un clone neuf, utiliser `./Escarmouche.ps1 -Exporter -Tester`. Le script installe les matériaux depuis les sources versionnées dans le contenu local généré. En cas de modification des expressions, rejouer Tools/atelier.py dans Unreal. L’option `-EssaiRTS -Avance=1300 -Bourg -SansHUD` avance la simulation automatique puis cadre le centre depuis une caméra de contrôle. `-Suivi -SeriePas` suit le premier villageois et enregistre 19 vues si -PhotoRTS indique un fichier PNG. Ces réglages ne changent pas la partie normale.

Vérification U5. Les 9 duels de l’exécutable Windows ont atteint le quatrième âge, déclenché la foire et terminé sur une victoire ou une défaite. Mesure hors écran à 1600 × 900 sur 200 images avec 160 gardes, 37,62 images/s sur RTX 2070 SUPER. Même scène U4, 57,57 images/s sans animation des membres. Le scénario de charge ne simule pas de combat. Captures Windows dans Saved, BourgFinal, FortFinal, RiveFinal et InterfaceFinal. MarcheU5.gif est une séquence de 19 prises de vue du mode jeu dans UnrealEditor avant optimisation des ombres du terrain.

## U4 · Escarmouche des deux rives

Lancer **Builds/U4/Windows/RoyaumesDuSeuil.exe**. Garder tout le dossier Windows. Choisir le peuple et la carte par clic ou avec les flèches puis Entrée. L'adversaire est le peuple suivant dans la table. Le but est de détruire sa halle.

- F sélectionne les villageois. Clic droit sur les denrées, les arbres, l’or et la pierre. Sélection individuelle ou par rectangle. G rassemble les troupes. Ctrl + chiffre mémorise un groupe, chiffre seul le rappelle.
- Cliquer une construction puis une case libre. Pour le premier passage, bâtir une maison et récolter des vivres. Les coûts, durées et manques sont indiqués dans le panneau. Le marché donne accès à la foire dès l’âge II. La caserne puis le fort conditionnent les âges III et IV.
- La foire donne +50 % sur les livraisons pendant 60 secondes. Pour une charge de 24 or, les Ottomans reçoivent 42 pendant la foire et 30 hors foire. Les Français déplacent plus vite leur cavalerie et les Germains renforcent leurs bâtiments. Chaque centre a sa silhouette et son fanion. Les unités spéciales et monuments réemploient des modèles et assemblages U2.
- Flèches, molette et clic sur la minicarte déplacent la vue. Espace suspend, Tab règle la vitesse. Les gués sont franchissables, les falaises bloquent et le dénivelé ralentit les marches.
- Tables dans Content/Rules. Atlas et grilles 64 × 48 dans Content/Vallees. Pour ajouter un terrain, ajouter un fichier de grille et une ligne à Atlas.csv. Sur clone propre, lancer ./Escarmouche.ps1 -Exporter -Tester avec Unreal 5.9, les Build Tools et le runtime Microsoft x64 14.50.35719 ou plus récent. La cuisson écrit seulement dans les dossiers locaux ignorés. Version de développement Windows. Aucun envoi distant ni fusion.

### Vérification dans l’export
Les neuf duels de -Serie ont atteint IV, activé la foire et fini par destruction de la halle. Depuis l’ouest, trois victoires dans la vallée, trois défaites sur les plateaux, une victoire et deux défaites dans le delta. Ce déséquilibre de l’IA mérite une évaluation humaine. Sans ordre, défaite sur les trois cartes. Tester() couvre la réaffectation d’un porteur et la foire. Les captures MenuFinal, Ottomans, Francais, Germains, Victoire et Defaite sont dans Saved. Vérification du jeu interactif à l’écran sans prise de contrôle de la partie de l’utilisateur. Les raccourcis et les clics n'ont pas fait l’objet d’un parcours manuel complet.
Mesure hors écran à 1600 × 900 sur RTX 2070 SUPER, 57,57 images/s sur 200 images pour 160 gardes décalés en temps réel, avec ombres des unités désactivées en nombre. Pas de combat ni de navigation dans ce test. Les modèles sont statiques et le rendu reste stylisé.

## U3 · Vallée des Cyprès
Branche u3/royaumes, Unreal 5.9. Le quartier U2 reste accessible par Ouvrir.ps1. Tools/vallee.py crée Frontiere et son matériau. Lancer la carte par défaut en mode jeu. F sélectionne les villageois, G l’armée, clic droit pour commander. Les constructions se placent au clic suivant.
Test -EssaiRTS dans UnrealEditor -game. Sur la carte CSV, les deux camps pilotés ont atteint la victoire du joueur à l’âge IV en 2495 pas avec foire. Sans ordre du joueur, défaite à 2012 pas. Tester() vérifie aussi la progression et les deux fins sur grille témoin. Capture Saved/U3b.png. Cuisson Windows initiale en cours, non validée à ce jalon.

## U27 · Figures ottomanes
Unreal 5.9, u27/figures. Figures27.inl partage un visage procédural entre cavaliers et janissaires. Caftan, gants, fusil, armure et harnachement modifiés. Export local Builds/U27/Windows (contenu U26 identique, binaire recompilé). Quatre captures Saved/*U27.png avec -EssaiRTS -Campagne -Arsenal24, dont trois avec -Revue26. RTS_LOT24 ok=1. Rendu stylisé, animations en combat et performances en masse non évaluées.

## U28 · Portraits ottomans
Deux illustrations originales ImageGen dans Content/Portraits28, chargées pour les vignettes et le survol du janissaire au Saray et du garde à l’écurie. Modèles 3D U27 inchangés. Export Builds/U28/Windows avec binaire recompilé et portraits NonUFS. Vérifié dans Unreal avec -EssaiRTS -Campagne -Arsenal24 -Portrait28 -Focus24=Keep ou Stable. Captures Saved/SarayU28.png et Saved/EcurieU28.png.

## U29 · Janissaire et garde du Saray
Branche u29/sculpture, Unreal 5.9. Export Builds/U29/Windows/RoyaumesDuSeuil.exe. Sources et reproduction dans ASSETS.md. Blender 5.3.1, Orta29 27 176 triangles et 18 os, nouvelle tenue et fusil intégré. La visée et le recul s’appliquent aux deux bras. Garde ottoman, trois pièces Blender, 42 384 triangles, jambes et accessoires animés par Galop.h. Les autres rangs sont inchangés.
Compilation et cuisson Windows réussies, binaire recompilé après correction de la visée, Monture29.bin réexporté. Contrôle en jeu par -EssaiRTS -Campagne -Arsenal24 -Revue26 -SansHUD avec -RevueCentre=2 -Duo29, -RevueCentre=3 -Visee29 et -Tactique29. Captures Saved/*U29.png. Le groupe de revue et la visée forcée sont réservés au test. Pas de capture de mouvement, de rechargement complet ni de benchmark de masse. Les portraits U28 sont plus détaillés que ces modèles.
J1 ottomans-batiments. Test Windows -Osman30 -EssaiRTS sur 17 bâtiments, 22 unités et 4 âges réussi. Volumes provisoires. Voir docs/osmanli.
J2 — Centre, maisons, moulin, dépôts et caserne par âge avec kit Blender et LOD. Test Windows OS30 validé.
J3 — Archerie, écurie, Tophane et forge, contres et couleurs des façades. Test Windows OS30 validé.
J4 — Marché, médersa, mosquée et port, pêche et transports. Test Windows OS30 validé.
J5 — Fortifications, dégâts de zone, ruines et intégration de la navigation. Test Windows OS30 validé.

## J6 — Bâtiments ottomans

Branche ottomans-batiments. Export Builds/U30/Windows. Essais et décisions dans docs/osmanli. Dans l’export Win64, construction de 17 bâtiments, 22 unités, 28 commandes de recherche ou économiques et progression à IV. IA testée sur terrain riche avec port, caserne, arsenal et neuf militaires. Test hors écran de 200 bâtiments à 100,50 images/s sur RTX 2070 SUPER en 1600 × 900 avec les réglages du script Tools/VerifierOsmanli.ps1. Projection NavMesh réussie. Tests historiques solo et siège réussis dans Saved/BaseJeuU30.log et Saved/CampagneJeuU30.log. Aucune mesure de bataille complète à cette densité. Les captures de présentation utilisent des bâtiments placés par scénario.

## Départ et commandes U31
L’export U30 ouvre directement la carte avec le centre. Le paramètre -Fondation réactive le placement manuel. L’éclaireur est séparé du centre et des canons. Le panneau ottoman en bas filtre les plans selon l’âge. Captures vérifiées à 1600 × 900 avec -Ouvriers dans Saved/Depart31U30.png et Saved/Siege31U30.png. Les deux scénarios donnent RTS_TEST 1.

## U33 — Panneau fixe
Export U30, commandes en bas à gauche et fiche adjacente. Ressources et population en haut. Survol dans la fiche. En campagne, -EssaiRTS -Campagne -Mixte33 -Filtre33 vérifie la commande de filtrage (9 unités puis 6 janissaires). Les essais Windows en 1600 × 900 ont donné RTS_TEST 1 en solo et au siège. Captures dans Saved/*33U30.png. Les commandes ont été exercées par scénario, sans parcours manuel exhaustif.

## U34 — Matériaux, terrain et sélection
Export Windows Builds/U30. Décor ee438d9 de l’agent 2 avec massifs stratifiés, filons, terrasses minérales, lisières, prairies et sentes. Matériau commun des 66 variantes avec grain, joints et patine. Référence de palette transmise par l’agent 03, sans intégration de ses personnages. Cadrage de départ et H, périmètres et capacité des bâtiments, progression de file. Voir docs/osmanli/DECISIONS.md.
Export réussi, préparation 0 erreur et 0 avertissement. Tests RTS_TEST 1 en solo et au siège, stratégie, projection et charge 200 bâtiments à 80,23 images/s hors écran en 1600 × 900. Captures vérifiées dans Saved/Village34U30.png, Palais34U30.png, Depart34U30.png, Moulin34U30.png et Poste34U30.png. Les ressources restent regroupées par quatre et les lisières anguleuses. Aucun test de bataille complète à cette densité.

## U35 — Solo et équipes

Export Win64 local Builds/U30/Windows/RoyaumesDuSeuil.exe. Partie libre ouvre un duel. Les boutons modifient les places IA, la civilisation rivale, le plafond et le terrain.

Essais reproductibles avec -EssaiRTS -Equipes35 -Vallee=N pour N de 0 à 6. Les quatre compositions ont passé les contrôles de recrutement, ciblage des centres, plafond et élimination par équipe sur chaque carte. Chaque composition teste une combinaison de taille et de plafond. Le duel de la Vallée des Cyprès se termine au pas 2839 en pilotage automatique et au pas 1950 en restant inactif. Constantinople a renvoyé RTS_TEST 1. Captures dans Saved avec Salon35U30, EquipeSalon35U30, Duel35U30 et Plateaux35U30. Les anciens matériaux Parvis déclenchent toujours des avertissements Nanite. Les études de personnages de DirectionArtistique restent hors du build.

## U36 et U37 — Huit peuples et dépôts

Menu Un joueur, Escarmouche, Métropoles, salon. F5 enregistre une escarmouche et Partie enregistrée la recharge. Les essais Huit36 et Reprise36 retrouvent 76 pions au pas 210 avec file active. Les fiches additionnelles Nations37.csv et Unites37.csv complètent les tables du jeu au chargement depuis Content/Osmanli. Le lot U37 valide 32 livraisons, 17 bâtiments ottomans, 22 unités et quatre âges. Les captures VillesU37, SalonU37, BourgU37 et TroupeauU37 sont dans Saved.

## U38 — Carte immense et commandes

Partie libre, terrain Immense. Les sept cartes admettent un chemin terrestre entre les deux bases sur leur grille élargie. La vallée a été lancée avec huit camps sur 320 × 240 cases et la reprise a retrouvé 76 pions au pas 210. Le siège reste sur sa grille initiale. Les essais utilisent -EssaiRTS -Huit36 -Grande38, puis -EssaiRTS -Reprise36. La sauvegarde des essais reste séparée.

Le portail propose des listes pour les empires, les équipes et les paramètres. En partie les ressources sont cliquables en bas à gauche. Les équipes sont visibles à droite. Les attaques sont signalées par une alerte cliquable et un anneau sur la minicarte. F10 ouvre les options.

## U39 — Camp minier et repérage en escarmouche

- Le camp passe de 1,12 à 0,77 en échelle visuelle. Son emprise reste identique. Pas39 observe les livraisons sans modifier la simulation. Convoyeur39.inl anime les lattes, le tambour et la charge pendant 25 ticks après dépôt.
- En escarmouche, les environs des halles adverses de départ sont visibles par défaut sur 10 cases. F10 > Villages adverses rétablit le brouillard. Les drapeaux de départ restent sur la minicarte. Cliquer sur un rival dans Joueurs centre la caméra sur son départ. H revient chez soi.
- Export Windows séparé dans Builds/U39. Sur la Vallée des Cyprès, duel Ottomans contre Français, essais -Duel39 en normal et immense, 6 travailleurs français visibles et 22 dépôts dans chaque essai. Essai -Mine39 avec dépôt d’or et 61 images du convoyeur. Prochains contrôles manuels sur la pierre et le basculement F10.

## U40 — Défense de la halle et combat au contact
- Clic droit avec les villageois sur le centre pour abriter jusqu’à dix personnes. Chaque occupant ajoute une flèche. Sélectionner la halle pour les faire sortir. Le cavalier attaque depuis la couronne extérieure à trois cases. Le survol du corps adverse prime sur l’entrée en garnison.
- Le janissaire ottoman de la caserne porte à cinq cases. Les pièces terrestres ne tirent plus si une troupe ennemie terrestre est à moins de deux cases. Reculer avec un ordre de déplacement. Le cor est limité à une alerte toutes les huit secondes. F9 active ou coupe le son.
- Export privé Builds/U40/Windows. Essais -Osman30 -Strategie30, -Raid40, -Raid40 -Lances40 et -Campagne -Percee -Boulet. Les tests de son emploient -TestSon21 sans benchmark. Captures dans Saved/RaidU40.png, DuelU40.png et TirU40.png.

## U41 — Combat
Portée réelle de mêlée et impacts confirmés par perte de PV dans FEmpire::OnCombatHit. Duel validé avec -EssaiRTS -Osman30 -Strategie30 -Combat41. Voir RAPPORT_AGENT1.md. Prochaine vérification avec le son intégré.

## Atlas 42 — Terrains historiques
Dix cartes en escarmouche aux indices 7 à 16, avec aperçu, climat, relief et vérification Recast. Les 20 essais isolés et les 40 traversées ont réussi après relance de Rome immense seule. Voir RAPPORT_MAPS.md et docs/Atlas42.html. Installation commune U41Nanite.

## Relief 44 — Escarmouches
Les reliefs, les abords des chemins et les cours d’eau utilisent des couches visuelles dérivées de la grille. Les dix territoires de l’atlas ont passé les tests standard de navigation et de départ. Comparaison locale dans [docs/Relief44.html](docs/Relief44.html) et détails dans [RAPPORT_MAPS.md](RAPPORT_MAPS.md). Prochaine vérification sur le paquet commun avec les variantes des peuples.

## Relief 45 — Pilotes Istanbul et Pétra
Les deux escarmouches historiques utilisent des roches Nanite, des textures de sol et des transitions de rive dédiées. Six essais Windows réussis sur les grilles standard et immense. Les captures et la méthode figurent dans [RAPPORT_MAPS_V2.md](RAPPORT_MAPS_V2.md). Attente de validation artistique avant extension aux huit autres cartes.

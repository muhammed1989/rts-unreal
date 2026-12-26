# Ottomans — choix techniques

Le nom du dépôt et le titre affiché restent Les Royaumes du Seuil. Moteur UE 5.9, carte Frontiere, simulation FEmpire à cinq pas par seconde. Le guide absent du dépôt a été transcrit du PDF fourni. Les planches servent à la géométrie, le PDF gouverne les déblocages. La tour à canon possède une étude III mais exige IV. Le Hisar remplace le Saray, la mosquée occupe la commande de monument. Les règles des autres peuples restent séparées.

La table Content/Osmanli/Empire30.csv est lue dans UDataTable. Les coûts et PV des bâtiments et les prix des âges viennent du guide. Les durées, prix et statistiques non fournis sont des choix de jeu. Les unités supplémentaires réemploient les silhouettes disponibles. Le commerce solitaire relie deux bazars du même camp. Le mode siège conserve six places militaires de départ. Le jeu garde sa navigation sur grille. Les composants de simulation sont des structures C++ de valeur afin de conserver les copies des parties et les tests déterministes.

Les vignettes sont calculées sur les mêmes géométries que les FBX. Les surfaces civiles restent sans coupoles, y compris au port. Les fichiers d’import résident sous /Game/SeuilU2/Batiments30. Le développement se fait sans fusion dans main.

## Navigation et charge

Le NavMesh Unreal utilise une surface de collision simplifiée par secteurs de 24 cases et les volumes des bâtiments. La grille de simulation conserve les décisions de trajet. Le test projette un point sur le NavMesh chargé. Il ne valide pas à lui seul tous les détours après démolition.

Le test de charge crée directement 200 bâtiments et mesure le débit hors écran à 1600 × 900 sur 200 images après stabilisation. La cible de 60 images par seconde concerne ce cas précis. Les deux tests de progression historiques disposent de 9 000 unités par gisement sur leur terrain synthétique pour financer les nouveaux âges. Les cartes jouables gardent leurs réserves.

La file reste mutualisée par catégorie dans chaque camp. Le panneau UMG partage les entrées avec le HUD et le fantôme est une vignette projetée. Les portées et cadences de certains effets restent dans le code. Les silhouettes réemployées pour les unités sont provisoires.

## U34 — Architecture et lecture du champ de bataille

La séquence aoe4 2.mp4 à 10 s et 39–46 s montre un spectateur. Les deux économies, commandes de lecture et statistiques de diffusion ne concernent pas le joueur. Le panneau de production garde le coût, la durée et le statut au même endroit. Les files sont partagées par catégorie et les compteurs indiquent donc les commandes du camp.

Le bonus français décrit sur [la fiche des Français](https://www.ageofempires.com/games/age-of-empires-iv/civilizations/french/) concerne la production autour du donjon. Dans notre jeu, le losange du Hisar représente uniquement sa portée de tir. Sa limite reprend la distance de Manhattan et le bonus de calibre est inclus pour la tour à canon. Le contour turquoise de la mosquée indique les soins. La [fiche ottomane](https://www.ageofempires.com/games/age-of-empires-iv/civilizations/ottomans/) distingue écoles militaires et artillerie de siège. Les règles de notre guide turc restent prioritaires.

Le pilote de l’agent 03 est le Janissaire.blend du dossier DirectionArtistique, 1,861 m avec sa coiffe. Palette de référence grenat #821D2A, pétrole #103E46, turquoise #0B7776, ivoire #F4E3BF et laiton #DDA052. Les murs et sols restent désaturés pour détacher les livrées. Le matériau des bâtiments utilise la position relative à l’acteur et atténue les détails fins avec la distance. Les couleurs de sommets du kit Blender déterminent les familles de surface. Aucun import de personnage dans ce lot.

## U35 — Partie libre

Un humain joue contre une IA par défaut. Les deux places facultatives ajoutent un allié et un adversaire. Rival règle le peuple du premier ennemi. Les autres sont attribués automatiquement. Les centres supplémentaires utilisent une plaine reliée au premier village de leur équipe. Chaque camp conserve son économie et ses commandes. Les alliés partagent la vision et le score des Marches. La conquête exige la perte des derniers centres de toute une équipe.

Le plafond individuel de 50, 100, 150 ou 200 borne la capacité des logements selon la règle de population terrestre existante. Les trois surfaces 224 × 168, 192 × 144 et 160 × 120 recadrent la grille existante. Les marges deviennent infranchissables, grisées sur la minicarte. Le décor extérieur et les positions initiales des deux premiers centres sont conservés. Le siège ignore ces réglages.

## U36 et U37 — Escarmouche et économie

Le salon ouvre deux à huit places avec une IA par place hors joueur. La difficulté agit sur les réserves de départ des IA et leur fréquence de décision. En solo F5 écrit un instantané local versionné, avec état économique, armées, production, projectiles, animaux et exploration. La session de test utilise un fichier distinct.

À six cases au maximum du centre ou du moulin, la brebis reste sur place. Au-delà le berger cherche un point accessible proche du côté d’arrivée. La valeur de 200 vivres vient de la mise à jour 11.0.782 d’AoE IV. Le moulin, le camp de bûcherons et le camp minier acceptent les livraisons de tous côtés. Le camp forestier prend le nom et le modèle de scierie à l’âge II sans nouvelle construction.

Les cinq choix initiaux sont maison, caserne, moulin et les deux camps. Le second centre ottoman et le port passent à l’âge II pour alléger le départ. Ce choix prévaut sur la fiche historique du projet. Les cinq nouvelles civilisations partagent les modèles et les règles de base européennes. Les statistiques des élites et monuments sont des choix de conception à équilibrer.

## U38 — Géographie

Le format immense fixe la grille active avant le chargement du monde. Le processus du jeu héberge une seule partie à la fois. Les clairières de départ sont préservées. On ajoute 96 colonnes entre les deux villages et on étend les lisières au nord et au sud. La distance entre les deux centres principaux passe de 87 à 183 cases. Cette option réemploie le relief central des cartes existantes. La campagne et les trois anciens formats gardent les dimensions précédentes.

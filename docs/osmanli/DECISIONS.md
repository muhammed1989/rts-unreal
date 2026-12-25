# Ottomans — choix techniques

Le nom du dépôt et le titre affiché restent Les Royaumes du Seuil. Moteur UE 5.9, carte Frontiere, simulation FEmpire à cinq pas par seconde. Le guide absent du dépôt a été transcrit du PDF fourni. Les planches servent à la géométrie, le PDF gouverne les déblocages. La tour à canon possède une étude III mais exige IV. Le Hisar remplace le Saray, la mosquée occupe la commande de monument. Les règles des autres peuples restent séparées.

La table Content/Osmanli/Empire30.csv est lue dans UDataTable. Les coûts et PV des bâtiments et les prix des âges viennent du guide. Les durées, prix et statistiques non fournis sont des choix de jeu. Les unités supplémentaires réemploient les silhouettes disponibles. Le commerce solitaire relie deux bazars du même camp. Le mode siège conserve six places militaires de départ. Le jeu garde sa navigation sur grille. Les composants de simulation sont des structures C++ de valeur afin de conserver les copies des parties et les tests déterministes.

Les vignettes sont calculées sur les mêmes géométries que les FBX. Les surfaces civiles restent sans coupoles, y compris au port. Les fichiers d’import résident sous /Game/SeuilU2/Batiments30. Le développement se fait sans fusion dans main.

## Navigation et charge

Le NavMesh Unreal utilise une surface de collision simplifiée par secteurs de 24 cases et les volumes des bâtiments. La grille de simulation conserve les décisions de trajet. Le test projette un point sur le NavMesh chargé. Il ne valide pas à lui seul tous les détours après démolition.

Le test de charge crée directement 200 bâtiments et mesure le débit hors écran à 1600 × 900 sur 200 images après stabilisation. La cible de 60 images par seconde concerne ce cas précis. Les deux tests de progression historiques disposent de 9 000 unités par gisement sur leur terrain synthétique pour financer les nouveaux âges. Les cartes jouables gardent leurs réserves.

La file reste mutualisée par catégorie dans chaque camp. Le panneau UMG partage les entrées avec le HUD et le fantôme est une vignette projetée. Les portées et cadences de certains effets restent dans le code. Les silhouettes réemployées pour les unités sont provisoires.

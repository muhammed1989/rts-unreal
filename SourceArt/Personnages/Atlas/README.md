# Atlas des quatre âges · Atelier du Seuil

[Galerie des bâtiments](../Architecture/Galerie.html) · [Lire les 25 fiches sur GitHub](Fiches.md) · [Ouvrir l’atlas sur disque](Atlas.html) · [Générique](Generique.csv) · [Bâtiments](Batiments.csv) · [Unités](Unites.csv)

## Lire l’atlas

Télécharger le dossier Atlas en entier et ouvrir `Atlas.html` dans un navigateur récent. Aucune connexion n’est nécessaire pour les fiches et les figurines. Choisir un âge puis une civilisation. Le mode **Ensemble** rassemble les quatre âges. La case **Inclure les âges précédents** donne le cumul jusqu’à l’âge choisi. Les filtres permettent d’isoler les bâtiments, les unités, les monuments ou les particularités. Les noms anglais peuvent aussi être recherchés par leur identifiant.

Le tronc commun présente 24 lignes de bâtiments et 24 familles d’unités. Il donne une référence de comparaison. Un peuple peut remplacer une classe, l’obtenir plus tôt ou ne pas y avoir accès. La colonne des constructions comprend les monuments de transition, les merveilles et deux mécanismes signalés comme règles. Ces deux derniers ne sont pas des chantiers. La fiche de la capitale distingue le forum initial d’un forum supplémentaire.

Les 755 lignes d’unités et les 727 lignes de constructions et mécanismes couvrent les 25 civilisations et variantes, avec des répétitions entre peuples. Les rangs successifs d’une même famille sont regroupés. Les variantes d’un héros, les offres de renforts, les troupes de contrat et les navires sont inclus. Les campagnes, coûts, statistiques de combat et arbres de recherche complets sont hors périmètre.

## Direction artistique

Cliquer sur une vignette, puis sur **Tourner en 3D**. Glisser pour tourner, utiliser la molette pour zoomer et maintenir Maj en glissant pour déplacer la figure. La molette agit sur la vue 3D. Le rendu fixe provient de Blender Cycles. La visionneuse WebGL 2 affiche une copie compacte du maillage avec un éclairage simplifié. Les modèles GLB se téléchargent sous la vue. La monture se charge à la même origine que le cavalier.

Les quatre tenues de chaque compagnie sont des propositions originales pour le Seuil, indépendantes du relevé documentaire. [GLB](GLB) contient ces 100 silhouettes. [Atelier](Atelier) regroupe les autres études de rôle, leurs déclinaisons et les montures. Plusieurs lignes partagent leur modèle si la silhouette et l’équipement sont proches. Les uniformes, couvre-chefs, armes et couleurs sont des interprétations de travail. Les figures des lignes de commandement sont des représentants de la troupe. Le Seuil conserve ses propres règles et son identité visuelle.

Les figurines sont statiques et sans squelette. Les engins et navires sont représentés par leur personnel, les contingents par un représentant. Les chevaux servent de montures provisoires pour les cavaliers sur d’autres espèces. Les troupes à éléphant disposent d’un accompagnateur à pied. Le bovin malien, le bovin des Highlands et l’éléphant de trait restent des entrées documentaires. Les 725 constructions physiques sont dans le [dossier Architecture](../Architecture/README.md). Conserver les dossiers Atlas et Architecture côte à côte pour activer les liens de maquette. Aucune déclaration de jouabilité, d’animation ou d’intégration moteur n’est induite par ces vues.

## Sources et arbitrages

- Les fiches [sombre](https://ageofempires.fandom.com/wiki/Dark_Age_%28Age_of_Empires_IV%29), [féodale](https://ageofempires.fandom.com/wiki/Feudal_Age_%28Age_of_Empires_IV%29), [des châteaux](https://ageofempires.fandom.com/wiki/Castle_Age_%28Age_of_Empires_IV%29) et [impériale](https://ageofempires.fandom.com/wiki/Imperial_Age_%28Age_of_Empires_IV%29) fournissent les repères communs. Les deux premières mentionnent le navire de transport, retenu au premier âge cité. L’accès peut varier selon la version.
- Le [répertoire officiel](https://www.ageofempires.com/civilizations/) donne la liste des civilisations et variantes. Les guides individuels complètent les fiches. Le Danevirke viking appartient au III, malgré le rang technique initial de la palissade. Le pèlerin templier dépend de la recherche de passage sûr.
- Les [tables publiques](https://data.aoe4world.com/) et le [dépôt AoE4 World](https://github.com/aoe4world/data) complètent les familles, les noms français, les rangs et les producteurs. Une ligne de production peut citer des bâtiments disponibles ultérieurement. Les fiches ne constituent pas une simulation vérifiée de chaque version. Les rangs techniques sont conservés dans le CSV pour repérer les divergences.
- Le chiffre romain représente l’âge de première disponibilité retenu, le niveau de Jeanne pour ses formes ou l’âge atteint pour un monument. Les recherches, dynasties, contrats, voies religieuses et commanderies peuvent conditionner les choix. Deux voies affichées ensemble ne sont pas nécessairement cumulables.
- Age of Empires IV © Microsoft Corporation. Étude indépendante, sans affiliation ni approbation de Microsoft. [Règles d’utilisation de Microsoft](https://www.xbox.com/en-us/developers/rules). Aucun graphisme, son ou fichier de modèle du jeu de référence n’est fourni.
- Les figures reprennent le travail du [premier atelier](../Armees/README.md), dont la morphologie MakeHuman Community CC0, les matières et la source équestre du projet.

## Données et contrôle

[Registre.json](Registre.json) associe chaque entrée à son âge, sa source de base, ses conditions et ses études de tenue. [Modeles.json](Modeles.json) donne les chemins GLB, les bornes, la signature et les associations de montures. Convention glTF en mètres, verticale Y, avant +Z. Les CSV en UTF-8 utilisent le séparateur français.

Pour régénérer les visuels, placer Atlas à côté de la version complète du dossier Armees. Utiliser Python 3.13 avec bpy 5.3.1, NumPy et Pillow. Les scripts ignorent les paires GLB et PNG déjà présentes. Pour refaire un modèle modifié, travailler dans une nouvelle copie de sortie. Le registre livré suffit au rendu. Seule sa reconstruction éditoriale avec `Tools/exporter.py` demande les instantanés publics `units/all.json`, `buildings/all.json` et `locales/fr.json` dans Recherche, en remplaçant le séparateur de chemin par un souligné.

```powershell
python Tools/compagnies.py
python Tools/atelier_atlas.py
python Tools/controle.py --complet
python Tools/assembler.py
python Tools/fiches.py
```

Le contrôle lit les tampons, les indices de triangles, les matériaux et les textures de chaque GLB. Il vérifie les dimensions des rendus et prépare la visionneuse hors ligne. Les fichiers de travail du répertoire Recherche restent locaux.

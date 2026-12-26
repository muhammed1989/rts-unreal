# Les Royaumes du Seuil · Architecture

[Galerie interactive à ouvrir localement](Galerie.html) · [Inventaire CSV](Batiments.csv) · [Manifeste des GLB](Manifest.json) · [Contrôles](Verification.json) · [Fiches des civilisations](../Atlas/Fiches.md)

![Six maquettes réimportées dans Blender](EA.png)

De gauche à droite, au fond, Notre-Dame, la Mosquée bleue et le château japonais. Au premier plan, la Grande Mosquée malienne, la pagode chinoise et le Kremlin. Rendus Blender Cycles après réimportation des GLB.

## Ouvrir les maquettes

Télécharger le dossier Architecture en entier. Ouvrir `Galerie.html` dans Chrome ou Edge avec WebGL 2. Sélectionner la civilisation, l’âge et un bâtiment. Glisser sur la maquette pour la tourner. Utiliser la molette ou les boutons de zoom. Les vues **Façade** et **Vue du dessus** facilitent les contrôles d’alignement. Le bouton **Modèle GLB** désigne la variante affichée. Les pastilles de livrée colorent les bannières dans l’aperçu.

Le chiffre sur la vignette donne l’âge d’apparition. Le sélecteur supérieur et les boutons de comparaison donnent l’âge visuel. Le filtre **Nouveautés de l’âge** permet de voir uniquement les constructions introduites au palier choisi. Le filtre **Monuments** regroupe les transitions, les merveilles et les bâtiments de progression. Les choix alternatifs sont tous consultables.

La galerie reconstruit localement la géométrie avec les fonctions qui ont produit les fichiers. Le navigateur utilise un éclairage et un traitement de surface simplifiés. Le modèle GLB contient ses propres matières et textures. Aucun serveur ni accès réseau nécessaire.

## Couverture de l’atlas

Le registre comprend 185 identifiants physiques répartis sur 725 couples civilisation et bâtiment. Chaque couple reçoit une maquette du premier âge indiqué dans l’atlas jusqu’au IV inclus. Les entrées « Préservation du paysage » et « Pierres runiques » du registre sont des mécanismes de collecte et de gravure. Elles ne créent pas un bâtiment à poser. Les monuments sont rangés à l’âge atteint. Les rangs de la documentation n’écrasent pas les règles actuelles de la simulation.

| Âge | Premiers accès | Variantes à cet âge |
|---|---:|---:|
| I · Sombre | 279 | 279 |
| II · Féodal | 237 | 516 |
| III · Châteaux | 115 | 631 |
| IV · Impérial | 94 | 725 |
| Ensemble | 725 | 2 151 |

Les modèles originaux du Seuil partagent des modules de maçonnerie, de couverture, de menuiserie et d’équipement. L’évolution peut concerner le volume, les parements, les annexes, le décor ou les éléments de signalisation. Les 2 151 fichiers représentent des déclinaisons, avec une géométrie ou une couleur de sommets distincte par fichier. Les noms et les disponibilités viennent du [registre documentaire de l’atelier](../Atlas/README.md). Aucun modèle ou graphisme du jeu de référence n’est inclus.

![Bâtiments économiques rendus dans Blender](EB.png)

Au fond, le ger mongol, le moulin anglais et la Maison de la sagesse des Abbassides. Au premier plan, une habitation du Saint-Empire, une maison longue viking et le camp minier ottoman.

## Raccords pour les moteurs

- Les [GLB](GLB) sont classés par code de civilisation. La convention est `PEUPLE_identifiant_Aâge.glb`. Une unité représente un mètre. La verticale est +Y, la façade +Z et le pivot est au centre du terrain, au niveau du sol.
- `sol` donne l’emprise nominale en X et Z. `min` et `max` incluent les saillies, les mâts et les ornements. `raccords` fournit les entrées, les extrémités des segments défensifs et les rives du quai. Les sections courantes font 3 m et les portes 6 m. Les passages sont à vérifier avec les collisions de gameplay.
- La première primitive porte le matériau `M_Faience`. Les couleurs de sommets de cette primitive sont réservées au changement de livrée. Rebrancher le paramètre `Livree` du moteur sur cet emplacement en conservant les autres matériaux. Le GLB de base utilise une bannière rouge.
- Les cases UE font 300 cm. La correspondance avec OS est indicative. Les facteurs d’acteur existants figurent dans `acteur` et ne sont pas appliqués aux sommets. Le centre ottoman occupe 6,84 m avant l’échelle de 1,67, soit 11,42 m dans une réserve de 15 m. Le facteur maison est 0,91, celui de la mine 0,77 et celui des autres correspondances OS 1,12. La rotation de référence UE est 180° autour de Z. Vérifier la conversion des axes lors de l’import glTF.
- Pour OS 13, le convoyeur reste sur l’acteur externe. Les repères de support, tambour et lattes sont donnés en centimètres UE dans `convoyeurExterneCmUE`. L’animation existante n’est pas dupliquée.
- Les modèles sont statiques. Aucune substitution des FBX du jeu, aucune modification des scènes, des collisions, de la navigation, du code Unreal ou Godot. L’import en moteur, les matériaux dynamiques, les niveaux de détail et les raccords animés restent à valider dans le projet de jeu.

## Production et vérification

Conserver les dossiers Atlas et Architecture côte à côte. L’export utilise Node.js 26 et le fichier `Atlas/Registre.json`. Les contrôles utilisent Python 3, NumPy et Pillow. Les deux rendus utilisent bpy 5.3.1. Effectuer une régénération dans une copie de travail car les sorties sont remplacées.

```powershell
node Tools/export.js
python Tools/verifier.py
python Tools/revue.py 0
python Tools/revue.py 1
```

Pour appeler également le vérificateur de maillages du projet, ajouter le chemin du dépôt Unreal à `python Tools/verifier.py`. Le contrôle compare les clés du registre aux sorties, vérifie les empreintes des fichiers, les tampons, les indices, les normales, les triangles, le matériau de livrée, les bornes, le pivot et la lecture des PNG embarqués. Les planches Blender illustrent douze réimportations. Elles ne sont pas des captures Unreal.

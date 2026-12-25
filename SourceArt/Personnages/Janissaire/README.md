# Les Empires du Seuil · Atelier 03

[Ouvrir la revue locale](Revue.html) · [Scène Blender](SourceArt/Janissaire.blend) · [Mesures des GLB](SourceArt/manifest.json)

## Pilote proposé pour l’âge IV

Le long fusil du [portrait U28](Revue/Reference_U28.png) oriente ce pilote vers le **fusilier janissaire**, ligne 34 de la table de jeu `Content/Osmanli/Empire30.csv`. Le janissaire de mêlée de l’âge III est une autre unité, ligne 8. L’ancien catalogue SANCAK classe son janissaire tireur en III. Cette étude suit la table Unreal pour le rôle et la fiche artistique pour le titre. L’affectation reste à valider avant production en série.

Le maître statique mesure 1,861 m, coiffe comprise. Pieds au sol, bras en A, paumes libres. La coiffe, les protections et la ceinture constituent la tenue fixe. Les objets amovibles sont le fusil, le sabre dans son fourreau et la giberne. La bandoulière diagonale du portrait a été omise pour dégager le torse. Le sabre et le fourreau forment un seul objet pour cet essai.

| Fichier dans SourceArt | Triangles | Usage |
|---|---:|---|
| Fusilier.glb | 70 186 | Gros plans et silhouettes |
| Fusilier_LOD1.glb | 18 245 | Essai en plongée, réduction automatique |
| Fusil.glb | 6 940 | Prise près de la platine |
| Sabre_et_fourreau.glb | 2 916 | Origine à la garde |
| Giberne.glb | 1 572 | Origine sur le bord supérieur |

Les GLB sont en mètres, Y vertical et avant +Z. Blender travaille avec Z vertical et avant −Y. Le fichier Blender ouvre le personnage détaillé seul. Les autres objets sont masqués dans la vue et au rendu. Afficher chaque accessoire indépendamment dans l’Outliner. La variante de distance occupe exactement le même emplacement que le maître.

## Lecture artistique

En gros plan, les boutons suivent l’axe du corps, les plaques se chevauchent et le pan de feutre retombe derrière la nuque. La moustache, les épaules et les plis restent plus anguleux que dans U28. Le métal demande des traces d’usage et les broderies gagneraient à suivre plus finement les coutures. Conserver les contrastes actuels jusqu’au test sur terrain clair et sombre.

À [environ 40 pixels de haut](Revue/Jeu40.png), l’ivoire, le grenat et les deux éclats des épaules dominent. Le bleu central s’amenuise. Les deux versions gardent une silhouette proche mais le LOD perd de la précision sur les doigts et les motifs. Les rendus à 49° dans la revue simulent la distance de jeu. Aucun seuil de bascule n’a été mesuré en moteur.

## Grammaire visuelle proposée pour les quatre âges

Ces directions sont des choix de conception pour le jeu. Les déblocages restent ceux de la simulation.

| Âge | Unités et repère à distance | Bâtiments et décors | Icône militaire témoin |
|---|---|---|---|
| I | Yaya, tunique courte, cuir mat, ceinture grenat | Poteaux bruts, torchis clair, petit auvent | Bouclier rond en cuir, un clou central |
| II | Azap, manche bleu pétrole, gilet renforcé, fer sombre | Charpente apparente, soubassement de pierre, toile rayée | Pointe de lance contre un pli de toile |
| III | Janissaire de mêlée, coiffe claire, acier aux avant-bras | Maçonnerie plus régulière, portique, porte cloutée | Sabre oblique devant la coiffe |
| IV | Fusilier, long manteau ouvert, épaulières d’acier et galon de laiton | Pierre taillée, ferrures, frises de céramique, étals plus garnis | Long canon sombre sur fond ivoire |

- Grenat `#821D2A` sur les grandes surfaces, pétrole `#103E46` sur la seconde couche, ivoire `#F4E3BF` pour la coiffe. Garder le safran `#C18325` à la taille et le laiton `#DDA052` sur les arêtes. Acier `#59606B` et cuir `#68352A` partagent les mêmes valeurs entre soldats et harnachement.
- Réserver les silhouettes à coupole aux édifices qui en ont besoin. Maintenir les toits civils sans coupole conformément aux décisions de la branche des bâtiments. Réduire les contrastes des accessoires de rue sur les axes de déplacement.
- Tester les icônes à 32 et 64 px. À 32 px garder un contour distinct et une seule indication du rôle. Pour la cavalerie, construire cheval, selle et cavalier séparément et contrôler leurs points de contact avant animation.

## Jeu de vues pour un essai Rodin

Le dossier [Rodin](Rodin/) contient six PNG RVB de 1 280 × 1 280 sur gris uniforme. Les vues sont calculées par Cycles sur le même maillage. Le champ orthographique mesure 2,10 m. Le haut et le bas du sujet restent aux lignes 72 et 1 206. Les profils sont nommés du point de vue du soldat.

1. Prendre `01_Face` comme identité et ajouter le dos et les deux profils selon les angles disponibles dans l’outil. Les deux vues restantes montrent les trois quarts à ±45°.
2. Exclure les accessoires, le portrait U28 et les images de revue de cette série. Demander un seul adulte en A, mains vides et doigts distincts, avec le même costume sur toutes les faces.
3. En cas d’essai, garder la sortie dans un dossier distinct. Comparer à hauteur constante la pointe de la coiffe, le col, les doigts, la fente du caftan et le contact des semelles. Refaire la plongée sur le maillage obtenu.

Aucun fichier envoyé à un service externe. Aucun résultat Rodin disponible.

## Reproduction et contrôle

Python 3.13, bpy 5.3.1, NumPy et Pillow. Exemple PowerShell depuis ce dossier, avec le module Blender local du projet.

```powershell
$env:PYTHONPATH = 'C:\Jeux\RTS-Unreal\Saved\Blender'
python Tools/etoffes.py
python Tools/creer.py --final
python Tools/verifier.py
python Tools/reimporter.py
```

La génération remplace les exports et les rendus de ce dossier. Le vérificateur utilise aussi la fonction `check` du validateur Unreal si le dépôt est disponible (variable `SEUIL_UE`). Les cinq fichiers passent ce contrôle, celui des attributs et des indices, puis la réouverture Blender. Neuf textures sont empaquetées dans la scène. Les vues de comparaison des GLB sont recalculées après import. La vue miniature Jeu40 est un rendu supplémentaire de la scène à 56 × 56.

Le personnage est une étude de surface par pièces. Prévoir retopologie aux articulations, consolidation des 18 matériaux, squelette et poids avant essai d’animation. Comparer la tenue au repos, en marche et en visée dans les deux moteurs, puis vérifier une formation sur terrain clair et sombre. La revue statique ne mesure ni les performances en bataille ni l’intégration des animations.

## Sources et coordination

- Morphologie adulte et mains issues de MakeHuman Community. [base.obj](SourceArt/base.obj) et [male.target](SourceArt/male.target) proviennent de `SourceArt/Orta29`. Les en-têtes CC0 et les crédits d’origine sont conservés. [Maillage amont](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj) et [morphologie amont](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/targets/macrodetails/caucasian-male-young.target).
- Illustration U28 du projet utilisée comme référence de costume. Volumes vestimentaires, motifs, accessoires et éclairage conçus pour cette étude. L’illustration est affichée séparément dans la revue.
- Le catalogue de l’archive SANCAK a servi au rapprochement des rôles. Aucune animation ni géométrie de cette archive reprise.

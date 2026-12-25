# Sources de la scène

## U11 · Enceinte et port

Sources originales. Générer les 15 maillages et leurs textures via `python SourceArt/port.py`, les deux personnages avec `python Tools/porteurs.py` dans l’environnement Python de Blender. Les modèles préfabriqués sont versionnés dans `SourceArt/Port` et `SourceArt/Hommes`. L’import Unreal passe par `Tools/port.py`. Le tracé stylisé, les portes et les emprises viennent de `Tools/atlas_villes.py`. Aucun fond cartographique ni modèle tiers ajouté.

## U10 · Istanbul

Créations originales du projet. Les huit maillages de `SourceArt/Mahalle` et leurs textures de calcaire, bois et tuiles sont générés par `python SourceArt/mahalle.py` (Pillow, NumPy). Les fichiers Blender et glTF de Batelier et Sentinelle viennent de `Tools/personnages.py`. Import par `Tools/mahalle.py` pour Unreal 5.9. Les façades et le plan des rues sont une interprétation libre. Aucun modèle ou fond de carte tiers ajouté.

## U9 · Cités et personnages

Sources originales du projet. Les cinq monuments sont générés par `SourceArt/cites.py` à partir de volumes, profils de révolution et textures procédurales. `Tools/personnages.py` utilise Blender pour générer les maillages et leurs poids sur 18 os. Les modèles et fichiers de travail se trouvent dans `SourceArt/Cites` et `SourceArt/Hommes`. L’import Unreal est dans `Tools/cites.py`. Les fichiers Unreal générés restent locaux selon les règles du dépôt.

La [documentation officielle sur les cartes générées d’Age of Empires IV](https://support.ageofempires.com/hc/en-us/articles/4865310033684-Generated-Map-Basics) a servi de repère pour distinguer gisements de départ et ressources disputées. Géographie simplifiée et tracés originaux dans `Tools/atlas_villes.py`. Aucun fichier du jeu de référence ni fond satellitaire intégré.

À l'origine, les huit modèles du dossier `SourceArt` sont des exportations statiques de la scène ottomane de l’âge IV des Royaumes du Seuil, version Godot M8, commit local `f645408`. Le jeu d’origine conserve son historique et l’exporteur `tests/export_vers_unreal.gd`. Les maillages de l'architecture, des fantassins, du villageois et de l'artillerie ainsi que leurs variantes de matériaux ont été réalisés dans le projet. Les planches de textures du jeu incluent des images originales créées avec OpenAI ImageGen.

Le cavalier réutilise deux modèles de **Quaternius**, adaptés et réunis avec le harnachement et l’équipement du jeu. Les sources sont [LowPoly Animated Knight](https://opengameart.org/content/lowpoly-animated-knight) et [LowPoly Animated Farm Animal Pack](https://opengameart.org/content/lowpoly-animated-farm-animal-pack), sous [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

`Coast.glb` et ses textures ont été générés par le script original `SourceArt/terrain.py`. Le dessin du littoral est une évocation libre et ne prétend pas restituer la topographie historique.

Le dépôt ne contient aucun binaire du moteur Unreal Engine ni contenu extrait d’un autre jeu.

U2 remplace les gardes et l'ouvrier par des variantes originales pour Les Royaumes du Seuil, avec trois équipements de garde et des atlas de 1536 pixels. Le cyprès a été construit pour cette scène. La géométrie des étals, les fruits, les vases, les ajouts au fort et les textures de relief dérivées des matériaux du jeu sont produits par `SourceArt/quartier.py`. Aucune photographie aérienne ni donnée Google Earth n'a été intégrée.
Le relief, les ressources et les brins d’herbe de Frontiere sont générés par Paysage.cpp avec un matériau local créé par Tools/vallee.py. Les cartes sont originales.

## U5
Textures Terre et Terre_N de 1024 pixels générées par Tools/sol.py avec NumPy et Pillow. Parvis.glb est créé par SourceArt/parvis.py et les fonctions de géométrie existantes de quartier.py. Les textures et le maillage sont autonomes. La déformation des personnages est originale, dans Tools/Mouvement.hlsl et Tools/atelier.py. Aucune ressource externe ou d’un autre jeu n’a été importée pour ce jalon.

## U6
Artisan et Fantassin sont des créations originales réalisées avec Blender 5.3.1 via son module Python bpy. Le générateur Tools/personnages.py produit les .blend et .glb de SourceArt/Hommes et vérifie les poids, les os et la géométrie des exports. Tools/armatures.py les importe dans Unreal et crée le matériau de livrée. Les mouvements sont calculés dans Source/Seuil/Silhouette.h. Aucun clip ni modèle tiers.

## U7
Illustration estuaire.png et planche armoiries.png reprises du portail Godot de ce projet (assets/portail, crédits OpenAI ImageGen). Police Cinzel des auteurs du projet Cinzel, SIL OFL 1.1, licence dans Content/Portail/OFL.txt. Les pictogrammes de partie et la mini-carte sont dessinés par le code Unreal du projet.

## U8
Tools/rivage.py utilise Terre.png et Terre_N.png produits par le projet. Source/Seuil/Paysage.cpp génère chaque arbre, les détails des prairies et les reflets des gués. Le cavalier de départ réutilise Rider. La consultation des pages officielles Age of Empires IV (Français, Ottomans et Saint-Empire) a servi de référence visuelle et stratégique. Aucun fichier du jeu tiers incorporé.

## U29 · Orta et Garde du Saray

Les visages du janissaire et du garde monté sont adaptés de deux fichiers MakeHuman Community déclarés CC0 dans leurs en-têtes (conservés sous SourceArt/Orta29).

- [Maillage de base](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj)
- [Morphologie adulte](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/targets/macrodetails/caucasian-male-young.target), enregistrée sous male.target

Depuis la racine du projet, avec Python 3.13 et bpy 5.3.1 dans Saved/Blender, régénérer les sources avec les commandes suivantes.

```powershell
$env:PYTHONPATH="$pwd/Saved/Blender"
python Tools/orta29.py
python Tools/monture29.py
```

Tools/import29.py importe le GLB sous /Game/SeuilU2/Corps29 et crée le matériau M_Damas dans Unreal Editor. Le modèle équestre est original, exporté par Blender en trois groupes dans Content/Figures29/Monture29.bin. Les membres, la queue, la lance et les rênes sont complétés dans le moteur. Les deux illustrations U28 servent de références visuelles, sans projection sur les personnages.

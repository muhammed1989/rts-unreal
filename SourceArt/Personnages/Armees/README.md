# Les Empires du Seuil · Personnages des trois peuples

[Ouvrir l’armorial](Galerie.html) · [Inventaire](Personnages.csv) · [Table SANCAK](Sancak.csv) · [Correspondance Unreal U30](Empire30.csv)

Conserver le dossier entier après clonage ou extraction. Ouvrir `Galerie.html` dans un navigateur récent. Choisir le peuple puis l’âge, chercher un nom ou un équipement et cliquer sur une figurine. « Nouveautés de l’âge » ne garde que les rôles qui apparaissent à cet âge. Les boutons sous le nom permettent de comparer la même unité d’un âge à l’autre.

« Voir en 3D » active WebGL 2. Glisser pour tourner, utiliser la molette pour zoomer et maintenir Maj en glissant pour recadrer. Les aperçus fixes sont des rendus Blender Cycles. La vue interactive utilise une copie compacte du maillage et un éclairage simplifié. Toutes les données restent sur le disque local.

![Cortège de l’âge IV](Cortege.png)

Au centre, le chevalier royal. À gauche, le porte-étendard et le fusilier janissaire. À droite, le lansquenet et le hallebardier impérial. Rendu Blender de six GLB du lot, monture comprise.

## Périmètre

| Peuple | I | II | III | IV | Total des modèles |
|---|---:|---:|---:|---:|---:|
| Ottomans | 17 | 30 | 48 | 62 | 157 |
| Français | 16 | 30 | 47 | 60 | 153 |
| Germains | 17 | 31 | 48 | 61 | 157 |
| Ensemble | 50 | 91 | 143 | 183 | 467 |

Le registre distingue **183 rôles au total**, en comptant par exemple trois villageois pour trois peuples. Chaque rôle reste présent de son premier âge jusqu’à IV. Les 467 tenues partagent des éléments de morphologie et de costume. Les variations portent sur la coupe, les manches, les ceintures, les coiffes, les protections et l’équipement. Les différences sont plus discrètes chez certains civils. Les noms et les déblocages constituent une proposition de direction artistique pour le Seuil. Plusieurs rôles supplémentaires, dont les servants de siège, n’ont pas de commande de recrutement indépendante.

Le lot couvre les personnes civiles et militaires, les religieux, les équipages et les cavaliers. Les servants incarnent leur spécialité. Les navires, charrettes, canons et autres engins restent des objets de jeu séparés. Aucune campagne, aucun personnage nommé d’une œuvre et aucun modèle d’un jeu commercial ne sont repris.

- **Ottomans** · La coiffe claire, les pans grenat, les tuniques pétrole et la tulipe turquoise distinguent tireurs, musiciens et cavaliers. OT35 est le janissaire de mêlée, OT36 le tireur de l’ancien registre et OT51 le fusilier à cuirasse de l’âge IV. Le pilote de détail en A reste dans le dossier Janissaire du projet.
- **Français** · L’étoile à quatre rais, le bleu, l’ivoire et les arêtes dorées relient le pavois du FR34 et le bouclier de poitrine du FR40. À l’âge II, l’Éperon du Val FR27 représente la cavalerie de la branche Godot. Le chevalier royal FR40 suit le déblocage de l’âge III du projet Unreal.
- **Germains** · Les chevrons, le noir, l’ocre et le métal clair distinguent le Pavois du Rhin GE31 et le hallebardier GE33. La mitre du prélat GE17, le plumet du lansquenet GE47 et l’arme du cavalier noir GE59 sont lisibles en silhouette.

## Sources et décisions

Les fiches officielles d’Age of Empires IV ont servi à différencier les spécialités. Le jeu du Seuil garde ses propres âges de production et ses modèles originaux.

- Les [Ottomans](https://www.ageofempires.com/games/age-of-empires-iv/civilizations/ottomans/) ont inspiré le tambour monté, les tireurs du corps des janissaires et le rôle du servant de grosse pièce. [Inventaire de comparaison](https://aoe4.soultown.net/en/civs/ottomans/).
- Les [Français](https://www.ageofempires.com/games/age-of-empires-iv/civilizations/french/) ont inspiré la distinction entre la charge de la cavalerie lourde et les arbalétriers protégés. [Inventaire de comparaison](https://aoe4.soultown.net/en/civs/french/).
- La fiche du [Saint-Empire](https://www.ageofempires.com/games/age-of-empires-iv/civilizations/holy-roman-empire/) a guidé le choix du prélat et du combattant à grande épée. L’[inventaire complémentaire](https://aoe4.soultown.net/en/civs/hre/) mentionne aussi le tireur monté lourd.

Les 40 références de `San4/Birimler.csv` ont un équivalent dans `Sancak.csv`. Les 22 entrées d’unités et navires d’`Empire30.csv` sont reliées à un personnage ou un membre d’équipage dans la table locale du même nom. Ce CSV est un document de correspondance. Ne pas remplacer la table Unreal par ce document. Autres repères consultés dans `Content/Rules/Empire.csv`, `Peuples.csv`, `CIVILISATIONS.md` et les définitions Godot de `data/civilisations`.

Les têtes reprennent la morphologie MakeHuman Community de la base du projet. Les mentions CC0 sont conservées dans [base.obj](SourceArt/base.obj) et [male.target](SourceArt/male.target). Les tissus, le visage et les motifs procéduraux de l’atelier Janissaire ont été réemployés. [Garde.blend](SourceArt/Garde.blend) est la source équestre U29 du projet. Le corps et le chanfrein ont été adaptés, les membres, les sabots, la queue et les rênes complétés pour ces montures. Les habits, armes, outils et insignes du lot sont générés par les scripts fournis. Aucun fichier artistique téléchargé depuis les références de jeu.

## Production 3D

- Dans `GLB/OT/4`, le fichier `OT51_A4.glb` est le fusilier équipé. Les codes FR et GE suivent le même schéma. Les 130 tenues montées sont en position assise. Le cheval requis se trouve dans la colonne cheval du CSV. Importer les deux GLB à la même origine, sans translation. Deux montures par peuple et par âge donnent 24 fichiers. Un cavalier seul est volontairement au-dessus du sol.
- Chaque GLB est statique, en mètres, Y haut, +Z avant, textures JPEG embarquées. Les personnages comptent de 21 724 à 39 242 triangles, jusqu’à 21 matériaux. Ils requièrent des niveaux de détail et des regroupements de matériaux avant déploiement en masse.
- Les douze scènes Blender regroupent les personnages en rangées et utilisent des instances pour les chevaux. En mode Édition, le groupe de sommets `Equipement` sélectionne les objets tenus et les boucliers générés avec les armes. Ces éléments font partie du maillage exporté. Les mains sont faites pour la pose statique. Des ajustements de contact peuvent encore être nécessaires sur les pièces superposées, les rênes et les armes.
- `manifest.json` contient les dimensions, nombres de triangles et matériaux. Les signatures servent à repérer les doublons géométriques avec les mêmes matériaux. La série a été vérifiée automatiquement sur les indices, les textures, le cadrage et la réouverture Blender. Le contrôle visuel porte sur un échantillon de chaque peuple.
- Cette livraison artistique est indépendante des dépôts de jeu. Aucun squelette, clip, réglage de collision ou import de ces personnages dans Unreal ou Godot. Les essais de performances en formation et la validation en mouvement restent à faire.

## Reproduire le lot

Python 3.13, module bpy 5.3.1, NumPy et Pillow. Lancer depuis la racine du dossier après avoir conservé les modifications manuelles ailleurs. La génération remplace les sorties de même nom.

```powershell
$env:PYTHONPATH = 'C:\Jeux\RTS-Unreal\Saved\Blender'
$env:PYTHONUTF8 = '1'
./Generer.ps1
python Tools/catalogue.py
python Tools/reouvrir.py
python Tools/portrait.py
python Tools/livrer.py
```

`Generer.ps1 -Peuples FR -Ages 3` régénère une seule scène. Pour toute modification du registre, actualiser les totaux de contrôle et les correspondances avant de reconstruire la galerie. L’archive inclut les correspondances déjà calculées. Leur régénération utilise le catalogue SANCAK et la table U30 quand ils sont présents sur la machine.

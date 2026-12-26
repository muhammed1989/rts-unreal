# Les Royaumes du Seuil · Unreal Engine 5.9

Double-cliquer sur **Les Royaumes du Seuil** sur le Bureau ou ouvrir `Builds/U41Nanite/Windows/RoyaumesDuSeuil.exe`. Le menu du jeu s’ouvre directement. Pour accéder à la bataille, utiliser `Assaut.cmd` dans le même dossier. F4 change la vue et F3 masque ou rétablit l’interface.

Pour livrer une mise à jour locale, fermer le jeu puis lancer `./Escarmouche.ps1 -Exporter` à la racine du projet. Unreal prépare les fichiers dans `Saved/StagedBuilds`. La mise à jour réutilise la même installation et laisse les sauvegardes et réglages du joueur dans `Windows/RoyaumesDuSeuil/Saved`. Le nom U41Nanite reste fixe.

Voir [PROJET.md](PROJET.md) pour l’historique des jalons. Les anciens chemins de versions y sont conservés à titre documentaire. Les sections ci-dessous décrivent le prototype historique U2.

# Les Royaumes du Seuil · Quartier de Constantinople

Prototype jouable U2 pour Unreal Engine 5.9 sous Windows. L'essai porte sur une place marchande, le fort voisin et les premières commandes économiques. Cette carte de détail ne couvre pas toute la ville. Il n'y a pas encore d'adversaire, de combat, de construction ou de changement d'âge. Les personnages se déplacent sans animation squelettique. Les itinéraires évitent les bâtiments sur une grille simplifiée. Des unités peuvent se chevaucher.

## Lancement

Installer Unreal Engine 5.9, Visual Studio Build Tools 2022 avec MSVC v143 à jour, le SDK Windows 11 26100 et le SDK .NET Framework 4.8. Depuis PowerShell, dans le dossier du projet, lancer `./Ouvrir.ps1`. Le premier démarrage compile le module et prépare les cartes dans `Content/SeuilU2`. Pour recompiler après modification du C++, fermer Unreal et utiliser `./Ouvrir.ps1 -Compiler`. La scène U1 reste intacte dans son dossier distinct. Le script ne régénère pas les cartes déjà présentes.

- Clic gauche ou rectangle pour sélectionner. F sélectionne les villageois, G les gardes. Clic droit au sol pour marcher en formation.
- Après F, clic droit sur un étal rayé rouge pour les vivres ou sur un cyprès pour le bois. Un villageois rapporte dix unités à la halle puis repart. Les réserves sont finies.
- V affiche le plan de Constantinople. Il reprend le tracé stylisé de la carte Godot de 160 × 120 cases, avec la Corne d’Or, le Bosphore, la côte sud, les remparts et les pontons. Il sert à choisir une spécialisation temporaire. B engage les chantiers de Galata pour doubler la vitesse de coupe pendant 45 secondes contre 35 vivres.
- M ouvre la Foire du Bosphore pendant 45 secondes pour 10 bois. Les deux marchés sont exclusifs pendant ce délai. La vitesse de collecte de vivres double, les trajets restent identiques.
- R réserve 35 vivres et 10 bois pour former un veilleur en trois secondes à la caserne. Avec les ressources initiales, il faut choisir entre le recrutement immédiat et la foire.
- Flèches et molette pour la caméra, Début pour la recentrer et Tab pour l'interface.
- `./Ouvrir.ps1 -TestJeu` exécute des ordres automatisés accélérés et vérifie récolte, dépôt, dépense et recrutement dans le moteur. `-TestGalata` teste le choix concurrent. `-Capture -Vue Garde` prend une photo sans interface. Les autres vues sont Constantinople, Marche et Porte. Sorties dans `Saved/SeuilU2/Captures`.
- `-Editeur` ouvre l'éditeur et `-Preparer` s'arrête après l'import. Au besoin, préciser `-Moteur "D:\Epic Games\UE_5.9"`.

## Coordination du projet

Le titre commun est **Les Royaumes du Seuil**. La branche de référence Godot 4.8 est `m6/constantinople-imperiale` au commit `0c327d7`. Elle contient le portail turquoise et or, la rose des vents, la typographie Cinzel, cinq civilisations et sept cartes. La branche artistique `m8/matieres-et-silhouettes` au commit `1663b4b` fournit les visuels de cet essai. Les deux historiques restent séparés. Les quatre vues Unreal observent le même quartier ottoman.

## Sources

- `SourceArt/scene.json` place les modèles en mètres et les caméras en coordonnées glTF. Chaque rangée d'acteur indique le modèle, X, Z et la rotation en degrés.
- `SourceArt/manifest.json` précise les dimensions des modèles hors terrain. Chaque GLB contient ses matériaux et ses textures.
- `SourceArt/terrain.py` recrée la côte et ses textures avec Python 3. L’exécution réécrit `Coast.glb` dans le même dossier.
- `python Tools/validate.py` vérifie les maillages, les indices et les ressources sans lancer Unreal.
- `Tools/prepare.py` s'exécute dans l'éditeur avec son module Python. Il importe les modèles et prépare les vues Constantinople, Porte, Garde et Marche.

- `SourceArt/quartier.py` produit le bazar et enrichit les quatre bâtiments à partir du dossier SourceArt U1 (1346d75) passé en argument. La régénération seule requiert Python, Pillow et NumPy.
- `Source/Seuil/Quartier.cpp` applique à 20 pas par seconde les capacités, rendements, coûts et durées de la branche Godot de référence (data/economie.json, data/unites.json).

Les origines et licences sont indiquées dans [CREDITS.md](CREDITS.md).

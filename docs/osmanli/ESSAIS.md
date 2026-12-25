# Essais du lot ottoman

## J1 — Construire
1. Ouvrir une partie libre ottomane.
2. Sélectionner un villageois et survoler une vignette.
3. Vérifier les manques puis placer une maison pour gagner dix places.

## J2 — Comparer les époques
1. Construire maison, moulin, scierie et camp minier près des ressources.
2. Envoyer les villageois récolter et observer leurs dépôts.
3. Passer les âges au centre. Les bâtiments conservent leurs cases.

## J3 — Recruter
1. Construire caserne, puis archerie et écurie à l’âge II.
2. Construire la Tophane à l’âge III et commander la catapulte.
3. À l’âge IV, sélectionner la Tophane pour le Şahi ou l’archerie pour le fusilier.

## J4 — Économie et soin
1. Bâtir deux bazars espacés et former une caravane.
2. Vérifier l’or après un trajet et rapprocher un blessé de la mosquée.
3. Placer un arsenal naval sur une côte avec trois cases d’eau et former une barque.

## J5 — Garnison
1. Construire une tour, puis sélectionner les fantassins.
2. Cliquer droit sur la tour, vérifier le nombre abrité et ordonner la sortie.
3. À l’âge IV, attirer des ennemis groupés devant une tour à canon.

## J6 — IA et charge
1. Choisir les Germains en partie libre pour rencontrer les Ottomans.
2. Explorer leur base et surveiller les productions. Le scénario de test utilise une côte et quatre gisements proches.
3. Pour la mesure synthétique, lancer le script de vérification depuis la racine du dépôt. Les 200 édifices de la grille de charge sont créés directement, sans contrôle du terrain ni de l’économie. Le test de construction est distinct.

## Reproduction technique
Charger les objets LFS avant de compiler. La génération complète emploie Python avec bpy, numpy et Pillow. Dans l’ordre, exécuter Tools/architecture30.py --force puis Tools/portraits30.py. Dans UnrealEditor-Cmd sur /Engine/Maps/Entry, exécuter séparément Tools/import30.py et Tools/faience30.py via -ExecutePythonScript. Les scripts ne sont pas nécessaires pour jouer à l’export Windows. Lancer les tests Seuil.Osmanli dans Automation, ou Tools/VerifierOsmanli.ps1 après export. Le journal du jeu doit contenir RTS_TEST 1 Osman30.

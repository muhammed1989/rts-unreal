# Atlas historique — Les Royaumes du Seuil

## Accès et périmètre

Dans **Un joueur → Escarmouche**, ouvrir la liste **Territoire**. Les sept cartes existantes (0–6) sont conservées. Les dix nouveaux territoires occupent les indices 7–16. Istanbul et Rome ont ainsi chacun deux variantes. La campagne utilise toujours la carte 3.

Ces terrains sont des compositions originales inspirées de la géographie des sites. Les distances, les orientations et les altitudes sont adaptées au jeu. Aucun relevé altimétrique, bâtiment historique ou maillage de tiers n’a été importé. Le forum correspond à la halle de départ. Le centre attire les joueurs par ses gisements d’or et de pierre. L’atlas ne crée pas de mécanique de reliques, de marée ni de bonus de hauteur.

[Galerie locale des captures de la caméra RTS](docs/Atlas42.html). Les fichiers PNG et journaux sont produits localement dans Saved, hors de Git.

## Tableau de contrôle

Chaque ligne résume deux lancements Win64 Development, en 224 × 168 et 320 × 240. Les colonnes de contrôle donnent les réussites cumulées. Le lien du nom ouvre la capture normale.

| Carte | Terrain et tactique | Départs /32 | Traversées /4 | Recast /2 | Avertissements LogMaterial | Assets manquants |
|---|---|---:|---:|---:|---:|---:|
| [Istanbul](Saved/Map_Istanbul.png) | Détroit, deux rives, tabliers de bois et cyprès. Contrôler les débouchés et l’or entre les passes. | 32 | 4 | 2 | 0 | 0 |
| [Rome](Saved/Map_Rome.png) | Sept bosses et chaussée de pierre, pins parasols. Le Tibre protège une partie des approches. | 32 | 4 | 2 | 0 | 0 |
| [Cordoue](Saved/Map_Cordoue.png) | Remonter les cols du nord ou traverser le Guadalquivir au sud. Oliviers et sols rougeâtres. | 32 | 4 | 2 | 0 | 0 |
| [Kyoto](Saved/Map_Kyoto.png) | Deux cours d’eau découpent les bois de bambous et d’érables. Le brouillard matinal est visuel. | 32 | 4 | 2 | 0 | 0 |
| [Pétra](Saved/Map_Petra.png) | Gorges de grès et oasis. Surveiller les entrées plutôt que le seul bassin. | 32 | 4 | 2 | 0 | 0 |
| [Venise](Saved/Map_Venise.png) | Îlots, bancs de sable et chaussées de pierre. La navigation reste limitée à chaque bassin connecté. | 32 | 4 | 2 | 0 | 0 |
| [Samarcande](Saved/Map_Samarcande.png) | Plaine centrale ouverte aux flancs et sommets enneigés en bordure. | 32 | 4 | 2 | 0 | 0 |
| [Carcassonne](Saved/Map_Carcassonne.png) | Bastion naturel en terrasses, traversées de l’Aude et réserves de bois. | 32 | 4 | 2 | 0 | 0 |
| [Gondar](Saved/Map_Gondar.png) | Hauteurs tabulaires, rampes centrales et avancées rocheuses. | 32 | 4 | 2 | 0 | 0 |
| [Mont-Saint-Michel](Saved/Map_MontSaintMichel.png) | Promontoire, chemins de sable et marais. Les eaux restent statiques. | 32 | 4 | 2 | 0 | 0 |

## Résultats et incident

Compilation Unreal Engine 5.9 Win64 Development réussie (Saved/BuildAtlas42.log). Validation Tools/validate.py réussie pour 73 instances et quatre caméras. Essais effectués avec une copie de travail isolée dans Saved/Atlas42. L’installation commune et le raccourci Bureau sont gérés séparément par l’agent d’intégration.

Les 20 contrôles finaux ont réussi. Total de 320 départs, 40 traversées, 20 requêtes Recast complètes et 20 captures. Le salon montre les 17 entrées dans [la capture de sélection](Saved/Map_Salon.png).

Un premier lancement de Rome immense a échoué pendant deux essais simultanés. Windows a épuisé sa mémoire virtuelle, avec une erreur d’allocation de 29,5 Mio. La trace est conservée dans Saved/Incident_Rome_Parallele42.log. La relance isolée a réussi sans changement du fichier d’échange. Ne pas lancer deux campagnes de contrôle simultanées. Les performances sur une autre machine restent à mesurer.

## Méthode et limites

- Chaque lancement crée la vraie carte d’escarmouche avec les acteurs, les ressources et les matériaux du jeu. Les captures sont prises à l’image 85, en 1536 × 864, sans HUD. La vue couvre la zone tactique, pas forcément tous les confins.
- Huit départs dans la répartition standard, avec contrôle du terrain de 15 × 15 cases autour de chaque halle, présence des quatre ressources et tests TerrainLibre pour une caserne et un moulin. Les tailles 160 × 120, 192 × 144 et 224 × 168 partagent la première grille avec des marges différentes. Une seconde grille sert à la taille immense. Les bâtiments ne sont pas payés ni construits dans ces essais.
- Deux copies isolées de la simulation vérifient les trajets opposés. L’une utilise un éclaireur à cheval. L’autre utilise un pion de test avec le modèle logique Cannon. Le tir des deux sujets est neutralisé dans les copies. L’essai vérifie le chemin case par case puis l’arrivée effective sous 1 600 pas. Aucun changement dans le déplacement ou l’IA du jeu.
- Une requête Unreal Recast distincte projette les deux accès et exige un chemin complet entre eux. La grille vérifie aussi un dénivelé maximal de 65 cm par pas praticable de 3 m. Les falaises et l’eau profonde sont exclues. Ces sondes ne garantissent pas toutes les formations, alliances atypiques ou obstructions après construction.
- À Istanbul et Venise, contrôle d’un emplacement de chantier naval sur chaque rive avec la fonction du jeu. Les ponts séparent les bassins. Le combat naval et le passage des bateaux sous les ponts ne font pas partie des tests.
- Les notices de démarrage mentionnent des DLL de profilage externes facultatives (aqProf, Vtune et WinPixGpuCapturer) et PerfToolset.CsvProfilerToolset. Elles sont distinctes des assets du jeu. Le vérificateur conserve les journaux, ignore uniquement ces DLL pour le comptage des ressources et signale les erreurs, matériaux manquants et échecs de chargement.

## Architecture et fichiers

- `Source/Seuil/Atlas42.inl` contient les dix profils, le repère local, les formes de terrain, les ressources, les passes, le filtrage des poches isolées et le lissage des pentes praticables.
- `Source/Seuil/Paysage.cpp` et `Paysage.h` raccordent la génération au relief 3D, à la végétation, aux ponts, aux aperçus et à Recast. Les couleurs de sommet mélangent les couches selon la pente, l’altitude et l’humidité. Les falaises utilisent le maillage procédural du jeu, auquel le réglage Nanite des Static Meshes ne s’applique pas.
- `Source/Seuil/Rendu30.inl` étend aux nouvelles cartes le choix de M_FaienceCypres. La fonction AmbianceCypres est réutilisée avant d’adapter soleil, ciel et brume. Le fichier ValleeCypres.inl et les matériaux validés restent intacts.
- `Source/Seuil/SeuilPortal.cpp` adapte la liste et les aperçus. `Frontiere.cpp` contient deux points d’entrée de test. `EssaiAtlas42.inl` isole les contrôles de la partie normale.
- `Tools/VerifierAtlas42.ps1` relance les contrôles sur le dossier Windows commun. `docs/Atlas42.html` présente les captures locales. Aucun changement du lot dans les règles, les civilisations, l’audio ou les maillages verrouillés.

## Reproduction

Depuis la racine du dépôt, après compilation et déploiement, exécuter les deux commandes successivement, en laissant la première se terminer.

```powershell
./Tools/VerifierAtlas42.ps1
./Tools/VerifierAtlas42.ps1 -Immense
```

## Relief 44 — Rives, passages et falaises

Les huit vues fournies servent de références pour la lisibilité des chemins, du relief et des lisières. Les formes sont générées dans le jeu. Aucun élément des captures n’est intégré aux assets.

- `Source/Seuil/Paysage.cpp` raccorde le rendu des escarmouches, les masques de terrain et les UV du courant. Il libère les tableaux géométriques transitoires après copie. La grille de jeu et le maillage de navigation utilisent toujours les altitudes d’origine.
- `Source/Seuil/Courbes44.inl` mélange les tons de prairie, terre, sol humide, éboulis et accotements, et adoucit visuellement les bords de cases. Les bifurcations sont des repères peints sans effet sur la vitesse.
- `Source/Seuil/Rives44.inl` regroupe les traversées contiguës, construit le tablier en bois à Kyoto et en pierre à Istanbul, Rome, Venise et Carcassonne. Les corniches suivent les gradients des falaises. Galets, arbustes et herbes sont sans collision.
- [Comparateur local](docs/Relief44.html) avec quatre paires de captures en 1 536 × 864 dans `Saved/Relief44_{Avant,Apres}_{0,7,10,14}.png`. Chaque jeu a été lancé avec `-EssaiRTS -VueGue -SansHUD -Vallee=N`, centre 108 × 63 et zoom 9 800, en rendu hors écran Unreal. Les PNG restent dans Saved, hors Git.

### Contrôles de cette passe

Compilation Win64 Development réussie sous Unreal 5.9. Journal local `Saved/BuildRelief44.log`. Le validateur Python retrouve 73 instances et quatre caméras. Les quatre cadrages après modification ont renvoyé `RTS_TEST 1`.

`./Tools/VerifierAtlas42.ps1 -Dossier Saved/Relief44/Windows` a été exécuté en série sur le paquet d’essai. Les dix captures `Saved/Map_*.png` standard ont été renouvelées. Chaque carte a validé 24 départs sur les trois formats standard, deux arrivées et une requête Recast complète, sans alerte LogMaterial ni ressource manquante détectée. Les rives d’Istanbul et de Venise ont chacune un emplacement naval testé de chaque côté.

Les résultats Immense du tableau précédent appartiennent au lot 42. La présente passe ne mesure ni les performances à 200 unités, ni les parties complètes, ni chaque point de contact entre le décor et les unités. L’installation unique sur le Bureau est gérée avec le lot artistique, séparément des essais.

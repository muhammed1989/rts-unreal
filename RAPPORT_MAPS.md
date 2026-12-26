# Atlas historique — Les Royaumes du Seuil

## U52 · Galata et escarmouches d’Istanbul

Le siège de 1453 garde sa grille, ses objectifs et son circuit de halage. Le soleil, la brume et le volume de contraste sont créés et détruits avec le paysage de campagne. La tour est une interprétation originale à l’échelle de lecture du jeu. Elle est dessinée dans le décor sans changer la collision du site ni le maillage source. Les ruelles de la colline ont une hauteur de rendu distincte de celle de la simulation.

Sur les nouvelles parties des cartes 3 et 7, les profils du Bosphore, de la Corne d’Or et de Marmara sont exprimés dans un repère commun. Les sept collines sont des reliefs jouables. Les distances sont comprimées pour le jeu. Les nouvelles parties sont enregistrées au format 3603, les versions 3601 et 3602 conservent leurs cartes d’origine. Les 2 continents sont séparés même après épuisement des ressources. Le plateau du départ est réservé à la construction. Le transport occupe la commande 15 sur les deux cartes, y compris à la place de la félouque armée des peuples non ottomans. Les galères restent disponibles. Les adversaires sur une même rive peuvent se battre directement.

### Contrôle de simulation

Les contrôles sont consignés dans les journaux de simulation `Saved/Collines52-QA*.log`. L'essai `-EssaiRTS -Atlas42 -TestMer52 -Vallee=3` suit une copie de la partie, sans accélérer la production ni créditer des ressources à l’IA. Remplacer 3 par 7 pour le second territoire, ajouter `-Grande38` pour Immense. Temps exprimés en tours de simulation depuis le lancement. Le joueur humain reste inactif. Les deux trajets terrestres de contrôle desservent chacun leur propre rive. Le test vérifie l'absence de gué et une même étendue d'eau joignant les deux côtes.

| Carte | Grille | Départs conformes | Port | Transport | À bord | Débarquement | Dégâts à la halle |
|---|---|---:|---:|---:|---:|---:|---:|
| Istanbul | 224 × 168 | 24/24 | 291 | 336 | 417 | 631 | 878 |
| Istanbul | 320 × 240 | 8/8 | 291 | 336 | 629 | 869 | 1410 |
| Le Bosphore | 224 × 168 | 24/24 | 510 | 557 | 642 | 1124 | 1275 |
| Le Bosphore | 320 × 240 | 8/8 | 291 | 336 | 612 | 869 | 1393 |

Les grilles 224 × 168 incluent trois tailles de zone jouable. Sauvegarde et recharge du contrôle à huit joueurs sur Istanbul Immense au tour 210, 77 pions. Ces essais ne mesurent pas l’équilibrage entre les huit peuples ou les performances d’une partie complète.

### Vérification visuelle et limites

- Binaire Windows Development du 26 décembre, empreinte commençant par 610F2ED7. Les quatre contrôles des cartes 3 et 7 confirment la séparation des continents et les itinéraires locaux avec Recast. Au sud du cap, le détroit mesure 39 cases sur Istanbul Immense et 44 sur Le Bosphore Immense. L’estuaire mesure 11 cases à la coupe de contrôle.
- `Saved/Collines52-QA3.png` et `Saved/Collines52-QA3XL.png` montrent l'escarmouche. L'ancienne sauvegarde 3602 a été relue sur une copie isolée. Aucun test manuel complet des ordres au clic n’a été réalisé.
- Même cadrage de campagne avant et après en 1600 × 900. Plan de la tour avec `-EssaiRTS -Campagne -SansHUD -Galata` dans `Saved/Collines52-Avant.png` puis `Saved/CoteGalata.png`. Ensemble avec `-VueHalage50` à la place de `-Galata` dans `Saved/Collines52-AvantLarge.png` puis `Saved/CoteVueHalage50.png`. Les prises finales incluent également les nouveaux matériaux de côte et de façade. Elles ne mesurent donc pas l'éclairage seul.
- Ombre continue de la tour jusqu’à la piste, ouvertures et toiture visibles, premier plan dégagé. L’horizon lointain est hors champ de ces deux vues. Le journal de campagne donne 31°, 235 m, contraste 1,052, EV 0 et netteté 0,38. Aucun avertissement LogMaterial dans les deux prises finales. Le contrôle `-TestHalage50` confirme 12/12 navires et une brèche. Aucun réglage global modifié.

## Istanbul · détroits et péninsule (51)

Dans **Un joueur → Escarmouche**, sélectionner **Istanbul** (3) ou **Istanbul · Le Bosphore** (7). Le salon privilégie Immense (320 × 240) à la sélection. Le joueur peut ensuite réduire le terrain. Les deux halles principales sont espacées de 183 cases en Immense, contre 87 sur la grille standard. L’aperçu reprend la grille de la partie. Les marges des deux formats réduits ne sont pas représentées.

La carte d’origine de la capture était la 3. Le prolongement de son CSV déformait le détroit et laissait un long gué dans l’axe de l’estuaire. Désormais, les deux variantes utilisent une même échelle horizontale et verticale pour les côtes. L’Atlas décale le chenal et prolonge la péninsule. Deux ponts de bois maintiennent la circulation terrestre. Ils constituent un choix de jeu, sans prétention de reconstitution de 1453.

Les proportions s’inspirent de [l’étude géotechnique sur la Corne d’Or](https://www.issmge.org/uploads/publications/1/30/2001_04_0002.pdf#page=2) (7,5 km, jusqu’à 700 m à l’embouchure) et de [The Sea of Marmara](https://www.marmara.gov.tr/uploads/old-site/2022/06/The-Sea-of-Marmara-TUDAV-2016.pdf#page=316) (environ 2,5 km à la sortie sud du Bosphore). Les sinuosités et les reliefs sont dessinés pour une escarmouche à échelle réduite. Les coordonnées ne sont pas géoréférencées.

### Mesures et contrôles

Le test lit le terrain jouable. Il mesure le Bosphore sur une ligne au sud du pont central, la Corne d’Or et la terre jusqu’à Marmara sur une colonne à l’ouest du confluent. Les valeurs sont des coupes locales en cases, pas des moyennes.

| Carte et capture | Grille | Bosphore | Corne d’Or | Péninsule | Départs validés |
|---|---:|---:|---:|---:|---:|
| [Istanbul](Saved/Detroit51-Istanbul.png) | 224 × 168 | 27 | 5 | 42 | 24 |
| [Istanbul immense](Saved/Detroit51-IstanbulXL.png) | 320 × 240 | 42 | 10 | 62 | 8 |
| [Bosphore](Saved/Detroit51-Bosphore.png) | 224 × 168 | 27 | 5 | 46 | 24 |
| [Bosphore immense](Saved/Detroit51-BosphoreXL.png) | 320 × 240 | 42 | 10 | 69 | 8 |

[Ancienne carte](Saved/Detroit51-Avant.png) · [Vue de contrôle élargie](Saved/Detroit51-VueEnsemble.png) · [Salon](Saved/Detroit51-Salon.png). Cette dernière capture utilise le format imposé par la ligne de commande. Le panorama élargi est réservé aux essais.

Sous Unreal 5.9 Win64 Development, les quatre essais valident les deux traversées simulées (éclaireur et canon), une liaison Recast, deux rives aménageables, des pentes praticables plafonnées à 65 cm par case et les ressources des huit départs. Le total de 24 correspond à huit départs sur chacune des trois tailles utilisant la grille standard. Aucun avertissement LogMaterial dans ces quatre journaux. Les tests ne couvrent pas chaque trajet possible.

Pour reproduire dans le paquet Windows, utiliser `-EssaiRTS -Atlas42 -Vallee=3 -SansHUD -benchmark -fps=30 -benchmarkseconds=3.6 -windowed -ResX=1600 -ResY=900 -nosound`. Remplacer 3 par 7 pour la variante Atlas. Ajouter `-Grande38` pour Immense, `-Panorama51` pour la vue élargie et `-PhotoRTS="C:/Jeux/RTS-Unreal/Saved/IstanbulControle.png"` pour une capture. Rechercher `DETROIT51` avec `ok=1`, `grille=1`, `arrivees=2` et `Recast=1`.

La campagne utilise toujours Istanbul.csv. Le test `-EssaiRTS -Campagne -TestHalage50` valide les 12 navires et la brèche. Les 74 avertissements de matériaux déjà suivis dans [la QA Galata](docs/qa_galata1453.md) persistent sur ce mode.

Les anciennes sauvegardes 3601 conservent leurs terrains, y compris le CSV LibreIstanbul et l’ancienne génération de la carte 7. Le marqueur 3602 est réservé aux nouvelles escarmouches de ces deux cartes. L’ancien exécutable ne peut pas les relire. Test sur Istanbul immense à huit joueurs, reprise d’une partie de chaque version au tour 210, 76 pions pour 3601 et 77 pour 3602. Les essais utilisent Controle36.sav dans le paquet temporaire, hors des sauvegardes du joueur.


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

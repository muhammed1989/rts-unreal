# Galata · contrôle de la campagne de 1453

## Cadrage et points de contrôle

Contrat confirmé avec l’agent carte avant intégration. Campagne 3, 224 × 168, nord en haut de la grille, Y vers le sud. Ajouter (52, 21) aux coordonnées CSV puis multiplier chaque composante par 300 pour obtenir les centimètres monde. La hauteur suit le terrain ou l’eau.

| Repère | CSV local | Grille | Monde XY en cm |
|---|---|---|---|
| Tour de Galata | 69, 23 | 121, 44 | 36 300, 13 200 |
| Ancrage nord | 80, 29 | 132, 50 | 39 600, 15 000 |
| Ancrage sud | 80, 37 | 132, 58 | 39 600, 17 400 |
| Départ du halage | 91, 17 | 143, 38 | 42 900, 11 400 |
| Remise à l’eau | 59, 30 | 111, 51 | 33 300, 15 300 |

Le plan d’ensemble `-VueHalage50` doit réunir tour, deux rives de la Corne d’Or, barrière et convois à terre. Utiliser `-Galata` pour la façade. Conserver les angles séparés dans toute comparaison. Le contrôle des berges porte sur les 192 tronçons du couloir, la bande de 540 cm de chaque côté et la réserve de végétation de 720 cm.

## Spécification de matériaux et lecture RTS

Cibles artistiques proposées à 1600 × 900, 100 % d’échelle, exposition identique. Elles guident la revue manuelle. Aucune modification du graphe partagé ni des géométries verrouillées.

| Surface | Sorties PBR et masques | Transition à distance |
|---|---|---|
| Tour, courtines et bastions | Pierre calcaire mate, Metallic 0, Roughness 0,72–0,90. BaseColor sRGB, normale tangentielle et masques linéaires. Varier les assises en monde, conserver des angles clairs. | Atténuer le joint et sa normale sous 2 px. Garder les bandeaux et l’ombre des créneaux. |
| Fenêtres, volets, embrasures | Séparer fond, retour intérieur, linteau et volet dans les masques locaux. Occlusion sur les retours, jamais peinte sur le pan entier. Bois mat 0,58–0,80, verre sombre sans émission permanente. | Fond plus sombre que le mur. En dessous de 3 px fusionner les croisillons, garder une forme pleine. Ne pas éclaircir les cavités pour simuler un reflet. |
| Tuiles et ardoises | Tuile non métallique, Roughness 0,65–0,85, variation douce par pan. Mips filtrés et normales à amplitude décroissante. | Conserver le faîtage. Éviter les motifs fins à fort contraste et les reflets ponctuels. |
| Chaîne et flotteurs | Fer exposé métallique, oxydation diélectrique en masque distinct, rugosité 0,50–0,80. Bois de flottaison non métallique. | Lire une ligne continue et des flotteurs espacés quand un maillon passe sous 2 px. Éviter transparence, fil spéculaire et surfaces coplanaires avec l’eau. |
| Coques sur rouleaux | Bois goudronné, bordés et cordages en coordonnées locales. Rugosité 0,55–0,78. Aucune texture projetée en monde sur les pièces mobiles. | Silhouette de proue et ligne de quille conservées. Réduire les cordages avant les grands volumes. |

### Checklist de capture

- [ ] À 100 %, distinguer les baies de la tour, une fenêtre ouverte et un volet fermé sur les maisons, ainsi que l’alternance des créneaux. Les fenêtres ne doivent pas devenir une grille identique partout.
- [ ] Sur trois ouvertures d’au moins 5 px, relever fond et pierre voisine hors reflet, médiane sur 3 × 3 px. Viser un fond au moins 25 % plus sombre que la pierre en luminance linéaire. Noter les coordonnées et toute ouverture trop petite pour être mesurée.
- [ ] Sur la vue rapprochée, distinguer le retour latéral, le linteau et le fond de l’embrasure. Un simple rectangle noir ne valide pas la profondeur. Contrôler aussi les murs à contre-jour.
- [ ] Observer dix secondes de déplacement lent puis de zoom en partie. Vérifier absence de scintillement sur tuiles, crêtes et chaîne, pas de saut de détail, de traînée temporelle ou de maillon disparu sur l’eau. Une capture fixe ne valide pas ce point.
- [ ] Vérifier que les deux terminaisons de chaîne rejoignent les rives. Contrôler la silhouette à travers les reflets, les coques au départ, sur la pente et à la remise à l’eau. Pas de jour sous la quille au contact des supports, ni de végétation traversant le bois.

## Contrat des assets

| Famille | Conditions de validation |
|---|---|
| Galata, Courtine, Bastion et quatre maisons du port | StaticMesh fixe, Nanite activé, chaque slot renseigné et compatible Nanite (opaque ou masqué), repli lisible. Contrôler silhouette du toit, rythme des baies, créneaux et absence de matériau de secours. |
| GalereAmirale, Felouque | Racine mobile, pivot et pente conservés. Minimum deux LOD non vides avec sommets décroissants, cible trois. Nanite facultatif pour la coque. Préserver la ligne d’eau et le contact avec les rails. |
| Chaîne flottante | Composant procédural `Chaine50` de `FGeometrie`, matériau `/Game/SeuilU2/M_Relief`. Aucun StaticMesh de chaîne à exiger. Contrôler sa lisibilité aux deux distances et sa disparition après ouverture. Si convertie en maillage, prévoir LOD de maillons, puis ruban continu. |

```powershell
Set-Location C:\Jeux\RTS-Unreal
python -B Tools/qa_visual_audit.py --galata --sources
python -B Tools/qa_visual_audit.py --galata --light-editor
python -B Tools/qa_visual_audit.py --campaign-log Saved/V48-GalataAvant.log
```

La première passe vérifie les GLB, les chemins d’import et le site de la tour. La deuxième, hors compilation et export, lit les données d’Unreal. La dernière affiche les chemins complets des matériaux en défaut dans le journal indiqué. Remplacer le journal V48 par celui du candidat. Un code de sortie non nul bloque la validation. Le mode éditeur allégé ne s’applique jamais au jeu.

## Prises comparatives et chronométrage

Intégrer la carte avant les outils QA, puis les berges. Sur la révision carte + QA et sur la révision intégrée, utiliser le même binaire Win64 de développement reconstruit, les mêmes réglages et le même GPU. Garder les sorties dans `Saved/QAVisual/`. Pour une cuisson isolée, passer `--game` avec le chemin du binaire `RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe` sous `Saved`.

1. Vérifier séparément la progression avec `-EssaiRTS -Campagne -TestHalage50` et le marqueur `HALAGE50 OK 12/12`. Le test de progression ne sert pas au chronométrage.
2. Capturer l’ensemble avec la commande ci-dessous. La scène de mesure est figée au jalon 8/12, chaîne fermée. Le journal doit contenir `RTS_MODE siege=1`, `RTS_TEST 1 civ=0 map=3`, `HALAGE50 zones=6 points=193` et `HALAGE50 jalon=8/12 verrou=1`. Rejeter toute mention d’échec de la mission.
3. Distinguer la photo de l’image 85 à pas fixe de 30 Hz et la mesure sans plafond. La mesure porte sur les images 121 à 360. Ne pas chronométrer la passe `--stats`. Faire une chauffe puis trois mesures par version, en séries et hors export.
4. Répéter avec `apres` et comparer les fichiers JSON deux à deux. Relever la médiane des trois mesures de chaque indicateur. Un delta positif en millisecondes indique un ralentissement. Conserver les temps GPU indisponibles comme non mesurés.

```powershell
python -B Tools/qa_visual_benchmark.py --view Halage50 --run avant --reference
python -B Tools/qa_visual_benchmark.py --view Halage50 --run avant
python -B Tools/qa_visual_benchmark.py --view Halage50 --run apres --reference
python -B Tools/qa_visual_benchmark.py --view Halage50 --run apres
python -B Tools/qa_visual_benchmark.py --compare $avantJson $apresJson
```

Les deux variables PowerShell représentent les chemins des `Halage50.json` de mesure. Chaque série produit le PNG, son journal, un JSON de contexte et, hors mode photo, un CSV. Pour réexaminer une série même bloquée par les matériaux, utiliser `--read` avec le chemin du CSV. Relever les médianes et P95 image, GPU, jeu et rendu. À 60 images/s le budget moyen est de 16,67 ms. Le P95 correspond à la 228ᵉ durée triée sur 240. Les temps parallèles ne s’additionnent pas.

## Suivi et décision

| Série | Image médiane / P95 ms | GPU médiane / P95 ms | Jeu médiane / P95 ms | Rendu médiane / P95 ms | LogMaterial | Lecture visuelle |
|---|---|---|---|---|---|---|
| Carte + QA | | | | | | |
| Carte + QA + berges | | | | | | |
| Écart après − avant | | | | | | |

**Référence antérieure à la mission** — La prise `Saved/V48-GalataAvant.png` cadre la tour seule et son voisinage. Le journal correspondant contient 74 avertissements pour 37 matériaux sans usage Nanite, dont Galata, Bastion, Courtine, les quatre maisons, GalereAmirale et Felouque. Le moteur annonce un matériau de secours. Cette prise sert à diagnostiquer les façades et ne doit pas servir de référence de performance du convoi.

**Critère de livraison** — Aucun avertissement ou erreur `LogMaterial` sur les prises de campagne, aucune substitution par défaut, neuf modèles contrôlés, lecture de la chaîne et des ouvertures confirmée aux deux distances. Un export non conforme conserve ses mesures brutes pour le diagnostic. Les corrections des instances nécessitent un lot d’assets distinct. Voir aussi [la mission](halage1453.md) et [le protocole général](qa_visual_benchmark.md).

## Contrôle du 26 décembre · Unreal 5.9.0 CL 61469031

**Validation bloquée.** Les trois commits `ff875e0`, `8bebc0a`, `21a257f` suivent l’ordre carte, QA, berges. Les deux captures ci-dessous isolent l’espacement des coques. Elles ne mesurent pas l’effet des masques de berge.

- Les 9 GLB et leurs 9 imports ont été lus. Nanite est déjà actif sur les 9 maillages. Leurs 13 matériaux inspectés sont opaques mais sans usage Nanite. Les deux coques ont seulement le LOD0 (7 729 et 2 281 sommets). Il reste à valider un niveau de repli réduit pour chaque coque. Voir `Saved/QAVisual/audit-20261226-153853-229323/audit.json`.
- `Saved/Halage50-Galata.png` conserve le contraste des baies de la tour. Mesuré sur 3 × 3 pixels en luminance linéaire, le fond est 57,8 % plus sombre que la pierre en (800,384)/(811,384), 70,4 % en (800,425)/(810,425) et 64,1 % sur une maison en (1044,470)/(1054,470). La profondeur réelle des embrasures, la continuité des contacts et le scintillement en mouvement restent à confirmer.
- Le plan d’ensemble montre la tour, les murailles et quatre navires répartis le long du halage après espacement. Le raccord de la chaîne au premier plan est peu lisible près des arbres. Les reflets très clairs à droite concurrencent les voiles. Contrôler le raccord sur les vues suivantes.

| Dossier dans Saved/QAVisual | Image médiane / P95 ms | GPU médiane / P95 ms | Jeu médiane / P95 ms | Rendu médiane / P95 ms |
|---|---|---|---|---|
| avant-mesure-20261226-154654-389417 | 9,857 / 11,387 | 9,391 / 10,340 | 3,332 / 4,410 | 9,861 / 11,346 |
| apres-mesure-20261226-154836-475274 | 9,492 / 10,254 | 8,938 / 9,537 | 3,174 / 3,850 | 9,479 / 10,225 |

Ces deux prises de diagnostic sur RTX 2070 SUPER sont limitées à une passe par variante. Chacune comporte 74 lignes LogMaterial pour les mêmes 37 matériaux et une sortie non nulle `777003` après écriture du CSV. Le moteur nomme ce code `CrashReporterCrashed` dans `GenericPlatformCrashContext.h`. La cause reste à établir. La comparaison automatique doit refuser les deux fichiers, même si les 360 images sont disponibles.

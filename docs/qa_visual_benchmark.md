# Contrôle visuel des Royaumes du Seuil

## 1. Choisir le témoin

Depuis PowerShell, ouvrir `C:\Jeux\RTS-Unreal`. Le jeu de référence est le paquet Windows Development d’Unreal 5.9 dans `Builds/U41Nanite/Windows`. Les scripts ne déploient rien. L’audit lit le projet **éditeur** alors que le benchmark lance le **paquet installé**. Relever la révision des deux avant de les comparer.

- Fermer jeu et éditeur. Attendre la fin des imports, de la compilation et de l’export des autres agents.
- Utiliser la même machine, le même pilote, le même profil graphique et la même alimentation. Noter toute différence volontaire entre les deux séries.
- Python 3 avec Pillow pour les PNG, Python intégré d’Unreal pour les assets. Le benchmark utilise uniquement la bibliothèque standard de Python.
- Les rapports sont horodatés dans `Saved/QAVisual/`. Conserver chaque dossier complet. Aucun changement de configuration globale, de matériau ou de maillage.

## 2. Contrôler les assets

```powershell
Set-Location C:\Jeux\RTS-Unreal
python -B Tools/qa_visual_audit.py --self-test
python -B Tools/qa_visual_audit.py --sources
python -B Tools/qa_visual_audit.py
```

La commande complète ouvre UnrealEditor-Cmd hors écran. Si la compilation des variantes DXR bloque le démarrage, ajouter `--light-editor`. Cette option désactive DXR et la compilation Skin Cache pour le seul processus d’audit, jamais pour les mesures du jeu. En cas d’installation différente, passer `--editor "D:\epic games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"`. Conserver le chemin de son `audit.json`. Après modification des assets, lancer `python -B Tools/qa_visual_audit.py --baseline "chemin du premier audit.json"` pour détecter les pertes de LOD. Le mode `--sources` seul ne contrôle aucun import.

Le JSON associe chaque entrée de matériau à une image et un canal ou à une constante. Les chemins sont relatifs à `/Game/SeuilU2/` et à `SourceArt/` pour les PNG. Une référence absente, une exception de lecture ou un écart bloquant donne un code non nul. Les lignes `review` exigent une décision visuelle et deviennent bloquantes avec `--strict`.

| Ensemble | BaseColor | Normal | Roughness | Metallic | AO | Taille |
|---|---|---|---|---|---|---|
| Units46 · M_Peaux | Couleur | Relief, +Y | Patine G | Patine B | Patine R | 2048² |
| Relief45 · M_Gres et M_Calcaire | Strates_D | Strates_N, −Y | Strates_R, rouge | 0 | 1 | 1024² |
| Relief45 · M_Limon | Limon_D | Limon_N, −Y | Limon_R, rouge | 0 | 1 | 1024² |
| Batiments30 · M_FaienceCypres | Couleurs de sommets et shader | Selon version du shader | Calculée | Calculé | Selon version du shader | Sans atlas |

- [ ] BaseColor PNG RGB sRGB `TC_DEFAULT`. Normale tangentielle RGB linéaire `TC_NORMALMAP`. Masques linéaires `TC_MASKS`, RGB pour ORM, niveaux de gris pour la rugosité seule. Contrôler aussi le format rapporté par le registre UE. Le témoin Windows utilise BC5 pour les normales et DXT1 pour les autres images. Toute différence exige une vérification.
- [ ] Pour la source +Y, inverser le vert **une seule fois** à l’import. Pour −Y, le conserver. Le drapeau d’import teste une convention déclarée. Confirmer le sens des bossages et des coutures sous lumière oblique, surtout si le fichier a changé de convention.
- [ ] Le bleu de Patine doit contenir du tissu et du métal (minimum ≤ 64, maximum ≥ 180 sur 255) et différer des deux autres canaux. Vérifier visuellement lame et plastron brillants, textile mat et bois sans reflet métallique.
- [ ] Contrôler les connexions réelles du graphe. Pour une expression Custom, le script vérifie les textures en amont. Vérifier manuellement que le HLSL emploie bien R pour AO, G pour rugosité, B pour métal et que les sorties procédurales de la halle différencient bois et métal.
- [ ] Huit SkeletalMesh avec squelette présent, LOD0 conservé, cible V47 de trois niveaux avec nombre de sommets décroissant. Examiner la silhouette, les armes et les ombres pendant la transition. Comparer les compteurs au témoin. Une réduction ne prouve pas l’absence de défaut d’animation.
- [ ] StaticMesh de la halle OS_01_1 et rochers Aiguille, Banc et Corniche avec sommets, Nanite activé et matériaux de rendu déclarés compatibles (opaques ou masqués, usage Nanite). Contrôler les substitutions effectives et les avertissements dans le paquet. Le périmètre couvre la scène témoin et ces trois décors.

L’audit du 26 décembre 2026 avec Unreal 5.9.0 CL 61469031 a retrouvé les neuf textures, trois LOD décroissants par squelette et Nanite actif sur les quatre décors. Les trois canaux de Patine passent par des expressions Custom. La lecture de `Tools/pbr47.py` confirme O.r, O.g et O.b pour AO, rugosité et métal. Vérifier également leur rendu. Le journal de ce contrôle contient 18 lignes `LogAutomationTest: Error: Condition failed` au démarrage, déjà présentes dans le journal d’import V47. Le compteur `startup_automation_errors` les conserve séparément des résultats de l’audit.

## 3. Rejouer les deux cadrages

```powershell
python -B Tools/qa_visual_benchmark.py --dry-run
python -B Tools/qa_visual_benchmark.py --run avant
python -B Tools/qa_visual_benchmark.py --run avant --stats
```

Après installation du paquet candidat, répéter avec `--run apres`. Pour isoler une vue, ajouter `--view Proche` ou `--view Large`. Refaire une passe de chauffe puis trois séries mesurées par version. Respecter l’ordre Proche puis Large. Retenir la médiane des trois résultats de chaque indicateur par vue.

Les deux caméras de `Frontiere.cpp` utilisent `-EssaiRTS -Peuple=0 -SansHUD` sur la Vallée des Cyprès, FOV 56°, 1600 × 900, sans son ni VSync. Les décalages de l’œil sont relatifs à la cible en centimètres.

| Vue | Argument | Cible par rapport à la halle | Œil XYZ | Contrôle |
|---|---|---|---|---|
| Proche | `-Units46=1` | +7 cases Y, +108 cm Z du sol | +100, +560, +101 | Orta, Fusilier, Garde, façade de la halle derrière eux |
| Large | `-Units46=4` | +4,6 cases Y puis −625 cm Y, +108 cm Z du sol | +610, +2430, +2560 | Même trio, halle, cavalerie, villageois et sol à distance RTS |

- [ ] Comparer les PNG au même cadrage et à 100 %. Vérifier le contact des pieds, les ombres, les reflets des toits, la lisibilité des équipes, les halos et le scintillement. Le plan est figé et ne mesure pas une bataille de 200 unités.
- [ ] Archiver PNG, journal, CSV et JSON pour chaque vue. Exiger `RTS_TEST 1 civ=0 map=0`, les bonnes dimensions et aucun nouveau `LogMaterial` Warning ou Error. Tout message matière fait échouer le lanceur et doit être comparé au journal initial.
- [ ] La passe séparée `--stats` demande `stat fps`, `stat unit`, `stat gpu`. Vérifier leur présence sur l’image selon le support du paquet. Ne pas utiliser cette passe pour le tableau.
- [ ] Lire les variables sans leur attribuer de valeur. Sous UE 5.9, les paramètres VSM interrogés sont `r.Shadow.Virtual.Enable`, `r.Shadow.Virtual.MaxPhysicalPages`, `r.Shadow.Virtual.ResolutionLodBiasDirectional` et `r.Shadow.Virtual.ResolutionLodBiasLocal`. Vérifier aussi Lumen, Nanite, anticrénelage, pourcentage de rendu, limite FPS, VSync et biais LOD dans `settings`. Un champ `null` signifie indisponible.
- [ ] Mesurer 360 images avec `-csvCaptureFrames=360 -csvGpuStats -csvCompression=0 -ExitAfterCsvProfiling`. Écarter les 120 premières. FPS = 1000 / durée moyenne en ms. P95 = 228ᵉ durée triée sur 240. Les temps des threads et du GPU peuvent se chevaucher. Ne pas les additionner.

## 4. Fiche avant / après

Noter date, révision, paquet, GPU, pilote, profil, changements intentionnels, liens vers les prises et décision. À 60 images/s le budget est de 16,67 ms par image. Signaler toute régression du P95 et vérifier sa répétabilité.

| Vue | Version | FPS | Image médiane / P95 ms | GPU médian / P95 ms | Jeu / rendu médians ms | LOD / Nanite | Messages matériau | Décision |
|---|---|---:|---|---|---|---|---|---|
| Proche | Avant | | | | | | | |
| Proche | Après | | | | | | | |
| Large | Avant | | | | | | | |
| Large | Après | | | | | | | |

Pour relire les prises initiales sans démarrer le jeu, utiliser la commande suivante.

```powershell
python -B Tools/qa_visual_benchmark.py --read Saved/V47-AvantProche.csv Saved/V47-AvantLarge.csv
```

Exemple de lecture d’une seule série V47 avant, sur RTX 2070 SUPER avec pilote 610.88. Proche atteint 81,17 images/s avec P95 de 13,674 ms et Large 102,25 images/s avec P95 de 10,580 ms. Ces mesures servent à vérifier le lecteur CSV. La validation comparative nécessite les séries appariées.

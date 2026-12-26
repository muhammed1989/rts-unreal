# Rendu RTS · Unreal 5.9 · Windows DX12 SM6

Dans **Options graphiques**, choisir Moyen, Élevé ou Épique avant de charger une carte. Les profils s’appliquent aussi avec `scalability 1`, `scalability 2` et `scalability 3`. Recharger la partie après un changement à la console pour recréer la prairie et les lumières. Les contrôles de caméra, la simulation, les collisions de jeu et la navigation restent inchangés.

## Réglages

| Réglage | Moyen | Élevé | Épique |
|---|---:|---:|---:|
| `sg.ResolutionQuality` → `r.ScreenPercentage` via PerfIndexValues_ResolutionQuality | 67 | 77 | 90 |
| `r.Shadow.Virtual.MaxPhysicalPages` | 1024 | 2048 | 3072 |
| `r.Shadow.Virtual.ResolutionLodBiasDirectional` et `r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving` | 0,5 | 0 | −0,75 |
| `r.Lumen.DiffuseIndirect.Allow` et `r.Lumen.ScreenProbeGather.ShortRangeAO` | 1 | 1 | 1 |
| `r.Lumen.TraceMeshSDFs.Allow` | 0 | 0 | 1 |
| `r.SkeletalMeshLODBias` | 1 | 0 | 0 |
| Seuil de poses alternées, nombre d’acteurs | 56 | 85 | 112 |
| `grass.DensityScale` | 0,45 | 0,75 | 1 |
| Fin de visibilité HISM, m | 71 | 90 | 112 |
| Contact du soleil, cm | 0 | 28 | 28 |

- Le verrou projet `r.ScreenPercentage=100` et le forçage à 100 dans le menu neutralisaient les profils. `r.ScreenPercentage.Default.Desktop.Mode=0` et `r.ScreenPercentage.Default=77` servent quand le joueur laisse la résolution automatique. Les niveaux 0 et Cine gardent 50 et 100 %. `r.Tonemapper.Sharpen` passe de 0,65 à 0,38 pour calmer les contours sous TSR.
- Conservés dans DefaultEngine.ini, `r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`, `r.GenerateMeshDistanceFields=True`, `r.Shadow.Virtual.Enable=1`, `r.AntiAliasingMethod=4`. Le volume ne force plus GI sur None. Le SSAO existant reste en repli. La lumière d’appoint descend de 2,45 à 1,38 avec GI, intensité de contact 0,72. `r.Shadow.Virtual.Cache=1` conserve les pages réutilisables.
- Pour proposer DXR, `r.RayTracing` passe de `False` à `True` et `r.SkinCache.CompileShaders=1`. Par défaut `r.RayTracing.Enable=0` et `r.Lumen.HardwareRayTracing=False` utilisent le tracé logiciel. Sur GPU compatible, tester `r.RayTracing.Enable 1` puis `r.Lumen.HardwareRayTracing 1`. Revenir au logiciel dans l’ordre inverse avec `0`. Le mode matériel peut alourdir la mise à jour des squelettes et la consommation mémoire.
- Les unités non ouvrières alternent les poses sur deux images au-delà du seuil. Les modèles animés gardent le rendu squelettique. Les LOD réduisent le nombre de sommets à déformer. Le relief procédural reste dynamique. Les touffes 3D utilisent un HISM sans ombre, collision ni participation aux champs de distance. Leur pied suit le triangle du terrain. Densité multipliée par 0,52 à Istanbul et Pétra pour tenir compte des sous-bois. Les arbres existants conservent leur maillage groupé. La matière opaque n’utilise pas de fondu progressif à la limite du culling.

## Matériaux

| Graphe | Paramètres et comportement |
|---|---|
| M_Peaux | `Livree` (0,05 / 0,13 / 0,14 avant remplacement par joueur), couleur de sommet, masque alpha, UV0 répétées et UV1 de cellule 8 × 8. `ForceNormale=1,48`, `Usure=0,45`, `Terre=0,32`, `Cavite=0,64`. Patine R/G/B donne AO/rugosité/métal. L’occlusion module aussi la couleur. Métal 0,23–0,55 et matières mates 0,58–0,96 en rugosité avant salissure. Le veinage et les joints suivent les UV des boucliers. Les normales et la rugosité servent à estimer les arêtes, sans carte de courbure. |
| M_FaienceCypres | `Livree` (0,04 / 0,40 / 0,48 avant remplacement par joueur). `ReliefToiture=0,9`, `ProfondeurJoints=0,63`. Tuiles, chaume, joints et cavité calculés en cm depuis le pivot. Le détail décroît avec les dérivées écran. |
| M_Herbe | Aucun paramètre exposé. Opaque double face, normale vers le haut et variation par instance entre (0,085 / 0,139 / 0,032) et (0,38 / 0,32 / 0,102). Rugosité 0,91. Dégradé UV de 0,51 à 1,18. |

## Mesures et contrôle

Win64 Development hors écran, Ryzen 7 3700X, RTX 2070 Super, 1 600 × 900, VSync désactivée. Une prise par cas, 120 images d’échauffement puis 240 mesurées. Chaque cellule donne **proche / large**. Les réglages du joueur mélangent GI 1, ombres 2, AA et feuillage 3.

| Profil | i/s moyennes | GPU médian (ms) | Image p95 (ms) | Mémoire GPU locale (Mo) |
|---|---:|---:|---:|---:|
| Avant, 100 % | 81,2 / 102,2 | 11,74 / 9,23 | 13,67 / 10,58 | 2298 / 2301 |
| Joueur, défaut 77 % | 93,2 / 117,8 | 10,05 / 7,86 | 11,62 / 9,24 | 2597 / 2592 |
| Joueur, 100 % forcé | 81,7 / 96,0 | 11,74 / 9,83 | 13,13 / 11,10 | 2616 / 2619 |
| Moyen | 117,8 / 146,4 | 7,85 / 5,78 | 9,09 / 7,58 | 2334 / 2339 |
| Élevé | 94,2 / 118,3 | 9,86 / 7,65 | 11,38 / 9,40 | 2662 / 2693 |
| Épique | 72,2 / 87,9 | 13,35 / 10,61 | 14,65 / 12,04 | 3285 / 3281 |

Variation GPU par rapport à l’ancien rendu, en ms, -1,69 / -1,37 avec la résolution par défaut et 0,00 / +0,60 à résolution identique. À 77 %, TSR passe de 3,02 / 2,76 à 2,13 / 2,13 ms et ShadowDepths de 3,71 / 1,95 à 3,29 / 1,35 ms. Le coût de Basepass, qui inclut la prairie et les matériaux, est de 0,80 / 0,72 ms à 100 % contre 0,95 / 0,94 auparavant. Le tampon de visibilité Nanite coûte 0,39 / 0,36 ms. La passe de sondes Lumen passe de 0,89 / 0,82 à 1,89 / 1,88 ms entre Élevé et Épique. Ces temps de passes se recouvrent. Aucun coût isolé par paramètre n’en est déduit.

En vue large, DXR à la demande donne 99,7 i/s et 8,18 ms GPU. L’activation des commandes a pris 2,03 s. La passe RayTracingScene est visible. Garder le logiciel en partie et basculer avant la bataille.

Le raccourci Bureau a lancé U41Nanite douze fois. Les deux captures de diagnostic montrent 172 / 65 pages VSM demandées sur 2 048 et une résolution interne de 1 232 × 693. Le chiffre instantané de FPS en mode benchmark à pas fixe est inexploitable. Les débits du tableau viennent des CSV sans pas fixe, validés avec l’en-tête final.

Compilation Win64 réussie, cuisson finale sans erreur ni avertissement, 129 empreintes conformes et sept fichiers protégés inchangés. Aucun avertissement de matériau ni ressource manquante détectés dans les 23 journaux de jeu contrôlés. Les essais de combat, siège, accueil, salon, audio et navigation sur les deux cartes pilotes ont réussi. Hors cuisson, le compilateur signale des conversions C4305, Fab et PerfToolset émettent des avertissements et les autotests de démarrage de l’éditeur consignent 18 échecs de condition déjà présents avant l’import. Les premiers essais d’import ont nécessité une relance avec l’éditeur hors écran.

Contrôler en mouvement les transitions de LOD et de prairie, le scintillement des toitures, les ombres des bottes et quelques grands brins sombres du décor initial. Les scènes témoins sont fixes. Les batailles massives et le multijoueur restent à tester.

Dans une console PowerShell à la racine du dépôt, lancer une ligne à la fois. La première vue place trois soldats devant le centre. La seconde ajoute un cavalier en vue RTS.

```powershell
$jeu = './Builds/U41Nanite/Windows/RoyaumesDuSeuil.exe'
& $jeu -EssaiRTS -Peuple=0 -SansHUD -Units46=1 -windowed -ResX=1600 -ResY=900 -NoVSync -NoSaveConfig
& $jeu -EssaiRTS -Peuple=0 -SansHUD -Units46=4 -windowed -ResX=1600 -ResY=900 -NoVSync -NoSaveConfig
```

Dans la console UE Development, activer séparément `stat fps`, `stat unit`, `stat gpu`, puis `r.Shadow.Virtual.Stats basic`. Surveiller les pages allouées, invalidées et tout débordement lors du dézoom. Fermer avec `r.Shadow.Virtual.Stats 0` et `stat none`. Mesurer sans incrustation via `python -B Tools/qa_visual_benchmark.py --run apres`.

## Éditeur et retour arrière

Aucune réimportation à faire sur cette livraison. Le script contrôle 66 bâtiments et trois rochers Relief45, dont 18 activations Nanite supplémentaires, ainsi que trois LOD par squelette sur huit modèles. Les fichiers sources et le LOD 0 restent intacts. Pour auditer, retirer `-Appliquer47`. Après réimport de bâtiments par import30, utiliser `-Nanite47` à sa place. Les autres étapes isolées sont `-LOD47`, `-Prairie47` et `-Materiaux47 -Cypres3`.

```powershell
& 'D:/epic games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/RoyaumesDuSeuil.uproject" /Engine/Maps/Entry "-ExecutePythonScript=$PWD/Tools/visuel47.py" -Appliquer47 -Cypres3 -unattended -nosound -nop4 -NoSplash -RenderOffscreen -NoLiveCoding '-ini:Engine:[/Script/Engine.RendererSettings]:r.RayTracing=False,[/Script/Engine.RendererSettings]:r.SkinCache.CompileShaders=0'
```

Ces deux surcharges limitent les shaders pendant l’import uniquement. Après modification, laisser finir la reconstruction et relancer `./Escarmouche.ps1 -Exporter`. En jeu, `-SansPrairie47` et `-SansArchitecture47` permettent de comparer avec les brins et le rendu classique des bâtiments. Pour restaurer les anciens graphes, remplacer `-Appliquer47` par `-Materiaux47 -Classique47` en gardant `-Cypres3`. Pour tout annuler, inverser le commit de rendu et réexporter.

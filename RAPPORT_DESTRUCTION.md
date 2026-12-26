# Siège et destruction • Unreal 5.9 Win64

## Intégration

Le rendu de Frontiere.cpp appliquait une hauteur proportionnelle à la vie des murs, puis une seconde transformation les aplatissait jusqu’à 3,2 % de leur hauteur. Sur les bâtiments à planche, le maillage était masqué immédiatement et remplacé par cent blocs statiques. Les deux branches passent maintenant par le même changement d’état. L’échelle de construction et les transformations normales des modèles sont conservées.

Les impacts viennent de FEmpire::OnCombatHit, après Pas39 au même pas que SonsDuTour. La transition à zéro vient des PV réels du pion ou du rempart. La simulation peut s'arrêter à la défaite tandis que la scène poursuit l'effondrement. Les coups au contact et les tirs utilisent toujours Sons.cpp. Le son kalkan accompagne l'impact lourd et la rupture. Aucun fichier audio brut, réglage global, coût, carte ou profil de civilisation modifié.

## Fichiers

- Source/Seuil/Frontiere.cpp et Frontiere.h — liaison avec la caméra, le tir, les acteurs, les PV et le scénario -SiegeFX.
- Source/Seuil/Seuil.Build.cs — dépendance Niagara.
- Source/Seuil/SiegeFX.h — état visuel, fracture, projections, fumée, brasier et ruines.
- Tools/siegeFX.py — génération dans Unreal Editor avec rendu actif, depuis le LOD 1 des bâtiments déjà importés. Les originaux restent intacts.
- Content/Osmanli/Fracture43.bin — positions locales quantifiées par dixième de cm et regroupées en morceaux sur une grille 6 × 6 × 4 pour les 66 variantes. Le dossier Osmanli est déjà distribué hors pak.
- Content/SeuilU2/SiegeFX/NS_Eboulement.uasset — impulsion Niagara issue de SimpleExplosion. La nappe de poussière supplémentaire est dessinée par les voiles procéduraux.
- Content/SeuilU2/SiegeFX/M_Cendres.uasset — matériau translucide à bord irrégulier commun aux fumées, braises, poussières et traces.
- Tools/VerifierSiege.py et RAPPORT_DESTRUCTION.md — contrôle et compte rendu.

## Choix et limites

Les morceaux suivent une chute balistique sous 980 cm/s², avec rotation, impulsion radiale et rebond amorti. Le sol de référence est celui du bâtiment. Pas de résolution de contacts entre débris. En vue proche, la géométrie découpée reprend la forme du modèle, avec des teintes simplifiées. Les remparts et les modèles sans fracture utilisent des modules génériques. La collision de l'acteur et la contribution de sa racine à la navigation sont désactivées. Les effets ne créent aucun obstacle.

Un composant procédural réutilise deux sections, avec une réserve de quatre lumières locales sans ombres, 192 impacts actifs au maximum et des systèmes Niagara recyclés en AutoRelease. Le détail baisse avec le zoom et la distance. Jusqu'à sept foyers proches reçoivent le niveau détaillé par mise à jour. Les ruines persistent, le feu résiduel dure sept secondes et la fumée s'éteint en 22 secondes. Les brûlures sont des surfaces translucides au sol pendant 18 secondes, sensibles aux fortes pentes. Les fissures sont des traits géométriques approximés sur les façades. La simulation de combat reste inchangée.

## Combat

- Boulets et pierres suivent la parabole de vol du jeu et la traînée suit sa tangente. L'impact lourd confirmé projette des éclats, une onde et une brûlure.
- Les effets de bélier sont associés au rôle Belier, avec recul visuel, bois et impulsion de caméra à proximité. Les cavaliers soulèvent de la poussière et laissent de courtes traces. Les cibles des coups directs reculent visuellement sans changer de case.
- Les flèches sur un bâtiment ont une pointe en feu et restent visibles environ deux secondes. L'animation courte de 0,16 s démarre sur la notification du coup, le son part à la validation. Le sens vient du tireur ayant la même case d'impact au même tour. En cas de tirs simultanés sur une même case, la première orientation trouvée est retenue.
- Les effets de contact, les flèches et les performances d'un siège massif restent à vérifier séparément en jeu. Le test automatisé mesure la destruction d'une caserne et les captures, sans évaluer la qualité sonore.

## Reproduire

1. Depuis la racine du projet, lancer le binaire interne Win64 du paquet avec les arguments suivants. Le dossier Saved doit exister.

```powershell
$exe = "$pwd/Builds/U41Nanite/Windows/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe"
Start-Process -FilePath $exe -Wait -ArgumentList "-EssaiRTS -SiegeFX -Vallee=0 -benchmark -fps=30 -benchmarkseconds=14 -windowed -RenderOffscreen -unattended -ResX=1600 -ResY=900 -abslog=$pwd/Saved/TestSiege.log -PhotosFX=$pwd/Saved"
```

2. Exécuter `python Tools/VerifierSiege.py` puis vérifier les lignes SIEGE43 de Saved/TestSiege.log.
3. Ouvrir les quatre PNG de Saved dans l'ordre 75, 40, Collapse et Ruins. La caméra est fixe et le HUD masqué uniquement pour le scénario.

## Résultat exécuté

Win64 Development, binaire interne SHA-256 8FBB00B1665A72CEF6833E60439C6531BC9EC4C2C47697D04BB1FA72E2115560 dans Saved/SiegeExport. Compilation finale Saved/BuildSiege3.log `Result: Succeeded`. Cuisson Saved/CuissonSiege.log `Success - 0 error(s), 0 warning(s)`, export `BUILD SUCCESSFUL`. Après la première revue visuelle, seules les sources C++ ont changé. Le dernier binaire a été réinjecté dans ce paquet et relancé. Tools/validate.py a signalé 73 instances et quatre caméras valides.

La caserne d’âge III reçoit cinq boulets de test dans la file normale de simulation. Dégâts injectés par projectile de 100, 200, 420, 240 et 240. Les PV sont calculés par le jeu, sans modifier les règles. Le scénario isole les impacts de la décision de tir de l’IA. Le premier coup donne 1 100 PV et le quatrième 240 PV. Le journal Saved/TestSiege.log confirme les 66 variantes, le matériau, Niagara et une échelle Z constante à 1,1200.

| Capture 1600 × 900 | PV | Voiles de fumée et poussière demandés | Fragments | Observation |
|---|---:|---:|---:|---|
| Saved/Siege_75.png | 900 | 18 | 0 | premières flammes au toit et fissures |
| Saved/Siege_40.png | 480 | 54 | 0 | fumée noire, foyers multiples |
| Saved/Siege_Collapse.png | 0 | 70 | 313 | 99 morceaux du modèle, 214 éléments de gravats, une émission Niagara |
| Saved/Siege_Ruins.png | 0 | 28 | 214 | ruines et fumée à 4,3 secondes |

Le premier passage montrait des flammes cachées et trop de blocs cubiques. Les foyers ont été relevés, les pierres retaillées et la poussière étendue. Les quatre captures du deuxième passage ont été contrôlées visuellement. Le journal passe de collision=1 nav=1 cache=0 à collision=0 nav=0 cache=1. Ce contrôle porte sur l’acteur et son composant racine. Il ne mesure pas un trajet d’unité à travers le site.

Aucun avertissement ou erreur LogMaterial en génération finale, cuisson et exécution. Les entrées « Missing cached shadermap » sont de niveau Display et indiquent la compilation. Avertissement hors matériau au lancement, LogToolsetRegistry signale « Unable to register Toolset PerfToolset.CsvProfilerToolset: invalid tool list ». Aucune valeur de FPS en charge n’est déduite du pas fixe.

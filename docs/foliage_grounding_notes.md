# Végétation et contacts au sol · Unreal 5.9

## Décision et état du lot

Outils prêts à intégrer sous `Tools/FoliageGrounding`. Aucun changement de carte, de configuration ni de conversion Nanite. Pas d’activation automatique. Cette proposition complète le lot parallèle `FPrairie47` observé pendant le travail. Ne pas ajouter de deuxième couche de touffes. La carte est créée en C++ par FPaysage. Le mode Peinture de feuillage sur un Landscape ne suffira donc pas pour les cartes générées en partie.

Une case fait 300 cm. Avec Zoom = 3850 et une pente caméra de 0,78, le centre se trouve à environ 4 882 cm de l’œil sur terrain plat. Une coupure à 4 300 cm retire l’herbe au centre dès l’ouverture. C’est la raison du premier seuil à 5 000 cm.

## Presets de départ

| Niveau | Candidats par case de 9 m² | grass.DensityScale lu | Instances moyennes par m² en prairie | Début / fin en cm | Empreintes simultanées max. |
|---|---:|---:|---:|---:|---:|
| Medium | 3 | 0,45 | 0,098 | 5 000 / 7 100 | 24 |
| High | 6 | 0,75 | 0,328 | 6 100 / 9 000 | 48 |
| Epic | 9 | 1 | 0,655 | 7 800 / 11 200 | 96 |

Estimation pour une couverture de 0,5, une probabilité de 0,655 et un sol libre plat. Une instance représente un bouquet, pas un brin. Les lisières saturent à une probabilité de 1. Les pilotes Relief45 conservent le coefficient 0,52 du lot parallèle. Low coupe les instances. Le budget des empreintes est une limite proposée pour le futur pool, pas une mesure GPU. Ne pas multiplier une seconde fois par le facteur global de densité HISM. Laisser Enable Density Scaling désactivé sur ce lot.

## Étapes d’intégration

1. Dans le navigateur de contenu vérifier `/Game/SeuilU2/Prairie47/SM_Touffe` créé par le lot parallèle. Pivot au sol, largeur cible 55 à 90 cm, hauteur 15 à 35 cm. Préférer des bouquets de brins courbes, de largeurs et de longueurs variées, avec base assombrie. Retirer la collision et contrôler les normales en lumière rasante. Vérifier la disponibilité en version cuite. Faute de mesh, garder le chemin existant.
2. Inclure `../../Tools/FoliageGrounding/HismAdapter.h` en tête de Paysage.cpp hors de tout espace de noms. Lire une seule fois `const auto BudgetHerbe = SeuilGrass::SelectBudget(Scalability::GetQualityLevels().FoliageQuality);` après la préparation de Prairie. Utiliser uniquement sur le chemin où Prairie.Motte existe et où Pilote.Surface est disponible. Ne pas activer en siège tant que la compatibilité n’a pas été vérifiée.
3. Dans la boucle de cases libres, non urbaines et hors monuments, après calcul de Lisiere, appeler le code ci-dessous **une fois par case**. Dans cette variante remplacer l’appel interne à Prairie.Semer, garder les tirages historiques des pierres et fleurs et la suppression des triangles de Touffes. Conserver les haies de Relief44::Lisieres et les fleurs de Prairie30. Diminuer uniquement leurs grandes lames triangulaires en cas de cumul visible.

```cpp
if (Prairie.Motte && !Monuments[Index(X,Y)]) {
    SeuilGrass::FeedCell(Prairie, Pilote, BudgetHerbe, X, Y, Lisiere, V2,
        [&](const FVector2D& Q) { return TraceSentier(Q, Aspect); });
}
```

Compléter ce callback par le maximum entre la trace du sentier et les masques d’exclusion locaux des routes, bases et ressources, dans la plage 0 à 1. Pour les nouvelles fondations après le départ, recalculer seulement les lots concernés à la fin de la pose. Ne jamais reconstruire la carte à chaque passage d’un villageois. Le filtre actuel coupe à 0,30, à 14 cm au-dessus de l’eau et sur les pentes au-delà d’environ 24°. La racine descend de 2,5 cm. La rotation couvre 360°, la largeur varie de 0,72 à 1,24 et la hauteur varie indépendamment. La graine 4701 conserve les premières positions à chaque changement de qualité.

4. Garder l’unique appel Prairie.Installer(Support). Dans Installer, passer BudgetHerbe en argument et utiliser `SeuilGrass::ApplyFade(*Lot, BudgetHerbe)` à la place du calcul à 75 % de Distance pour obtenir les débuts de fondu du tableau. La version parallèle observée utilise déjà les trois distances finales, avec des débuts de fondu différents. Pas de collision, d’ombres portées, d’influence sur la navigation ou les champs de distance pour les petites herbes.
5. Dans une copie locale du matériau de touffe, cocher Used with Instanced Static Meshes. Pour un matériau Masked, brancher PerInstanceFadeAmount dans DitherTemporalAA puis multiplier ce résultat par la découpe alpha existante dans Opacity Mask. Tester avec le mode d’anticrénelage réel. Sans temporel, préférer un seuil de bruit stable par instance. Un matériau opaque ignorant le fondu coupe brutalement à la distance finale. Vérifier que le mesh utilise bien le chemin HISM classique avant de compter sur ce fondu.
6. Sur le terrain garder une texture de fond visible en permanence. Partager le bruit de couverture de FeedCell, par exemple via les couleurs de sommets lors de la génération. Dans le matériau du sol, calculer `t = smoothstep(debut, fin, distance(CameraPositionWS, AbsoluteWorldPosition))` sur les mêmes distances. Moduler la couleur vers la moyenne locale de l’herbe avec un poids de `0.16 * t * couverture * (1 - usure)`. Ne pas assombrir la route ou la pierre. Conserver le détail fin filtré par mipmaps. Tester aussi la vue de bataille oblique.

## Masques de contact

Dans une copie de travail, créer un matériau Deferred Decal, mode Translucent, DBuffer Color uniquement si disponible. Sinon réutiliser les masques dans le matériau du terrain. Éviter de changer la configuration globale. Copier le corps de Contact.hlsl dans un nœud Custom de sortie Float3. Entrées sensibles à la casse.

| Entrée | Valeur |
|---|---|
| UV | coordonnées float2 de 0 à 1, axe Y dans le sens de marche |
| HalfSizeCm | demi-emprise XY réelle du bâtiment en cm, hors marge, float2 |
| Noise01 | bruit gris filtré 0 à 1, 0,5 pour un test neutre |
| UpDot | produit scalaire normale du terrain et verticale, ou 1 après filtrage de pente côté terrain |
| Life01 | 1 pour un masque fixe, 1 vers 0 en fin de vie |

Utiliser une instance du matériau par usage. Le canal choisi pilote Opacity avec un coefficient borné. Prélever la couleur locale du biome pour la teinte. Ne pas lire SceneColor depuis un decal.

- **R, bottes.** Projection de 22 × 38 cm, profondeur totale 12 cm, opacité 0,13 en poussière ou 0,20 en boue. Émettre au contact du pied en mouvement après 55 cm parcourus, jamais par image. Fondre entre 0,45 et 1,4 s, recycler le plus ancien élément au plafond du preset. Ne rien émettre au-delà du début du fondu de l’herbe.
- **G, passage.** Bande de 140 à 240 cm de large. Multiplier par 0,22. Pour les routes fixes préférer le poids TraceSentier dans le sol. Pour une route dynamique accumuler les passages dans un masque basse résolution borné, avec décroissance, au lieu de superposer des centaines de projections.
- **B, fondations.** Utiliser les dimensions de l’emprise orientée, ajouter 48 cm de chaque côté à la projection. Le masque suit son périmètre sur environ 41 cm. Opacité de 0,24 sous le bâtiment et de 0,17 sous les palissades. Une seule bande par tronçon rectiligne. Libérer le masque au retrait des ruines.

Orienter l’axe de projection vers le bas. Limiter les récepteurs au sol, contrôler les pieds et les murs pour éviter les projections verticales. Sur une plateforme sans normale de réception disponible dans le decal, filtrer la pente en amont et fournir UpDot = 1. Les matériaux et le pool de projection restent à créer dans le lot d’intégration.

## Vérification et risques

- **Overdraw.** Inspecter Shader Complexity, Quad Overdraw, stat GPU et ProfileGPU au ras des lisières et en vue normale. Réduire les surfaces transparentes inutiles, les cartes croisées et les decals superposés avant d’augmenter la densité. Comparer les coûts BasePass et DBuffer entre High et Epic.
- **Cache VSM.** Garder les petites touffes sans ombre et sans WPO animé. Ne pas déplacer le composant de toute la carte. Pour les buissons porteurs d’ombre, borner la déformation et observer les pages invalidées en mode Virtual Shadow Map, caméra fixe puis mobile. Ne jamais forcer un cache statique sur une vraie déformation.
- **Budget CPU et mémoire.** Mesurer le temps de construction du HISM, le pic de transforms et les instances visibles sur 224 × 168 et 320 × 240. Les distances seules ne limitent pas la mémoire des lots. Si nécessaire réduire les candidats Epic ou préparer les secteurs à proximité de la caméra avant d’étendre la couverture.
- **Comparaison.** Même carte, graine et caméra avec et sans -SansPrairie47. Relever les temps CPU/GPU pour 1 350, 3 850, 6 000, 9 000, 12 000 et 34 500 cm de zoom. Faire un travelling lent sur une porte, une route, un gué et un bois. Vérifier l’absence de saut de couleur, de taches sur les unités et de petits triangles isolés. Aucune mesure FPS ni validation visuelle revendiquée ici.

## Contrôles isolés

TestScatter.cpp lit les quatre CSV locaux de 112 × 84, avec hauteur bilinéaire, couverture de 0,5 et sans correction de sentier ni facteur de qualité global. Les cas synthétiques séparés couvrent eau, pente et chemin. Les valeurs sont des comptages avant le filtrage de Prairie47, pas des instances mesurées en partie.

| Carte | Medium | High | Epic |
|---|---:|---:|---:|
| Athènes | 8 872 | 17 815 | 26 652 |
| Istanbul | 7 450 | 14 909 | 22 342 |
| Paris | 11 666 | 23 266 | 34 905 |
| Rome | 8 784 | 17 576 | 26 234 |

Dans un terminal développeur Visual Studio x64 à la racine du projet, en utilisant le dossier Saved existant, lancer les commandes suivantes.

```powershell
cl.exe /nologo /EHsc /std:c++20 /W4 /WX /utf-8 Tools/FoliageGrounding/TestScatter.cpp /FoSaved/TestGrass.obj /FeSaved/TestGrass.exe
$cartes = (Get-ChildItem Content/Vallees/Libre*.csv).FullName
& ./Saved/TestGrass.exe @cartes
dxc.exe -WX -T ps_6_0 -E main Tools/FoliageGrounding/TestContact.hlsl -Fo Saved/TestContact.dxil
```

Le test DXC compile le corps du masque avec des entrées représentatives. La compilation du graphe de matériau et le rendu réel dans l’Éditeur sont des vérifications distinctes.

TestAdapter.cpp a passé la vérification MSVC /Zs avec les en-têtes Unreal 5.9 et les définitions du module Seuil Win64 Development, sur une structure de test exposant Motte, Densite et Plants. Cette vérification ne lie pas l’exécutable du jeu. Avant intégration, vérifier que le contrat de FPrairie47 est toujours identique et que Pilote.Surface est valide pendant toute la boucle. Le dossier Tools n’est pas compilé automatiquement par UnrealBuildTool.

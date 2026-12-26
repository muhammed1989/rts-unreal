# Campagne de 1453 · berges et halage

## Branchement et limites

Ces outils ne changent ni le terrain jouable ni les collisions. Le fichier Coast.h consomme les points fournis par la mission, sans recopier la spline. Le jeu doit appeler les filtres à la création du décor. Le branchement de campagne se fait dans Paysage.cpp et Cote1453.inl. Un résultat de test hors moteur ne garantit ni l’activation ni le temps GPU en partie.

1. Inclure CoastFeed.h en dehors des espaces de noms. Créer un masque par carte de campagne après constitution des Ilots et de Theodose, avant la dispersion des pierres et des touffes. Passer la polyligne complète ordonnée en **XY monde cm**, y compris ses deux extrémités. Chaque point expose X et Y. Dans ff875e0, Plan50.Axe est déjà en cm (Halage50.cpp construit Q * Pas). Ne pas multiplier une seconde fois. Si une autre spline est en cases locales, ajouter (52,21) puis multiplier par 300 une seule fois. L’axe Y pointe au sud. Une liste vide ou réduite à un point renvoie false. Dans ce cas différer la dispersion côtière et signaler le tracé manquant.
2. En grille 500 × 375, Structures lit directement les cases globales de FPaysage. Les lots Quai et Ponton sont des rectangles. Courtine, Bastion et Seuil ainsi que les cellules Theodose couvrent le pied des remparts. Ajouter les éventuels ouvrages hors Ilots via Plot ou Segment avec leur véritable emprise. Le masque indexe ces obstacles par secteurs de 12 m. Reconstruire le masque sur changement de carte, pas à chaque image.
3. Garder la végétation existante en escarmouche. Pour la campagne, Prairie47::Preparer exclut Siege dans la version examinée. Le filtre doit donc aussi intervenir avant les émissions de Brins48, Prairie30, Touffes et Glacis et avant Bloc pour les pierres libres. La décoration cérémonielle, les fortifications, les mines, les rochers structurels de falaise et la navigation restent inchangés. Pour un HISM campagne, utiliser BankCell au lieu de FeedCell ou Semer sur les mêmes cases. L’outil ne crée aucun composant.
4. Filtrer les **candidats finaux** après décalage. Utiliser comme rayon le disque englobant le mesh projeté au sol après échelle, vent compris. Ne pas interrompre le flux aléatoire du jeu. Comparer les poids à un tirage stable indépendant strictement inférieur au poids, pour rejeter les valeurs nulles.

```cpp
namespace Cote = SeuilGrass::Coast;
Cote::Mask zones(Largeur, Profondeur);
zones.Structures(*this, Largeur);
const bool ready = zones.HaulRoute(Plan50.Axe, FPlan50::Rayon);
// Si ready est faux, différer le lot.
const auto m = zones.At({xCm,yCm}, rayonCm, zSolCm-NiveauEau, usure01);
const bool garderRoche = ready && tirage01 < m.stone;
const bool garderHerbe = ready && tirage01 < m.grass;
```

BankCell accepte le masque, Campaign(tier), X, Y, lisière, couverture 0–1, rayon maximal, cote de l’eau, puis trois callbacks. Les deux premiers reçoivent XY monde et renvoient respectivement Z en cm et usure 0–1. Le dernier reçoit un SeuilGrass::Sample à ajouter au lot. Réserver cette passe aux cases terrestres libres, hors monuments. Les graines sont indépendantes de la simulation. Pour un niveau Low, omettre la passe. Ne pas appliquer une seconde réduction de densité globale.

## Exclusions et raccords

| Zone | Emprise de référence | Marge herbe | Marge pierres | Reprise progressive |
|---|---|---:|---:|---:|
| Halage | 900 cm de chaque côté de l’axe | 180 cm | 240 cm | 125 cm |
| Quai et ponton | rectangle réel des cases | 45 cm | 90 cm | 80 cm |
| Pied des murailles | emprise au sol | 55 cm | 105 cm | 95 cm |
| Débarquement | disque de 1 020 cm à chaque extrémité | 80 cm | 145 cm | 145 cm |

Les marges s’ajoutent au rayon de l’objet. La limite la plus contraignante gagne dans les courbes et aux intersections. La bande libre de végétation couvre au moins 1 080 cm de chaque côté. Le couloir reste dégagé à tous les niveaux de détail.

Au-dessus de la cote locale de l’eau, les petites pierres réapparaissent entre 2 et 21 cm et l’herbe entre 14 et 74 cm. Le poids damp passe de 1 à 0 sur 85 cm verticaux. Le sentier élimine progressivement herbe et pierres entre 0,04 et 0,30 d’usure. Pour le sol, échantillonner At avec un rayon nul et utiliser track comme mélange terre tassée, damp comme humidité. Limiter la couche de terre à la partie émergée avec smoothstep(0,18,WaterCm). Au dézoom conserver cette texture filtrée par mipmaps. Hormis le masque de terre, ne pas superposer une seconde bande sombre aux rails.

## Contacts de campagne

Dans un matériau Deferred Decal, mettre le corps de CoastContact.hlsl dans un nœud Custom Float3. Garder Contact.hlsl pour les contacts génériques. Les entrées UV et SizeCm ont deux composantes. Les autres sont scalaires. SizeCm représente les dimensions **entières** dans le plan, Y suivant le halage. AlongCm est l’abscisse curviligne en cm au début du tronçon. Noise01 vaut 0,5 au neutre. UpDot vient de la pente du terrain, WaterCm vaut Z sol moins Z eau, Life01 décroît de 1 à 0 en fin de vie. Utiliser PitchCm = 78, Split01 = 1 pour le bœuf, 0 pour le cheval. Le shader est autonome, sans lecture de SceneColor. Projeter seulement sur la terre, exclure eau, coques, personnages et murs. Le filtre de pente et la profondeur réduite complètent la sélection des récepteurs.

| Preset C++ | Canal | Largeur × longueur × profondeur en cm | Opacité max. | Durée | Pas |
|---|---|---|---:|---|---:|
| Rails | R | 660 × 780 × 24 | 0,29 | fixe | rondin tous les 78 cm |
| Hoof | G | 23 × 31 × 10 | 0,23 | 3,8 s | 88 cm |
| Ox | G | 31 × 37 × 12 | 0,29 | 5,2 s | 110 cm |
| Beach | B | 850 × 1 100 × 30 | 0,25 | fixe | une par extrémité |

Affecter le canal choisi multiplié par l’opacité à Opacity. Choisir la couleur du limon local pour le sillon, un brun plus froid sur sol humide. Les deux traces longitudinales et l’empreinte transversale des rondins se calculent avec l’abscisse continue. Les rondins de Piste50.inl mesurent 592 cm avec un pas de 78 cm. Les deux rails sont à ±165 cm. Utiliser Plan50.Abscisses (longueur 3D, pente comprise) et conserver la phase depuis S = 0 même sur les portions immergées. Dans les virages, préférer un ruban de terrain continu ou une cuisson dans un masque local plutôt que des rectangles se chevauchant. Pour les sabots, émettre sur appui au sol, après la distance et l’intervalle minimaux, avec une seule réserve circulaire partagée. Recycler les plus anciennes traces. Fondre sur le dernier tiers de vie. La gestion du pool appartient au consommateur des presets.

## Budgets et risques

| Niveau | Candidats / 9 m² × densité | Herbe, début → fin | Petits rochers | Sabots | Max. actifs / intervalle par animal |
|---|---|---|---|---|---|
| Medium | 3 × 0,45 | 50 → 71 m | 68 → 104 m | 29 → 47 m | 12 / 0,32 s |
| High | 5 × 0,72 | 61 → 90 m | 85 → 132 m | 40 → 60 m | 28 / 0,23 s |
| Epic | 7 × 0,92 | 78 → 112 m | 105 → 160 m | 53 → 73 m | 48 / 0,16 s |

Appliquer les distances en cm des presets Campaign aux groupes correspondants. Pour les touffes HISM, exploiter PerInstanceFadeAmount avec découpe progressive. Pour Brins48 sans HISM, faire porter le fondu par le matériau ou par secteur. Pour les contacts mobiles, multiplier Life01 par le fondu de distance. Ne jamais couper les rondins de mission ou masquer la voie navigable avec le budget des débris.

- **VSM sur les rives.** Désactiver les ombres des petites touffes et l’animation de vent lointaine. Éviter de déplacer un composant couvrant toute la côte. Les bœufs, coques et attelages mobiles au pied de la tour peuvent invalider des pages de mur. Borner leurs volumes et séparer les ombres dynamiques des lots fixes. Les decals de contact ne nécessitent aucune lumière supplémentaire.
- **Incendies en ville.** Les lumières de feu mobiles avec ombres et les grands volumes animés peuvent multiplier les invalidations. Préférer des lumières locales sans ombres pour les flammes secondaires. Vérifier les pages VSM invalidées depuis Galata, d’abord caméra fixe puis en travelling. Ne jamais figer artificiellement les ombres des attelages.
- **Overdraw.** L’eau translucide, les fumées superposées, les feuillages masqués et les impacts à terre peuvent couvrir les mêmes pixels en vue rasante. Limiter les projections aux récepteurs secs, cuire les deux débarcadères et le ruban, réduire d’abord les particules de fumée éloignées et les traces secondaires. Contrôler Shader Complexity, Quad Overdraw, Translucency, DBuffer et ShadowDepths dans ProfileGPU. Comparer mêmes caméra et incendies avec et sans marques. Mesurer les temps CPU et GPU avant toute promesse de FPS.

## Vérification

Depuis un terminal développeur Visual Studio x64 à la racine du dépôt, avec DXC du SDK Windows disponible et Saved existant.

```powershell
cl.exe /nologo /EHsc /std:c++20 /W4 /WX /utf-8 Tools/FoliageGrounding/TestCoast.cpp /FoSaved/TestCoast.obj /FeSaved/TestCoast.exe
& ./Saved/TestCoast.exe
dxc.exe -WX -T ps_6_0 -E main Tools/FoliageGrounding/TestCoastContact.hlsl -Fo Saved/TestCoastContact.dxil
```

Le test reconstruit uniquement pour contrôle les 9 points locaux communiqués par l’agent carte, en Catmull-Rom uniforme à 24 subdivisions par segment. Contrôles sur 64 points des deux extrémités, 576 positions, 63 quais et pontons et 96 lots de murs du CSV campagne après filtrage de l’ouverture ouest. La cellule Theodose supplémentaire est synthétique. Le test vérifie les limites, le franchissement des secteurs par les grands rayons, la monotonie et l’alignement des rondins. Une grille synthétique de 19 × 11 cases avec eau à +80 cm donne 82, 216 et 396 touffes acceptées selon le niveau. Ce ne sont pas des nombres mesurés dans le jeu.

Contrôle visuel à réaliser après branchement avec -EssaiRTS -Campagne -Galata -SansHUD puis -VueHalage50 à la place de -Galata. Contrôler les deux bouts du trajet, les virages, les pieds de murs et le bord des quais avec ou sans fumées. Vérifier séparément la progression de la mission avec -TestHalage50. Les tests isolés ne lancent ni l’Éditeur ni le jeu.

## Exports de campagne

Dans Saved, contrôler les deux exports avec python Tools/FoliageGrounding/TestR16.py Saved/Constantinople_1009.r16 Saved/Constantinople_2017.r16. Les largeurs correspondent au couloir garanti à partir de x 89 au nord et de x 85 dans la confluence. Elles excluent la Corne d’Or.

Pour préparer les couches Landscape, passer ces mêmes chemins à python Tools/FoliageGrounding/Masques1453.py (NumPy). Les fichiers _Pente.r8 et _Cote.r8 remplacent leurs précédentes sorties à côté de chaque export. La pente passe de 0 à 255 entre 18° et 30° avec un milieu à 24°. La côte décroît sur 12 m par distance approchée à huit directions, en tenant compte des deux pas physiques. Les valeurs sous-marines sont nulles. Ces masques de préparation ne remplacent pas les calculs du matériau en jeu.

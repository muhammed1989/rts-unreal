# Unités 46 — Les Royaumes du Seuil

## Portée

Branche `ottomans-batiments`, Unreal 5.9 Win64 Development. Remplacement dans la partie jouable. Aucun changement de simulation, de OnCombatHit, de Sons.cpp, des cartes, du mixage, de l’éclairage ou des modèles maîtres. Les PNG de contrôle viennent du moteur. La pose et le cadrage de revue sont réservés à -EssaiRTS.

## Ressources effectivement liées

Chaque nom X désigne `/Game/SeuilU2/Units46/X/SkeletalMeshes/X.X`. Les fichiers X_Skeleton et X_PhysicsAsset associés sont importés avec chaque GLB. Les composants visuels ont la collision et la navigation désactivées.

| X | Source du maillage | Os | Triangles source | Emploi |
|---|---|---:|---:|---|
| Orta | OT35_A4 | 20 | 33 022 | Garde ottoman, sabre et bouclier |
| Fusilier | OT51_A4 | 20 | 39 242 | Fusiliers |
| Garde | FR08_A4 | 20 | 28 590 | Autres gardes |
| Paysan | OT01_A4 | 20 | 25 410 | Villageois avec faucille |
| Maraichere | OT02_A4 | 20 | 28 770 | Villageoise avec panier |
| Sipahi | OT4_Selle + OT27_A4 | 38 | 59 886 | Cavalerie |
| Chevalier | FR4_Caparacon + FR40_A4 | 38 | 58 342 | Styles 1 et 2 ou rang monté ≥ 2 |
| Brebis | Quaternius, Low Poly Animated Farm Animal Pack, Sheep.blend, CC0 | 19 | 40 448 | Mouton vivant |

Les GLB statiques d’origine viennent de DirectionArtistique/Matieres/Modeles. Tools/Peaux46.py adapte des copies et conserve les silhouettes existantes. Pour la brebis, Blender subdivise la peau originale et ajoute du relief à la laine. Les fichiers d’échange sont dans SourceArt/Units46. Tools/importUnits46.py importe les GLB et crée M_Peaux dans /Game/SeuilU2/Units46. Couleur, Relief et Patine fournissent couleur, normales, occlusion, rugosité et métal. Les cartes proviennent de l’atelier existant. Substance 3D Painter indisponible sur ce poste. Le masque de livrée utilise l’alpha de sommet sur une partie des boucliers et des harnachements. Les teintes de costume d’origine restent visibles.

## Animation et limites

Frontiere.cpp/h branche Units46.h et Laine.h. Même facteur 1,12 pour hommes et cavaliers. Retargeting en C++ par pose de référence avec FSilhouette et UPoseableMeshComponent. Marche, gestes de travail, attaque, flexion du torse, cycle des quatre membres, crinière et queue, chute visuelle en fin de vie. Les repères weapon et shield sont des os enfants des mains. Le fusil suit le thorax pour les deux prises. Il ne s’agit pas de sockets éditables dédiés ni d’un AnimBlueprint avec clips de capture de mouvement.

Les poids sont approximatifs. Les doigts, le contact des pieds et la tenue des armes en mouvement demandent encore une passe manuelle. Visages et laine restent stylisés. Les unités partagent ces huit apparences, y compris les tireurs sans fusil qui n’ont pas encore leur arc dédié. Les tenues ne déclinent pas les âges. Les passants, portraits de commande, accessoires de récolte et carcasses restent ceux du jeu. Aucun squelette d’engin approprié trouvé dans les ressources accessibles. Catapultes, béliers et canons gardent leurs visuels précédents. Aucun nouveau substitut en primitives. Pas de validation à grande échelle du coût des nouveaux squelettes.

## Vérifications réalisées

- Saved/BuildUnits46.log porte Result: Succeeded. Saved/CuissonUnits46.log porte BUILD SUCCESSFUL. Dans le paquet de contrôle Saved/Units46Export, le nouvel exécutable a remplacé celui de la cuisson initiale. python Tools/validate.py a donné OK 73 instances 4 cameras.
- Six lancements séquentiels à 1600 × 900 ont donné RTS_TEST 1. Dans les journaux de partie, les huit noms UNIT46 ont un matériau MID_M_Peaux. Aucun avertissement LogMaterial ni référence de maillage ou matériau None relevé.
- Options communes `-EssaiRTS -Peuple=0 -SansHUD -benchmark -fps=30 -benchmarkseconds=3.5 -windowed -RenderOffscreen -unattended -ResX=1600 -ResY=900`, avec `-PhotoRTS=<chemin absolu du PNG>` et `-abslog=<chemin absolu du journal>`.
- `-Units46=1` Saved/Units_Infantry_Close.png, 2 Saved/Units_Cavalry_Close.png, 3 Saved/Units_Villagers_Sheep.png, 4 Saved/Units_RTS.png. Comparaison en pose avec simulation en pause. Ruban réduit après le premier essai.
- `-Units46=5` Saved/Units_Galop.png. Cycle forcé. Coordonnée Y du sabot avant en cm à 45, 65 et 85 images respectivement 83,00 / 11,78 / 102,78. Position de la base de la mèche constante dans ce test en pause. Il ne valide pas toute la dynamique de la queue.
- `-Galop20` Saved/Units_Course.png. Ordre de déplacement réel sur 14 cases puis vue de suivi. Le cavalier quitte le centre. La visée, la charge sur cible, la mort et la récolte à genoux ne sont pas validées visuellement par ces vues.

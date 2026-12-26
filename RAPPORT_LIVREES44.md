# Livrées, architecture et artillerie • Unreal 5.9

## Portée

Les huit vues transmises ont été consultées comme références d’échelle et de contraste. Aucune image n’est intégrée. Les modèles sources GLB locaux de DirectionArtistique/Architecture sont lus sans modification. Les portraits, la géométrie des personnages sous verrou, les règles, les cartes, l’audio et le mixage sont inchangés.

Le jeu charge actuellement trois profils dans Rules/Peuples.csv et cinq dans Osmanli/Nations37.csv. Cette intervention couvre ces huit peuples jouables. Le catalogue artistique beaucoup plus large ne constitue pas un ensemble de peuples jouables supplémentaires.

| Ordre | Peuple | Source du bâti | Variantes ajoutées |
|---|---|---|---:|
| 0 | Ottomans | Les 66 variantes historiques du moteur restent prioritaires | 0 |
| 1 | Français | FR | 30 |
| 2 | Germains | HR | 31 |
| 3 | Anglais | EN | 29 |
| 4 | Byzantins | BY | 29 |
| 5 | Mongols | MO, ger, pâture et redoute | 30 |
| 6 | Ayyoubides | AY | 29 |
| 7 | Vénitiens | Adaptation FR avec terre cuite et monument de guilde | 30 |

## Sources et fonctionnement

- Tools/Livrees44.py convertit les sommets, normales, couleurs, matériaux et indices des GLB en sept lots comprimés dans Content/Osmanli/Livrees44. Lancer `python Tools/Livrees44.py "chemin/DirectionArtistique"` avec NumPy pour les régénérer. Les fichiers .bin sont distribués en NonUFS avec le dossier Osmanli.
- Source/Seuil/Livrees44.h décompresse le modèle requis au changement d'âge, conserve l’emprise par type et applique le matériau partagé M_FaienceCypres. La façade GLB +Z et la verticale +Y deviennent +Y et +Z dans Unreal. En l’absence d’un âge exact, la variante la plus proche est choisie. En l’absence de lot, la représentation précédente est disponible.
- Source/Seuil/Frontiere.cpp appelle la présentation pendant l’escarmouche. Centres, maisons, casernes, marchés, forts, écuries, ports, monuments, bâtiments spéciaux français et germains et moulins sont associés à leur rôle. Les bâtiments spécifiques de Constantinople restent ceux de la campagne.
- Les villageois portent des coiffes et les combattants de mêlée des boucliers liés à la main. Les ornements changent par culture. La catapulte possède des roues à rayons, un contrepoids et un bras animé par la phase de tir. Le bélier ottoman qui partage le type interne Catapult a un toit et une poutre distincts. Les accessoires sont additionnels. Les cavaliers et les fusiliers gardent leurs modèles existants.

## Limites

L'habillage réutilise les silhouettes animées en place. La conversion reprend la palette de sommets et les matériaux du moteur, sans les cartes de texture PBR d'origine. Deux des monuments les plus denses dépassent 20 000 triangles dans la série, avec un maximum de 22 906. Les variantes de Venise empruntent la géométrie française. Leurs couleurs et leur monument diffèrent. Aucune modification du nombre de civilisations, des coûts, des portées ou des collisions.

## Vérifications

Le build Win64 Development est enregistré dans Saved/BuildLivrees.log. L’exécutable de contrôle a pour empreinte SHA-256 E967A1CC75E4029D93A74022FFE4A2051C9E1F88CABEE58B01A32DEBD295A459. Les sept fichiers sont ajoutés au répertoire Osmanli du paquet de contrôle sous Saved. Aucun déploiement parallèle dans Builds.

Chaque exécution emploie `-EssaiRTS -Livrees44 -Peuple=N -SansHUD -benchmark -fps=30 -benchmarkseconds=3.5 -windowed -RenderOffscreen -unattended -ResX=1440 -ResY=810` avec des chemins absolus pour -abslog et -PhotoRTS. N va de 0 à 7. Les fichiers sont Saved/Armees44_N.log et Saved/Armees44_N.png.

Le test de simulation existant est suivi d'une présentation mise en pause sur la carte 0 avec six acteurs de démonstration. La présence d'un bélier de présentation ne débloque pas son recrutement pour chaque peuple. Les images montrent l'échelle et les silhouettes à l'âge I, sans démontrer le mouvement du bras ni la production de chaque modèle à tous les âges. Les 208 entrées ont été décomprimées et contrôlées pour les bornes, tailles, âges et indices. Tools/validate.py valide 73 instances et quatre caméras.

Résultat de la dernière série, Result: Succeeded puis huit RTS_TEST 1 et huit sorties normales. Les huit captures ont été examinées. Aucun LogMaterial Warning dans ces huit journaux après suppression des matériaux des anciens supports invisibles. Le message LogToolsetRegistry relatif à CsvProfilerToolset reste présent.

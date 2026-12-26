# Campagne 1453 · Façades et hauteurs

## Rendu

Les trois surfaces statiques M_Port, M_Mahalle et M_Rade s’appliquent aux emplacements Ornement des huit modèles de maison et des blocs maritimes Bastion, Courtine et Seuil. M_Enceinte traite les sections procédurales de Théodose. Les toits, les graphes partagés, les fichiers de maillage, la logique de siège et les tracés restent inchangés.

Le verre est identifié par la bande 17 des palettes de quartier et de port. Un test de largeur distingue les fenêtres du parement de MaisonBleue, de couleur identique. Un gradient froid, l’occlusion de feuillure et des normales procédurales différencient la baie des bois mats. Les assises, le grain et la patine s’atténuent selon la taille de pixel. Les variations de couleur sont stables au pivot de chaque maison. Les ateliers spécialisés conservent leurs matériaux. La tour de Galata, distincte des tours du mur, dépend du lot de l’agent siège.

## Hauteurs depuis le pivot

| Élément | Hauteur visée | Mesure |
|---|---:|---|
| Avant-mur | 10,00 m | Sommet des merlons |
| Grand mur | 13,40 m | Sommet des merlons |
| Tours des deux enceintes | 18,00 et 21,20 m | Sommet des merlons |
| Courtine et seuil du port | 10,90 et 12,10 m | Borne supérieure locale |
| Bastion du port | 19,50 m | Pointe de couverture |

Seul le facteur Z de l’acteur change. Le pied reste au sol. Les dimensions XY et les coordonnées de simulation sont préservées. Les hauteurs ne tiennent pas compte des parties enterrées. Les pieds des gardes suivent le retrait vertical multiplié par l’échelle Z dans Frontiere.cpp.

## Vérification

La commande `-SansFacades54` désactive les nouveaux matériaux et `-SansHauteurs54` désactive les échelles verticales. Les deux options fonctionnent indépendamment. Les témoins utilisent la même caméra sous `-EssaiRTS -Campagne -Galata -SansHUD`. La comparaison ne requiert aucun changement de configuration globale.

Les 20 expressions passent le compilateur DirectX en SM 6.6 avec avertissements bloquants. Les quatre matériaux sont générés par `Tools/Facades54.py` via UnrealEditor-Cmd avec `-run=pythonscript -nullrhi -NoShaderCompile`. La compilation des matériaux pour le jeu intervient à la cuisson Windows.

Le paquet isolé Windows 404E25B9 de Saved/Facades54Export contient les quatre matériaux. La cuisson affiche zéro erreur et zéro avertissement. Les six prises de Saved/Facades54 se terminent avec le code 0 et sans LogMaterial Warning ou Error. Comparatif.html superpose les témoins et les vues avec traitement.

Sur la grille 500 × 375, les journaux confirment 120 maisons, 166 pièces maritimes et 105 sections terrestres aux hauteurs visées. La différence de traitement des fenêtres reste discrète à distance RTS. L’assise de plusieurs maisons de Galata dépasse du relief sur la première passe.

Le port, la brèche en deux temps, les six salves et le halage 12/12 passent. Le contrôle global RTS_TEST renvoie 0 sur les six prises, y compris les deux témoins sans les nouveaux matériaux ni les échelles. Les conditions journalisées de scénario, port et travail sont satisfaites. Le contrôle FEmpire::Tester reste à vérifier côté simulation. Ces vues à cadence imposée ne valident pas les 60 FPS. Aucune installation sur le Bureau.

## Contrôle après correction de CaseTest

Le binaire Win64 70571E18 remplace le témoin initial pour la validation. Campagne54-Galata.log confirme RTS_TEST 1 et HALAGE50 OK 12/12. Campagne54-Cale.log confirme RTS_TEST 1. Les captures mises à jour sont sous Saved. Le rendu de la colline inclut les soubassements du lot terrain.

Les mesures isolées sous Saved/Facades54/Profil7057 utilisent qa_visual_benchmark.py via controleSiege53.py. RTX 2070 SUPER, 1600 × 900, Élevé 77 %, VSync désactivée, VSM 2048 pages et Lumen logiciel. Chaque série conserve 240 images après 120 de chauffe. Proche et Large restent les témoins Units46. Seule Halage50 mesure la campagne, à 8/12 navires et chaîne fermée. Il s’agit d’une vue de référence fixe, sans combat massif en mouvement.

Toutes les durées sont en ms. Les colonnes de passes GPU indiquent le P95 individuel et ne se cumulent pas.

| Vue | Série | Médiane | P95 | GPU P95 | ShadowDepths | Lumen ScreenProbeGather | Lumen Reflections | Lumen SceneLighting | FPS moyens |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Proche | 1 | 11,212 | 13,307 | 12,304 | 4,684 | 1,305 | 0,207 | 0,211 | 88,980 |
| Proche | 2 | 10,410 | 11,168 | 9,971 | 3,301 | 0,898 | 0,205 | 0,212 | 95,950 |
| Proche | 3 | 10,963 | 12,361 | 11,410 | 4,038 | 1,211 | 0,210 | 0,214 | 90,340 |
| Large | 1 | 8,764 | 10,192 | 7,731 | 1,371 | 0,841 | 0,155 | 0,190 | 112,790 |
| Large | 2 | 9,166 | 11,235 | 9,518 | 1,898 | 1,290 | 0,158 | 0,199 | 106,410 |
| Large | 3 | 8,350 | 9,108 | 8,466 | 1,696 | 1,088 | 0,157 | 0,187 | 119,180 |
| Halage50 | 1 | 11,693 | 13,778 | 11,752 | 2,765 | 0,881 | 0,156 | 0,167 | 83,900 |
| Halage50 | 2 | 12,899 | 17,452 | 13,003 | 3,972 | 1,830 | 0,155 | 0,171 | 73,850 |
| Halage50 | 3 | 11,735 | 13,767 | 11,814 | 3,276 | 1,195 | 0,156 | 0,165 | 84,240 |

Les neuf processus se terminent normalement et les neuf journaux ne présentent aucun LogMaterial Warning ou Error. Huit P95 sur neuf respectent 16,67 ms. La deuxième série de halage dépasse le budget de 0,782 ms. Le fil de rendu monte à 17,528 ms au P95 contre 13,003 ms pour le GPU. Il faut profiler le fil de rendu et ses attentes avant d’attribuer ce dépassement à un matériau. Le contrôleur retourne donc 1 pour le budget. Sur les 720 images de halage cumulées, le P95 est de 15,876 ms et la moyenne de 80,36 FPS.

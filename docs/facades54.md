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

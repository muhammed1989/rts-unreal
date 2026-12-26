# Rapport de nuit — Agent 2, audio du combat U41

Mission confirmée par le producteur, audio uniquement. Les plans STRATEGIE_AOE4.md et PLANS_3D_LOCK.md étaient absents des emplacements consultés. Aucun changement de géométrie, de dégâts, d’IA, d’interface visuelle, de carte, de civilisation ou de mixage global.

## Résultat

| Contrôle | Constat |
| --- | --- |
| Compilation Unreal 5.9 Win64 Development | Oui, Saved/BuildAudio41.log, Result Succeeded |
| Charge et coup de cavalier audibles | Oui, duel au zoom 1900 et attaque du centre au zoom 3600 |
| Coup de mêlée audible | Oui, sonde au zoom 7350, deux coups distincts |
| Zéro chemin de banque manquant ou vide | Oui, 176 fichiers lus, 0 invalide, 6 sources de combat en mémoire |
| Périmètre audio respecté | Oui |

## Causes et modifications

Sons.cpp sélectionnait le son sur Feu au lieu de la perte constatée de PV. Les cavaliers partageaient les prises de mêlée avec les fantassins. Deux pistes séparées par camp et une limite de répétition de 180 ms pouvaient masquer les coups simultanés. La sélection excluait brusquement les sources au-delà de 20 cases, indépendamment du zoom. Le silence total en premier plan chez le joueur n’a pas été reproduit.

Sons.cpp consomme le tableau OnCombatHit de l’agent 1 après chaque pas. Pour les contacts de cavalerie, de mêlée et de flèches, il vérifie le tour et la baisse réelle de PV. Il garde le coup le plus proche par famille et par pas, avec une atténuation progressive selon la distance horizontale et le zoom. Les prises locales celik, kalkan et savur sont combinées en mémoire selon la monture et la surface. Les tirs de poudre conservent leur son de départ. Frontiere.h accueille le cache et les pistes audio. Seuil.Build.cs ajoute la dépendance privée AudioMixer pour les enregistrements de contrôle. Aucun fichier sonore source remplacé.

## Preuves et reproduction

Exécutable local Builds/U41Audio/Windows/RoyaumesDuSeuil.exe. Les captures WAV stéréo 48 kHz de 3,968 s ont été écoutées dans Builds/U41Audio/Windows/RoyaumesDuSeuil/Saved/BouncedWavFiles. Utiliser les paramètres communs suivants puis les options du scénario.

`-EssaiRTS -Vallee=0 -Audio41 -AllowAudio -AudioMixer -DeterministicAudio -unattended -windowed -RenderOffscreen -UseFixedTimeStep -fps=30 -TestSon21 -ResX=1600 -ResY=900`

- `-Raid40 -Lances40` donne Charge41.wav. Deux cavaliers, coups et cor. Saved/AcierMix41.log montre notamment 100 → 90 PV. Les deux coups simultanés du même type produisent un seul effet.
- `-Raid40` donne Raid41.wav. Saved/SonMix41.log montre 2500 → 2490 PV pour le bâtiment et 110 → 70 pour le cavalier, puis 30 → 0.
- `-EcouteMelee41` donne Melee41.wav. Saved/LameMix41.log montre deux déclenchements aux images 18 et 104. Les doublons sont filtrés et la sonde 100 → 100 de l’image 64 reste muette. Cette sonde teste le lecteur sans modifier le monde.
- `-EssaiRTS -Osman30 -Strategie30 -Combat41` valide séparément le duel réel cavalerie contre infanterie. Saved/DuelAudioMix41.log contient les événements Melee et Cavalerie puis le dernier coup 1 → 0 au tour 43 et RTS_TEST 1.

## Limites

La première prise temps réel en arrière-plan était entièrement muette malgré des lecteurs actifs. Le moteur signale une sortie silencieuse. Les captures finales utilisent le rendu audio déterministe hors ligne, sans changement du volume Windows. Elles prouvent le signal au mixeur, pas le niveau acoustique des haut-parleurs du joueur. Aucun essai exhaustif sur toutes les unités, aucune validation d’équilibrage IA dans cette mission audio. Les prises privées et les enregistrements restent locaux.

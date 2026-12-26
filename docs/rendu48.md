# Les Royaumes du Seuil · Rendu, architecture et son

## Accès en jeu

Depuis le Bureau, ouvrir **Options graphiques → Architecture du joueur en escarmouche**. Les flèches changent de style, le bouton central rétablit le choix automatique. Le changement est cosmétique et limité à la session. La sélection des huit peuples jouables, les emprises de collision, les coûts, l’IA, les contrôles de caméra et les dégâts restent inchangés. Le siège historique conserve sa présentation spécifique.

Les 25 styles reprennent les 2 151 modèles originaux du dossier artistique, distribués sur quatre âges (279, 516, 631 et 725). Chacun possède une table par fonction et âge. Si le style ne comporte pas un type ou un âge donné, le moteur choisit le modèle correspondant le plus proche dans sa tradition. Parmi les huit peuples jouables, les Vénitiens conservent leur variante propre dans le mode automatique. Les autres traditions ne créent pas de nouvelles factions ni de commandes de construction.

Pour prévisualiser un édifice du catalogue, ouvrir Windows PowerShell à la racine du projet et exécuter `./Tools/VoirArchitecture48.ps1`. Filtrer par nom, âge ou civilisation, choisir une ligne et fermer la fenêtre du jeu après inspection. Le paramètre `-Liste` affiche le registre uniquement. Le contrôle utilise le centre de départ comme support visuel, sans modifier la partie enregistrée. Les bâtiments spécifiques hors règles restent disponibles en prévisualisation.

## Direction artistique

- Les coordonnées des personnages avant déformation animent le veinage du bois, les petits éclats de peinture, les rayures et la trame du tissu avec le squelette. Les normales et les cartes de matière existantes pilotent l’acier et la maille. Les couleurs de joueur sont conservées.
- Sur les bâtiments, variation par tuile, patine de la pierre, joints, planches, fibres et ombres à la base du chaume. Les bâtiments ottomans hors siège utilisent le même graphe que les autres peuples. La saturation des cartes avec le volume Cyprès passe de 0,94 à 0,87, le contraste de 1,015 à 1,038.
- Les brins de lisière, fleurs de prairie, sous-bois, roseaux et herbes des fossés ont leur propre section sans collision. Leur matériau double face utilise une normale monde verticale sur les deux faces avec les couleurs de sommets. La prairie instanciée conserve ses distances de disparition. Aucun modèle source verrouillé n’a été remodelé. Les silhouettes, visages et détails de géométrie restent stylisés.
- **La Porte de cuivre** est une création instrumentale originale de 48 secondes. Le menu la joue une fois à 48 kHz en stéréo, avec un fondu de 0,65 s à l’entrée en partie. L’ambiance habituelle reprend ensuite. La voix de l’ouvrier suit son modèle, les groupes mixtes alternent. Les fusiliers utilisent les réponses de l’infanterie. Le cri ottoman est remplacé par un effet de lame pour les autres peuples. Voir [le rapport audio](audio_civilisations48.md).

## Bataille de contrôle

Windows 11, Unreal 5.9 Development Win64, DirectX 12, RTX 2070 SUPER et Ryzen 7 3700X. Une exécution hors écran par profil à 1 600 × 900, sans synchronisation verticale, avec interface et mixeur actifs. Les 120 premières images servent à la mise en route. Moyenne des cadences calculée par durée totale sur les 480 suivantes. Le p95 indique le temps sous lequel sont rendues 95 % des images.

| Profil | TSR | FPS moyens | p95 image (ms) | GPU médian (ms) | Survivants | Impacts cumulés |
|---|---:|---:|---:|---:|---:|---:|
| Moyen | 67 % | 109,66 | 10,18 | 8,52 | 190 | 492 |
| Élevé | 77 % | 91,56 | 11,86 | 10,37 | 186 | 513 |
| Épique | 90 % | 71,69 | 15,00 | 13,36 | 179 | 555 |

Ces cadences sont indicatives. La première exécution de la bataille en Élevé a renvoyé 777003 après l’écriture du CSV. Le moteur classe ce code comme une anomalie du rapporteur de plantage. Les essais suivants ont livré des captures complètes, mais le premier lanceur ne distinguait pas ce code d’une sortie normale dans son bilan. Une nouvelle série avec codes de sortie enregistrés est nécessaire pour valider ces chiffres.

Le scénario de test place 120 combattants de chaque côté dans la vallée des Cyprès, soit 72 cavaliers, 112 gardes et 56 fusiliers. Le combat utilise la simulation du jeu. Les compteurs de fin sont pris à l’image 600, qui survient plus tôt sur les profils rapides. Ils ne mesurent donc pas l’équilibrage. Le compteur de visibilité indique les acteurs non masqués. La mesure concerne cette mêlée courte, sans garantie de cadence pour une partie longue, une ville dense ou une autre résolution.

## Vérifications

Compilation éditeur et jeu réussie, cuisson Windows avec zéro erreur et zéro avertissement. Les 30 prises de préparation couvrent neuf scènes de rendu, trois batailles, dix enregistrements et les huit peuples jouables. Le contrôle de structure porte sur les 2 151 modèles. Les cinq planches rendent les centres sur quatre âges et les monuments, avec quelques façades partiellement cachées par la végétation. L’examen visuel n’est pas exhaustif. Les deux faces des brins ne noircissent plus à contre-jour dans le plan de référence. Certaines touffes restent anguleuses et des zones d’ombre subsistent.

Le lancement de l’éditeur pour réimporter le matériau a émis dix-huit messages génériques « Condition failed » de LogAutomationTest déjà présents avant cette intervention. L’import du graphe a abouti. Le plugin Fab et le registre PerfToolset signalent aussi des avertissements d’outillage indépendants des matériaux. Aucun échec de compilation de matériau dans les parties testées. L’ouverture et les 176 sons ont été contrôlés dans le manifeste. La synchronisation du thème a été mesurée sur 3,968 s. Les voix de sélection ne sont disponibles qu’en turc.

Depuis la racine du projet, `python -B Tools/auditStyles48.py` contrôle les lots installés et `python -B Tools/auditAudio48.py` la banque. Pour reproduire les essais, préparer une cuisson temporaire dans `Saved/StagedBuilds/Windows` et exécuter `./Tools/Controle48.ps1`. Les séries Rendu, Bataille, Peuples et Audio sont aussi accessibles séparément avec `-Serie`. Lancer ensuite `python -B Tools/mesurerBataille48.py`. Les prises sont dans `Saved`. Utiliser `stat fps`, `stat unit`, `stat gpu` et `r.Shadow.Virtual.Stats basic` dans le jeu pour compléter le suivi en situation.

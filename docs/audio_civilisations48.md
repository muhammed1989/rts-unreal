# Contrôle audio des civilisations · Unreal 5.9

**Huit peuples jouables et une banque de réponses en turc.** Le registre du jeu assemble `Rules/Peuples.csv` et `Osmanli/Nations37.csv` par ordre numérique. Les 25 styles architecturaux n’ajoutent aucun peuple au registre audio.

| ID | Peuple | Répliques d’unités | Autres annonces piste 1 | Sources PCM communes | Ordre d’attaque sur la piste 2 |
|---:|---|---:|---:|---:|---|
| 0 | Ottomans | 31 | 5 | 12 | Cri et lame |
| 1 | Français | 0 | 0 | 12 | Lame |
| 2 | Germains | 0 | 0 | 12 | Lame |
| 3 | Anglais | 0 | 0 | 12 | Lame |
| 4 | Byzantins | 0 | 0 | 12 | Lame |
| 5 | Mongols | 0 | 0 | 12 | Lame |
| 6 | Ayyoubides | 0 | 0 | 12 | Lame |
| 7 | Vénitiens | 0 | 0 | 12 | Lame |

## Banque et routage

- 176 PCM privés indexés dont 172 mono et quatre stéréo. Les fichiers sont distincts octet pour octet et chaque canal présente un signal variable, sans échantillon à la limite du PCM16. Le moteur lit du PCM16 little-endian à 48 kHz. Le décodage local des enregistrements d’origine et la découpe des WAV ont reproduit les 176 fichiers octet pour octet.
- 49 fichiers participent aux appels de `Sons.cpp` et `Frontiere.cpp`. Le reste, 127, est en réserve. Les 12 sources communes couvrent musique de partie, marche, extraction d’or, chantier, alertes, recrutement, changement d’âge, lames, flèches et poudre. Quatre impacts assemblés en mémoire et une sonnaille synthétique complètent ces fichiers.
- Écoute de contrôle des 31 réponses accessibles, des cinq annonces et d’extraits des effets et du fond commun. Les réponses se répartissent entre villageois (8), villageoise (8), fantassin (4), archer (4), cavalier (4) et commandant (3). Le niveau RMS brut va de −20,7 à −19,3 dBFS avant gain 0,86. Les cinq annonces supplémentaires comprennent aussi un roulement de tambour. La naissance du paysan réutilise la réplique `koylu_02`, comptée une seule fois. Sept peuples restent sans doublage propre.
- Contrôles de routage après correction dans `Sons.cpp` et `Frontiere.cpp`. Le cri turc `hucum` est réservé au peuple 0, les autres emploient `savur` sans parole. Le sélecteur `VoixVillage49.h` consulte le modèle de chaque villageois et alterne dans un groupe mixte. L’indice 1 est un paysan et l’indice 2 une maraîchère. Les fusiliers ne déclenchent plus les répliques d’archer et un ordre sur mouton utilise la réponse de mouvement. La cloche faible (−45,9 dBFS RMS, crête −19,8 dBFS) reçoit un gain de 1,35 pour les âges et la fin de partie.
- `Ouverture48.pcm` est indépendante de l’index. Ses 9 216 000 octets correspondent à 48 secondes stéréo, RMS −24,2 dBFS, crête −5,5 dBFS. Le code du menu l’affecte une seule fois à la piste 0 avec gain 0,52. Une entrée en partie pendant le thème déclenche un fondu de 0,65 s avant `village`.

## Captures du mixeur Windows

Paquet de préparation sous `Saved/StagedBuilds/Windows`, avant le dernier réexport. Les dix captures de 3,968 s sont en PCM16 stéréo à 48 kHz. Aucune n’atteint la pleine échelle. Les journaux de partie confirment 176 fichiers valides et six sources de combat. Les niveaux de cette table sont mesurés après mixage.

| Captures sous `Saved` | RMS / crête en dBFS | Résultat |
|---|---:|---|
| `Audio48_0` | −35,9 / −18,5 | Sélection du groupe ottoman, voix du paysan audible, corrélation 0,992 avec `koylu_01`. |
| `Audio48_1` à `Audio48_7` | −48,6 / −29,8 | Sept signaux identiques entre eux, corrélation supérieure à 0,99999 par canal avec `village`. Aucune voix ottomane détectée. |
| `V48-Ouvriere` | −36,3 / −14,1 | Maraîchère ottomane audible, corrélation 0,992 avec `koylu_kadin_01`. |
| `V48-Musique` | −35,7 / −22,7 | Un démarrage du thème signalé par le journal. Corrélation supérieure à 0,99999 par canal avec le début du PCM à décalage nul. |

L’écoute des quatre signaux distincts confirme les mesures. Les sept prises sans doublage ne couvrent que la sélection. Les ordres d’attaque sont contrôlés dans les sources. Seul le début des 48 secondes du thème a été capturé dans le jeu. Le fondu vers la partie et le volume sur les haut-parleurs restent à vérifier.

## Reproduction du contrôle

À la racine du projet, `python -B Tools/auditAudio48.py --sources --detail` vérifie les sources sans ouvrir Unreal. Sur le poste de création, ajouter `--origin ../MonRTS` pour comparer aux originaux avec miniaudio. Retirer `--sources` après installation pour inclure le manifeste UFS local. Pour un export temporaire, préciser `--manifest Saved/StagedBuilds/Windows/Manifest_UFSFiles_Win64.txt`.

Pour tester la sélection, lancer successivement les huit parties Development avec les options suivantes, en remplaçant N par l’ID et en donnant à chaque journal son propre chemin absolu.

```text
-EssaiRTS -Peuple=N -Vallee=0 -Ouvriers -Audio41 -AllowAudio -AudioMixer -DeterministicAudio -unattended -windowed -RenderOffscreen -UseFixedTimeStep -fps=30 -TestSon21 -NoSaveConfig -abslog=C:/Jeux/RTS-Unreal/Saved/Audio48_N.log
```

Après chaque sortie, copier le nouveau `RoyaumesDuSeuil/Saved/BouncedWavFiles/Raid41.wav` du paquet sous le même nom que le journal, extension `.wav`. Vérifier sa date de création. Le contrôle `python -B Tools/auditAudio48.py --logs "Saved/Audio48_[0-7].log" --waves --correlate` requiert NumPy uniquement pour la corrélation. Il recherche les prises `koylu_01` et `koylu_kadin_01` dans le signal stéréo de chaque partie, avec un seuil indicatif de 0,35. La première réponse du groupe d’ouvriers doit être masculine chez les Ottomans. Les deux prises doivent être absentes chez les autres peuples. Sans captures WAV, retirer les deux dernières options. La sélection seule ne couvre ni les autres ordres ni le niveau des haut-parleurs.

Pour la maraîchère, remplacer `-Ouvriers` par `-Ouvriere49` et choisir le peuple 0. Pour l’ouverture, lancer le menu avec les mêmes options audio et `-Ecoute48 -csvCaptureFrames=180 -ExitAfterCsvProfiling`, sans les options de partie. Le mixeur écrit alors `Accueil48.wav`. Conserver chaque WAV à côté de son journal avec le même nom de base. Pour reproduire les dix contrôles pendant une cuisson, utiliser la commande suivante.

```powershell
python -B Tools/auditAudio48.py --sources --logs "Saved/Audio48_[0-7].log" --waves --correlate --worker Saved/V48-Ouvriere.log --menu Saved/V48-Musique.log
```

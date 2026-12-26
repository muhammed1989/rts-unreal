# Rapport de nuit — Agent 3, gameplay et rendu RTS

Projet Les Royaumes du Seuil, Unreal Engine 5.9, Win64 Development, branche `ottomans-batiments`. Le producteur a remplacé les deux guides indisponibles par les consignes du rapport de nuit et le verrouillage de toute la géométrie.

## Version de nuit U41Nanite

La version Windows testée se trouve dans `Builds/U41Nanite/Windows/RoyaumesDuSeuil.exe`. Le dépôt conserve les sources, les corrections de matériaux par Git LFS et les contrôles. Les exécutables, les captures, les journaux et la banque audio privée restent sur le poste du projet.

## Bilan

| Contrôle | Constat |
| --- | --- |
| Coût, points de vie et production de la caserne | Oui, deux simulations dans le moteur, à l’âge I |
| Deux civilisations configurées | Oui, fiches d’Edirne et de Paris complétées avec leurs vulnérabilités tactiques. Bonus existants conservés |
| Post Process Volume et lumière | Oui, uniquement en escarmouche dans la Vallée des Cyprès, entrée 0 de l’atlas |
| Compilation sans erreur | Oui, jeu et éditeur. Voir `Saved/Agent3-jeu.log` et `Saved/Agent3-build.log`, résultat `Succeeded` |
| Nanite | 31 avertissements avant correction, zéro sur les cinq lancements de contrôle, sans désactiver Nanite |
| Ressources | Aucun fichier audio, VFX ou texture manquant signalé dans ces parcours. 176 fichiers PCM contrôlés |
| Périmètre | Respecté. Aucune intervention sur les dégâts, l’IA, l’audio, les autres cartes, les maillages, les échelles, les pivots, les collisions ou les animations |

## Caserne et civilisations

| Peuple | Bonus et vulnérabilité | Caserne | Recrue |
| --- | --- | --- | --- |
| Ottomans | Or récolté +25 %. Un raid sur les mines coupe l’accès à cette ressource utilisée par les janissaires. | 150 bois, 1 200 PV, 90 pas | Yaya, 50 vivres et 20 bois, 45 pas, 120 PV |
| Français | Vitesse de cavalerie +20 %. Les défilés réduisent les possibilités de débordement des chevaliers royaux. | 110 bois, 410 PV, 85 pas | Épéiste, 50 vivres et 25 bois, 55 pas, 120 PV |

Les deux avantages sont ceux des tables du jeu. Le test vérifie leurs valeurs chargées et les identifiants des unités distinctives. Il ne chronomètre pas la cavalerie et ne mesure pas un cycle minier. Les points faibles affichés sont des conseils tactiques sans pénalité numérique supplémentaire.

`VerificationCaserne.inl` crée deux parties indépendantes sur une grille de test vierge. Un villageois est placé à portée du chantier pour isoler le temps de construction. Le test utilise `Commander` et `Pas` et contrôle les quatre stocks, les PV actuels et maximaux, les files et la sortie d’une seule recrue au pas attendu. Deux commandes doivent échouer sans débit, le recrutement sans caserne puis la seconde caserne sans bois suffisant. Les essais ne changent pas la partie à l’écran.

## Image et matériaux

- Soleil chaud orienté à −31° en élévation et −49° en azimut. Intensité 6,35 et appoint froid sans ombre à 2,45. Distance dynamique de 30 000 cm conservée. Le ciel utilise le SkyAtmosphere et le SkyLight existants.
- Brouillard exponentiel de densité 0,006, atténuation verticale 0,18, départ à 38 m et opacité plafonnée à 8,5 %.
- Volume de post-traitement de priorité 5 sur la vallée. Saturation 0,94, contraste 1,015 et occlusion ambiante en espace écran de 0,78, rayon 95 cm et qualité 70. Le volume remplace localement l’illumination globale Lumen par l’éclairage direct et le ciel pour permettre le SSAO. L’exposition de la caméra est conservée. Les acteurs temporaires sont retirés au changement de paysage.
- La variante `M_FaienceCypres` des bâtiments OS utilise les couleurs des sommets et les coordonnées relatives à l’acteur. Elle module couleur de base, rugosité et métallicité pour le veinage du bois, les salissures et la mousse en pied de mur, les rayures du métal et l’usure du tissu. Le paramètre `Livree` reste associé au joueur. Les autres cartes et les anciens paquets gardent `M_Faience`.
- Sol et végétation utilisent les ressources locales du projet, dont `M_Prairie`, `Terre` et `Terre_N`. L’eau conserve `M_Courant`. Les effets procéduraux de fumée et de galop utilisent `M_Relief`. Aucun import Megascans ni passage dans Substance Painter. Aucun nouveau son ou effet.

## Vérification et limites

La version Windows U41Nanite a démarré hors écran. La génération du matériau et la cuisson des 989 paquets ont chacune terminé avec zéro erreur et zéro avertissement. Voir `Saved/A3-Materiau.log` et `Saved/Nanite41-Cuisson.log`. La compilation C++ réussie conserve des avertissements existants, notamment la dépendance de Fab à ToolsetRegistry.

Le journal local `Saved/Nanite41-Vallee.log` contient deux résultats `AGENT3_CASERNE OK`, `RTS_TEST 1 Agent3`, `AGENT3_VALLEE ciel=1 brume=1 volume=1` et `AGENT3_MATIERE M_FaienceCypres`. L’audit de l’agent 2 confirme 176 fichiers PCM, zéro invalide et six sources de combat. Le vérificateur de ce lot a contrôlé huit références directes et ne relève aucun fichier audio, VFX ou texture manquant dans ce parcours. Les éléments non chargés par le scénario ne sont pas tous couverts.

### Correction des 31 avertissements Nanite

Unreal pouvait remplacer certains matériaux par le matériau par défaut, car leur usage Nanite n’était pas déclaré. Le script `Tools/nanite41.py` active uniquement cet usage sur 30 instances constantes et le matériau de base `M_Relief`. Les instances concernées sont celles des familles Barracks (9), House (8), Keep (11), Sipahi (1) et Parvis (1). Une comparaison SHA-256 avant et après intervention sur 614 fichiers de `Content/SeuilU2` et `SourceArt` montre que seuls ces 31 matériaux ont changé. Aucun maillage ni fichier de carte n’a été modifié. Les matériaux partagés bénéficient de la correction partout où ils sont utilisés.

Le contrôle renforcé échoue sur le journal précédent `Saved/A3-Vallee.log` avec 31 erreurs. Il réussit sur les cinq lancements de la nouvelle version. Les résultats de production restent vérifiés à l’âge I, indépendamment de l’âge affiché par le mode d’exposition.

| Journal dans Saved | Scénario | Avertissements Nanite | Test des deux casernes |
| --- | --- | --- | --- |
| `Nanite41-Vallee.log` | Escarmouche de départ | 0 | Réussi |
| `Nanite41-Age1.log` | OS_03_1 | 0 | Réussi |
| `Nanite41-Age2.log` | OS_03_2 | 0 | Réussi |
| `Nanite41-Age3.log` | OS_03_3 | 0 | Réussi |
| `Nanite41-Age4.log` | OS_03_4 | 0 | Réussi |

La cuisson de la version Windows a réussi. Le journal de jeu signale encore l’enregistrement de PerfToolset et le délai des commandes graphiques au démarrage. Aucun avertissement de remplacement de matériau ne subsiste sur les parcours vérifiés.

**Contrôle visuel.** Les fiches d’Edirne (`Saved/A3-Fiche.png`) et de Paris (`Saved/A3-Paris.png`) sont lisibles sur la copie de contrôle à 1 600 × 900. Sur les vues de référence (`Saved/A3-Reference.png`) et finale (`Saved/Nanite41-Vallee.png`) au même cadrage, la médiane des niveaux de gris dans l’ombre portée à droite du centre passe de 59 à 68 sur 255, dans le rectangle x = 901–929 et y = 264–355. La zone éclairée voisine passe de 132 à 127. Ce relevé local décrit une image de départ.

Les vues rapprochées de la caserne ottomane aux âges I (`Saved/Nanite41-Age1.png`), II (`Saved/Nanite41-Age2.png`), III (`Saved/Nanite41-Age3.png`) et IV (`Saved/Nanite41-Age4.png`) utilisent le mode d’exposition du projet. Elles complètent les tests de production de l’âge I. À vérifier manuellement en mouvement, la lisibilité des huit couleurs d’équipe et le scintillement des tuiles au dézoom. À l’âge IV le contour blanc de sélection traverse les façades en vue rapprochée. Cet élément d’interface existant est resté intact.

## Nettoyage local

10,29 Go de fichiers temporaires ont été supprimés. Les trois dossiers de préparation Windows, les paquets de test, la copie de contrôle et trois en-têtes précompilés sont régénérables. Les archives jouables restent disponibles. Les données de la copie de test ont été conservées dans `Saved/A3-Controle-sauvegardes`. La prochaine compilation C++ devra recréer les en-têtes.

## Reproduire le contrôle

Après une réimportation des matériaux, exécuter `UnrealEditor-Cmd.exe` avec le projet et les paramètres `-run=pythonscript -script=C:/Jeux/RTS-Unreal/Tools/nanite41.py -unattended -nop4 -nullrhi -nosound -NoShaderCompile` avant de préparer la version Windows. Conserver le répertoire de ressources locales du projet et la banque privée pour les tests complets.

Depuis la racine du projet avec PowerShell, après compilation et empaquetage de la cible Windows, lancer les commandes suivantes.

```powershell
$jeu = 'Builds/U41Nanite/Windows/RoyaumesDuSeuil.exe'
$options = "-EssaiRTS -Agent3 -Vallee=0 -Peuple=0 -Audio41 -AllowAudio -AudioMixer -DeterministicAudio -unattended -windowed -RenderOffscreen -UseFixedTimeStep -fps=30 -TestSon21 -ResX=1600 -ResY=900 -abslog=`"$PWD/Saved/Nanite41-Vallee.log`" -PhotoRTS=`"$PWD/Saved/Nanite41-Vallee.png`" -ExecCmds=`"sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.ShadowQuality 2,sg.PostProcessQuality 2`""
Start-Process -FilePath $jeu -ArgumentList $options -WindowStyle Hidden -Wait
python Tools/verifier_agent3.py
python Tools/validate.py
```

Le second validateur a confirmé 73 instances et quatre caméras. Pour revoir une caserne, ajouter `-Osman30 -Planche=3 -Epoque=4` en variant l’époque et le nom de la capture. Pour régénérer la variante avec UnrealEditor-Cmd, utiliser le projet et les paramètres `-run=pythonscript -script=C:/Jeux/RTS-Unreal/Tools/faience30.py -Cypres3 -AllowCommandletRendering -RenderOffscreen -unattended`.

## Fichiers du lot

- `Content/Rules/Peuples.csv`, `Content/Osmanli/Nations37.csv`, `Source/Seuil/Regles.h` et `Source/Seuil/SeuilPortal.cpp` pour la colonne Faiblesse et sa lecture dans le menu. Les six autres fiches reçoivent une colonne vide pour que les deux tables fusionnées gardent le même nombre de champs.
- `Source/Seuil/Frontiere.cpp` et `Source/Seuil/VerificationCaserne.inl` pour le scénario activé par option.
- `Source/Seuil/Paysage.cpp`, `Source/Seuil/ValleeCypres.inl`, `Source/Seuil/Rendu30.inl`, `Tools/faience30.py` et `Content/SeuilU2/Batiments30/M_FaienceCypres.uasset` pour le rendu.
- `Tools/nanite41.py` et les 31 matériaux de `Content/SeuilU2` pour activer la permutation Nanite.
- `Tools/verifier_agent3.py` et `RAPPORT_AGENT3.md` pour le contrôle et sa restitution.

Les validations du combat et de l’audio sont consignées séparément dans [le rapport de l’agent 1](RAPPORT_AGENT1.md) et [le rapport de l’agent 2](RAPPORT_AGENT2.md).

# Atlas V2 — Istanbul et Pétra

## Périmètre

Dans **Un joueur → Escarmouche → Territoire**, choisir **Istanbul · Le Bosphore** (7, distinct de la carte 3 de la campagne) ou **Pétra · Canyon rouge** (11). Le rendu se charge en partie normale. Les autres territoires conservent leur rendu. La grille, les ressources, les positions de départ, le combat, le son et les peuples sont inchangés.

## Assets originaux

`Tools/sculpter45.py` produit les neuf sources de `SourceArt/Relief45` avec Python, NumPy et Pillow. Aucune image du jeu de référence, bibliothèque de roches ou texture tierce n’est incorporée. Créations du projet, aucune attribution externe à ajouter pour ces œuvres. Les formes sont inspirées de paysages calcaires et gréseux, sans relevé topographique.

| Sources | Usage dans Unreal 5.9 |
| --- | --- |
| `Corniche.obj` | 3 888 triangles. Banc de roche interrompu par deux retraits. Parois et blocs de rive. |
| `Aiguille.obj` | 3 108 triangles. Crête inclinée, plus fréquente dans le canyon. |
| `Banc.obj` | 3 192 triangles. Contreforts, gradins secondaires et blocs côtiers. |
| `Limon_D.png`, `Limon_N.png`, `Limon_R.png` | Couleur, normales et rugosité du sol avec grain et petits graviers. |
| `Strates_D.png`, `Strates_N.png`, `Strates_R.png` | Couleur, normales et rugosité de la roche avec lits, cassures et pores. |

Les deux jeux de textures sont en 1 024 × 1 024. `Tools/import45.py` crée treize assets dans `Content/SeuilU2/Relief45`, dont trois Static Meshes avec Nanite activé, six textures et les matériaux `M_Limon`, `M_Calcaire`, `M_Gres` et `M_Eaux`. Les roches utilisent des composants instanciés sans collision ni contribution à la navigation. Les matériaux de roche déclarent les usages Nanite et instances. `M_Eaux` réemploie le grain du limon pour les reflets mobiles, les remous et les variations de profondeur. Le shader existant du feuillage reste partagé. Les palmes de l’oasis sont dessinées par le maillage de végétation, sans ajouter de ressource récoltable.

## Intégration

- `Source/Seuil/Paysage.cpp` charge les ressources des deux pilotes, règle le soleil et la brume de hauteur et conserve les données de navigation séparées.
- `Source/Seuil/Patine45.inl` combine la teinte à grande échelle, les pistes claires, les embranchements vers l’or, le sol forestier et les sédiments humides.
- `Source/Seuil/Relief45.inl` recouvre les cellules de falaise par des volumes à différents niveaux, orientés selon la pente. Les cellules boisées portent plusieurs étages de végétation. Les touffes et roseaux bordent les rives.
- `Source/Seuil/EssaiAtlas42.inl` ajoute les cadrages optionnels du test uniquement. `Tools/VerifierPilotes45.ps1` lance les parties une par une, contrôle les journaux et la fraîcheur des images.

## Procédure de contrôle

Depuis la racine du dépôt, ces commandes relancent les essais sur le paquet de validation local. Le script sans paramètre de dossier cible l’installation commune une fois mise à jour.

```powershell
python Tools/validate.py
./Tools/VerifierPilotes45.ps1 -Dossier Saved/Pilotes45/Windows
./Tools/VerifierPilotes45.ps1 -Dossier Saved/Pilotes45/Windows -Immense
```

Le rendu D3D12 hors écran utilise la vraie escarmouche et le réglage de caméra RTS pour la vue normale. Les détails emploient un point de vue de contrôle, avec l’interface masquée. Aucun décor de démonstration ni montage d’image. Les fichiers PNG et les journaux de même nom sont locaux dans `Saved`.

### Vérifications techniques

- Contrôle des trois OBJ par lecture des indices. Chaque arête est partagée par deux triangles, sans triangle d’aire nulle. L’axe initial de l’import OBJ a été corrigé en Z haut et recontrôlé à l’import.
- `Saved/Import45.log` confirme l’import et l’activation Nanite. Le démarrage de l’éditeur émet aussi 18 messages `LogAutomationTest: Error: Condition failed` avant le script Python. Le même nombre était déjà présent dans `Saved/Logs/RoyaumesDuSeuil-backup-2026.12.25-10.35.43.log`. Cause non déterminée.
- `Tools/validate.py` a validé 73 instances et quatre caméras. La compilation Win64 Development a réussi après correction d’un appel trigonométrique ambigu dans les roseaux. Voir `Saved/BuildPilotes45.log`.
- Cuisson Windows réussie, zéro erreur et zéro avertissement dans `Saved/Cuisson45.log`. Le dernier binaire a ensuite été recompilé et copié dans le paquet d’essai, sans nouvelle modification des assets. Les galets, le pied des palmes et les roseaux utilisent désormais la hauteur du triangle visible après lissage de la rive.
- Les annonces de DLL de profilage optionnelles et du module PerfToolset au démarrage sont distinctes du chargement des assets. Aucune erreur de chargement des ressources de jeu ni alerte `LogMaterial` n’a été relevée sur les six lancements finaux.

| Territoire | Caméra RTS | Angle rapproché | Immense | Départs standard + XL | Recast |
| --- | --- | --- | --- | --- | --- |
| Istanbul | [Détroit](Saved/Map_Istanbul_V2.png) | [Calcaire](Saved/Detail_Istanbul_V2.png) | [XL](Saved/Map_Istanbul_V2_XL.png) | 24 + 8 | complet |
| Pétra | [Canyon](Saved/Map_Petra_V2.png) | [Oasis](Saved/Detail_Petra_V2.png) | [XL](Saved/Map_Petra_V2_XL.png) | 24 + 8 | complet |

Par carte, les trois formats standard partagent la première grille et le format immense en utilise une seconde. Pour chaque grille, les sondes ont vérifié deux arrivées en sens opposés dans la simulation et une requête Recast complète. La vue de détail répète le contrôle standard. Les 64 combinaisons format × départ ont passé les vérifications de planéité, de ressources et de placement d’une caserne et d’un moulin. Deux accès navals ont été vérifiés à Istanbul. Les essais ne couvrent pas les obstructions après construction ni toutes les formations.

## Limites et validation artistique

Les silhouettes sont composées de trois maillages réutilisés. Certaines strates se répètent et le feuillage reste stylisé à courte distance. Quelques brins paraissent encore très sombres en vue rasante. Aucun relevé de terrain n’a été utilisé. Les tests ne constituent pas une mesure de fluidité avec 200 unités. Le jeu d’essai se trouve dans `Saved/Pilotes45/Windows`. Aucun remplacement du raccourci Bureau. Attendre la validation de la direction artistique avant d’étendre cette méthode aux huit autres territoires.

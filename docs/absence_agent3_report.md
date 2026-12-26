# Audit visuel pendant l’absence · Agent 3

**26 décembre 2026 · UE 5.9.0 CL 61469031 · Windows**
**Vallée conforme à V47. Validation graphique de Galata bloquée.** Aucune réimportation, aucune écriture de maillage, texture ou graphe. Le créneau Unreal a été vérifié libre avant l’audit complet, puis rendu à l’équipe. Ce relevé est ponctuel et le protocole peut être rejoué entre deux compilations.

## Contrôles de contenu

| Indicateur | Avant V47 | Après | Statut |
|---|---:|---:|---|
| Autotest et sources | 9 PNG | 9 PNG | Autotest et sources réussis |
| Personnages et animaux | 8 × 3 LOD | 8 × 3 LOD | Même squelette et mêmes sommets par LOD |
| Décors statiques | 4 Nanite | 4 Nanite | Niveaux et sommets identiques |
| Normales | 3 BC5 | 3 BC5 | Orientation verte et sRGB inchangés |
| Couleurs et masques | 6 DXT1 | 6 DXT1 | Dimensions et compression inchangées |
| LogMaterial éditeur | 0 | 0 | Conforme |
| LogMaterial en escarmouche proche | 0 | 0 | Conforme |
| LogAutomationTest au démarrage | 18 | 18 | Isolés, aucune autre erreur dans ces deux journaux |

Le champ `moving=false` ajouté sur les quatre décors ne change pas les données géométriques. Trois vérifications manuelles de `M_Peaux` sont communes aux deux audits. Contrôler les canaux R pour l’occlusion, G pour la rugosité et B pour le métal dans les expressions personnalisées. Aucune conclusion visuelle n’est tirée de la seule égalité des formats.

**Campagne** · Le témoin disponible pour Galata est V48, car V47 ne comporte pas de vue appariée de campagne. Les journaux `V48-GalataAvant`, `Halage50-GalataApres` et `Halage50-Bureau` comportent chacun 74 avertissements LogMaterial, aucune erreur LogMaterial et exactement les mêmes 37 chemins sans usage Nanite. Deux lignes par matériau. Aucun chemin ajouté ou retiré. Le contrôle dédié à neuf modèles de l’équipe campagne signale treize matériaux incompatibles et deux coques sans LOD réduit, GalereAmirale et Felouque. Ces neuf modèles sont distincts du lot de douze maillages de la vallée. Voir [le diagnostic de campagne](qa_galata1453.md).

## Performances et fiche à compléter

Windows, RTX 2070 SUPER, 1 600 × 900. Le P95 est le temps d’image au 95e centile. La colonne VSM donne le budget configuré après scalabilité. La consommation réelle de pages reste à relever. Aucun débordement signalé dans les journaux archivés.

| Scène | Avant (FPS) | Après (FPS) | P95 avant / après (ms) | GPU médian avant / après (ms) | VSM avant / après (pages) | Statut |
|---|---:|---:|---:|---:|---|---|
| Vallée proche | 93,18 | — | 11,618 / — | 10,051 / — | 2 048 / 2 048 | Témoin V47, reprise à programmer |
| Vallée large | 117,83 | — | 9,239 / — | 7,860 / — | 2 048 / — | Témoin V47, reprise à programmer |
| Galata 8/12, espacement des coques | 99,87 | 105,11 | 11,387 / 10,254 | 9,391 / 8,938 | 2 048 / 2 048 | Diagnostic uniquement |
| Prochaine passe · carte et profil | … | … | … / … | … / … | … / … | À remplir |

La vallée reprend `Saved/V47-ApresProche.csv` et `Saved/V47-ApresLarge.csv`. Il n’y a pas de nouvelle mesure appariée de vallée dans cet audit. Les deux prises Galata comparent l’espacement initial et corrigé, avant intégration des berges. Elles comportent 360 images chacune dont 120 de chauffe. La sortie 777003 correspond à `CrashReporterCrashed` dans le moteur. Les CSV restent lisibles mais les substitutions de matériaux et cette sortie anormale interdisent de conclure à un gain GPU. Pour la prochaine paire, garder cadrage, profil, pilote et résolution identiques et vérifier une sortie nulle. Relever séparément `stat fps`, `stat unit`, `stat gpu` et `r.Shadow.Virtual.Stats basic`.

## Traçabilité

Sous `Saved/QAVisual/` les dossiers de référence sont les suivants.

| Pièce | Dossier |
|---|---|
| V47 complet | `audit-20261226-142807-553206` |
| Sources seules | `audit-20261226-155033-094818` |
| Audit complet actuel | `audit-20261226-155117-046651` |
| Audit campagne de l’équipe | `audit-20261226-153853-229323` |
| Galata avant et après | `avant-mesure-20261226-154654-389417` et `apres-mesure-20261226-154836-475274` |
| Archive locale | `absence3-20261226-155335-665906.zip` |

L’archive contient les journaux bruts avec empreintes SHA-256, deux rapports éditeur, `derive.json`, `formats.json`, `bilan.json` et les extractions par journal. Le ZIP a passé le contrôle d’intégrité. Son empreinte SHA-256 est `BB9B10B7A12B9DE61248FB9E841C64DDE813F70285090879298A9364F8625748`.

Chaque alerte LogMaterial est relevée sur le journal brut indépendamment du classement des erreurs. Seules les dix-huit lignes exactes `LogAutomationTest: Error: Condition failed` en image zéro, dans le bloc qui suit le diagnostic TextureGraph historique, sont isolées dans `*-history.json`. Les autres erreurs restent dans `*-failures.json`. Un essai synthétique vérifie que la dix-neuvième erreur et deux messages de matériaux restent visibles.

## Relance non destructive

Depuis la racine du dépôt, effectuer les deux premiers contrôles sans lancer le moteur.

```powershell
python -B Tools/qa_visual_audit.py --self-test
python -B Tools/qa_visual_audit.py --sources
```

Uniquement sur créneau libre, exécuter l’audit complet. L’option légère est limitée au processus éditeur.

```powershell
python -B Tools/qa_visual_audit.py --light-editor --baseline Saved/QAVisual/audit-20261226-142807-553206/audit.json
```

Pour archiver à nouveau, remplacer le premier chemin par le nouvel audit complet. Le script ne lance pas Unreal. Il crée un nouveau dossier et un ZIP, puis renvoie 1 en présence de dérives ou d’alertes. C’est le résultat attendu ici en raison de Galata.

```powershell
python -B Tools/archiverAbsence3.py Saved/QAVisual/audit-20261226-155117-046651/audit.json --logs Saved/V47-BureauProche.log Saved/V47-BureauLarge.log Saved/V48-BureauLarge.log Saved/Halage50-Escarmouche.log Saved/V48-GalataAvant.log Saved/Halage50-GalataApres.log Saved/Halage50-Bureau.log
```

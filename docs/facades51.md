# Façades de la Vallée des Cyprès

Seuil de 16,67 ms respecté dans les deux vues. P95 final de 11,474 ms en Proche et 9,051 ms en Large. Les quatre captures se terminent avec un code de sortie nul, sans avertissement ni erreur LogMaterial.

## Coût mesuré

UE 5.9 Development, D3D12 SM6, RTX 2070 SUPER, 1 600 × 900. Préréglage Élevé sur les onze groupes, TSR 77 % confirmé à l’exécution, VSync coupée, Lumen logiciel et VSM à 2 048 pages. Chaque cellule de temps indique la médiane / le P95 en ms sur 240 images après 120 de chauffe. Les passes GPU peuvent se chevaucher. La colonne Lumen sondes correspond à LumenScreenProbeGather.

| Vue | Image | GPU | ShadowDepths | Lumen sondes | Lumen éclairage | Lumen reflets | FPS moyens | LogMaterial W/E | Sortie |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Proche · Avant | 10,676 / 11,780 | 10,115 / 10,861 | 3,302 / 3,913 | 0,884 / 1,216 | 0,202 / 0,211 | 0,189 / 0,197 | 93,11 | 0 | 0 |
| Proche · Après | 10,630 / 11,474 | 9,916 / 10,788 | 3,299 / 3,879 | 0,885 / 1,144 | 0,201 / 0,211 | 0,199 / 0,207 | 93,75 | 0 | 0 |
| Large · Avant | 8,362 / 9,270 | 7,648 / 8,598 | 1,343 / 1,692 | 0,823 / 1,147 | 0,183 / 0,189 | 0,135 / 0,152 | 118,8 | 0 | 0 |
| Large · Après | 8,317 / 9,051 | 7,673 / 8,326 | 1,343 / 1,673 | 0,822 / 1,078 | 0,183 / 0,189 | 0,150 / 0,157 | 119,39 | 0 | 0 |

La référence vient du paquet installé avant intervention (Win64 56F49B18). Le paquet final commun (610F2ED7) inclut aussi les travaux des autres agents sur Istanbul et la côte. Les écarts mesurent le lot complet dans la Vallée des Cyprès. Un passage par cadrage ne suffit pas pour isoler le coût du seul shader ni prédire celui d’une bataille.

Les premières captures de diagnostic sont exclues. Le profileur CSV en traitement séparé quittait avec le code 777003. Un autre démarrage différé a donné 361 lignes. La série retenue utilise le compteur natif de 360 images avec `-csvNoProcessingThread -seconds=11`, sans limiteur et sans désactiver la remontée des erreurs. L’import avec rendu a aussi reproduit les 18 erreurs historiques de démarrage LogAutomationTest. Aucune ne relève de LogMaterial.

## Galata

Après les imports du port, des ateliers, de l’arsenal, du quartier et du canon, lancer `-run=pythonscript -script=<chemin absolu vers Tools/naniteGalata51.py> -nullrhi -NoShaderCompile` avant cuisson. L’outil vérifie sa liste de 36 instances et active uniquement la permutation Nanite manquante. Le rocher M_Ecueil est traité par Tools/Cote1453.py. Les 40 matériaux visés apparaissent au manifeste Windows. Zéro avertissement ou erreur LogMaterial en cuisson et dans les quatre journaux finaux CoteGalata, CoteVueHalage50, CotePortVue et CoteTestHalage50. Les relevés FPS du tableau concernent uniquement les vues Proche et Large.

## Installation

Le raccourci Bureau a lancé U41Nanite deux fois avec les options de test Proche et Large. Les deux journaux confirment RTS_TEST 1 et M_FaienceCypres sans alerte matériau. Les 156 fichiers exportés ont été vérifiés par SHA-256. Les sept éléments protégés sont restés identiques, y compris les réglages personnalisés. Les mesures en Élevé 77 % viennent de la copie isolée du même paquet.

## Fichiers du lot façades

- `Tools/faience30.py`, `Tools/pbr47.py`, `Content/SeuilU2/Batiments30/M_FaienceCypres.uasset`
- `Tools/mesurerFacades51.py`, `Tools/naniteGalata51.py`, `docs/facades51.md`
- Les 36 instances énumérées ci-dessous, sans modification de maillage ni de texture.

<details><summary>Chemins des instances</summary>

- `Content/SeuilU2/Arsenal/ChantierNaval/Materials/ChantierNaval_Ornement.uasset`
- `Content/SeuilU2/Arsenal/GalereAmirale/Materials/GalereAmirale_Ornement.uasset`
- `Content/SeuilU2/Ateliers/Entrepot/Materials/Entrepot_Ornement.uasset`
- `Content/SeuilU2/Ateliers/Entrepot/Materials/Entrepot_Patine.uasset`
- `Content/SeuilU2/Ateliers/Mercier/Materials/Mercier_Ornement.uasset`
- `Content/SeuilU2/Ateliers/Mercier/Materials/Mercier_Patine.uasset`
- `Content/SeuilU2/Ateliers/Teinturerie/Materials/Teinturerie_Ornement.uasset`
- `Content/SeuilU2/Ateliers/Teinturerie/Materials/Teinturerie_Patine.uasset`
- `Content/SeuilU2/Mahalle/Cesme/Materials/Cesme_Ornement.uasset`
- `Content/SeuilU2/Mahalle/Han/Materials/Han_Ornement.uasset`
- `Content/SeuilU2/Mahalle/Han/Materials/Han_Patine.uasset`
- `Content/SeuilU2/Mahalle/Konak/Materials/Konak_Ornement.uasset`
- `Content/SeuilU2/Mahalle/Konak/Materials/Konak_Patine.uasset`
- `Content/SeuilU2/Mahalle/Lokanta/Materials/Lokanta_Ornement.uasset`
- `Content/SeuilU2/Mahalle/Lokanta/Materials/Lokanta_Patine.uasset`
- `Content/SeuilU2/Mahalle/Yali/Materials/Yali_Ornement.uasset`
- `Content/SeuilU2/Mahalle/Yali/Materials/Yali_Patine.uasset`
- `Content/SeuilU2/Modeles/Cannon/Cannon/Materials/Cannon_CopperPaint.uasset`
- `Content/SeuilU2/Modeles/Cannon/Cannon/Materials/Cannon_Paint.uasset`
- `Content/SeuilU2/Port/Bains/Materials/Bains_Ornement.uasset`
- `Content/SeuilU2/Port/Bastion/Materials/Bastion_Ornement.uasset`
- `Content/SeuilU2/Port/Courtine/Materials/Courtine_Ornement.uasset`
- `Content/SeuilU2/Port/Etal/Materials/Etal_Ornement.uasset`
- `Content/SeuilU2/Port/Felouque/Materials/Felouque_Ornement.uasset`
- `Content/SeuilU2/Port/Fret/Materials/Fret_Ornement.uasset`
- `Content/SeuilU2/Port/MaisonBleue/Materials/MaisonBleue_Ornement.uasset`
- `Content/SeuilU2/Port/MaisonBleue/Materials/MaisonBleue_Tuiles.uasset`
- `Content/SeuilU2/Port/MaisonOcre/Materials/MaisonOcre_Ornement.uasset`
- `Content/SeuilU2/Port/MaisonOcre/Materials/MaisonOcre_Tuiles.uasset`
- `Content/SeuilU2/Port/MaisonRose/Materials/MaisonRose_Ornement.uasset`
- `Content/SeuilU2/Port/MaisonRose/Materials/MaisonRose_Tuiles.uasset`
- `Content/SeuilU2/Port/MaisonSaule/Materials/MaisonSaule_Ornement.uasset`
- `Content/SeuilU2/Port/MaisonSaule/Materials/MaisonSaule_Tuiles.uasset`
- `Content/SeuilU2/Port/Ponton/Materials/Ponton_Ornement.uasset`
- `Content/SeuilU2/Port/Quai/Materials/Quai_Ornement.uasset`
- `Content/SeuilU2/Port/Seuil/Materials/Seuil_Ornement.uasset`

</details>

## Lecture et réglages

- `M_FaienceCypres` conserve le masque de livrée et les sommets d’origine. La couleur des panneaux et des cadres sélectionne les vitres et le bois sur les faces verticales. Les deux ailes du centre ont en plus un retour d’enduit projeté aux dimensions des fenêtres. Cette projection suppose le gabarit actuel à l’échelle 1,67.
- `ProfondeurBaie` à 1 pilote la normale procédurale et l’occlusion. Les détails fins s’estompent entre 2 et 11 cm par pixel. `RugositeVitre` à 0,265 et spéculaire à 0,55 pour le verre, rugosité à 0,71 et spéculaire à 0,26 pour le bois sombre.
- `NuanceToit` à 0,085 déplace la teinte chaude ou froide selon le pivot monde de chaque bâtiment. `PatineSocle` à 0,25 assombrit les murs sur les 93 premiers cm avec une limite irrégulière. Aucune lecture de texture supplémentaire.
- Régénération avec `Tools/faience30.py -Cypres3` dans l’éditeur, puis cuisson Windows. `-classique47` rétablit la surface classique sans le module PBR. Pour retrouver exactement le matériau précédent, reprendre les versions antérieures des deux scripts et du seul matériau.

## Reproduction

Utiliser des paquets isolés sous Saved. Le pilote appelle les fonctions de `qa_visual_benchmark.py` et restaure le profil temporaire. Une sortie moteur anormale, une erreur de matériau ou un P95 de 16,67 ms ou plus invalide le contrôle.

```powershell
python -B Tools/mesurerFacades51.py --run avant
python -B Tools/mesurerFacades51.py --run apres --game Saved/Cote1453Export/Windows/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe
python -B Tools/qa_visual_benchmark.py --read Saved/QAVisual/facades-apres-20261226-205305-795976/Proche.csv Saved/QAVisual/facades-apres-20261226-205305-795976/Large.csv
```

Dossiers locaux des captures, journaux, CSV et JSON

- `Saved/QAVisual/facades-avant-20261226-205223-405173`
- `Saved/QAVisual/facades-apres-20261226-205305-795976`
- `Saved/ComparatifFacades51.html`

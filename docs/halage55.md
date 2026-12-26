# Livraison du halage · U41Nanite

La campagne espace les mises à jour des poses des unités à plus de 130 et 220 m de la caméra et celles des passants à plus de 105 m. Les ombres des squelettes d’unités s’arrêtent à 185 m. Les déplacements et cycles restent continus. -SansBudget55 désactive ces trois réglages. Les attelages réutilisent les sphères unitaires et génèrent leurs indices seulement à la création des sections. Les contacts et cordages restent calculés sur la piste.

## Mesures

La commande `python -B Tools/mesurerConvoi55.py Perf55` utilise une copie fraîche du paquet sous Saved/Perf55/Windows. Le contrôle lance alternativement -VueHalage50 et -VueHalage50 -Convoi55 en campagne. Il compare le tour et la distance cumulée des navires sur les rails aux images 120 et 350. Les trois essais mobiles progressent de 14 ou 15 tours entre ces deux relevés.

RTX 2070 SUPER, 1600 × 900, Élevé 77 %, VSM 2048 pages et Lumen logiciel. Chaque prise mesure 240 images après 120 de chauffe. Seuil strict par prise de 16,67 ms au P95. Le précédent maximum à l’arrêt était de 17,452 ms. Les résultats varient selon la charge du PC. La marge minimale observée est de 0,160 ms.

| Vue | Médiane ms | P95 ms | FPS moyens | ShadowDepths P95 ms | Lumen ScreenProbeGather P95 ms |
|---|---:|---:|---:|---:|---:|
| Fixe 1 | 12,250 | 14,256 | 79,83 | 3,228 | 1,190 |
| Fixe 2 | 12,867 | 16,510 | 75,90 | 3,200 | 1,129 |
| Fixe 3 | 12,130 | 14,320 | 80,84 | 3,337 | 1,133 |
| Mobile 1 | 12,375 | 14,759 | 79,47 | 3,262 | 1,122 |
| Mobile 2 | 12,426 | 14,035 | 79,64 | 3,298 | 1,131 |
| Mobile 3 | 11,942 | 14,480 | 82,29 | 3,278 | 1,173 |

## Installation et contrôles

Binaire Win64 C86C7F44C9CC54B83E6A9E7582DA7249538749637D9B33B6A8E062654FCCBCEB. Les 156 fichiers du paquet correspondent par SHA-256 à Builds/U41Nanite/Windows. La sauvegarde du joueur correspond à la copie de sécurité sous Saved/Perf55/AvantBureau.

Trois lancements hors écran via le raccourci Les Royaumes du Seuil.lnk avec sortie normale et sans LogMaterial Warning ou Error. Les captures BureauMenu, BureauConvoi et BureauSortie sous Saved/Perf55 vérifient le menu, la campagne en mouvement, le jalon 8/12 chaîne fermée et l’alerte de sortie. Le contrôle distinct -TestHalage50 confirme 12/12, rupture, brèche et secteur libéré. Ces prises à cadence fixe sont séparées des mesures GPU.

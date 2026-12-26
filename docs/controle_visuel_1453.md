# Campagne 1453 · Contrôle de lisibilité

## Verdict du paquet livré

Les neuf P95 passent le seuil de 16,67 ms. Le plus haut atteint 13,004 ms sur la deuxième prise du halage, soit 3,666 ms de marge. La validation visuelle reste partielle. Aucun test de bataille massive ou de stabilité prolongée n’est inclus.

Révision 63bb4f2, Win64 Development 610F2ED78B2CABB5654C07FCB8B4A1D6EE1C311B8481C23F289B01579AACA5D0. UE 5.9, RTX 2070 SUPER, pilote 610.88, D3D12 SM6, 1 600 × 900. Élevé, TSR 77 %, VSM 2 048 pages, Lumen logiciel, aucun limiteur. Chaque prise élimine 120 images de chauffe et en mesure 240. Les neuf prises totalisent 2 160 images retenues. Une compilation Win64 d’un autre agent a pu solliciter le processeur pendant les mesures.

Proche et Large montrent la Vallée des Cyprès. La vue de campagne Halage50 fige la simulation au jalon 8/12 avec chaîne fermée. Elle évalue le coût du rendu du convoi à l’arrêt. Le HUD est retiré pendant les mesures et rétabli dans les vues de contrôle.

| Vue | Médiane agrégée | P95 agrégé | P95 maximal par série | FPS moyens |
|---|---:|---:|---:|---:|
| Proche | 10,487 | 11,622 | 12,011 | 94,87 |
| Large | 8,513 | 9,875 | 10,334 | 115,20 |
| Halage50 | 9,555 | 11,569 | 13,004 | 102,57 |

### Relevés par série

Temps en millisecondes. Les colonnes GPU indiquent le P95 de chaque compteur. Les temps de ShadowDepths, LumenScreenProbeGather, LumenReflections et LumenSceneLighting peuvent se chevaucher.

| Vue | Série | Médiane | P95 | GPU | ShadowDepths | Sondes | Reflets | Éclairage | FPS moyens |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Proche | 1 | 10,391 | 11,241 | 9,959 | 3,302 | 0,902 | 0,205 | 0,212 | 96,160 |
| Proche | 2 | 10,459 | 11,263 | 9,961 | 3,301 | 0,901 | 0,206 | 0,212 | 95,650 |
| Proche | 3 | 10,760 | 12,011 | 10,939 | 3,882 | 1,219 | 0,206 | 0,216 | 92,860 |
| Large | 1 | 8,319 | 9,034 | 7,722 | 1,355 | 0,839 | 0,154 | 0,190 | 119,710 |
| Large | 2 | 8,658 | 9,715 | 7,720 | 1,361 | 0,841 | 0,153 | 0,192 | 114,350 |
| Large | 3 | 8,819 | 10,334 | 8,565 | 1,690 | 1,167 | 0,156 | 0,192 | 111,810 |
| Halage50 | 1 | 9,561 | 10,654 | 8,520 | 1,226 | 0,921 | 0,147 | 0,196 | 103,880 |
| Halage50 | 2 | 9,979 | 13,004 | 8,528 | 1,232 | 0,928 | 0,149 | 0,196 | 96,230 |
| Halage50 | 3 | 9,169 | 10,240 | 9,127 | 1,548 | 0,912 | 0,149 | 0,195 | 108,350 |

## Audit et journaux

- Autotest et inspection des neuf PNG réussis. Audit Unreal de campagne en lecture seule sur neuf GLB et neuf maillages. Code 1 pour trois écarts. Galata_Ornement est opaque sans usage Nanite sur le maillage audité. La tour de la carte 3 passe par TourDeGalata dans Galata52.inl. GalereAmirale et Felouque n’ont qu’un seul LOD chacune.
- Les 18 occurrences historiques exactes de LogAutomationTest sont recopiées dans `Saved/Controle1453/demarrage-18.log`. Les originaux restent intacts. Zéro LogMaterial Warning/Error sur le journal éditeur et sur les neuf mesures et les cinq captures du paquet. Toutes les quatorze sorties du jeu rendent 0.
- Le test de simulation RTS_DOUBLE confirme la brèche avant le grand mur. Le test de campagne du paquet (`Saved/CoteTestHalage50.log`) vérifie le tir sur ancre, le passage, les douze livraisons, la sape et la libération. Les états finaux de ce test sont calculés dans des copies de simulation.

## Lecture du siège

Les embrasures sombres se distinguent des bandes claires. Les tours et l’écart de hauteur permettent de séparer les deux enceintes. Les vues Bombarde et Ouverture ne montrent pas de disparition du bloc maritime et ne suffisent pas à certifier le résultat d’un tir.

### Témoins de dégâts et de chaîne

Pour éviter de changer le jeu, une archive locale de 63bb4f2 a été compilée séparément sous Saved/Controle1453/Temoin. Le rendu reçoit une copie du rempart à 100 %, 70 %, 35 % et 0 %. Les captures aux images 85, 120, 155 et 255 montrent le même angle. Aucun PV simulé n'est écrit dans la partie. Les gardes du témoin restent donc sur place au-dessus des brèches. En jeu, le contrôle MurIntact retire le guetteur. Le masque de visibilité de la chaîne est testé à part. Ces images ne sont pas chronométrées.

| Cible en coordonnées locales | 70 % | 35 % | 0 % | Lecture |
|---|---:|---:|---:|---|
| Avant-mur (22,44) | 0,00 % | 0,01 % | 14,14 % | Passage évident à zéro |
| Théodose (27,44) | 0,00 % | 0,01 % | 2,46 % | La tour masque le tronçon |
| Porte de Saint-Romain (26,47) | 0,01 % | 0,01 % | 26,23 % | Brèche claire, porte peu différenciée à distance |
| Maritime (63,37) | 0,02 % | 0,00 % | 12,71 % | Ouverture visible depuis la mer |

Les pourcentages dans le tableau indiquent la fraction de pixels qui changent d’au moins 32 niveaux sur un canal RVB par rapport à l’état intact, dans le carré central de 400 × 400 pixels. Cette mesure inclut le mouvement résiduel. Les quatre journaux confirment les phases 1, 2 et 3. Les deux états intermédiaires sont visuellement trop proches. Priorité à un parement ébréché à 70 %, puis à une rupture de la ligne des créneaux à 35 %. Tester à nouveau depuis la mer et le fossé.

Les maillons sont visibles en plan rapproché et difficiles à détacher de la mer au zoom du convoi. L’ouverture masque toute la chaîne en laissant le poteau de rive. Un reste de maillon ou une éclaboussure à l’ancrage rendrait la rupture plus explicite. Voir `Saved/Controle1453/Galerie.html` pour comparer les états.

Les quatre coques sur la piste sont repérables grâce aux voiles claires. Dans l’ombre de la tour, le fond des coques et les rondins se confondent. Aucun attelage identifiable sur le paquet livré. Le HUD affiche « Galata · 8/12 navires » en même temps que « Percer la première enceinte ». La vue figée ne déclenche pas d’alerte de sortie ou de raid. Sur la version de travail ultérieure de l’agent siège, les captures Siege53-Raid et Siege53-Sortie confirment les deux alertes et RTS_TEST 1. Le raid annonce les six secondes de blocage en haut à gauche et au centre. Au premier navire livré, la sortie affiche 1/12 et les renforts génois. Le texte central est petit, en particulier sur les toits. Les chronométrages ne couvrent pas ces nouvelles vues.

## Reproduction

Dans le projet avec l’installation U41Nanite, préparer une copie neuve de son dossier Windows sous Saved/Controle1453/Windows en excluant les Saved du joueur. Conserver les résultats antérieurs à part. Le pilote restaure le profil de test. Il utilise les commandes et lecteurs CSV de qa_visual_benchmark.py, avec traitement CSV sans thread séparé et fermeture différée à 13 s. Un échec du budget ou une sortie anormale renvoie un statut non nul.

```powershell
python -B Tools/qa_visual_audit.py --self-test
python -B Tools/qa_visual_audit.py --sources
python -B Tools/qa_visual_audit.py --galata --light-editor
python -B Tools/controleSiege53.py
1..3 | ForEach-Object {
  $s = "Saved/Controle1453/Serie$_"
  python -B Tools/qa_visual_benchmark.py --read "$s/Proche.csv" "$s/Large.csv" "$s/Halage50.csv"
  python -B Tools/qa_visual_audit.py --campaign-log "$s/Halage50.log"
}
```

Données locales dans `Saved/Controle1453/Serie1` à `Serie3`. Audit dans `Saved/QAVisual/audit-20261226-210145-357145`. Le jeu livré, les graphes, la spline, la simulation et les boucles FeedCell restent inchangés.

## Nouveau paquet commun en préparation

Contrôle indépendant du lot siège et terrain (a0354d1 et e183962), Win64 9F0D66305769671AA2925BD009AACAC79E4920F84C217D3BCDD69C281F4CDBD5. Les tests de la version de travail après correction du port confirment la porte graphique de Saint-Romain (26,47), le raid au tour 365, l’alerte au tour 549 et la libération à 12/12. Dans Sol53VueHalage50, six tireurs se distinguent au départ. Le contraste reste faible au niveau du bois et les 48 points de contact ne prouvent pas la présence de 48 animaux. Le journal confirme zéro emplacement bloqué. La galerie distingue les captures de développement du paquet livré et des témoins simulés.

Mesures sur une copie de Saved/Sol53Export/Windows sous Saved/Controle1453/Lot53/Windows avec le même protocole et l’option `--lot53`. Chaque vue totalise 720 images utiles. Le P95 maximal se lit sur les trois séries de chaque cadrage.

| Vue | Série | Médiane | P95 | GPU | ShadowDepths | Sondes | Reflets | Éclairage | FPS moyens |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Proche | 1 | 10,375 | 11,026 | 9,966 | 3,309 | 0,900 | 0,208 | 0,211 | 96,180 |
| Proche | 2 | 10,406 | 11,074 | 9,966 | 3,312 | 0,901 | 0,209 | 0,210 | 95,990 |
| Proche | 3 | 10,366 | 10,851 | 9,938 | 3,309 | 0,903 | 0,209 | 0,210 | 96,310 |
| Large | 1 | 8,295 | 8,764 | 7,716 | 1,356 | 0,836 | 0,155 | 0,191 | 120,220 |
| Large | 2 | 8,482 | 9,113 | 7,717 | 1,357 | 0,836 | 0,156 | 0,191 | 117,640 |
| Large | 3 | 8,243 | 8,757 | 7,715 | 1,354 | 0,836 | 0,158 | 0,192 | 120,630 |
| Halage50 | 1 | 9,318 | 9,975 | 8,819 | 1,201 | 0,908 | 0,145 | 0,197 | 107,240 |
| Halage50 | 2 | 9,326 | 10,001 | 8,850 | 1,206 | 0,910 | 0,148 | 0,194 | 107,290 |
| Halage50 | 3 | 9,299 | 9,792 | 8,857 | 1,208 | 0,910 | 0,146 | 0,196 | 107,470 |

- Proche avec une médiane de 10,382 ms, un P95 agrégé de 10,979 ms et un maximum des P95 de 11,074 ms (96,16 FPS moyens).
- Large avec une médiane de 8,316 ms, un P95 agrégé de 8,927 ms et un maximum des P95 de 9,113 ms (119,48 FPS moyens).
- Halage50 avec une médiane de 9,312 ms, un P95 agrégé de 9,946 ms et un maximum des P95 de 10,001 ms (107,33 FPS moyens).

Neuf sorties normales et zéro LogMaterial Warning/Error sur ce second paquet. Aucun déploiement depuis la branche QA.

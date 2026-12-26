# Constantinople 1453 · Contourner la chaîne

## Jouer la mission

Depuis la campagne, sélectionner une galère ou une felouque du joueur et faire un clic droit sur le chemin de rondins ou sur l’eau intérieure de la Corne d’Or tant que la chaîne est tendue. L’approche depuis la mer de Marmara reste soumise au trajet naval. Utiliser le chantier naval pour compléter la flotte. Une coque doit atteindre la sortie vivante. Une réservation est rendue si une coque sombre ou si son ordre est annulé avant la traction. La flotte d’essai de douze navires est réservée au diagnostic.

L’objectif de halage compte douze navires distincts. Le stade **8/12** de la référence est une étape intermédiaire. Un ordre sur la chaîne cible la courtine d’ancrage et permet de rouvrir le chenal par bombardement. Cette voie directe ne crédite aucune traversée terrestre. Après cette ouverture, viser la piste pour continuer le halage. Le douzième passage lève aussi le barrage.

Pour saper les murailles maritimes, détruire une section de la façade nord de la ville à l’ouest de l’ancrage. Une brèche préalable est conservée. Le secteur est libéré quand les deux objectifs sont remplis. Cela préserve l’objectif principal du palais et la limite de quinze minutes. La campagne bénéficiait déjà d’une exclusion des sauvegardes solo, qui reste en place.

## Repères

Grille 500 × 375 (1 500 × 1 125 m). Une case vaut 300 cm. Ajouter (52, 21) aux couples locaux du tableau pour obtenir la grille globale. L’axe Y croît vers le sud. La mer est à 0 cm. La surface continue couvre le fond visuel jusqu’à −14 m. La grille de simulation conserve les hauteurs côtières pour le calcul des rampes. Le terrain procédural utilise 1 009 × 1 009 sommets, marge visuelle de cinq cases incluse. La résolution est définie par FPlan50::Echantillons. Le paramètre -Relief2017 sélectionne 2 017 × 2 017 sur le même composant de terrain. Cette option demande un nouveau contrôle de mémoire et de temps de construction. La sélection des eaux repose sur les cases réellement navigables de la carte de campagne. Les masques de `FPlan50::Zones` sont combinables avec `Dans(I, EZone50::...)`.

| Zone | Définition locale sur la carte de jeu |
|---|---|
| Bosphore | Eaux orientales du détroit et de son entrée jusqu’au raccord méridional |
| Corne d’Or | Eau intérieure du côté négatif de CoteChaine hors barrage, x < 85, −16 ≤ y < 37 |
| Marmara | Eaux au sud du détroit et baie du camp occidental |
| Galata | Terre entre x 50 et 86, y −7 à 14. Tour à (69,7) |
| Couloir | Rayon de 900 cm autour de l’axe, de (91,1) à (59,14) |
| Théodose | Indices de la double enceinte dans `FPaysage::Theodose`, distincts de la ligne maritime |

Le barrage relie (85,10) à (54,37) sur 123,3 m. Les cases touchées par le segment, même en coin, sont fermées dans `Navigable` tant que le verrou est actif. Le point sud reprend les PV et les impacts de la courtine existante. Les sections de la sape sont les vrais remparts de y 37, x 43 à 79. Le terrain n’est pas transformé en eau pour simuler le contournement.

## Mouvement et rendu

Les neuf points locaux sont (91,1), (85,1), (78,-3), (70,-5), (62,-3), (56,3), (56,8), (58,12), (59,14). La spline de Catmull-Rom uniforme est échantillonnée en 192 segments. `Plan50.Axe` contient les positions monde en cm après raccord au relief et `Abscisses` les distances 3D cumulées. Pour le masque des berges, utiliser XY en cm et réserver 1 080 cm autour de l’axe. Deux passes bornent la pente longitudinale à 0,305 (16,96°). Les rondins suivent le profil à pas de 78 cm, les maillons suivent la diagonale. Les seuils de début du fondu restent 5 000, 6 100 et 7 800 cm. Rejouer Tools/FoliageGrounding/TestCoast.cpp depuis la racine pour contrôler les trois budgets et la marge de 180 cm au-delà de la piste. Le composant `Chaine50` utilise le matériau existant `M_Relief`. Les coques sont les acteurs existants de GalereAmirale et Felouque.

| État | Déclencheur et sortie |
|---|---|
| Approche | Ordre accepté et route navale valide vers le Bosphore. Un autre ordre valide peut annuler l’approche. |
| Attente | Le navire attend que la cale soit dégagée. Espacement minimum de 28,5 m sur la piste. |
| Traction | 30 cm par pas à 5 Hz, soit 1,5 m/s contre 3,6 ou 5,1 m/s sur l’eau. La pente suit la tangente sur 5,6 m. Les nouveaux ordres ne peuvent détourner la coque sur la terre. |
| Mise à l’eau | Les 7,4 derniers mètres ramènent la coque à la mer. Les pertes en transit ne rapportent aucun point. |
| Libre | Passage compté une seule fois à la sortie, puis dégagement vers un mouillage et retour à la navigation normale. |

## Contrat HUD et mini-carte

Aucun dessin HUD ajouté dans cette intervention. Lire les données de `FEmpire::Halage50` en campagne seulement, en réinitialisant les valeurs mises en cache à chaque partie.

| Élément | Source et comportement attendu |
|---|---|
| Compteur | Afficher `Passes.Num() / Objectif` après chaque changement, cocher à douze. |
| Icône de chaîne | `Fermee` choisit cadenas fermé ou ouvert. Position sur `FPlan50::Case(70,23)`. PV de `Murs[Plan.Ancre]` pour le tir sur le point d’amarrage. |
| Ping | À chaque changement de `Revision`, récupérer `Ping` (index de case global). Convertir en (I % FPlan50::Largeur, I / FPlan50::Largeur). La première indication vise le départ, les suivantes la sortie ou la courtine. |
| Sape et secteur | Cocher la seconde ligne sur `Breche`, annoncer la libération au front montant de `SecteurLibre`. |
| Tracé et mouvement | Projeter `Plan.Axe` sur la mini-carte. Pour un navire en transit, lire `Convoi[Id].Etat` et son avancement `S / Plan.Abscisses.Last()`. |

## Validation

Exécutable Development Win64 dans le paquet temporaire. Ajouter à la commande de jeu `-EssaiRTS -Campagne -SansHUD -benchmark -benchmarkseconds=4 -fps=30 -nosound -windowed -ResX=1600 -ResY=900`, puis choisir une vue.

- `-Galata` garde le cadrage de la vieille ville pour comparaison avec la version antérieure.
- `-VueHalage50` prépare un convoi de douze galères en mer sur une copie de la mission. La simulation avance jusqu’au huitième passage et fige le cadrage de référence. Attendre `HALAGE50 zones=6 points=193` et `HALAGE50 jalon=8/12 verrou=1`.
- `-TestHalage50` vérifie le verrou sur le chemin naval, la réouverture sous les tirs, le convoi, l’inclinaison des coques et la destruction d’une courtine. Attendre `HALAGE50 OK 12/12 pente=1 chaine=0 breche=1 secteur=1`, `RTS_PORT 1` et `RTS_TEST 1 civ=0 map=3`. Les galères en supplément sont créées uniquement dans l’essai. La simulation normale garde ses deux bateaux de départ.

Sur la version de référence d52f58e, le journal de campagne Galata contient déjà des avertissements d’usage Nanite portant sur 37 matériaux. La campagne utilise alors des matériaux de substitution. Une comparaison visuelle définitive exige le traitement de ces ressources en dehors du périmètre de la carte. Les graphes partagés et les outils QA restent inchangés par cette intervention.

L’essai Win64 du 26 décembre 2026 lancé via le raccourci Bureau a confirmé le verrou, la destruction de l’ancrage, le refus du treizième ordre, la place récupérée après perte, l’annulation et les deux jalons. La huitième galère est arrivée au pas 1 172 et la douzième au pas 1 560 de la simulation de contrôle. La sape a libéré le secteur. La régression du port et l’assaut du palais passent également. Les éléments de preuve locaux sont `Saved/Halage50-Bureau.log` et `Saved/Halage50-Bureau.png`. Voir [l’audit avant et après](absence_agent3_report.md).

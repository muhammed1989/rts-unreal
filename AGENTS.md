# Les Royaumes du Seuil

## Installation Windows unique

Le producteur veut une seule installation dans `Builds/U41Nanite/Windows`. Le raccourci du Bureau pointe directement sur `RoyaumesDuSeuil.exe` dans ce dossier. Conserver ce chemin pour toutes les livraisons, quel que soit le numéro du jalon. Ne pas créer de dossier de version supplémentaire dans `Builds`.

Pour une mise à jour, utiliser `./Escarmouche.ps1 -Exporter`. Les chemins et la copie sont définis dans `Tools/Installation.ps1`. Effectuer les essais isolés sous `Saved`. Préserver `Windows/RoyaumesDuSeuil/Saved`, les sauvegardes, les réglages, les lanceurs, l’archive de conservation et le rapport. Ne jamais nettoyer l’installation par une synchronisation miroir.

## Coordination

Le titre retenu par le producteur est **Les Royaumes du Seuil**. Le projet Unreal 5.9 est `RoyaumesDuSeuil.uproject`. Voir la section Coordination du projet dans le README pour les branches de référence Godot.

Avant de travailler à plusieurs sur le même élément, annoncer la branche et les fichiers concernés aux autres agents. Transmettre les changements de nom ou de direction artistique et vérifier leur intégration dans les deux moteurs. Conserver les branches distinctes jusqu’à validation de la fusion par le producteur.

Les fichiers GLB et le placement de la scène résident dans `SourceArt`. Les fichiers générés dans `Content/Seuil` et les captures de `Saved/Seuil` sont locaux. Vérifier `python Tools/validate.py`, lancer les vues concernées et identifier le moteur utilisé pour les captures. Une scène de comparaison statique ne démontre pas le fonctionnement de la simulation.

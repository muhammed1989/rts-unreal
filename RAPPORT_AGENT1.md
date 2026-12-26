# Rapport de nuit — Agent 1, combat U41

Le producteur a autorisé le combat seul sans les deux guides absents. Aucune modification de géométrie, audio, IA, carte, interface ou civilisation par ce lot. Les coûts, les plans et les autres missions du premier cahier des charges ne sont pas certifiés ici.

## Diagnostic et correction

La portée de mêlée se fondait sur la case de départ pendant une interpolation. Une cible à 1,75 case pouvait donc être considérée adjacente. Le test vérifie ce cas avant de ramener la cible au contact. La distance réelle complète désormais le contrôle de grille contre les unités mobiles. La portée spécifique des bâtiments reste inchangée. Aucun défaut d’AnimNotify démontré.

- Source/Seuil/Regles.h et Regles.cpp définissent FImpact41 et centralisent les pertes de PV. FEmpire::OnCombatHit liste les impacts du pas courant avec type, position grille, PV avant et après, tour. Lire après chaque Pas. Les projectiles déclenchent un impact à la résolution des dégâts. Une cible abritée est aussi exclue des dégâts de zone.
- Source/Seuil/Marine.cpp utilise le même traitement sur navires et remparts.
- Source/Seuil/Combat41.inl et Osmanli30.inl ajoutent le duel de régression à la commande de test existante.

## Vérification

1. Compilation Unreal Win64 Development réussie. Saved/BuildCombat41.log indique Result: Succeeded.
2. Exécutable Combat41.exe dans Builds/U40/Windows/RoyaumesDuSeuil/Binaries/Win64 avec -EssaiRTS -Osman30 -Strategie30 -Combat41 -Vallee=0 -RenderOffscreen -nosound. Code de sortie 0. Saved/Combat41.log indique RTS_TEST 1 Osman30.
3. OnCombatHit(type, location) visible. 15 impacts dans le duel automatisé Agir avec les fiches du jeu. Premier coup de cavalerie 120 → 103, première riposte 135 → 121. Tour 43, fantassin 1 → 0, cavalier 37. Égalité vérifiée à chaque tour entre pertes de PV et impacts. Aucun impact hors de portée ou après décès.
4. Tools/validate.py réussi, 73 instances et 4 caméras. Aucun contrôle visuel image par image du contact des armes. Les voies navales et les zones ne sont pas testées individuellement par le duel. L’exécutable de lancement U40 reste intact.

## Avertissements

Aucune erreur relevée dans le journal du test. 62 avertissements LogMaterial, dont des matériaux sans indicateur Nanite pouvant afficher le matériau par défaut, et un avertissement LogToolsetRegistry pour PerfToolset.CsvProfilerToolset. Hors périmètre combat. Les résultats audio et artistiques relèvent des rapports séparés.

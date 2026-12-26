# Hygiène de compilation et prairie hors siège

Contrôle du 26 décembre 2026 sur `ottomans-batiments`, Unreal 5.9, Win64 Development Editor. Référence des sources pour vérifier les différences locales après le passage de l’agent campagne, `c1f7ecb`.

## Résultat

**Compilation réussie, 12 actions, zéro C4305** dans `Saved/AbsenceAgent1-Build.log`. Les unités de compilation Frontiere et Paysage ont bien été recompilées et le module éditeur lié. Pas de cuisson, d’export, de lancement du jeu ni de modification de l’installation Bureau. Aucune intervention sur les objectifs, la simulation, le réseau, les réglages, DXR, Nanite ou les plugins. Aucun merge.

### Fichiers touchés

Le journal antérieur `Saved/V48-Build.log` contient 393 C4305 dans sa partie éditeur, tous avant la ligne 1214. Les deux en-têtes sont chacun compilés trois fois. Les précédents relevés de compilation ne sont pas cumulés avec cette référence. Les journaux d’export sont exclus.

| Sous Source/Seuil | Diagnostics V48 | Constantes corrigées |
|---|---:|---:|
| Atlas42.inl | 103 | 103 |
| Courbes44.inl | 56 | 56 |
| Frontiere.cpp | 11 | 11 |
| Laine.h | 9 | 3 |
| Patine45.inl | 27 | 27 |
| Paysage.cpp | 20 | 20 |
| Relief45.inl | 32 | 32 |
| Rives44.inl | 38 | 38 |
| SiegeFX.h | 88 | 88 |
| Units46.h | 9 | 3 |
| **Total** | **393** | **381** |

Le seul autre fichier livré est `docs/absence_agent1_report.md`. Les corrections ajoutent uniquement le suffixe `f` à des arguments constants de rendu déjà convertis en float (teintes, effets et tracés du HUD). Contrôle des 84 lignes par position du diagnostic et vérification octet par octet contre Git après normalisation CRLF. Pour les 381 valeurs, le float obtenu par `ucrtbase.strtof` est identique sur 32 bits à la conversion du double en float. Aucune expression de calcul modifiée ni désactivation d’avertissement. Risque résiduel faible, sans essai de partie ou de synchronisation réseau dans cette passe.

### Diagnostics externes conservés

- **Fab** apparaît une fois dans la compilation de contrôle, comme dans V48. UBT signale une dépendance non déclarée. Dans le moteur, `Plugins/Fab/Source/FabToolset/FabToolset.Build.cs` référence `ToolsetRegistry` et `Plugins/Fab/Fab.uplugin` le liste avec `Enabled: false`. Cela n’a pas bloqué la liaison. Ne pas modifier le moteur partagé.
- **PerfToolset** apparaît au lancement, notamment dans `Saved/Halage50-Mission.log`. Le registre refuse `PerfToolset.CsvProfilerToolset` avec `invalid tool list`. L’outil enregistré peut être indisponible. Des CSV ont été produits par ailleurs, sans preuve de lien avec les sorties anormales de Galata. Aucun nouvel essai du moteur en exécution ici.
- Sur le relevé des fichiers `*Build*.log` et `Halage50*.log` à la racine de Saved, cinq occurrences Fab et sept PerfToolset, sauvegarde de journal comprise. Elles ne représentent pas douze erreurs différentes. Aucune dépendance directe à ces modules dans Source ou le fichier projet.

## Contrats de placement hors siège

**Le chemin actif est cohérent.** `Tools/FoliageGrounding/HismAdapter.h` reste expérimental. Aucun appel à `FeedCell` dans Source. Les exclusions de campagne et la spline ne sont pas injectées dans les cartes libres.

| Contrat | Vérification et risques |
|---|---|
| Surface | `Modeler` remplit le terrain puis `Pilote.Surface=&Terrain` est exécuté même hors V2. La prairie est installée avant `Terrain.Envoyer`. Ne pas conserver le pointeur local au-delà de la création. |
| Coordonnées | Une case vaut 300 cm. Résolution 3, bord de 5 cases de chaque côté, largeur de ligne (Largeur + 10) × 3 + 1. `SolVisuel` interpole les triangles I-B-C et I-C-D sur la diagonale I-C. La marge couvre les décalages de ±0,5 case et les dérivées à ±0,1. |
| Masques | `FPrairie47` se désactive en siège, sous `-SansPrairie47` ou en qualité 0. La boucle exige Libre et non urbain. Les quatre voisins cardinaux définissent la lisière. L’adaptateur dépend de l’appelant pour ces filtres et la fonction `TraceSentier`. Conserver le seul lot sans collision ni influence sur la navigation. |
| Chemins | Le premier filtre à 0,18 pilote `Prairie30`. Pour les touffes, le jeu exclut au-delà de 0,30. Scatter atténue dès 0,04 et exclut dès 0,30, égalité comprise. Différence visible possible sur les accotements. |
| Eau et pente | Eau à −60 cm. Préfiltre à −49 cm sur Relief pour le jeu, sur SolVisuel pour l’adaptateur. Filtre final commun à −46 cm sur SolVisuel. Rejet si Δx² + Δy² > 27² sur une portée de 60 cm. Les deux surfaces peuvent diverger en rive. |
| Densité et ancrage | Facteur pilote 0,52 et fins de visibilité à 7 100, 9 000 et 11 200 cm. Débuts de fondu actifs à 75 %, budgets outil à 5 000, 6 100 et 7 800 cm. Racines à Z − 1,6 cm dans le jeu et Z − 2,5 cm dans Scatter. Graines, densités et échelles distinctes. Ne pas substituer l’adaptateur sans comparaison visuelle. |

**Tests isolés réussis.** TestScatter vérifie pente, eau, sentier, ancrage et stabilité des échantillons entre budgets. Ses CSV utilisent une interpolation bilinéaire, sans le dernier filtrage du jeu. Les nombres ci-dessous sont des échantillons de test. `Tools/validate.py` confirme 73 instances et 4 caméras. Ces contrôles ne mesurent ni le nombre réel de touffes ni les performances GPU.

| Carte CSV | Moyen | Haut | Épique |
|---|---:|---:|---:|
| Athènes | 8 872 | 17 815 | 26 652 |
| Istanbul | 7 450 | 14 909 | 22 342 |
| Paris | 11 666 | 23 266 | 34 905 |
| Rome | 8 784 | 17 576 | 26 234 |

## Reproduire sous PowerShell

Exécuter depuis la racine Unreal. Coordonner le créneau de compilation. Une relance incrémentale peut ignorer les sources déjà compilées. Le journal de reprise est distinct de la preuve initiale.

```powershell
Set-Location C:/Jeux/RTS-Unreal
$ErrorActionPreference='Stop'
$log="$PWD/Saved/AbsenceAgent1-Reprise.log"
& 'D:/epic games/UE_5.9/Engine/Build/BatchFiles/Build.bat' RoyaumesDuSeuilEditor Win64 Development "-Project=$PWD/RoyaumesDuSeuil.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3 -NoUBA *> $log
if ($LASTEXITCODE) { Get-Content $log -Tail 30; throw 'Build' }
Select-String -Path $log -Pattern 'Compile |warning|Result:|up to date'
if (Select-String -Path $log -Pattern 'warning C4305:' -Quiet) {throw 'C4305'}
rg -c 'warning C4305:' Saved --max-depth 1 -g '*.log' -g '!*Export*' -g '!*Cook*'
rg -in 'Warning: Plugin .Fab.|Warning: Unable to register Toolset PerfToolset' Saved --max-depth 1 -g '*Build*.log' -g 'Halage50*.log'
g++ -std=c++17 -O2 -Wall -Wextra -Werror Tools/FoliageGrounding/TestScatter.cpp -o Saved/AbsenceAgent1-Scatter.exe
if ($LASTEXITCODE) {throw 'Compilation Scatter'}
$cartes=(Get-ChildItem Content/Vallees/Libre*.csv).FullName
if ($cartes.Count -ne 4) {throw 'Jeu de cartes incomplet'}
& ./Saved/AbsenceAgent1-Scatter.exe @cartes
if ($LASTEXITCODE) {throw 'TestScatter'}
python -B Tools/validate.py
if ($LASTEXITCODE) {throw 'Validation'}
```

<details>
<summary>Vérifier les contrats de source sans exécuter Unreal</summary>

Contrôle textuel des appels, des seuils et de leur ordre. En cas de renommage, réexaminer les assertions avant de conclure à une régression.

```powershell
@'
from pathlib import Path
import re
def compact(file):
    return re.sub(r'\s+', '', Path(file).read_text(encoding="utf-8-sig"))
def check(file, *parts):
    src=compact(file)
    for part in parts:
        assert part in src, (file,part)
    return src
r='Source/Seuil/'
t='Tools/FoliageGrounding/'
check(r+'Paysage.h','Pas=300;')
check(r+'Patine45.inl','ResolutionSol=3;')
p=check(r+'Paysage.cpp','NiveauEau=-60.0;', 'Resolution=Relief45::ResolutionSol;',
        'Colonnes=(Largeur+10)*Resolution+1;', 'Lignes=(Profondeur+10)*Resolution+1;',
        'Q(X/double(Resolution)-5.0,Y/double(Resolution)-5.0)',
        'B=I+1;', 'C=I+Colonnes+1;', 'D=I+Colonnes;',
        'Terrain.Triangle(I,B,C);Terrain.Triangle(I,C,D);',
        'TraceSentier(Q,Aspect)>.3f','Z<NiveauEau+11.0',
        'Prairie.Semer(Q,Index(X,Y),I,Surface47,PiloteActif);')
pos=0
for term in ('V2=!Siege&&Relief45::Pilote(Aspect);',
             'Modeler(Sol,RocVisuel,Urbain,Aspect,Terrain,Riviere,Siege);',
             'Pilote.Surface=&Terrain;', 'Prairie.Preparer(Siege);',
             'if(Type==Libre&&!Urbain[Index(X,Y)])',
             'Touffes(Decor,Hauteur,X,Y,Aspect,Lisiere,Brins48,Prairie,Pilote,V2);',
             'Prairie.Installer(Support);','Terrain.Envoyer('):
    pos=p.index(term,pos)+len(term)
assert 'FeedCell(' not in p
check(r+'Relief45.inl','W=(Largeur+10)*ResolutionSol+1;', 'Surface->Sommets',
      'X=(P.X+5.)*ResolutionSol,Y=(P.Y+5.)*ResolutionSol','T[I+(DX>DY?1:W)]')
check(r+'Prairie47.inl','if(Siege||','if(!Niveau)return;', '7100,9000,11200',
      'Z=Sol47.SolVisuel(Q)','Z<NiveauEau+14.', 'DX*DX+DY*DY>27.*27.',
      'PiloteActif?.52f:1.f','Q*Pas,Z-1.6','SetCanEverAffectNavigation(false)')
check(t+'HismAdapter.h','Terrain.SolVisuel(FVector2D(U,V))','Exclusion(FVector2D(U,V))',
      'S.z+2.5<-46.', 'Pilot?.52:1.', 'B.candidates==0')
check(t+'Scatter.h','7100','9000','11200','h<-49.', 'Smooth(.04,.30,wear(u,v))',
      'dx*dx+dy*dy>27.*27.', 'u*300.,v*300.,h-2.5')
print("OK contrats hors siege")
'@ | python -B -
if ($LASTEXITCODE) {throw 'Contrats'}
```

</details>

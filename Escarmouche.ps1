[CmdletBinding()]
param([string]$Moteur='D:/epic games/UE_5.9',[switch]$Exporter,[switch]$Tester)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$project=Join-Path $PSScriptRoot 'RoyaumesDuSeuil.uproject'
$bin=Join-Path $Moteur 'Engine/Binaries/Win64'
& "$Moteur/Engine/Build/BatchFiles/Build.bat" RoyaumesDuSeuilEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4 -NoUBA
if($LASTEXITCODE){throw 'Compilation'}
if(!(Test-Path 'Content/SeuilU2/Modeles/Hall')){
    & ./Ouvrir.ps1 -Preparer -Moteur $Moteur
}
if(!(Test-Path 'Content/SeuilU2/Frontiere.umap')){
    $p=Start-Process -FilePath "$bin/UnrealEditor-Cmd.exe" -WindowStyle Hidden -PassThru -Wait -ArgumentList @(('"' + $project + '"'),'/Engine/Maps/Entry',('-ExecutePythonScript="' + $PSScriptRoot + '/Tools/vallee.py"'),'-unattended','-nosound','-nop4','-RenderOffscreen','-NoLiveCoding')
    if($p.ExitCode -or !(Test-Path 'Content/SeuilU2/Frontiere.umap')){throw 'Import du niveau'}
}
foreach($script in @('atelier','parvis','armatures','rivage','cites','mahalle','port','ateliers15','import16','import19','import29')){
    $cible=if($script -eq 'import29'){'Corps29/M_Damas.uasset'}elseif($script -eq 'import19'){'Civils/KonakCivil/StaticMeshes/KonakCivil.uasset'}elseif($script -eq 'import16'){'Arsenal/JanissaireOrta/SkeletalMeshes/JanissaireOrta.uasset'}elseif($script -eq 'ateliers15'){'Ateliers/Orta/SkeletalMeshes/Orta.uasset'}elseif($script -eq 'atelier'){'Atelier/M_Mouvement.uasset'}elseif($script -eq 'armatures'){'Armatures/M_Habit.uasset'}elseif($script -eq 'port'){'Port/MaisonBleue/StaticMeshes/MaisonBleue.uasset'}elseif($script -eq 'mahalle'){'Mahalle/Cesme/StaticMeshes/Cesme.uasset'}elseif($script -eq 'cites'){'Cites/Cathedrale/StaticMeshes/Cathedrale.uasset'}elseif($script -eq 'rivage'){'Atelier/M_Courant.uasset'}else{'Atelier/Parvis/StaticMeshes/Parvis.uasset'}
    if(!(Test-Path "Content/SeuilU2/$cible")){
        $p=Start-Process -FilePath "$bin/UnrealEditor-Cmd.exe" -WindowStyle Hidden -PassThru -Wait -ArgumentList @(('"'+$project+'"'),'/Engine/Maps/Entry',('-ExecutePythonScript="'+$PSScriptRoot+'/Tools/'+$script+'.py"'),'-unattended','-nosound','-nop4','-RenderOffscreen','-NoLiveCoding')
        if($p.ExitCode -or !(Test-Path "Content/SeuilU2/$cible")){throw "Import de $script"}
    }
}
if($Exporter){
    & "$Moteur/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Game/SeuilU2/Frontiere -stage -pak -archive "-archivedirectory=$PSScriptRoot/Builds/U41Nanite" -unattended -utf8output -noeditorcompile -nocompileeditor -iterative
    if($LASTEXITCODE){throw 'Export Windows'}
    Copy-Item Tools/Fluide.cmd Builds/U41Nanite/Windows/Fluide.cmd
    Copy-Item Tools/Assaut.cmd Builds/U41Nanite/Windows/Assaut.cmd
}
if($Tester){
    $exe="$PSScriptRoot/Builds/U41Nanite/Windows/RoyaumesDuSeuil.exe"
    foreach($n in 0..7){
        $log="$PSScriptRoot/Saved/Controle$n.log"
        $mode=if($n -eq 7){'-Campagne -Groupes'}else{'-Serie'}
        $p=Start-Process -FilePath $exe -ArgumentList @('-EssaiRTS',$mode,'-Traverse',"-Peuple=$($n%3)","-Vallee=$n",('-abslog="'+$log+'"'),'-nosound','-unattended','-windowed','-RenderOffscreen','-benchmark','-fps=30','-benchmarkseconds=5') -WindowStyle Hidden -Wait -PassThru
        if($p.ExitCode -or !(Test-Path $log) -or (Select-String 'RTS_NO_SKIN|RTS_NO_BONE|RTS_SITE_ABSENT|RTS_MESH' $log -Quiet) -or !(Select-String 'RTS_SKIN Batelier bones=18' $log -Quiet) -or !(Select-String 'RTS_RALLIEMENT 1' $log -Quiet) -or !(Select-String 'RTS_PORTRAITS 19' $log -Quiet) -or !(Select-String 'RTS_TEST 1' $log -Quiet) -or !(Select-String 'RTS_IDLE end=1' $log -Quiet) -or ($n -lt 7 -and @(Select-String 'RTS_SERIE .*age=4 end=[01]' $log).Count -ne 3)){throw "Echec sur carte $n"}
        if($n -eq 7 -and (!(Select-String 'RTS_MIXTE ctrl1=1 effectif=8' $log -Quiet) -or !(Select-String 'RTS_CALE depart=2 chantiers=2 production=3 garnison_en_place=1' $log -Quiet))){throw 'Groupes ou chantiers en échec'}
        if($n -eq 7 -and (!(Select-String 'RTS_DOUBLE 1' $log -Quiet) -or !(Select-String 'RTS_RIPOSTE 1' $log -Quiet) -or !(Select-String 'RTS_CANON stable=1 coups=16' $log -Quiet) -or !(Select-String 'RTS_DETROIT nord=1 corne=1' $log -Quiet) -or @(Select-String 'RTS_RUE .*atteint=1' $log).Count -ne 5 -or !(Select-String 'RTS_PORT 1 murs=' $log -Quiet))){throw 'Traversee des quartiers et du port impossible'}
        Select-String 'RTS_' $log|ForEach-Object {$_.Line}
    }
    foreach($essai in 'Production18','Caserne18'){
        $log="$PSScriptRoot/Saved/Controle$essai.log"
        $p=Start-Process -FilePath $exe -ArgumentList @('-EssaiRTS','-Campagne',("-"+$essai),'-Positions',('-abslog="'+$log+'"'),'-nosound','-unattended','-windowed','-RenderOffscreen','-benchmark','-fps=30','-benchmarkseconds=4') -WindowStyle Hidden -Wait -PassThru
        $ouvrier=$essai -eq 'Production18'
        $modele=if($ouvrier){'Worker'}else{'Guard'}
        $sortie=if($ouvrier){'RTS_SORTIE devant=1'}else{'RTS_GARDE_SORTIE 1'}
        $pose=Select-String "POSE [0-9]+ $modele 0 " $log |Select-Object -Last 1
        if($p.ExitCode -or !$pose -or $pose.Line -notmatch 'move=0\.0 tool=0\.0' -or !(Select-String $sortie $log -Quiet) -or !(Select-String 'RTS_PROGRES type=1 taux=[1-9]' $log -Quiet)){throw "Sortie ou animation incorrecte dans $essai"}
        if($ouvrier -and !(Select-String 'RTS_PROGRES type=0 taux=[1-9]' $log -Quiet)){throw 'Progression du bâtiment absente'}
    }
}
if(!$Exporter -and !$Tester){
    Start-Process -FilePath "$bin/UnrealEditor.exe" -ArgumentList @(('"'+$project+'"'),'-game','-windowed','-ResX=1600','-ResY=900')
}
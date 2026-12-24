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
if($Exporter){
    & "$Moteur/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Game/SeuilU2/Frontiere -stage -pak -archive "-archivedirectory=$PSScriptRoot/Builds/U4" -unattended -utf8output -noeditorcompile -nocompileeditor -iterative
    if($LASTEXITCODE){throw 'Export Windows'}
}
if($Tester){
    $exe="$PSScriptRoot/Builds/U4/Windows/RoyaumesDuSeuil.exe"
    foreach($n in 0..2){
        $log="$PSScriptRoot/Saved/Controle$n.log"
        $p=Start-Process -FilePath $exe -ArgumentList @('-EssaiRTS','-Serie',"-Peuple=$n","-Vallee=$n",('-abslog="'+$log+'"'),'-nosound','-unattended','-windowed','-RenderOffscreen','-benchmark','-fps=30','-benchmarkseconds=5') -WindowStyle Hidden -Wait -PassThru
        if($p.ExitCode -or !(Test-Path $log) -or !(Select-String 'RTS_TEST 1' $log -Quiet) -or !(Select-String 'RTS_IDLE end=1' $log -Quiet) -or @(Select-String 'RTS_SERIE .*age=4 end=[01]' $log).Count -ne 3){throw "Echec sur carte $n"}
        Select-String 'RTS_' $log|ForEach-Object {$_.Line}
    }
}
if(!$Exporter -and !$Tester){
    Start-Process -FilePath "$bin/UnrealEditor.exe" -ArgumentList @(('"'+$project+'"'),'-game','-windowed','-ResX=1600','-ResY=900','-nosound')
}
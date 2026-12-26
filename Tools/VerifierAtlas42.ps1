[CmdletBinding()]
param([string]$Dossier='Builds/U41Nanite/Windows',[int[]]$Indices=0..9,[switch]$Immense)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$jeu=Join-Path $root "$Dossier/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe"
if(!(Test-Path -LiteralPath $jeu)){throw "Export absent $jeu"}
$villes='Istanbul','Rome','Cordoue','Kyoto','Petra','Venise','Samarcande','Carcassonne','Gondar','MontSaintMichel'
$mutex=[Threading.Mutex]::new($false,'Local\SeuilVerifierAtlas42')
try{
    try{$libre=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$libre=$true}
    if(!$libre){throw 'Un autre contrôle Atlas est en cours. Attendre la fin avant de relancer.'}
    $echecs=0
foreach($k in $Indices){
    if($k -lt 0 -or $k -ge $villes.Count){throw 'Indice de carte incorrect'}
    $nom=$villes[$k]
    $id=7+$k
    $options=''
    if($Immense){$options='-Grande38';$nom+='_XL'}
    $sortie=Join-Path $root "Saved/Map_$nom"
    $debut=[DateTime]::UtcNow
    $op="-EssaiRTS -Atlas42 -Vallee=$id -SansHUD -PhotoRTS=`"$sortie.png`" -abslog=`"$sortie.log`" -unattended -windowed -RenderOffscreen -benchmark -fps=30 -benchmarkseconds=3.5 -ResX=1536 -ResY=864 -nosound -NoSplash $options"
    $processus=Start-Process -FilePath $jeu -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList $op
    if(!$processus.WaitForExit(160000)){throw "Délai dépassé sur $nom"}
    $texte=Get-Content -Raw -LiteralPath "$sortie.log"
    $photo=Test-Path -LiteralPath "$sortie.png"
    if($photo){$photo=(Get-Item -LiteralPath "$sortie.png").LastWriteTimeUtc -ge $debut}
    $erreurs=[regex]::Matches($texte,'(?im)^.*(?:LogMaterial: Warning|Error:|Fatal error|RTS_INIT_FAIL|Failed to find object|Failed to load (?!''(?:aqProf|VtuneApi(?:32e)?|WinPixGpuCapturer)\.dll'')|Couldn.t find file|Can.t find file|Missing package).*$')
    $ok=$processus.ExitCode -eq 0 -and $photo -and $texte.Contains("ATLAS42 carte=$id grille=1 ") -and $texte.Contains("ATLAS42 Recast=1 carte=$id") -and !$erreurs.Count
    if(!$ok){$echecs++}
    "$nom ok=$ok capture=$photo anomalies=$($erreurs.Count)"
    Select-String -LiteralPath "$sortie.log" -Pattern 'Display: ATLAS42 ' | ForEach-Object {$_.Line}
    $erreurs | Select-Object -First 3 -ExpandProperty Value
}
if($echecs){throw "$echecs carte(s) à contrôler"}

}finally{if($libre){$mutex.ReleaseMutex()};$mutex.Dispose()}

[CmdletBinding()]
param([string]$Dossier='Builds/U41Nanite/Windows',[switch]$Immense)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$jeu=Join-Path $root "$Dossier/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe"
if(!(Test-Path -LiteralPath $jeu)){throw "Export absent $jeu"}
foreach($ville in @('Istanbul','Petra')){
    $id=if($ville -eq 'Istanbul'){7}else{11}
    foreach($prise in @('Map','Detail')){
        if($Immense -and $prise -eq 'Detail'){continue}
        $option=if($Immense){'-Grande38'}elseif($prise -eq 'Detail'){'-Detail45'}else{'-VuePilote45'}
        if($prise -eq 'Detail'){
            if($id -eq 7){$option+=' -OeilX=33300 -OeilY=8500 -OeilZ=1490 -ViseX=29500 -ViseY=5400 -ViseZ=248'}
            else{$option+=' -OeilX=31900 -OeilY=18600 -OeilZ=1160 -ViseX=33200 -ViseY=15500 -ViseZ=285'}
        }
        $nom=$prise+'_'+$ville+'_V2'
        if($Immense){$nom+='_XL'}
        $sortie=Join-Path $root "Saved/$nom"
        $debut=[DateTime]::UtcNow
        $arg="-EssaiRTS -Atlas42 -Vallee=$id -SansHUD -PhotoRTS=`"$sortie.png`" -abslog=`"$sortie.log`" -unattended -windowed -RenderOffscreen -benchmark -fps=30 -benchmarkseconds=3.5 -ResX=1920 -ResY=1080 -nosound -NoSplash $option"
        $p=Start-Process -FilePath $jeu -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList $arg
        if(!$p.WaitForExit(170000)){throw "Délai dépassé $nom"}
        $texte=Get-Content -Raw -LiteralPath "$sortie.log"
        $erreurs=[regex]::Matches($texte,"(?im)^.*(?:LogMaterial: Warning|Error:|Fatal error|RTS_INIT_FAIL|Failed to find object|Failed to load (?!'(?:aqProf|VtuneApi(?:32e)?|WinPixGpuCapturer)\.dll')|Couldn.t find file|Can.t find file|Missing package).*$")
        $ok=$p.ExitCode -eq 0 -and (Test-Path "$sortie.png") -and (Get-Item "$sortie.png").LastWriteTimeUtc -ge $debut
        $ok=$ok -and $texte.Contains("ATLAS42 carte=$id grille=1 ") -and $texte.Contains("ATLAS42 Recast=1 carte=$id")
        $ok=$ok -and $texte -match 'PILOTE45 parois=[1-9]\d* berges=[1-9]\d* instances=[1-9]\d* bois=[1-9]\d* lots=3'
        Select-String -LiteralPath "$sortie.log" -Pattern 'Display: (ATLAS42|PILOTE45) ' | ForEach-Object {$_.Line}
        "$nom ok=$ok anomalies=$($erreurs.Count)"
        if(!$ok -or $erreurs.Count){
            $erreurs | Select-Object -First 4 -ExpandProperty Value
            throw "Contrôle en échec $nom"
        }
    }
}

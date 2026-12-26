param([string]$Export)
. (Join-Path $PSScriptRoot 'Installation.ps1')
if (!$Export) { $Export=$WindowsSeuil }
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $Exe=Join-Path $Export 'RoyaumesDuSeuil.exe'
    foreach ($Cas in @('Strategie30','Charge30')) {
        $Log=Join-Path (Get-Location) "Saved/Test-$Cas.log"
        $Photo=Join-Path (Get-Location) "Saved/Test-$Cas.png"
        $Args30="-EssaiRTS -Osman30 -$Cas -Vallee=0 -PhotoRTS=$Photo -abslog=$Log -nosound -unattended -windowed -RenderOffscreen -benchmark -fps=32 -benchmarkseconds=11 -ResX=1600 -ResY=900 -ExecCmds=`"sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.ShadowQuality 2,sg.PostProcessQuality 2`""
        $Process=Start-Process -FilePath $Exe -WindowStyle Hidden -Wait -PassThru -ArgumentList $Args30
        if($Process.ExitCode -or !(Select-String 'RTS_TEST 1 Osman30' $Log -Quiet)){throw "Échec de $Cas. Voir $Log"}
        if(!(Select-String 'OS30 projection navigation=1 nav=1 systeme=1' $Log -Quiet)){throw "Navigation indisponible dans $Cas"}
        Select-String 'OS30 (IA age|projection|PERF|batiments|recherches|garnison)' $Log | ForEach-Object {$_.Line}
        if ($Cas -eq 'Charge30'){
            $Mesure=Select-String 'OS30 PERF 200 batiments ([0-9.]+)' $Log
            if(!$Mesure -or [double]$Mesure.Matches[0].Groups[1].Value -lt 60){throw "Sous la cible de 60 images/s"}
        }
    }
} finally { Pop-Location }

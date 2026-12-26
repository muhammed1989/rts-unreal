[CmdletBinding()]
param([ValidateSet('Tout','Rendu','Bataille','Audio','Peuples')][string]$Serie='Tout')
# Seul le paquet temporaire est lancé. Les préférences du joueur sont copiées en lecture seule.
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Installation.ps1"
$stage=Join-Path $PreparationSeuil 'Windows'
$exe=Join-Path $stage 'RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe'
$dev=Join-Path $stage 'RoyaumesDuSeuil/Saved'
$dest=Join-Path $RacineSeuil 'Saved'
$ini=Join-Path $dev 'Config/Windows/GameUserSettings.ini'
$source=Join-Path $WindowsSeuil 'RoyaumesDuSeuil/Saved/Config/Windows/GameUserSettings.ini'
if(!(Test-Path $exe) -or (Get-Process RoyaumesDuSeuil -ErrorAction SilentlyContinue)){throw 'Paquet absent ou jeu en cours'}
New-Item -ItemType Directory -Force -Path (Split-Path $ini) | Out-Null
if(Test-Path $ini){$previous=[IO.File]::ReadAllBytes($ini)}else{$previous=[IO.File]::ReadAllBytes($source)}
function Invoke-Sceneseuil48([string]$Name,[string]$Flags,[string]$Pattern,[string]$AudioFile=''){
    $start=[DateTime]::UtcNow
    $base=Join-Path $dest $Name
    $common="-windowed -ResX=1600 -ResY=900 -unattended -NoSplash -NoLiveCoding -NoSaveConfig -RenderOffscreen -abslog=" + [char]34 + "$base.log" + [char]34 + " -PhotoRTS=" + [char]34 + "$base.png" + [char]34
    $p=Start-Process -FilePath $exe -WorkingDirectory $stage -ArgumentList "$common $Flags" -WindowStyle Hidden -PassThru
    if(!$p.WaitForExit(220000)){throw "Délai dépassé $Name"}
    $txt=Get-Content -Raw -LiteralPath "$base.log"
    # Archiver le CSV terminé, puis signaler la sortie anormale même après LogExit.
    Set-Content -LiteralPath "$base.exitcode" -Value $p.ExitCode -Encoding ascii
    $finCsv=$p.ExitCode -eq 777003 -and $Flags.Contains('-ExitAfterCsvProfiling') -and $txt.Contains('RequestExitWithStatus(0, 0, CsvProfiler.ExitAfterCsvProfiling)')
    if(($p.ExitCode -ne 0 -and !$finCsv) -or (Get-Item "$base.log").LastWriteTimeUtc -lt $start -or $txt -notmatch 'LogExit: Exiting.' -or $txt -notmatch $Pattern -or $txt -match 'LogMaterial.*Warning|: Error: |Fatal error|RTS_INIT_FAIL|RTS_TEST 0|missing usage flag|Missing package|Failed to find object|page pool overflow'){throw "Échec de $Name ($($p.ExitCode)), voir $base.log"}
    if($Flags.Contains('csvCaptureFrames') -and !$AudioFile){
        $csv=Get-ChildItem "$dev/Profiling/CSV/*.csv" | Where-Object LastWriteTimeUtc -ge $start | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
        if(!$csv -or !$txt.Contains('Capture Ended.')){throw 'Capture CSV absente'}
        Copy-Item $csv.FullName "$base.csv"
        Select-String -Path "$base.log" -Pattern 'BATAILLE48|VISUEL47 TSR' | ForEach-Object {$_.Line}
    }elseif($AudioFile){
        $wav=Get-Item "$dev/BouncedWavFiles/$AudioFile.wav"
        if($wav.LastWriteTimeUtc -lt $start -or $wav.Length -lt 100000){throw "Prise invalide $Name"}
        Copy-Item $wav.FullName "$base.wav"
    }elseif((Get-Item "$base.png").LastWriteTimeUtc -lt $start){throw "Capture absente $Name"}
    if($finCsv){throw "Capture de diagnostic $Name conservée, sortie anormale 777003"}
    Write-Output "$Name OK"
}
try {
    Copy-Item $source $ini
    $vue='-EssaiRTS -nosound -benchmark -benchmarkseconds=4 -fps=30 -SansHUD'
    if($Serie -in 'Tout','Rendu'){
        Invoke-Sceneseuil48 V48-Proche "$vue -Units46=1" 'HERBE48 triangles=\d+ mat=1'
        Invoke-Sceneseuil48 V48-Large "$vue -Units46=4" 'RTS_TEST 1'
        Invoke-Sceneseuil48 V48-Style "$vue -Units46=1 -Style48=11" 'STYLE48 style=11 fonction=0'
        Invoke-Sceneseuil48 V48-Options "$vue -Options48 -Style48=10" 'LoadMap'
        foreach($age in 1..4){Invoke-Sceneseuil48 "V48-Age$age" "$vue -Expo48 -Age48=$age" "EXPO48 total=25 age=$age role=0"}
        Invoke-Sceneseuil48 V48-Monuments "$vue -Expo48 -Role48=7" 'EXPO48 total=25 age=4 role=7'
    }
    if($Serie -in 'Tout','Bataille'){
        foreach($i in 2,1,3){
            $r=@(0,67,77,90)[$i]
            $s=(Get-Content -Raw $source) -replace '(?m)^sg\.ResolutionQuality=[0-9.]+',"sg.ResolutionQuality=$r" -replace '(?m)^(sg\.(?!Resolution)[A-Za-z]+Quality)=[0-9]+',('$1='+$i)
            Set-Content -Encoding utf8 -LiteralPath $ini -Value $s
            Invoke-Sceneseuil48 "V48-Bataille$i" '-EssaiRTS -Bataille48 -Peuple=0 -NoVSync -AllowAudio -AudioMixer -csvCaptureFrames=600 -csvGpuStats -csvCompression=0 -ExitAfterCsvProfiling' 'BATAILLE48 .*coups=[1-9]'
        }
        Copy-Item $source $ini
    }
    if($Serie -in 'Tout','Audio'){
        $mix='-AllowAudio -DeterministicAudio -AudioMixer -UseFixedTimeStep -fps=30'
        Invoke-Sceneseuil48 V48-Musique "$mix -Ecoute48 -csvCaptureFrames=180 -ExitAfterCsvProfiling" 'OUVERTURE48 active=1' Accueil48
        foreach($n in 0..7){Invoke-Sceneseuil48 "Audio48_$n" "$mix -EssaiRTS -Ouvriers -Audio41 -Vallee=0 -Peuple=$n -TestSon21" "RTS_TEST 1 civ=$n" Raid41}
        Invoke-Sceneseuil48 V48-Ouvriere "$mix -EssaiRTS -Ouvriere49 -Audio41 -Vallee=0 -Peuple=0 -TestSon21" 'RTS_SON koylu_kadin_01 actif=1' Raid41
    }
    if($Serie -in 'Tout','Peuples'){
        foreach($n in 0..7){Invoke-Sceneseuil48 "V48-Peuple$n" "$vue -Units46=1 -Peuple=$n" "RTS_TEST 1 civ=$n"}
    }
} finally {
    [IO.File]::WriteAllBytes($ini,$previous)
}

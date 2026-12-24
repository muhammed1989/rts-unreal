[CmdletBinding()]
param(
    [ValidateSet('Constantinople','Porte','Marche','Garde')]
    [string]$Vue = 'Constantinople',
    [string]$Moteur = '',
    [switch]$Preparer,
    [switch]$Editeur,
    [switch]$Compiler,
    [switch]$TestJeu,
    [switch]$TestGalata,
    [switch]$Capture
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$project = Join-Path $root 'RoyaumesDuSeuil.uproject'
$version = (Get-Content $project -Raw | ConvertFrom-Json).EngineAssociation
$manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
if (-not $Moteur -and (Test-Path -LiteralPath $manifest)) {
    $installed = (Get-Content $manifest -Raw | ConvertFrom-Json).InstallationList
    $Moteur = ($installed | Where-Object AppName -eq "UE_$version" | Select-Object -First 1).InstallLocation
}
if (-not $Moteur) {
    $Moteur = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue).InstalledDirectory
}
if (-not $Moteur) {
    foreach ($candidate in @("D:\Epic Games\UE_$version", "$env:ProgramFiles\Epic Games\UE_$version")) {
        if (Test-Path (Join-Path $candidate 'Engine\Binaries\Win64\UnrealEditor.exe')) {
            $Moteur = $candidate
            break
        }
    }
}
if (-not $Moteur) { throw "Unreal Engine $version introuvable. Indiquer son dossier avec -Moteur." }
$binary = Join-Path $Moteur 'Engine\Binaries\Win64'
$editor = Join-Path $binary 'UnrealEditor.exe'
$command = Join-Path $binary 'UnrealEditor-Cmd.exe'
if (!(Test-Path $command) -or !(Test-Path $editor)) { throw "Installation incomplete dans $binary" }
if ($Compiler -or !(Test-Path (Join-Path $root 'Binaries\Win64\UnrealEditor-Seuil.dll'))) {
    $build = Join-Path $Moteur 'Engine\Build\BatchFiles\Build.bat'
    & $build RoyaumesDuSeuilEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4 -NoUBA
    if ($LASTEXITCODE -ne 0) { throw 'Echec de compilation. Verifier Build Tools C++, Windows SDK et .NET Framework SDK.' }
}
$map = Join-Path $root "Content\SeuilU2\Cartes\$Vue.umap"
$report = Join-Path $root 'Saved\SeuilU2\import.json'
$quoted = '"' + $project + '"'
$common = @('-unattended','-nosound','-nosplash','-nop4','-NoLiveCoding')
if (!(Test-Path -LiteralPath $map)) {
    $script = Join-Path $root 'Tools\prepare.py'
    $flags = @($quoted, '/Engine/Maps/Entry', ('-ExecutePythonScript="' + $script + '"'), '-windowed','-ResX=1280','-ResY=720','-RenderOffscreen') + $common
    $p = Start-Process -FilePath $command -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
    if ($p.ExitCode -ne 0 -or !(Test-Path $report) -or !(Test-Path $map) -or !(Get-Content $report -Raw | ConvertFrom-Json).ready) {
        throw 'Echec de la preparation. Consulter Saved\Logs\RoyaumesDuSeuil.log et Saved\SeuilU2\import.json.'
    }
}
if (!(Test-Path $report) -or !(Get-Content $report -Raw | ConvertFrom-Json).ready) {
    throw 'Import incomplet. Consulter Saved\SeuilU2\import.json.'
}
if ($Preparer) { Write-Output "Carte disponible : $map"; return }
$flags = @($quoted, "/Game/SeuilU2/Cartes/$Vue", '-nosplash','-nop4')
if (!$Editeur) { $flags += @('-game','-windowed','-ResX=1920','-ResY=1080','-NoSound') }
if ($TestGalata) { $TestJeu = $true; $flags += '-SeuilGalata' }
if ($TestJeu) {
    $flags += '-SeuilTest'
    $Capture = $true
}
if (!$Capture) {
    Start-Process -FilePath $editor -ArgumentList $flags -WorkingDirectory $root
    return
}
if ($Editeur) { throw 'La capture se fait dans le mode jeu.' }
$shots = Join-Path $root 'Saved\SeuilU2\Captures'
New-Item -ItemType Directory -Force -Path $shots | Out-Null
$nom = if ($TestGalata) { 'Galata' } elseif ($TestJeu) { 'Partie' } else { $Vue }
$out = Join-Path $shots ($nom + '-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.png')
$flags += @('-unattended','-RenderOffscreen','-benchmark','-fps=30','-benchmarkseconds=8','-NoScreenMessages')
if ($TestJeu) {
    $flags += ('-SeuilShot="' + $out + '"')
} else {
    $flags += @('-SeuilPhoto',
    ('-ExecCmds="r.ScreenPercentage 100,r.HighResScreenshotDelay 72,HighResShot filename=' + $out + ' 1920x1080"'))
}
$p = Start-Process -FilePath $editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
if ($p.ExitCode -ne 0 -or !(Test-Path -LiteralPath $out)) { throw 'Capture absente. Consulter Saved\Logs.' }
if ($TestJeu) {
    $test = Select-String -Path (Join-Path $root 'Saved\Logs\RoyaumesDuSeuil.log') -Pattern 'SEUIL_TEST OK'
    if (!$test) { throw 'Echec de la simulation. Consulter Saved\Logs.' }
    Write-Output $test.Line
}
Write-Output $out

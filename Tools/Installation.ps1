# Le raccourci Bureau et les mises à jour utilisent toujours cette installation.
$RacineSeuil = Split-Path -Parent $PSScriptRoot
$WindowsSeuil = Join-Path $RacineSeuil 'Builds\U41Nanite\Windows'
$JeuSeuil = Join-Path $WindowsSeuil 'RoyaumesDuSeuil.exe'
$PreparationSeuil = Join-Path $RacineSeuil 'Saved\StagedBuilds'

function Install-SeuilWindows {
    [CmdletBinding()]
    param()
    $ErrorActionPreference = 'Stop'
    $source = Join-Path $PreparationSeuil 'Windows'
    foreach ($rel in @(
        'RoyaumesDuSeuil.exe',
        'RoyaumesDuSeuil\Binaries\Win64\RoyaumesDuSeuil.exe',
        'RoyaumesDuSeuil\Content\Paks\RoyaumesDuSeuil-Windows.pak',
        'RoyaumesDuSeuil\Content\Paks\RoyaumesDuSeuil-Windows.utoc',
        'RoyaumesDuSeuil\Content\Paks\RoyaumesDuSeuil-Windows.ucas'
    )) {
        $file = Get-Item -LiteralPath (Join-Path $source $rel)
        if ($file.PSIsContainer -or !$file.Length) { throw "Export incomplet ($rel)" }
    }
    if (Get-Process -Name RoyaumesDuSeuil -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -and $_.Path.StartsWith($WindowsSeuil + '\', [StringComparison]::OrdinalIgnoreCase) }) {
        throw 'Fermez Les Royaumes du Seuil avant de mettre le jeu à jour.'
    }
    # Ne jamais purger la destination. Saved contient aussi les réglages du joueur.
    & robocopy.exe $source $WindowsSeuil /E /XD Saved /XJ /R:2 /W:1 /NFL /NDL /NP
    if ($LASTEXITCODE -ge 8) { throw "Erreur de copie du jeu ($LASTEXITCODE)" }
    # Les codes 1 à 7 de Robocopy signalent des différences et aucune erreur de copie.
    $global:LASTEXITCODE = 0
    foreach ($cmd in 'Assaut.cmd','Fluide.cmd') {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $cmd) -Destination (Join-Path $WindowsSeuil $cmd)
    }
    Write-Output "Installation mise à jour dans $WindowsSeuil"
}

param([string[]]$Peuples=@('OT','FR','GE'),[int[]]$Ages=@(1,2,3,4))
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$env:PYTHONDONTWRITEBYTECODE='1'
$env:PYTHONUTF8='1'
if (Test-Path 'C:/Jeux/RTS-Unreal/Saved/Blender/bpy') { $env:PYTHONPATH='C:/Jeux/RTS-Unreal/Saved/Blender' }
foreach ($age in $Ages) {
    foreach ($c in $Peuples) {
        if ($c -notin @('OT','FR','GE') -or $age -notin 1..4) { throw 'Paramètre inconnu' }
        python Tools/produire.py $c $age
        if ($LASTEXITCODE -ne 0) { throw "Échec de production $c $age" }
    }
}

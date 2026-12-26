[CmdletBinding()]
param([string]$Code,[switch]$Proche,[switch]$Liste)
. "$PSScriptRoot/Installation.ps1"
$ErrorActionPreference='Stop'
$root=Join-Path $WindowsSeuil 'RoyaumesDuSeuil/Content/Osmanli/Styles48'
$noms=Get-Content -Encoding UTF8 (Join-Path $root 'Styles.txt')
$items=Import-Csv -Encoding UTF8 -Delimiter ';' -LiteralPath (Join-Path $root 'Index.csv') |
    Select-Object @{n='Civilisation';e={$noms[([int]$_.style)-1]}},age,nom,code,style,index
if($Liste){$items;return}
if($Code){
    $choix=$items | Where-Object code -eq $Code
}else{
    $choix=$items | Out-GridView -Title 'Filtrer par civilisation, âge ou bâtiment et valider une ligne' -OutputMode Single
    if(!$choix){return}
}
if(@($choix).Count -ne 1 -or !$choix){throw "Modèle inconnu $Code"}
$vue=if($Proche){1}else{4}
# Vue de contrôle isolée sans modification de partie, de sauvegarde ou de préférences.
& $JeuSeuil -EssaiRTS -Peuple=0 -SansHUD -NoSaveConfig -nosound "-Style48=$([int]$choix.style)" "-Maquette48=$([int]$choix.index)" "-Units46=$vue" -windowed -ResX=1600 -ResY=900

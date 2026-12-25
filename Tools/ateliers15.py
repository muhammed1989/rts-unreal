import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Ateliers'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
for name in ['Mercier','Teinturerie','Entrepot','Maraicher','Orta']:
    humain=name in ('Maraicher','Orta')
    t=u.AssetImportTask()
    for k,v in dict(filename=str(root/'SourceArt'/('Hommes' if humain else 'Mahalle')/(name+'.glb')),destination_path=dest,automated=True,replace_existing=True,save=True).items():
        t.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    kind='SkeletalMeshes' if humain else 'StaticMeshes'
    assert assets.does_asset_exist(f'{dest}/{name}/{kind}/{name}'),name
u.log('ATELIERS_OK')
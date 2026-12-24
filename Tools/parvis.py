import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Atelier'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
if not assets.does_directory_exist(dest+'/Parvis'):
    t=u.AssetImportTask()
    for k,v in dict(filename=str(root/'SourceArt'/'Parvis.glb'),destination_path=dest,automated=True,save=True).items():t.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
for a in assets.list_assets(dest):
    if 'StaticMeshes' in a:u.log('PARVIS '+a)

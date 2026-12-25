"""Import UE des personnages et quartiers U11."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Port'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
for folder,names in [('Hommes',('Tisserand','Sabreur')),('Port',('Forum','Courtine','Bastion','Seuil','Felouque','Galere','Ponton','Quai','Fret','Bains','Etal','MaisonRose','MaisonOcre','MaisonSaule','MaisonBleue'))]:
    for name in names:
        t=u.AssetImportTask()
        for k,v in dict(filename=str(root/'SourceArt'/folder/(name+'.glb')),destination_path=dest,automated=True,replace_existing=True,save=True).items():
            t.set_editor_property(k,v)
        tools.import_asset_tasks([t])
        kind='SkeletalMeshes' if folder=='Hommes' else 'StaticMeshes'
        assert assets.does_asset_exist(f'{dest}/{name}/{kind}/{name}'),name
u.log('PORT_OK')

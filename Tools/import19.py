"""Import and validate the U19 models in the Unreal Editor."""
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
DEST="/Game/SeuilU2/Civils"
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
for name in ("Sipahi","KonakCivil","Mouton"):
    source=ROOT/"SourceArt"/"Civils"/(name+".glb")
    assert source.is_file(),source
    task=u.AssetImportTask()
    for key,value in dict(filename=str(source),destination_path=DEST,
                          automated=True,replace_existing=True,save=True).items():
        task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    path=f"{DEST}/{name}/StaticMeshes/{name}"
    mesh=assets.load_asset(path)
    assert isinstance(mesh,u.StaticMesh),(path,task.get_editor_property("imported_object_paths"))
    u.log(f"CIVILS_ASSET {mesh.get_path_name()} Bounds={mesh.get_bounding_box()}")
u.log("CIVILS_IMPORT_OK")

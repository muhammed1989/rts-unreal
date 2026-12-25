"""Import and validate the three U16 Arsenal assets in the Unreal Editor."""
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
DEST = "/Game/SeuilU2/Arsenal"
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
tools = u.AssetToolsHelpers.get_asset_tools()
for name, folder, kind in [
    ("GalereAmirale", "StaticMeshes", u.StaticMesh),
    ("ChantierNaval", "StaticMeshes", u.StaticMesh),
    ("JanissaireOrta", "SkeletalMeshes", u.SkeletalMesh),
]:
    filename = ROOT / "SourceArt" / "Arsenal" / (name + ".glb")
    assert filename.is_file(), filename
    task = u.AssetImportTask()
    for key, value in {
        "filename": str(filename), "destination_path": DEST,
        "automated": True, "replace_existing": True, "save": True,
    }.items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    path = f"{DEST}/{name}/{folder}/{name}"
    mesh = assets.load_asset(path)
    assert isinstance(mesh, kind), (path, task.get_editor_property("imported_object_paths"))
    if kind is u.SkeletalMesh:
        assert mesh.get_editor_property("skeleton"), path
    u.log(f"ARSENAL_ASSET {mesh.get_path_name()}")
u.log("ARSENAL_IMPORT_OK")

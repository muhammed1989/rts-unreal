from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Batiments30'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
folder=root/'Content/Osmanli'
folder.mkdir(exist_ok=True)
tasks=[]
retouche='-Retouche30' in u.SystemLibrary.get_command_line()
for f in sorted((root/'SourceArt/Batiments30').glob('OS*.fbx')):
 if retouche and f.stem[3:5] not in ('06','07','11','16','17'):continue
 t=u.AssetImportTask()
 for k,v in dict(filename=str(f),destination_path=dest,automated=True,replace_existing=True,save=True).items():t.set_editor_property(k,v)
 tasks.append(t)
tools.import_asset_tasks(tasks)
paths=[]
for t in tasks:
 mesh=next(x for x in t.get_objects() if isinstance(x,u.StaticMesh))
 paths.append(mesh.get_path_name())
 settings=sm.get_nanite_settings(mesh)
 settings.set_editor_property('enabled',False)
 sm.set_nanite_settings(mesh,settings,True)
 sm.remove_collisions(mesh)
 sm.add_simple_collisions(mesh,u.ScriptingCollisionShapeType.BOX)
 op=u.StaticMeshReductionOptions()
 op.set_editor_property('auto_compute_lod_screen_size',False)
 lods=[]
 for ratio,size in [(1.,1.),(.48,.12),(.18,.055)]:
  l=u.StaticMeshReductionSettings()
  l.set_editor_property('percent_triangles',ratio)
  l.set_editor_property('screen_size',size)
  lods.append(l)
 op.set_editor_property('reduction_settings',lods)
 sm.set_lods_with_notification(mesh,op,False)
 assets.save_loaded_asset(mesh,False)
 u.log('OS30 '+mesh.get_path_name()+' '+str(mesh.get_bounds().box_extent))
if retouche:paths=sorted(p for p in assets.list_assets(dest) if "/OS_" in p)
assert len(paths)==66
(folder/'Meshes.txt').write_text('\n'.join(paths))

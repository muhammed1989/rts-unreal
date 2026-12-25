from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Corps29'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
t=u.AssetImportTask()
for k,v in dict(filename=str(root/'SourceArt/Orta29/Orta29.glb'),destination_path=dest,automated=True,replace_existing=True,save=True).items():
    t.set_editor_property(k,v)
tools.import_asset_tasks([t])
mesh=assets.load_asset(dest+'/Orta29/SkeletalMeshes/Orta29')
assert isinstance(mesh,u.SkeletalMesh)
u.log('ORTA29_IMPORT_OK '+mesh.get_path_name())
lib=u.MaterialEditingLibrary
path=dest+'/M_Damas'
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_Damas',dest,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('used_with_skeletal_mesh',True)
m.set_editor_property('two_sided',True)
def node(kind,x,y):
    return lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
v=node('VertexColor',-750,0)
local=node('PreSkinnedPosition',-1000,300)
pos=node('VertexInterpolator',-750,300)
assert lib.connect_material_expressions(local,'',pos,'')
for i,(pin,code) in enumerate([
('BASE_COLOR','float n=frac(52.982*frac(dot(floor(P*3.1),float3(.067,.00584,.026))));float t=sin(P.z*16+P.x*4)*sin(P.x*13+P.y*16);return C.rgb*(.82+.30*n+.084*t);'),
('ROUGHNESS','return C.b>C.r*.96?.37:(C.r>C.g*2.7?.81:.61);'),
('METALLIC','return C.b>C.r*.96?.74:((C.r>.41 && C.b<.09)?.58:.0);')]):
    e=node('Custom',-400,235*i)
    inputs=[]
    for name in ('C','P'):
        a=u.CustomInput()
        a.set_editor_property('input_name',name)
        inputs.append(a)
    for k,val in dict(inputs=inputs,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+('3' if not i else '1'))).items():e.set_editor_property(k,val)
    assert lib.connect_material_expressions(v,'',e,'C')
    assert lib.connect_material_expressions(pos,'',e,'P')
    assert lib.connect_material_property(e,'',getattr(u.MaterialProperty,'MP_'+pin))
lib.recompile_material(m)
assets.save_loaded_asset(m,False)
u.log('ORTA29_MATERIAL_OK')

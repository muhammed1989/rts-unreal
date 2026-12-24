"""Import des deux personnages Blender et du tissu teint par camp."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Armatures'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
for name in ('Artisan','Fantassin'):
    t=u.AssetImportTask()
    for k,v in dict(filename=str(root/'SourceArt'/'Hommes'/(name+'.glb')),destination_path=dest,automated=True,replace_existing=True,save=True).items():
        t.set_editor_property(k,v)
    tools.import_asset_tasks([t])
rigs=[a for a in assets.list_assets(dest) if isinstance(assets.load_asset(a),u.SkeletalMesh)]
for a in rigs:u.log('ARMATURE_OK '+a)
assert len(rigs)==2,rigs
lib=u.MaterialEditingLibrary
path=dest+'/M_Habit'
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_Habit',dest,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('used_with_skeletal_mesh',True)
def node(kind,x,y,**kwargs):
    e=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in kwargs.items():e.set_editor_property(k,v)
    return e
v=node('VertexColor',-800,0)
d=node('VectorParameter',-800,300,parameter_name='Livree',default_value=u.LinearColor(.04,.40,.48,1))
def shader(code,pin,y,typ):
    inputs=[]
    for n in ('C','D'):
        i=u.CustomInput()
        i.set_editor_property('input_name',n)
        inputs.append(i)
    e=node('Custom',-400,y,inputs=inputs,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+typ))
    assert lib.connect_material_expressions(v,'',e,'C')
    assert lib.connect_material_expressions(d,'',e,'D')
    assert lib.connect_material_property(e,'',getattr(u.MaterialProperty,'MP_'+pin))
shader('float mask=saturate((min(C.g,C.b)-C.r*1.6)*35); return lerp(C.rgb,D.rgb*max(C.b,C.g)*2.5,mask);','BASE_COLOR',0,'3')
shader('return (C.b>C.r && C.r>C.b*0.52)?0.38:0.79;','ROUGHNESS',260,'1')
lib.recompile_material(m)
assets.save_loaded_asset(m,False)
u.log('ARMATURE_OK habit')
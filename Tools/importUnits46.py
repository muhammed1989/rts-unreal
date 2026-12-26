import unreal as u
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'SourceArt'/'Units46'
dest='/Game/SeuilU2/Units46'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
for f in sorted(src.glob('*')):
    if f.suffix not in ('.glb','.png'):continue
    path=dest+'/'+f.stem+('/SkeletalMeshes/'+f.stem if f.suffix=='.glb' else '')
    if not assets.does_asset_exist(path) or '-refresh46' in u.SystemLibrary.get_command_line().lower():
        task=u.AssetImportTask()
        for k,v in dict(filename=str(f),destination_path=dest,automated=True,replace_existing=True,save=True).items():task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
    obj=assets.load_asset(path)
    assert obj and (f.suffix!='.glb' or isinstance(obj,u.SkeletalMesh)),path
    u.log('UNIT46 '+obj.get_path_name())
path=dest+'/M_Peaux'
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_Peaux',dest,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('used_with_skeletal_mesh',True)
m.set_editor_property('two_sided',True)
def node(kind,x,y,**attrs):
    o=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in attrs.items():o.set_editor_property(k,v)
    return o
def fn(x,y,code,**pins):
    e=node('Custom',x,y)
    ins=[]
    for k in pins:
        a=u.CustomInput();a.set_editor_property('input_name',k);ins.append(a)
    e.set_editor_property('inputs',ins)
    e.set_editor_property('code',code)
    e.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT2 if 'Tile46' in pins else u.CustomMaterialOutputType.CMOT_FLOAT3)
    for k,(a,p) in pins.items():assert lib.connect_material_expressions(a,p,e,k),k
    return e
coord=fn(-850,0,'return (floor(Tile46+.5)+.013+frac(T46)*.974)/8.;',Tile46=(node('TextureCoordinate',-1200,0,coordinate_index=1),''),T46=(node('TextureCoordinate',-1200,240),''))
def sample(name,y,ctype,sampler):
    tex=assets.load_asset(dest+'/'+name)
    tex.set_editor_property('compression_settings',ctype)
    tex.set_editor_property('srgb',name=='Couleur')
    if name=='Relief':tex.set_editor_property('flip_green_channel',True)
    assets.save_loaded_asset(tex,False)
    o=node('TextureSample',-540,y,texture=tex,sampler_type=sampler)
    assert lib.connect_material_expressions(coord,'',o,'UVs')
    return o
paint=sample('Couleur',0,u.TextureCompressionSettings.TC_DEFAULT,u.MaterialSamplerType.SAMPLERTYPE_COLOR)
n=sample('Relief',360,u.TextureCompressionSettings.TC_NORMALMAP,u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
orm=sample('Patine',730,u.TextureCompressionSettings.TC_MASKS,u.MaterialSamplerType.SAMPLERTYPE_MASKS)
v=node('VertexColor',-560,-300)
d=node('VectorParameter',-560,-510,parameter_name='Livree',default_value=u.LinearColor(.05,.13,.14,1))
base=fn(-180,-130,'float3 c=Pigment.rgb*Tint46.rgb;float lum=dot(c,float3(.3,.55,.15));return lerp(c,Team46.rgb*(.18+lum*2.7),.61*(1-Masque));',Pigment=(paint,''),Tint46=(v,''),Team46=(d,''),Masque=(v,'A'))
if '-classique47' in u.SystemLibrary.get_command_line().lower().split():
    for o,p,k in [(base,'','BASE_COLOR'),(n,'','NORMAL'),(orm,'R','AMBIENT_OCCLUSION'),(orm,'G','ROUGHNESS'),(orm,'B','METALLIC')]:
        assert lib.connect_material_property(o,p,getattr(u.MaterialProperty,'MP_'+k)),k
else:
    import runpy
    root47=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    runpy.run_path(str(root47/'Tools/pbr47.py'))['unites'](node,base,n,orm,coord,v)
lib.recompile_material(m)
assets.save_loaded_asset(m,False)
u.log('UNIT46 PBR OK')

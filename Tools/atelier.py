import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Atelier'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
prop=u.MaterialProperty
def tex(name):
    if not assets.does_asset_exist(dest+'/'+name):
        task=u.AssetImportTask()
        task.set_editor_property('filename',str(root/'SourceArt'/(name+'.png')))
        task.set_editor_property('destination_path',dest)
        task.set_editor_property('automated',True)
        task.set_editor_property('save',True)
        tools.import_asset_tasks([task])
    return assets.load_asset(dest+'/'+name)
def mat(name):
    global m
    m=assets.load_asset(dest+'/'+name) if assets.does_asset_exist(dest+'/'+name) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
def node(kind,x,y,**kwargs):
    expr=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in kwargs.items():expr.set_editor_property(k,v)
    return expr
def link(a,b,pin='',out=''):
    assert lib.connect_material_expressions(a,out,b,pin),pin
def output(a,pin):
    assert lib.connect_material_property(a,'',getattr(prop,'MP_'+pin)),pin
def save():
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)
base=tex('Terre')
norm=tex('Terre_N')
norm.set_editor_property('srgb',False)
norm.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
assets.save_loaded_asset(norm,False)
mat('M_Terres')
t=node('TextureSample',-860,-80,texture=base)
v=node('VertexColor',-860,240)
mul=node('Multiply',-500,50)
link(t,mul,'A')
link(v,mul,'B')
boost=node('Multiply',-260,30,const_b=1.65)
link(mul,boost,'A')
output(boost,'BASE_COLOR')
output(node('TextureSample',-550,490,texture=norm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL')
output(node('Constant',-250,290,r=.91),'ROUGHNESS')
save()
mat('M_Mouvement')
palette=assets.load_asset('/Game/SeuilU2/Modeles/Guard/Guard/Textures/Guard_Palette')
output(node('TextureSampleParameter2D',-550,-200,texture=palette,parameter_name='Palette'),'BASE_COLOR')
for name,val in [('Metallic',.05),('Roughness',.68)]:
    output(node('ScalarParameter',-340,0 if name=='Metallic' else 160,parameter_name=name,default_value=val),name.upper())
names=['PointLocal','Phase','Vitesse','Geste','Choc','TypeCorps']
args=[]
for name in names:
    arg=u.CustomInput()
    arg.set_editor_property('input_name',name)
    args.append(arg)
custom=node('Custom',-540,600,inputs=args,code=(root/'Tools'/'Mouvement.hlsl').read_text('utf8'),output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
link(node('PreSkinnedPosition',-1040,380),custom,names[0])
for i,name in enumerate(names[1:]):
    e=node('ScalarParameter',-1020,600+i*190,parameter_name=name,default_value=0.0)
    link(e,custom,name)
tr=node('Transform',-250,550,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
link(custom,tr)
output(tr,'WORLD_POSITION_OFFSET')
save()
u.log('ATELIER_OK')
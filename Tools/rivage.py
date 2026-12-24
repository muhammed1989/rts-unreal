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
def custom(body,inputs):
    pins=[]
    for name in inputs:
        p=u.CustomInput()
        p.set_editor_property('input_name',name)
        pins.append(p)
    e=node('Custom',-260,0,inputs=pins,code=body,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for name,n in inputs.items():link(n,e,name)
    return e
def source(name):
    return node('TextureObject',-810,-240,texture=tex(name))
def channels(name):
    return dict(Grain=source(name),Coord=node('TextureCoordinate',-810,10),Pigment=node('VertexColor',-810,250))
mat('M_Prairie')
inputs=channels('Terre')
output(custom("""
float2 p=Coord.xy;
float3 a=Texture2DSample(Grain,GrainSampler,p*.64).rgb;
float2 q=mul(float2x2(.8,.6,-.6,.8),p)*2.6;
float3 b=Texture2DSample(Grain,GrainSampler,q+a.rg*.035).rgb;
float3 d=Texture2DSample(Grain,GrainSampler,p*6.3).rgb;
float3 base=Pigment.rgb;
float meadow=smoothstep(-.05,.07,base.g-base.r);
float3 patch=lerp(float3(1.09,.92,.79),float3(.75,1.04,.89),smoothstep(.26,.64,a.g+.16*b.b-.09)*meadow);
float grit=smoothstep(.64,.87,b.r)*smoothstep(.45,.7,d.r);
float3 c=base*patch*(.46+.47*a+.53*b+.36*d);
return c+grit*float3(.15,.128,.081);
""",inputs),'BASE_COLOR')
norm=tex('Terre_N')
output(node('TextureSample',-380,510,texture=norm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL')
output(node('Constant',-250,290,r=.94),'ROUGHNESS')
save()
mat('M_Courant')
inputs=channels('Terre')
inputs['Temps']=node('Time',-820,480)
waves="""
float2 uv=Coord.xy;
float t=Temps*.054;
float2 a=uv*float2(.76,1.85)+float2(.23*t,-t);
float2 b=mul(float2x2(.94,.34,-.34,.94),uv)*float2(1.53,3.8)+float2(-t*.54,-t*.77);
float2 d=Texture2DSample(Grain,GrainSampler,a).rg-.5;
float w=Texture2DSample(Grain,GrainSampler,b+d*.044).g-.5;
float f=Texture2DSample(Grain,GrainSampler,a*3.47+float2(0,t*1.6)).b-.5;
float2 n=float2(d.x+w*.61,w+f*.79-d.y*.28);
"""
output(custom(waves+"""
float shallow=smoothstep(.093,.32,Pigment.g);
float3 water=lerp(float3(.012,.077,.124),float3(.115,.294,.243),shallow);
float glint=smoothstep(.19,.41,n.y+.29*n.x);
float foam=smoothstep(.3,.55,Pigment.g+.14*w);
return water*(.93+.49*n.x+.54*n.y)+float3(.091,.143,.18)*glint+foam*.34;
""",inputs),'BASE_COLOR')
output(custom(waves+'return normalize(float3(n*.64,1));',inputs),'NORMAL')
output(node('Constant',-250,350,r=.32),'ROUGHNESS')
save()
u.log('RIVAGE_OK')

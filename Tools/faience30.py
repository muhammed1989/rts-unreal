from pathlib import Path
import unreal as u
dest='/Game/SeuilU2/Batiments30'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
path=dest+'/M_Faience'
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_Faience',dest,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
def node(kind,x,y,**kwargs):
 e=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
 for k,v in kwargs.items():e.set_editor_property(k,v)
 return e
v=node('VertexColor',-800,0)
d=node('VectorParameter',-800,300,parameter_name='Livree',default_value=u.LinearColor(.04,.40,.48,1))
pos=node('WorldPosition',-800,550)
for i,(pin,code) in enumerate([
('BASE_COLOR','float n=frac(52.982*frac(dot(floor(P*1.1),float3(.067,.00584,.026))));float t=sin(P.z*3+P.x*.42)*sin(P.x*2+P.y*3);float mask=step(C.g*2.85,C.r)*step(.14,C.r);float3 base=pow(abs(C.rgb),2.1);return lerp(base,D.rgb,mask)*(.84+.32*n+.08*t);'),
('ROUGHNESS','return C.b>C.r*.96?.41:.8;'),
('METALLIC','return C.b>C.r*.96?.51:.0;')]):
 inputs=[]
 for name in ('C','D','P'):
  k=u.CustomInput();k.set_editor_property('input_name',name);inputs.append(k)
 e=node('Custom',-400,i*240,inputs=inputs,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+('3' if not i else '1')))
 for n,label in [(v,'C'),(d,'D'),(pos,'P')]:assert lib.connect_material_expressions(n,'',e,label)
 assert lib.connect_material_property(e,'',getattr(u.MaterialProperty,'MP_'+pin))
lib.recompile_material(m)
assets.save_loaded_asset(m,False)
u.log('OS30 MATERIAL OK')

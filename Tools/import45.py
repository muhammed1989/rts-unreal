"""Importer les sources originales du relief dans le seul dossier Relief45."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src=root/'SourceArt/Relief45'
dest='/Game/SeuilU2/Relief45'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
lib=u.MaterialEditingLibrary

def charger(nom,ext):
    path=dest+'/'+nom
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(src/(nom+ext)),destination_path=dest,destination_name=nom,replace_existing=True,automated=True,save=True).items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    obj=next(a for a in task.get_objects() if isinstance(a,(u.StaticMesh,u.Texture2D)))
    u.log('PILOTE45 import '+obj.get_path_name())
    assert obj.get_name()==nom
    return obj

meshes=[charger(n,'.obj') for n in ('Corniche','Aiguille','Banc')]
for mesh in meshes:
    assert mesh.get_bounds().box_extent.z>155, "Z haut attendu"
    sm.remove_collisions(mesh)
    settings=sm.get_nanite_settings(mesh)
    settings.set_editor_property('enabled',True)
    sm.set_nanite_settings(mesh,settings,True)
    assets.save_loaded_asset(mesh,False)
    u.log('PILOTE45 '+mesh.get_name()+' '+str(mesh.get_bounds().box_extent))

def materiau(nom,serie,tint=None):
    path=dest+'/'+nom
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(nom,dest,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    if tint:
        for use in [u.MaterialUsage.MATUSAGE_NANITE,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES]:
            lib.set_base_material_usage(m,use,True)
    def node(kind,x,y,**attrs):
        n=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in attrs.items():n.set_editor_property(k,v)
        return n
    def output(n,pin,out=''):
        assert lib.connect_material_property(n,out,getattr(u.MaterialProperty,'MP_'+pin))
    def link(n,o,arg,ch=''):
        assert lib.connect_material_expressions(n,ch,o,arg)
    def sample(s,y):
        tex=charger(serie+'_'+s,'.png')
        if s!='D':
            tex.set_editor_property('srgb',False)
            tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if s=='N' else u.TextureCompressionSettings.TC_MASKS)
            assets.save_loaded_asset(tex,False)
        sampler=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+dict(N='NORMAL',D='COLOR',R='MASKS')[s])
        return node('TextureSample',-660,y,texture=tex,sampler_type=sampler)
    base=sample('D',-150)
    couleur=node('Constant3Vector',-670,-380,constant=u.LinearColor(*tint,1)) if tint else node('VertexColor',-670,-380)
    produit=node('Multiply',-230,-150)
    link(couleur,produit,'A');link(base,produit,'B')
    gain=node('Multiply',-90,-150,const_b=2.51)
    link(produit,gain,'A')
    if tint:
        teinte=node('LinearInterpolate',-300,-540,const_a=.72,const_b=1.16)
        link(node('PerInstanceRandom',-670,-570),teinte,'Alpha')
        patine=node('Multiply',80,-250)
        link(teinte,patine,'A');link(gain,patine,'B')
        output(patine,'BASE_COLOR')
    else:
        output(gain,'BASE_COLOR')
    output(sample('N',190),'NORMAL')
    output(sample('R',520),'ROUGHNESS','R')
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)
    return m

materiau('M_Limon','Limon')
calcaire=materiau('M_Calcaire','Strates',(.364,.329,.263))
materiau('M_Gres','Strates',(.54,.18,.079))
for mesh in meshes:
    mesh.set_material(0,calcaire)
    assets.save_loaded_asset(mesh,False)
    assert sm.get_nanite_settings(mesh).get_editor_property('enabled')
def eau():
    path=dest+'/M_Eaux'
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_Eaux',dest,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('tangent_space_normal',False)
    def node(kind,x,y,**attrs):
        n=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in attrs.items():n.set_editor_property(k,v)
        return n
    inputs=dict(Limon=node('TextureObject',-730,0,texture=charger('Limon_D','.png')),
                UV=node('TextureCoordinate',-730,180),Pigment=node('VertexColor',-730,370),
                Temps=node('Time',-730,540))
    def shader(code,pin,y):
        pins=[]
        for name in inputs:
            p=u.CustomInput()
            p.set_editor_property('input_name',name)
            pins.append(p)
        n=node('Custom',-330,y,inputs=pins,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        for name,x in inputs.items():assert lib.connect_material_expressions(x,'',n,name)
        assert lib.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+pin))
    vagues="""
float2 p=UV.xy;
float t=Temps*.035;
float2 st=mul(float2x2(.86,.5,-.5,.86),p);
float a=Texture2DSample(Limon,LimonSampler,p*.37+float2(0,-t*.23)).r-.38;
float b=Texture2DSample(Limon,LimonSampler,st*float2(.21,1.14)+float2(.13*t,-t)+a*.045).g-.38;
float c=Texture2DSample(Limon,LimonSampler,p*float2(.52,1.97)+float2(-t,.61*t)+b*.034).b-.38;
float w=.51*b+.43*c;
"""
    shader(vagues+"""
float bord=smoothstep(.153,.315,Pigment.g+.043*a);
float3 eau=lerp(float3(.018,.112,.156),float3(.136,.365,.303),bord);
float3 reflet=float3(.53,.71,.79)*smoothstep(.115,.23,w)*(.22+.46*bord);
return eau*(.91+.77*a+.92*w)+reflet+float3(.4,.55,.49)*smoothstep(.301,.39,Pigment.g+.15*c);
""",'BASE_COLOR',0)
    shader(vagues+"return normalize(float3(.37*b+.21*a,.44*c+.32*w,1));",'NORMAL',350)
    assert lib.connect_material_property(node('Constant',-140,630,r=.37),'',u.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)

eau()
u.log('PILOTE45 IMPORT OK')

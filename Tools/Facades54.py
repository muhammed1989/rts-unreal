"""UE 5.9 commandlet. Create only campaign materials, reusing local textures."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Facades54'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
def new(name):
    path=dest+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    assert m
    lib.delete_all_material_expressions(m)
    return m
def node(typ,x,y,**kwargs):
    n=lib.create_material_expression(m,getattr(u,'MaterialExpression'+typ),x,y)
    for k,v in kwargs.items():n.set_editor_property(k,v)
    return n
def tex(path,y):
    a=assets.load_asset('/Game/SeuilU2/'+path)
    assert a,path
    return node('TextureObject',-960,y,texture=a)
def out(n,p):
    assert lib.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+p)),p
def custom(code,inputs,y=0,scalar=False):
    pins=[]
    for name in inputs:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',name)
        pins.append(pin)
    kind=u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3
    c=node('Custom',-350,y,code=code,inputs=pins,output_type=kind)
    for k,val in inputs.items():
        a,s=val if isinstance(val,tuple) else (val,'')
        assert lib.connect_material_expressions(a,s,c,k),k
    return c
def save():
    # Compile at cook time so the asset pass works with NullRHI.
    if not lib.has_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE):
        lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE,True)
    assert lib.has_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE)
    assert assets.save_loaded_asset(m,False)
    u.log('FACADES54 OK '+m.get_name())

# Bandes de 64 px de quartier.face, indice 17 pour les baies, 10 pour les meurtrières.
for name,atlas,count in [
    ('M_Mahalle','Mahalle/Konak/Textures/Konak_Ornement_Base',19),
    ('M_Port','Port/MaisonRose/Textures/MaisonRose_Ornement_Base',27),
    ('M_Rade','Port/Bastion/Textures/Bastion_Ornement_Base',27),
    ('M_Enceinte',None,0)]:
    m=new(name)
    m.set_editor_property('two_sided',True)
    uv=node('TextureCoordinate',-1300,0)
    args=dict(Uv54=uv,World54=node('WorldPosition',-1300,280),Pivot54=node('ActorPositionWS',-1300,530))
    if atlas:
        args['Atlas54']=tex(atlas,850)
    else:
        args['Pigment54']=node('VertexColor',-950,850)
    house=name in ('M_Port','M_Mahalle')
    code="""
float3 p=World54.xyz-Pivot54.xyz;
float3 dx=ddx(p),dy=ddy(p);
float3 n=abs(normalize(cross(dx,dy)+.000001));
float side=1.-smoothstep(.20,.64,n.z);
float z=p.z;
float x=n.x>n.y?p.y:p.x;
float detail=1.-smoothstep(3.,16.,max(length(dx),length(dy)));
float2 seed=frac(floor(Pivot54.xy*.01+.5)*float2(.11369,.1031));
float age=frac(37.17*dot(seed,seed.yx+.381));
float silt=1.-smoothstep(8.,97.,z+8.*sin(x*.07));
float2 cell=frac(float2(x/62.+.5*floor(z/29.),z/29.));
float2 d=min(cell,1.-cell)*float2(62.,29.);
float seam=1.-smoothstep(.25,1.65,min(d.x,d.y));
float grain=sin(x*.31+sin(z*.161))*cos(.35*z+age*7.);
float wood=0.,glass=0.,cut=0.,stone=0.,lip=0.;
float2 bevel=float2(0.,0.);
"""
    if atlas:
        code+="""
float3 base=Texture2DSample(Atlas54,Atlas54Sampler,Uv54.xy).rgb;
float a=Uv54.x*COUNT54;
float id=floor(a);
float u=saturate((frac(a)-.13)/.74);
float v=saturate((Uv54.y-.09)/.77);
float edge=min(u,1.-u);
float under=1.-smoothstep(.05,.29,v);
lip=1.-smoothstep(.01,.20,edge);
bevel=float2(sign(.5-u)*lip,under*.60);
""".replace('COUNT54',str(count)+'.')
        if house:
            code+="""
wood=1.-step(1.5,id);
glass=side*(1.-step(.4,abs(id-17.)));
// L’enduit de la MaisonBleue réutilise la même bande. Exclure les grands panneaux.
float span=length(dx*ddy(Uv54.y)-dy*ddx(Uv54.y))/
    max(.0000001,abs(ddx(a)*ddy(Uv54.y)-ddy(a)*ddx(Uv54.y)));
glass*=1.-smoothstep(173.,310.,span);
stone=(1.-wood)*(1.-glass)*side;
float glint=smoothstep(.04,.94,1.-v);
float3 pane=lerp(float3(.018,.014,.010),float3(.071,.104,.116),glint);
pane*=.78+.42*age+.07*sin(33.*u);
base=lerp(base,pane,glass);
base*=1.-glass*(.39*lip+.36*under);
base*=1.-wood*(.11+.10*detail*sin(x*1.1+z*.13));
base=lerp(base,dot(base,float3(.21,.72,.07))*float3(1.09,1.,.88),.29*stone);
base*=1.-.18*stone*smoothstep(405.,625.,z);
"""
        else:
            code+="""
cut=side*(1.-step(.4,abs(id-10.)));
stone=side*step(9.,id)*(1.-cut)*(1.-step(.4,abs(id-23.)));
"""
    else:
        code+="""
float3 base=Pigment54.rgb;
cut=side*(1.-smoothstep(.051,.081,base.r))*step(150.,z);
stone=side*(1.-cut);
lip=1.-smoothstep(.01,.16,min(cell.x,1.-cell.x));
"""
    code+="""
float cavity=saturate(.55*cut+.17*silt+.27*glass*(lip+under54)+.13*detail*stone*seam);
""".replace('under54','under' if atlas else '0.')
    if not house:
        code+="""
base=lerp(base,dot(base,float3(.21,.72,.07))*float3(1.09,1.,.86),.39*stone);
base*=1.-.26*stone*detail*seam;
base=lerp(base,float3(.028,.021,.015),cut);
"""
    code+="""
base*=1.+stone*((age-.5)*.11+.075*grain*detail+.057*sin(.041*x+.023*z+age*8.));
base*=1.-silt*.31*float3(.80,.95,1.);
"""
    outputs=dict(BASE_COLOR="return saturate(base*(1.-.68*cavity));",
                 AMBIENT_OCCLUSION="return saturate(1.-cavity);",
                 ROUGHNESS="return saturate(.82-.095*wood-.53*glass+.04*cut+.035*grain*detail);",
                 SPECULAR="return .31+.23*glass-.14*cut;",
                 NORMAL="return normalize(float3(detail*(bevel*(glass*.32+cut*.29)+stone*(.13*seam*sign(cell-.5)+.039*float2(grain,-grain))),1.));")
    for i,(pin,body) in enumerate(outputs.items()):
        out(custom(code+body,args,-880+i*430,pin not in ('BASE_COLOR','NORMAL')),pin)
    save()

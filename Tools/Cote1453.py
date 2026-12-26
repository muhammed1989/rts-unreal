"""UE 5.9 commandlet. Create only campaign materials, reusing local textures."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
dest='/Game/SeuilU2/Cote1453'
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
    assert assets.save_loaded_asset(m,False)
    u.log('COTE1453 saved '+m.get_name())

m=new('M_Detroit')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
depth=node('DepthFade',-940,0,fade_distance_default=320.,opacity_default=1.)
def landing(name,y):
    return node('VectorParameter',-950,y,parameter_name=name,default_value=u.LinearColor(-1.e5,-1.e5,0.,1.))
water=dict(Launch=landing('Entree',850),Beach=landing('Sortie',1040),Fond=depth,Carte=node('TextureCoordinate',-960,200),Horloge=node('Time',-960,410),
           Grain=tex('Relief45/Limon_D',650))
out(custom("""
float2 p=Carte.xy;
float t=Horloge*.022;
float2 r=float2(.761*p.x+.649*p.y,-.649*p.x+.761*p.y);
float2 drift=float2(.6,-.38)*t;
float a=Texture2DSample(Grain,GrainSampler,p*.146+drift*.17).r-.38;
float b=Texture2DSample(Grain,GrainSampler,r*float2(.33,1.52)+drift+a*.12).r-.38;
float c=Texture2DSample(Grain,GrainSampler,p*float2(.67,2.4)-drift*1.52+b*.054).g-.38;
float d=saturate(Fond*(1.+a*.54)+.13*b);
float3 shallow=float3(.044,.334,.296);
float3 deep=float3(.006,.063,.116);
float3 col=lerp(shallow,deep,smoothstep(.04,.85,d));
float spec=smoothstep(.106,.256,.52*b+.48*c);
col*=max(.52,1.+.7*a+.58*b+.36*c);
col+=float3(.27,.44,.47)*spec;
float crest=sin(32.*Fond-2.25*Horloge+11.*a+6.*b+3.*c);
float foam=(1.-smoothstep(.025,.25,Fond))*smoothstep(-.12,.34,.43*crest+1.6*b+.9*c+.13);
float shore=min(length(p*950.-Launch.xy),length(p*950.-Beach.xy));
float churn=1.-smoothstep(320.,1280.,shore+160.*a);
float swash=.5+.5*sin(.021*shore-2.7*Horloge+8.*b+3.*c);
foam+=churn*(1.-smoothstep(.10,.36,Fond))*smoothstep(.30,.87,swash+b+c)*.60;
return lerp(col,float3(.66,.79,.74),saturate(foam)*.91);
""",water),'EMISSIVE_COLOR')
out(custom("return .66+.31*smoothstep(.0,.37,D);",dict(D=depth),440,True),'OPACITY')
save()

m=new('M_Talus')
pig=node('VertexColor',-950,-420)
contact=(root/'Tools/FoliageGrounding/Contact.hlsl').read_text(encoding='utf-8-sig').replace('return float3(foot','float3 contacts=float3(foot')
assert 'float3 contacts=' in contact
land=dict(Gaps=node('TextureCoordinate',-950,1100),Eye=node('CameraPositionWS',-950,1300),
          EndCm=node('ScalarParameter',-950,1450,parameter_name='FinContact',default_value=5000.),
          BaseTone=pig,Traces=(pig,'A'),Pos=node('WorldPosition',-950,-120),
          Nrm=node('PixelNormalWS',-950,110),Prairie=tex('Atelier/Terre',320),
          Sable=tex('Relief45/Limon_D',580),Strate=tex('Relief45/Strates_D',830))
out(custom("""
float2 q=Pos.xy*.001;
float2 r=float2(.813*q.x-.582*q.y,.582*q.x+.813*q.y);
float macro=Texture2DSample(Sable,SableSampler,r*.159).r-.38;
float broad=Texture2DSample(Prairie,PrairieSampler,q*.078+macro*.17).r-.49;
float2 uv=r+float2(macro,broad)*.14;
float meadow=Texture2DSample(Prairie,PrairieSampler,uv*1.94).g;
float soil=Texture2DSample(Sable,SableSampler,q*1.27+macro*.08).r;
float cliff=Texture2DSample(Strate,StrateSampler,float2(dot(q,float2(.58,.82)),Pos.z*.0014+uv.x*.18)).r;
float up=abs(Nrm.z);
float rock=1.-smoothstep(.868,.959,up+.043*macro);
float dry=smoothstep(165.,620.,Pos.z+490.*macro+330.*broad);
float bank=1.-smoothstep(4.,190.,Pos.z+60.+macro*160.);
float road=saturate(Traces);
float3 turf=lerp(float3(.105,.168,.046),float3(.384,.322,.129),saturate(.25+dry*.65+1.93*broad+macro));
turf=lerp(turf,BaseTone.rgb,.34)*(.44+meadow*1.18);
float3 sand=lerp(float3(.50,.386,.239),float3(.305,.17,.082),road)*(.52+1.27*soil);
float3 stone=float3(.36,.323,.258)*(.34+1.78*cliff);
float3 col=lerp(lerp(turf,sand,max(bank,road)),stone,rock*(1.-road*.85));
// Static scuffs near masonry and the paths on both sides of the ditch.
// Use physical offsets, never sample the back buffer.
float gap=min(Gaps.x,Gaps.y);
float Life01=(1.-smoothstep(.76,1.,distance(Eye.xyz,Pos.xyz)/max(1.,EndCm)))*step(1.,EndCm);
float UpDot=up;
float Noise01=soil;
float2 HalfSizeCm=float2(96.,80.);
float2 UV=float2(.5+(.5/144.)*(96.+gap),.5);
float3 marks;
{
""" + contact + """
marks=contacts;
}
float foundation=marks.b;
float lane=1.-smoothstep(40.,130.,abs(gap-125.));
float stride=Pos.y*.012+Pos.x*.009+macro*.7;
UV=float2(.5+(gap-128.+17.*sin(3.14159*floor(stride)+1.))*.004,frac(stride));
{
""" + contact + """
marks=contacts;
}
float boots=marks.r*lane*(1.-smoothstep(.16,.27,abs(UV.x-.5)))*(1.-smoothstep(.19,.32,abs(UV.y-.5)));
col*=1.-.33*foundation-.14*boots-.10*marks.g*lane;
return col*clamp(1.+.58*macro+.39*broad,.59,1.38)*lerp(.55,1.,smoothstep(-6.,48.,Pos.z+60.));
""",land),'BASE_COLOR')
out(node('Constant',-260,390,r=.83),'ROUGHNESS')
save()

m=new('M_Ecueil')
for usage in (u.MaterialUsage.MATUSAGE_NANITE,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
    lib.set_base_material_usage(m,usage,True)
    assert lib.has_material_usage(m,usage)
rock=dict(Pos=node('WorldPosition',-950,-430),Coord=node('TextureCoordinate',-950,-160),
          Roc=tex('Relief45/Strates_D',50),Tache=tex('Relief45/Limon_D',300),
          Variation=node('PerInstanceRandom',-950,550))
out(custom("""
float a=Texture2DSample(Roc,RocSampler,Coord.xy*1.8).r;
float b=Texture2DSample(Tache,TacheSampler,Pos.xy*.0029).r;
float wet=1.-smoothstep(2.,112.,Pos.z+60.+(b-.38)*82.);
float2 UV=float2(frac(Coord.x),saturate((Pos.z+85.)/116.));
float2 HalfSizeCm=float2(65.,36.);
float Noise01=b,UpDot=1.,Life01=1.;
""" + contact + """
float moss=wet*smoothstep(.345,.49,b+contacts.r*.12);
wet=saturate(wet+.24*contacts.b);
float3 calcaire=float3(.385,.342,.276)*(.41+1.61*a)*(.78+.36*Variation);
return lerp(calcaire*(1.-.44*wet),float3(.065,.098,.048),.74*moss);
""",rock),'BASE_COLOR')
out(node('TextureSample',-310,300,texture=assets.load_asset('/Game/SeuilU2/Relief45/Strates_N'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL')
out(custom("return lerp(.29,.83,smoothstep(-54.,58.,P.z));",dict(P=rock['Pos']),640,True),'ROUGHNESS')
save()

from pathlib import Path
import unreal as u
dest='/Game/SeuilU2/Batiments30'
assets=u.get_editor_subsystem(u.EditorAssetSubsystem)
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
# -Cypres3 produit une variante indépendante, sans modifier la faïence commune.
cypres='-cypres3' in u.SystemLibrary.get_command_line().lower().split()
name_asset='M_FaienceCypres' if cypres else 'M_Faience'
path=dest+'/'+name_asset
m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name_asset,dest,u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
def node(kind,x,y,**kwargs):
 e=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
 for k,v in kwargs.items():e.set_editor_property(k,v)
 return e
v=node('VertexColor',-800,0)
d=node('VectorParameter',-800,300,parameter_name='Livree',default_value=u.LinearColor(.04,.40,.48,1))
# Coordonnées relatives à l'édifice, en centimètres. Les joints ne glissent
# pas lorsque le terrain monte ou que la caméra change de projection.
pos=node('WorldPosition',-1050,550)
origin=node('ActorPositionWS',-1050,820)
relative=node('Subtract',-800,600)
assert lib.connect_material_expressions(pos,'',relative,'A')
assert lib.connect_material_expressions(origin,'',relative,'B')
surface='''
float3 p=P.xyz;
float3 dx=ddx(p), dy=ddy(p);
float3 n=abs(normalize(cross(dx,dy)+1e-7));
float pixel=max(length(dx),length(dy));
float detail=1-smoothstep(3.,16.,pixel);
float micro=1-smoothstep(.7,4.,pixel);
float u=n.x>n.y?p.y:p.x;
float v=n.z>.80?(n.x>n.y?p.x:p.y):p.z;
float2 uv=float2(u,v);
float row=floor(v/23.);
float2 brick=uv/float2(48,23)+float2(.5*frac(row*.5)*2,0);
float2 cell=frac(brick);
float2 edge=min(cell,1-cell)*float2(48,23);
float joint=1-smoothstep(.25,1.3+min(pixel,4.)*.36,min(edge.x,edge.y));
float block=frac(52.982*frac(dot(floor(brick),float2(.06711,.005837))));
float patina=sin(u*.039+sin(v*.024))*cos(v*.061+sin(u*.028));
float grain=frac(52.982*frac(dot(floor(p*.68),float3(.067,.00584,.026))))-.5;
float3 c=max(C.rgb,.001);
float3 base=pow(c,2.1);
float g=c.g/c.r, b=c.b/c.r;
float flag=step(g,.352)*step(.14,c.r);
float wall=step(.78,g)*step(.68,b)*step(b,.94);
float straw=step(.726,g)*step(g,.895)*step(b,.655)*step(.38,b);
float clay=step(.44,g)*step(g,.665)*step(b,.46);
float metal=step(.96,b)*step(g,1.2);
float accent=step(1.24,g);
float relief=1+micro*grain*.36+patina*.06;
float3 stone=base*float3(.98,.985,1.025)*(.91+.14*block);
stone*=1+detail*(-.36*joint+.10*smoothstep(.7,.96,cell.y));
base=lerp(base,stone,wall);
float bands=frac(v/34.);
float fibre=sin(u*1.65+sin(v*.059)+2*sin(u*.68));
float cover=.93+detail*(.12*bands-.28*(1-smoothstep(.02,.16,bands)))+micro*.17*fibre;
base=lerp(base,base*float3(.81,.75,.72)*cover,straw);
float2 tile=frac(float2(u/21.,v/17.));
float roll=sin(6.283*tile.x);
float shadow=1-smoothstep(.01,.20,tile.y);
base=lerp(base,base*float3(.88,.96,1.04)*(1+detail*(.13*roll-.32*shadow)),clay*step(.17,n.z));
base*=1+(1-wall)*(1-metal)*(1-clay)*(1-straw)*.11*micro*sin(u*1.7+sin(v*.4));
base=lerp(base,base*float3(.79,.92,1.13)*(1+.12*patina),metal);
base=lerp(base,lerp(float3(.004,.048,.060),float3(.034,.32,.32),.58+.42*cos(u*.23+v*.26)),accent);
base=lerp(base,D.rgb*(.82+.18*cos(u*.25)),flag);
float contact=lerp(.57,1.,smoothstep(0,68,p.z));
return saturate(base*relief*contact);
'''
roughness='return C.b>C.r*.96 && C.g<C.r*1.2 ? .46 : (C.g>C.r*1.24 ? .36 : .85);'
if cypres:
 # Masques issus des couleurs de sommets. Le grain fin s'efface au zoom stratégique.
 surface=surface.replace('base=lerp(base,D.rgb*(.82+.18*cos(u*.25)),flag);','''
float foot=1-smoothstep(8.,74.,p.z+12.*patina);
float moss=foot*wall*smoothstep(-.25,.78,patina+.5*joint*detail);
base=lerp(base,base*float3(.64,.47,.35),wall*foot*.58);
base=lerp(base,float3(.10,.126,.055)*(.84+.16*block),moss*.62);
float timber=saturate(1-wall-straw-metal-clay-accent-flag);
float veins=sin(v*.87+sin(u*.082+patina)*2.8);
base=lerp(base,base*float3(.91,.855,.79)*(1.+.13*detail*veins+.12*patina),timber);
float scratch=metal*micro*smoothstep(.89,.99,sin(v*2.7+u*.36))*smoothstep(.15,.55,patina);
base+=scratch*.14;
float3 dyed=lerp(D.rgb,dot(D.rgb,float3(.21,.72,.07)).xxx,.14)*.82;
float wear=saturate(.07+.07*patina+.12*micro*grain+.05*detail*fibre);
base=lerp(base,lerp(dyed,float3(.57,.48,.35),wear)*(.91+.09*cos(u*.25)),flag);
''')
 surface=surface.replace('return saturate(base*relief*contact);','''
// Variations minérales, carbonisation près des joints, fibres du chaume et du colombage.
float2 sandCell=floor(uv*1.1);
float sand=frac(52.982*frac(dot(sandCell,float2(.06711,.005837))))-.5;
float damp=sin(.095*u+sin(.048*v))*sin(.134*v+sin(.071*u));
float2 shingle=floor(float2(u/21.+.5*frac(.5*floor(v/17.)),v/17.));
float tileHue=frac(52.982*frac(dot(shingle,float2(.06711,.005837))));
float roof=step(.16,n.z)*saturate(straw+clay+metal);
float thatch=sin(u*2.35+.8*sin(.41*u+v*.083)+.7*sin(.39*v));
float grainWood=sin(u*1.63+sin(v*.055+2.*sin(.17*u))*.75+sin(.41*u+v*.021));
float board=1.-smoothstep(.08,1.05,abs(frac(u/23.)-.5)*23.);
base*=1.+micro*(.26*sand+.06*damp);
base*=1.+detail*(wall*(.095*damp-.18*joint)+roof*(tileHue-.5)*.27);
base=lerp(base,base*float3(.79,.81,.81)*(1.+.23*thatch*micro-.17*detail*shadow),straw);
base*=1.+timber*(.12*grainWood*micro-.22*board*detail);
base*=lerp(float3(1.,1.,1.),float3(.82,.74,.66),roof*.7);
base=lerp(base,dot(base,float3(.21,.72,.07))*float3(1.07,1.,.91),.11+.10*flag);
return saturate(base*relief*contact);
''')
 roughness='''
float nearGround=1-smoothstep(5.,70.,P.z);
float scuff=sin(P.z*2.7+dot(P.xy,float2(.28,.29)));
float detail=1-smoothstep(.7,4.,max(length(ddx(P)),length(ddy(P))));
if(C.b>C.r*.96 && C.g<C.r*1.2)return .43+.17*detail*smoothstep(.89,.99,scuff);
if(C.g<C.r*.352)return .90;
return C.g>C.r*1.24 ? .49 : .83-.12*nearGround;
'''
facade=cypres and '-classique47' not in u.SystemLibrary.get_command_line().lower().split()
for i,(pin,code) in enumerate([
('BASE_COLOR',surface),
('ROUGHNESS',roughness),
('METALLIC','return C.b>C.r*.96 && C.g<C.r*1.2 ? .24 : .0;')]):
 if facade and pin in ('BASE_COLOR','ROUGHNESS'):continue
 inputs=[]
 for name in ('C','D','P'):
  k=u.CustomInput();k.set_editor_property('input_name',name);inputs.append(k)
 e=node('Custom',-400,i*240,inputs=inputs,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+('3' if not i else '1')))
 for n,label in [(v,'C'),(d,'D'),(relative,'P')]:assert lib.connect_material_expressions(n,'',e,label)
 assert lib.connect_material_property(e,'',getattr(u.MaterialProperty,'MP_'+pin))
if facade:
 import runpy
 root47=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
 runpy.run_path(str(root47/'Tools/pbr47.py'))['bati'](node,relative,v,origin,d,surface,roughness)
 if not lib.has_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE):
  lib.set_base_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE,True)
 assert lib.has_material_usage(m,u.MaterialUsage.MATUSAGE_NANITE)
 for pin in ('BASE_COLOR','ROUGHNESS','NORMAL','AMBIENT_OCCLUSION','SPECULAR','METALLIC'):
  assert lib.get_material_property_input_node(m,getattr(u.MaterialProperty,'MP_'+pin)),pin
lib.recompile_material(m)
assert assets.save_loaded_asset(m,False)
u.log('OS30 MATERIAL OK '+path)

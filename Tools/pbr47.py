"""Expressions UE partagées. Les coordonnées restent en cm, les couleurs en espace linéaire."""
import unreal as u

lib = u.MaterialEditingLibrary


def param(node, name, value, y):
    return node('ScalarParameter', -1220, y, parameter_name=name, default_value=value,
                slider_min=0.0, slider_max=2.0), ''


def relative_position(node):
    p = node('Subtract', -900, 1180)
    for name, pin, y in (('WorldPosition', 'A', 1170), ('ActorPositionWS', 'B', 1390)):
        assert lib.connect_material_expressions(node(name, -1220, y), '', p, pin)
    return p


def wire(node, pin, code, y, **inputs):
    # Sorties indépendantes. Les expressions inutilisées sont éliminées par le compilateur.
    custom = [u.CustomInput() for _ in inputs]
    for desc, key in zip(custom, inputs):
        desc.set_editor_property('input_name', key)
    kind = 'FLOAT3' if pin in ('NORMAL', 'BASE_COLOR') else 'FLOAT1'
    graph = node('Custom', 180, y, inputs=custom, code=code,
                 output_type=getattr(u.CustomMaterialOutputType, 'CMOT_'+kind))
    for key, (src, channel) in inputs.items():
        assert lib.connect_material_expressions(src, channel, graph, key), key
    assert lib.connect_material_property(graph, '', getattr(u.MaterialProperty, 'MP_'+pin)), pin


def unites(node, base, n, orm, coord, vertex):
    # AO, rugosité, métal, dans cet ordre. N.xy est déjà décodé par le sampler Normal.
    pins = dict(O=(orm, ''), N47=(n, ''), U47=(coord, ''), P47=(relative_position(node), ''),
                Alpha47=(vertex, 'A'), Relief47=param(node, 'ForceNormale', 1.48, -620),
                Wear47=param(node, 'Usure', .45, -800), Soil47=param(node, 'Terre', .32, -980),
                Cavity47=param(node, 'Cavite', .64, -1160))
    common = """
float m47=smoothstep(.22,.74,O.b);
float2 uv47=U47.xy*8.;
float lod47=1.-smoothstep(.75,3.8,max(length(ddx(P47.xyz)),length(ddy(P47.xyz))));
float foot47=Soil47*(1.-smoothstep(2.,27.,P47.z));
float2 wave47=sin(uv47*float2(96.,132.));
float seam47=smoothstep(.12,.42,length(N47.xy));
float edge47=saturate(Wear47*lod47*(seam47+smoothstep(.93,.999,wave47.x*wave47.y)*.45));
float ao47=saturate(1.-Cavity47*((1.-O.r)*1.6+.17*seam47*lod47)-foot47*.5);
float wood47=(1.-m47)*saturate((1.-Alpha47)+1.-smoothstep(.6,.74,O.g));
float grain47=sin(uv47.y*71.+2.*sin(uv47.x*28.))*wood47*lod47;
// Dérouler la surface bombée du bouclier dans ses UV, sans glissement pendant les poses.
float2 st47=(frac(uv47)-.013)/.974;
float2 disc47=sin(st47.y*3.141593)*float2(cos(st47.x*6.283185),sin(st47.x*6.283185));
float board47=(1.-m47)*(1.-Alpha47)*lod47;
float cut47=frac(3.*disc47.x+.5);
float joint47=(1.-smoothstep(.012,.065,min(cut47,1.-cut47)))*board47;
grain47+=board47*(sin(102.*disc47.x+1.6*sin(disc47.y*5.))*.65+sin(25.*disc47.x)*.68);
ao47*=1.-.55*joint47;
"""
    wire(node, 'BASE_COLOR', common+"""
float3 diffuse47=Base47.rgb*(.43+.57*ao47)*(1.+grain47*.103);
diffuse47=lerp(diffuse47,diffuse47*float3(.64,.49,.35),saturate(foot47));
return saturate(diffuse47+edge47*(m47*.14+wood47*.035));
""", -360, Base47=(base, ''), **pins)
    wire(node, 'NORMAL', common+"""
float2 pert47=N47.xy*lerp(1.,Relief47,lod47)+float2(.021*grain47,0.);
pert47.x+=.23*sign(.5-cut47)*joint47;
pert47+=wave47*(.024*lod47*m47*seam47);
return normalize(float3(pert47,max(.18,N47.z)));
""", 100, **pins)
    wire(node, 'ROUGHNESS', common+"""
float matte47=clamp(O.g+.025+.05*grain47,.58,.96);
float metal47=clamp(O.g*.83+.055*wave47.y*lod47-edge47*.105,.23,.55);
return saturate(lerp(matte47,metal47,m47)+.18*foot47);
""", 560, **pins)
    wire(node, 'METALLIC', common+'return saturate((O.b*1.10+.07*edge47)*m47*(1.-foot47));', 1020, **pins)
    wire(node, 'AMBIENT_OCCLUSION', common+'return ao47;', 1480, **pins)


def bati(node, pos, color):
    args = dict(P47=(pos, ''), C47=(color, ''), Roof47=param(node, 'ReliefToiture', .9, -440),
                Depth47=param(node, 'ProfondeurJoints', .63, -670))
    # Les bâtiments procéduraux n'ont pas tous d'UV. La projection suit leur pivot.
    common = """
float3 p47=P47.xyz;
float3 dx47=ddx(p47),dy47=ddy(p47);
float3 dir47=abs(normalize(cross(dx47,dy47)+1e-6));
float u47=dir47.x>dir47.y?p47.y:p47.x;
float v47=dir47.z>.80?(dir47.x>dir47.y?p47.x:p47.y):p47.z;
float pixel47=max(length(dx47),length(dy47));
float d47=1.-smoothstep(3.,16.,pixel47);
float micro47=1.-smoothstep(.5,3.5,pixel47);
float2 ratios47=C47.gb/max(.001,C47.r);
float g47=ratios47.x,b47=ratios47.y;
float wall47=step(.78,g47)*step(.68,b47)*step(b47,.94);
float straw47=step(.726,g47)*step(g47,.895)*step(.38,b47)*step(b47,.655);
float tile47=step(.44,g47)*step(g47,.665)*step(b47,.46)*step(.17,dir47.z);
float2 grid47=frac(float2(u47/48.+frac(floor(v47/23.)*.5),v47/23.));
float2 mortar47=1.-smoothstep(.25,1.9,min(grid47,1.-grid47)*float2(48.,23.));
float course47=1.-smoothstep(.015,.16,frac(v47/17.));
float fibre47=sin(u47*1.65+sin(v47*.059)+2.*sin(u47*.68));
"""
    wire(node, 'NORMAL', common+"""
float2 slope47=Depth47*.19*wall47*mortar47*sign(grid47-.5)*d47;
slope47+=Roof47*tile47*d47*float2(.22*cos(u47*.2992),.27*course47);
slope47+=Roof47*straw47*float2(.15*fibre47*micro47,.085*d47*sin(v47*.1848));
return normalize(float3(slope47,1.));
""", 980, **args)
    wire(node, 'AMBIENT_OCCLUSION', common+"""
float joints47=wall47*max(mortar47.x,mortar47.y)+tile47*course47;
return saturate(1.-Depth47*.52*d47*joints47-.29*(1.-smoothstep(0.,68.,p47.z)));
""", 1310, **args)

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
    repos = node('VertexInterpolator', -810, 1600)
    assert lib.connect_material_expressions(node('PreSkinnedPosition', -1220, 1600), '', repos, '')
    pins = dict(Rest48=(repos, ''), O=(orm, ''), N47=(n, ''), U47=(coord, ''), P47=(relative_position(node), ''),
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
// Projection au repos pour suivre les poses sans glissement.
float3 p48=Rest48.xyz;
float2 disc47=float2(p48.x+p48.y,p48.z)*.035;
float2 weave48=sin(float2(p48.z,p48.x-p48.y)*3.81);
float3 h48=frac(floor(p48*2.35)*float3(.1031,.1030,.0973));
h48+=dot(h48,h48.yzx+33.33);
float fleck48=frac((h48.x+h48.y)*h48.z)-.5;
float stain48=sin(p48.x*.43+p48.y*.19+sin(p48.z*.27))*sin(p48.z*.76+sin(p48.x*.8));
float scratch48=smoothstep(.88,.998,cos(1.93*p48.z+.51*p48.y+.07*p48.x+sin(.55*p48.y)))*smoothstep(.15,.55,stain48)*m47*lod47;
float mail48=smoothstep(.26,.55,length(N47.xy))*m47*lod47;
float2 link48=frac(float2((p48.x+p48.y)/2.75+.5*floor(p48.z/1.94),p48.z/1.94))-.5;
float ring48=1.-smoothstep(.034,.15,abs(length(link48)-.32));
float board47=(1.-m47)*(1.-Alpha47)*lod47;
float cut47=frac(3.*disc47.x+.5);
float joint47=(1.-smoothstep(.012,.065,min(cut47,1.-cut47)))*board47;
grain47+=board47*(sin(102.*disc47.x+1.6*sin(disc47.y*5.))*.65+sin(25.*disc47.x)*.68);
ao47*=1.-.69*joint47;
ao47*=1.-.34*mail48*(1.-ring48);
"""
    wire(node, 'BASE_COLOR', common+"""
float3 diffuse47=Base47.rgb*(.43+.57*ao47)*(1.+grain47*.103);
diffuse47=lerp(diffuse47,diffuse47*float3(.64,.49,.35),saturate(foot47));
float cloth48=1.-m47;
float y48=dot(diffuse47,float3(.2126,.7152,.0722));
diffuse47=lerp(diffuse47,y48*float3(1.07,1.,.89),.16*cloth48+.09*m47);
diffuse47*=1.+lod47*(.27*fleck48+.094*stain48+.06*weave48.x*weave48.y*cloth48);
diffuse47=lerp(diffuse47,diffuse47*float3(.88,.91,.94)+float3(.055,.05,.044),m47);
float chips48=smoothstep(.82,1.30,fleck48+stain48+.14*grain47)*board47;
diffuse47=lerp(diffuse47,float3(.38,.21,.091),.47*chips48);
return saturate(diffuse47+edge47*(m47*.11+wood47*.024)+scratch48*.18+mail48*ring48*.065);
""", -360, Base47=(base, ''), **pins)
    wire(node, 'NORMAL', common+"""
float2 pert47=N47.xy*lerp(1.,Relief47,lod47)+float2(.021*grain47,0.);
pert47.x+=.23*sign(.5-cut47)*joint47;
pert47+=wave47*(.024*lod47*m47*seam47);
pert47+=lod47*(float2(fleck48,stain48)*float2(.087,.047)+.035*weave48*(1.-m47));
pert47+=.24*mail48*link48*ring48+float2(0.,scratch48*.086);
return normalize(float3(pert47,max(.18,N47.z)));
""", 100, **pins)
    wire(node, 'ROUGHNESS', common+"""
float matte47=clamp(O.g+.025+.05*grain47,.58,.96);
float metal47=clamp(.17+O.g*.62+(.16*fleck48+.085*stain48)*lod47-edge47*.13-scratch48*.06,.26,.61);
return saturate(lerp(matte47,metal47,m47)+.18*foot47);
""", 560, **pins)
    wire(node, 'METALLIC', common+'return saturate((O.b*1.10+.07*edge47)*m47*(1.-foot47));', 1020, **pins)
    wire(node, 'AMBIENT_OCCLUSION', common+'return ao47;', 1480, **pins)


# Couleurs du modèle architectural, avant conversion en albédo.
# Les panneaux 382f29 et le dormant 402a22 se distinguent du chêne et du crépi.
OPENING = """
float3 q51=P47.xyz;
float3 dx51=ddx(q51),dy51=ddy(q51);
float3 dir51=abs(normalize(cross(dx51,dy51)+1e-7));
float px51=max(length(dx51),length(dy51));
float fine51=1.-smoothstep(2.,11.,px51);
float face51=(1.-smoothstep(.10,.36,dir51.z))*step(28.,q51.z);
float2 rc51=C47.gb/max(.004,C47.r);
float glass51=face51*step(.175,C47.r)*step(C47.r,.237)*
    (1.-smoothstep(.026,.057,length(rc51-float2(.839,.732))));
float frame51=face51*step(.20,C47.r)*step(C47.r,.276)*
    (1.-smoothstep(.023,.055,length(rc51-float2(.656,.531))));
float x51=dir51.x>dir51.y?q51.y:q51.x;
float z51=q51.z;
// Ailes du centre. Le modèle a deux baies par aile, largeur 143 cm, hauteur 220 cm.
// Limiter le liseré extérieur à la façade des ailes. Ailleurs la couleur isole le dormant.
float2 wing51=float2(abs(abs(x51)-417.5)-59.7025,z51-270.039);
float plane51=abs(dir51.x>dir51.y?q51.x:q51.y);
float2 edge51=abs(wing51)-float2(34.03,53.27);
float sd51=max(edge51.x,edge51.y);
float fit51=(1.-smoothstep(13.,22.,abs(plane51-318.14)))*(1.-smoothstep(10.,15.,sd51))*face51;
float wall51=step(.51,C47.r)*step(.78,rc51.x)*step(.68,rc51.y)*step(rc51.y,.94);
float recess51=fit51*wall51*(1.-smoothstep(0.,11.,max(sd51,0.)));
float2 pane51=abs(wing51)-float2(27.56,45.28);
float border51=fit51*(1.-smoothstep(0.,10.,abs(max(pane51.x,pane51.y))));
float shade51=saturate(Depth51*(.39*frame51+.29*glass51+
    fine51*(.43*recess51+.36*border51*(frame51+glass51))));
float foot51=wall51*(1.-smoothstep(4.,93.,z51+9.*sin(.047*x51)));
"""


def bati(node, pos, color, origin, dye, surface, roughness):
    # Le pivot monde fournit une variation stable par édifice, indépendante de la caméra.
    channels = dict(P47=(pos, ''), C47=(color, ''), Depth51=param(node, 'ProfondeurBaie', 1., -925))
    tint = dict(C=(color,''), P=(pos,''), D=(dye,''), Pivot51=(origin,''),
                RoofTint51=param(node, 'NuanceToit', .085, -1110),
                Soil51=param(node, 'PatineSocle', .25, -1290))
    assert surface.count('return saturate(base*relief*contact);')==1
    pigment=surface.replace('return saturate(base*relief*contact);', """
float2 seed51=frac(floor(Pivot51.xy*.01+.5)*float2(.1031,.11369));
float salt51=frac(37.17*dot(seed51,seed51.yx+.381)) * 2.-1.;
float roofMask51=roof*step(96.,p.z)*(1.-flag);
base*=1.+min(RoofTint51,.18)*roofMask51*salt51*float3(1.,.36,-.63);
base*=1.-saturate(Soil51)*foot51*float3(.88,1.,1.14);
// Le verre capte le ciel en partie haute. La traverse et le seuil restent sombres.
float sky51=lerp(.5+.18*sin(z51*.058),smoothstep(-52.,48.,wing51.y),fit51);
float3 paneColor51=lerp(float3(.024,.023,.019),float3(.088,.134,.144),sky51);
base=lerp(base,paneColor51,glass51);
base*=1.-.77*shade51;
return saturate(base*relief*contact);
""")
    wire(node, 'BASE_COLOR', OPENING+pigment, -1500, **channels, **tint)
    wire(node, 'ROUGHNESS', OPENING+"""
if(glass51>.5)return clamp(Rough51+.035*fine51*sin(x51*.25),.17,.48);
if(frame51>.5)return .71;
"""+roughness, -660, C=(color,''), P=(pos,''),
         Rough51=param(node, 'RugositeVitre', .265, -1470), **channels)
    wire(node, 'SPECULAR', OPENING+"""
return saturate(.43+.12*glass51-.17*frame51-.085*foot51);
""", -10, **channels)
    args = dict(**channels, Roof47=param(node, 'ReliefToiture', .9, -440),
                Depth47=param(node, 'ProfondeurJoints', .63, -670))
    # Les bâtiments procéduraux n'ont pas tous d'UV. La projection suit leur pivot.
    common = OPENING+"""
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
// Chanfrein rentrant sur les jambages et le linteau, atténué sous le pixel.
float2 direction51=edge51.x>edge51.y?float2(sign(wing51.x)*sign(x51)*sign(abs(x51)-417.5),0.):float2(0.,sign(wing51.y));
float bevel51=frame51*(.36+.55*border51)+.58*recess51+.31*glass51*border51;
slope47*=1.-glass51;
slope47+=min(Depth51,1.4)*fine51*(fit51*direction51*bevel51+
    frame51*float2(.105*sin(.52*x51),.049*cos(.33*z51))+
    glass51*float2(.018*sin(.27*x51),.019*cos(.15*z51)));
return normalize(float3(slope47,1.));
""", 980, **args)
    wire(node, 'AMBIENT_OCCLUSION', common+"""
float joints47=wall47*max(mortar47.x,mortar47.y)+tile47*course47;
return saturate(1.-Depth47*.52*d47*joints47*(1.-glass51)-.29*(1.-smoothstep(0.,68.,p47.z))-.91*shade51-.16*foot51);
""", 1310, **args)

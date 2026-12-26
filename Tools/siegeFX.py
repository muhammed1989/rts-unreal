import unreal as u,traceback
a=u.get_editor_subsystem(u.EditorAssetSubsystem)
try:
    dest='/Game/SeuilU2/SiegeFX'
    path=dest+'/NS_Eboulement'
    if not a.does_asset_exist(path):
        src=u.load_object(None,'/Niagara/DefaultAssets/Templates/Systems/SimpleExplosion.SimpleExplosion')
        assert src
        sys=u.AssetToolsHelpers.get_asset_tools().duplicate_asset('NS_Eboulement',dest,src)
        assert sys
        a.save_loaded_asset(sys,False)
        u.log('FX43 Niagara '+sys.get_path_name())

except Exception:
    u.log_error('FX43 '+traceback.format_exc())
try:
    import unreal as u
    a=u.get_editor_subsystem(u.EditorAssetSubsystem)
    dest='/Game/SeuilU2/SiegeFX'
    lib=u.MaterialEditingLibrary
    tools=u.AssetToolsHelpers.get_asset_tools()
    def mat(name):
        path=dest+'/'+name
        m=a.load_asset(path) if a.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
        lib.delete_all_material_expressions(m)
        m.set_editor_property('two_sided',True)
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        def node(t,x,y):
            return lib.create_material_expression(m,getattr(u,'MaterialExpression'+t),x,y)
        v=node('VertexColor',-600,-150)
        uv=node('TextureCoordinate',-600,180)
        s=node('Custom',-300,200)
        inputs=[]
        for k in ('T','Alpha'):
            j=u.CustomInput();j.set_editor_property('input_name',k);inputs.append(j)
        s.set_editor_property('inputs',inputs)
        s.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
        s.set_editor_property('code','''
    float2 p=2*T-1;
    float r=dot(p,p);
    float n=0.0;
    float g=1;
    for(int i=0;i<4;i++){
     float2 q=p*(3.4*g)+23.9;
     float2 b=floor(q), f=frac(q);
     f=f*f*(3-2*f);
     float4 h=frac(sin(dot(b,float2(41.3,289.1))+float4(0,41.3,289.1,330.4))*1854.18);
     n+=(lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y)-.5)/g;
     g*=2.07;
    }
    return Alpha*saturate(1.0-r*1.12+n*.74)*saturate((1-r)*3.1);
    ''')
        assert lib.connect_material_expressions(uv,'',s,'T')
        assert lib.connect_material_expressions(v,'A',s,'Alpha')
        assert lib.connect_material_property(s,'',u.MaterialProperty.MP_OPACITY)
        assert lib.connect_material_property(v,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        lib.recompile_material(m)
        assert a.save_loaded_asset(m,False)
        u.log('FX43 material '+path)
    mat('M_Cendres')

except Exception:
    u.log_error('FX43 '+traceback.format_exc())
try:
    from pathlib import Path
    import struct
    # Répartition en cellules 6x6x4. Les coordonnées restent locales au maillage original.
    out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/'Osmanli'/'Fracture43.bin'
    def export():
        b=bytearray()
        for i in range(1,18):
            for age in range(3 if i==17 else 1,5):
                name=f'OS_{i:02}_{age}'
                m=a.load_asset('/Game/SeuilU2/Batiments30/'+name)
                vs,ids,*_=u.ProceduralMeshLibrary.get_section_from_static_mesh(m,1,0)
                p=[(v.x,v.y,v.z) for v in vs]
                assert p and ids,name
                lo=[min(k) for k in zip(*p)]
                hi=[max(k) for k in zip(*p)]
                groups={}
                for t in range(0,len(ids),3):
                    tri=[p[ids[t+j]] for j in range(3)]
                    key=tuple(min(d-1,max(0,int((sum(c)/3-l)*d/max(.01,h-l)))) for c,d,l,h in zip(zip(*tri),(6,6,4),lo,hi))
                    groups.setdefault(key,[]).extend(tri)
                b.extend(struct.pack('<ii',i*10+age,len(groups)))
                for key,points in sorted(groups.items()):
                    center=[sum(k)/len(k) for k in zip(*points)]
                    b.extend(struct.pack('<fffi',*center,len(points)))
                    for pt in points:
                        b.extend(struct.pack('<hhh',*(round((x-y)*10) for x,y in zip(pt,center))))
        out.write_bytes(b)
        u.log('FX43 Fractures '+str(len(b)))
    export()

except Exception:
    u.log_error('FX43 '+traceback.format_exc())

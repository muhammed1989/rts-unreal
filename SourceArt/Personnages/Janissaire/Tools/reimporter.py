"""Rouvrir le .blend et chaque .glb dans une scène propre, contrôler le LOD en plongée."""
from studio import *
import json
files=json.loads((ART/'manifest.json').read_text())['models']
bpy.ops.wm.open_mainfile(filepath=str(ART/'Janissaire.blend'))
assert set(o.name for o in bpy.data.objects if o.type=='MESH')==set(files)
assert sum(bool(i.packed_file) for i in bpy.data.images)==9
for name,item in files.items():
    obj=bpy.data.objects[name]
    assert not obj.data.validate(),name
    assert obj.hide_render==(name!='Fusilier')
bpy.ops.wm.read_factory_settings(use_empty=True)
import studio as st
st.s=bpy.context.scene
studio(True)
for name,item in files.items():
    bpy.ops.import_scene.gltf(filepath=str(ART/(name+'.glb')))
    obj=bpy.context.selected_objects[0]
    assert obj.name==name and obj.type=='MESH'
    assert not obj.data.validate(),name
    assert len(obj.data.polygons)==item['triangles']
    assert len(obj.data.materials)==item['materials']
    if name.startswith('Fusilier'):
        render('Revue/'+name+'_GLB',34,480,2.1,(0,0,.93),49)
    print('OK',name)
    bpy.data.objects.remove(obj,do_unlink=True)

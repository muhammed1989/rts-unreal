"""Vérification indépendante des importations Blender et des scènes partagées."""
import bpy,sys
from roles import *
def verify(c,age):
    rows=roster(c,age)
    path=ROOT/'Blender'/f'{c}_Age{age}.blend'
    if not path.exists() and '--partiel' in sys.argv:return
    bpy.ops.wm.open_mainfile(filepath=str(path))
    scene=bpy.context.scene
    names=set(r['code'] for r in rows)
    cav=set(r['code']+'_monture' for r in rows if r['famille']=='cav')
    visible={o.name for o in scene.objects if o.type=='MESH' and not o.hide_render}
    assert visible==names|cav,visible^(names|cav)
    for o in scene.objects:
        if o.type!='MESH':continue
        assert not o.data.validate(),o.name
        if o.name in names:assert 'Equipement' in o.vertex_groups
        if o.name in cav:assert tuple(o.location)==tuple(scene.objects[o.name.split("_monture")[0]].location)
    assert all(im.packed_file for im in bpy.data.images if im.source=='FILE' and im.filepath)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for path in sorted((ROOT/'GLB'/c/str(age)).glob('*.glb')):
        bpy.ops.import_scene.gltf(filepath=str(path))
        mesh=bpy.context.selected_objects
        assert len(mesh)==1 and mesh[0].name==path.stem,path
        assert not mesh[0].data.validate(),path
        bpy.data.objects.remove(mesh[0],do_unlink=True)
        bpy.data.orphans_purge(do_recursive=True)
    print('RELU',c,age,len(rows)+2,flush=True)
for age in range(1,5):
    if '--dernier' in sys.argv and age!=4:continue
    for c in CIV:verify(c,age)

"""Render the project's own models as command portraits with Blender bpy."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Saved/Blender'))
import bpy
from mathutils import Vector
out=root/'Content/Portail/Ordres'
out.mkdir(exist_ok=True)
for name in ['House','Barracks','Bazaar','Keep','Cites/GrandeCoupole','Worker','Guard','GuardB','GuardC','Rider','Cannon','Hall']:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    bpy.ops.import_scene.gltf(filepath=str(root/'SourceArt'/(name+'.glb')))
    corners=[o.matrix_world@Vector(p) for o in s.objects if o.type=='MESH' for p in o.bound_box]
    target=sum(corners,Vector())/len(corners)
    unit=name in ['Worker','Guard','GuardB','GuardC']
    direction=Vector((.56,-1,.16 if unit else .65)).normalized()
    rot=(-direction).to_track_quat('-Z','Y')
    view=[rot.inverted()@(p-target) for p in corners]
    size=max(max(p[i] for p in view)-min(p[i] for p in view) for i in [0,1])
    if unit:target.z+=size*.16
    bpy.ops.object.camera_add(location=target+direction*size*3)
    s.camera=bpy.context.object
    s.camera.rotation_euler=rot.to_euler()
    s.camera.data.type='ORTHO'
    s.camera.data.ortho_scale=size*(.72 if unit else .96)
    for pos,power,tint in [((-3,-4,6),3.7,(1,.84,.64)),((2,2,3),3.3,(.67,.88,1)),((4,-3,2),1.5,(1,.91,.85))]:
        bpy.ops.object.light_add(type='SUN')
        light=bpy.context.object
        light.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
        light.data.energy=power
        light.data.color=tint
    s.render.engine='CYCLES'
    s.cycles.samples=6
    s.cycles.use_denoising=False
    s.render.resolution_x=s.render.resolution_y=192
    s.render.resolution_percentage=100
    s.render.film_transparent=True
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.filepath=str(out/(name.split('/')[-1]+'.png'))
    bpy.ops.render.render(write_still=True)

"""Planche de contrôle Blender, réimportation des GLB sans modifier les sources du jeu."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=6
s.cycles.use_denoising=True
s.cycles.max_bounces=3
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.view_settings.exposure=-.25
s.world=bpy.data.worlds.new("Ciel")
s.world.use_nodes=True
sky=s.world.node_tree.nodes.get('Background')
sky.inputs[0].default_value=(.72,.81,1,1)
sky.inputs[1].default_value=.68
bpy.ops.object.light_add(type='SUN',location=(0,0,20))
sun=bpy.context.object
sun.data.energy=3.72
sun.data.angle=.13
sun.data.color=(1,.855,.688)
sun.rotation_euler=Vector((.54,.46,-.91)).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.light_add(type='AREA',location=(0,13,16))
light=bpy.context.object
light.data.energy=2400
light.data.shape='DISK'
light.data.size=12
light.rotation_euler=(-light.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.013))
floor=bpy.context.object
m=bpy.data.materials.new('Terre')
m.diffuse_color=(.31,.27,.198,1)
floor.data.materials.append(m)
def place(key,x,y,angle=0):
    path=root/'GLB'/key.split('_')[0]/(key+'.glb')
    bpy.ops.import_scene.gltf(filepath=str(path),merge_vertices=True)
    obj=bpy.context.selected_objects[0]
    assert not obj.data.validate(),key
    obj.location=(x,y,0)
    obj.rotation_mode='XYZ'
    obj.rotation_euler.z=math.radians(angle)
    print(key,len(obj.data.polygons),tuple(round(i,2) for i in obj.dimensions),flush=True)
cases=[['EA','FR_notre_dame_A4','OT_azure_mosque_A4','JA_castle_A4','MA_great_mosque_A4','CH_pagoda_A4','RU_kremlin_A3'],['EB','MO_ger_A2','EN_mill_A3','AB_house_of_wisdom_A3','HR_house_A3','VIK_longhouse_A3','OT_mining_camp_A4']]
for i,case in enumerate(cases):
    if i!=int(sys.argv[1]):continue
    for j,key in enumerate(case[1:]):place(key,(j%3-1)*11.8,6 if j<3 else -6,-22 if j%2 else 22)
    bpy.ops.object.camera_add(location=(0,-39,28))
    cam=bpy.context.object
    cam.data.type='ORTHO'
    cam.data.ortho_scale=38
    cam.rotation_euler=(Vector((0,0,2.7))-cam.location).to_track_quat('-Z','Y').to_euler()
    s.camera=cam
    s.render.resolution_x=1650
    s.render.resolution_y=995
    s.render.filepath=str(root/(case[0]+'.png'))
    bpy.ops.render.render(write_still=True)

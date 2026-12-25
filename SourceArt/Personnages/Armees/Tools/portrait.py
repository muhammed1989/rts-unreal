"""Rendu collectif des maillages réimportés depuis le catalogue."""
from studio import *
import json
studio(True)
models={x['id']:x for x in json.loads((ROOT/'manifest.json').read_text(encoding='utf8'))['characters'] if x['age']==4}
def place(id,x,y,az):
    a=models[id]
    folder=ROOT/'GLB'/id[:2]/'4'
    for name in (a['code'],a['monture']):
        if not name:continue
        bpy.ops.import_scene.gltf(filepath=str(folder/(name+'.glb')))
        ob=bpy.context.selected_objects[0]
        ob.location=(x,y,0)
        ob.rotation_mode='XYZ'
        ob.rotation_euler.z=radians(az)
place('FR40',.09,1.11,31)
place('OT51',-1.68,-.08,17)
place('GE47',1.36,-.21,-33)
place('OT24',-2.57,.984,27)
place('GE33',2.61,1.29,-22)
material('Sol','6b6154')
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.003))
bpy.context.object.data.materials.append(M['Sol'])
for ob in s.objects:
    if ob.type=='LIGHT':
        ob.location*=1.8
        ob.data.energy*={'Soie':5.4,'Rebond':2.8,'Liseré':7.4,'Dos':2.8}[ob.name]
        ob.data.size*=1.3
s.world.node_tree.nodes.get('Background').inputs[1].default_value=.32
cam=s.camera
cam.location=(0,-8,3.98)
cam.rotation_euler=(V((-.14,.51,1.31))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.ortho_scale=7.28
s.render.resolution_x=1536
s.render.resolution_y=876
s.cycles.samples=10
s.render.filepath=str(ROOT/'Cortege.png')
bpy.ops.render.render(write_still=True)

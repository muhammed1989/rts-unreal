"""Un GLB équipé par personnage et deux montures partagées par peuple et âge."""
from tenues import *
from armes import arms,weapon
from monture import horse
from studio import studio,s
import json,sys,time
import numpy as np
from mathutils import Vector

def soldier(a):
    m=Piece(a.code)
    face(m,a)
    coiffure(m,a)
    torso(m,a)
    for k in (-1,1):legs(m,a,k)
    hands=arms(m,a)
    split=len(m.v)
    weapon(m,a,*hands)
    m.v=[(x*a.width,y*a.width+(.11 if a.rider else 0),z*a.height+(.761 if a.rider else 0)) for x,y,z in m.v]
    ob=m.finish()
    group=ob.vertex_groups.new(name='Equipement')
    group.add(list(range(split,len(m.v))),1,'REPLACE')
    return ob

def export(ob,path):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(path),export_format='GLB',use_selection=True,
        export_animations=False,export_image_format='JPEG',export_jpeg_quality=79,export_extras=False)
    ob.select_set(False)

def setup():
    studio(False)
    s.render.film_transparent=True
    s.render.image_settings.color_mode='RGBA'
    s.cycles.samples=3
    s.cycles.max_bounces=2
    s.render.threads_mode='FIXED'
    s.render.threads=12
    s.render.use_persistent_data=True
    for ob in s.objects:
        if ob.type=='LIGHT':ob.data.energy*=1.23
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'

def snap(obs,name,rider=False):
    for ob in obs:ob.hide_render=False
    cam=s.camera
    az=radians(-32 if rider else -24)
    el=radians(9)
    v=V((sin(az)*cos(el),-cos(az)*cos(el),sin(el)))
    cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler()
    rot=cam.rotation_euler.to_matrix()
    coords=[]
    for ob in obs:
        vs=ob.data.vertices
        a=np.empty(3*len(vs),dtype=np.float32)
        vs.foreach_get('co',a)
        coords.append(a.reshape(-1,3))
    pts=np.concatenate(coords)@np.array(rot)
    lo,hi=pts.min(axis=0),pts.max(axis=0)
    span=max((hi[0]-lo[0])*1.15,hi[1]-lo[1],2.08 if not rider else 2.98)*1.087
    mid=(hi+lo)/2
    mid[1]=lo[1]+.454*span
    cam.location=rot@V(mid)+v*6
    cam.data.ortho_scale=span
    s.render.resolution_x=360
    s.render.resolution_y=416
    s.render.filepath=str(ROOT/'Planches'/(name+'.png'))
    bpy.ops.render.render(write_still=True)
    for ob in obs:ob.hide_render=True

def remove(ob):
    me=ob.data
    bpy.data.objects.remove(ob,do_unlink=True)
    if not me.users:bpy.data.meshes.remove(me)

def batch(c,age,only=None):
    rows=roster(c,age)
    folder=ROOT/'GLB'/c/str(age)
    folder.mkdir(exist_ok=True,parents=True)
    horses={}
    for heavy in (False,True):
        ob=horse(c,age,heavy)
        horses[ob.name]=ob
        if not only:export(ob,folder/(ob.name+'.glb'))
        ob.hide_render=True
    group=[]
    mounts=[]
    for row in rows:
        a=Unit(row)
        if only and a.id not in only:continue
        ob=soldier(a)
        group.append(ob)
        if not only:export(ob,folder/(a.code+'.glb'))
        mounts.append(horses[a.horse] if a.rider else None)
        snap([ob]+([mounts[-1]] if a.rider else []),a.code,a.rider)
        print('DONE',a.code,flush=True)
    if not only:
        # Une scène complète, montures instanciées, GLB individuels à l'origine.
        for j,(ob,mount) in enumerate(zip(group,mounts)):
            ob.location=((j%8-3.5)*2.65,(j//8)*3.95,0)
            ob.hide_render=False
            if mount:
                h=mount.copy()
                h.location=ob.location
                h.name=ob.name+'_monture'
                h.hide_render=False
                bpy.context.scene.collection.objects.link(h)
        for area in bpy.context.screen.areas:
            if area.type=='VIEW_3D':
                view=area.spaces.active
                view.region_3d.view_location=(0,((len(group)-1)//8)*1.98,1)
                view.region_3d.view_distance=23+len(group)*.24
                view.region_3d.view_rotation=mathutils.Euler((.87,0,-.12)).to_quaternion()
                view.region_3d.view_perspective='ORTHO'
                view.shading.color_type='TEXTURE'
        for h in horses.values():h.hide_set(True)
        s.camera.location=(0,-23,27)
        s.camera.rotation_euler=(V((0,((len(group)-1)//8)*1.98,1))-s.camera.location).to_track_quat('-Z','Y').to_euler()
        s.camera.data.ortho_scale=31
        s.render.resolution_x=2400
        s.render.resolution_y=2400
        s.render.filepath='//Revue_'+c+str(age)+'.png'
        for ob in s.objects:
            if ob.type=='LIGHT':
                ob.location*=8
                ob.data.energy*=68
                ob.data.size*=8
        bpy.ops.file.pack_all()
        bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Blender'/f'{c}_Age{age}.blend'),compress=True)

if __name__=='__main__':
    setup()
    batch(sys.argv[1],int(sys.argv[2]),sys.argv[3:])

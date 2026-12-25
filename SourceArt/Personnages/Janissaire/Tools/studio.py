from atelier import *
s=bpy.context.scene

def studio(full):
    s.world=bpy.data.worlds.new("Atelier")
    s.world.use_nodes=True
    bg=s.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.53,.61,.72,1)
    bg.inputs[1].default_value=.55
    s.render.engine='CYCLES'
    s.cycles.samples=8 if full else 2
    s.cycles.use_denoising=True
    s.cycles.max_bounces=3
    s.render.film_transparent=False
    nt=s.world.node_tree
    grey=nt.nodes.new('ShaderNodeBackground')
    grey.inputs[0].default_value=(.51,.51,.51,1)
    mix=nt.nodes.new('ShaderNodeMixShader')
    ray=nt.nodes.new('ShaderNodeLightPath')
    nt.links.new(ray.outputs['Is Camera Ray'],mix.inputs[0])
    nt.links.new(bg.outputs[0],mix.inputs[1])
    nt.links.new(grey.outputs[0],mix.inputs[2])
    nt.links.new(mix.outputs[0],nt.nodes.get("World Output").inputs[0])
    s.view_settings.exposure=-.52
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGB'
    for name,p,w,size,col in [('Soie',(-2,-3,3.8),245,2.4,(1,.85,.67)),
                              ('Rebond',(2,-2,2),90,2.2,(.79,.88,1)),
                              ('Liseré',(1,2.2,3.2),290,1.65,(1,.9,.72)),
                              ('Dos',(-2,2,2),100,1.8,(.78,.86,1))]:
        bpy.ops.object.light_add(type='AREA',location=p)
        l=bpy.context.object
        l.name=name
        l.data.energy=w
        l.data.shape='DISK'
        l.data.size=size
        l.data.color=col
        l.rotation_euler=(V((0,0,1))-l.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add()
    s.camera=bpy.context.object
    s.camera.data.type='ORTHO'

def render(name,angle,size,scale=2.1,center=(0,0,.93),pitch=0):
    a,b=radians(angle),radians(pitch)
    v=V((sin(a)*cos(b),-cos(a)*cos(b),sin(b)))
    cam=s.camera
    cam.data.ortho_scale=scale
    cam.location=V(center)+5*v
    cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler()
    s.render.resolution_x=s.render.resolution_y=size
    s.render.filepath=str(ROOT/name)
    bpy.ops.render.render(write_still=True)

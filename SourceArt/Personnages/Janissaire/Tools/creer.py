import sys
from studio import *
from habit import habit,limbs
from visage import anatomy,bork
full='--final' in sys.argv
body=Piece('Fusilier')
anatomy(body)
bork(body)
habit(body)
for side in (-1,1):
    limbs(body,side)
actor=body.finish()
studio(full)
if full:
    from objets import fusil,sabre,pouch
    items=[fusil(),sabre(),pouch()]
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.file.pack_all()
    lod=actor.copy()
    lod.data=actor.data.copy()
    lod.name='Fusilier_LOD1'
    bpy.context.collection.objects.link(lod)
    bpy.context.view_layer.objects.active=lod
    mod=lod.modifiers.new('Distance','DECIMATE')
    mod.ratio=.26
    mod.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=mod.name)
    # Nettoyer les faces après réduction avant de laisser l'exporteur les lire.
    lod.data.validate()
    lod.data.update()
    assert not lod.data.validate()
    for ob in [actor,*items,lod]:
        bpy.ops.object.select_all(action='DESELECT')
        bpy.context.view_layer.objects.active=ob
        ob.select_set(True)
        bpy.ops.export_scene.gltf(filepath=str(ART/(ob.name+'.glb')),export_format='GLB',
                                  use_selection=True,export_animations=False,export_image_format='AUTO')
        ob.hide_render=True
    for ob,(name,scale,y) in zip(items,[('Fusil',1.64,.24),('Sabre',1.09,.29),('Giberne',.19,0)]):
        ob.hide_render=False
        ob.location=(-y,0,.93 if name!='Giberne' else .987)
        render('Revue/'+name,-9 if name=='Giberne' else 0,900,scale,pitch=10 if name=='Giberne' else 0)
        ob.hide_render=True
        ob.hide_set(True)
    lod.hide_render=False
    render('Revue/Distance',34,640,2.1,(0,0,.93),49)
    lod.hide_render=True
    lod.hide_set(True)
    actor.hide_render=False
    actor.select_set(True)
    bpy.context.view_layer.objects.active=actor
    render('Revue/Portrait',26,1152,.852,(0,0,1.485),3)
    render('Revue/Tactique',34,640,2.1,(0,0,.93),49)
    for name,angle in [('01_Face',0),('02_Dos',180),('03_Profil_gauche',90),
                       ('04_Profil_droit',-90),('05_Trois_quarts',45),('06_Trois_quarts',-45)]:
        render('Rodin/'+name,angle,1280)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_location=(0,0,.93)
            area.spaces.active.region_3d.view_distance=3
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='TEXTURE'
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Janissaire.blend'))
else:
    render('Revue/Face_test',0,800)
    render('Revue/Profil_test',53,800)
    render('Revue/tete',12,600,.53,(0,0,1.63))
    render('Revue/dos',166,680)

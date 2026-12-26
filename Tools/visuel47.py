"""UE 5.9. Sans option, audit seul. -Appliquer47 ou une étape ciblée."""
from pathlib import Path
import math
import random
import re
import runpy
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
lib = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
base = '/Game/SeuilU2'
args = set(u.SystemLibrary.get_command_line().lower().split())
apply = '-appliquer47' in args
if not sm or not u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem):
    raise RuntimeError('Ouvrir UnrealEditor-Cmd avec -ExecutePythonScript et -RenderOffscreen')
if (apply or '-materiaux47' in args) and '-cypres3' not in args:
    raise RuntimeError('Préciser -Cypres3 avant de modifier les matériaux')


def save(obj):
    if not assets.save_loaded_asset(obj, False):
        raise RuntimeError(obj.get_path_name())


def usage(mat, flag):
    if lib.has_material_usage(mat, flag):
        return
    if isinstance(mat, u.MaterialInstanceConstant):
        lib.set_material_usage_override(mat, flag, True, True)
    elif isinstance(mat, u.Material):
        lib.set_base_material_usage(mat, flag, True)
    else:
        raise ValueError(mat)
    if not lib.has_material_usage(mat, flag):
        raise RuntimeError(mat.get_path_name())
    save(mat)


def architecture(write):
    # Liste fermée. Aucun arbre, équipement mobile, maillage procédural ou squelette.
    prefix = base + '/Batiments30/'
    paths = sorted(p.split('.')[0] for p in assets.list_assets(prefix, recursive=False)
                   if re.fullmatch(r'OS_\d{2}_[1-4]', p.split('.')[0].split('/')[-1]))
    assert len(paths) == 66, len(paths)
    paths += [base + '/Relief45/' + name for name in ('Corniche', 'Aiguille', 'Banc')]
    n = 0
    for path in paths:
        mesh = assets.load_asset(path)
        if not isinstance(mesh, u.StaticMesh):
            raise ValueError(path)
        slots = [slot.material_interface for slot in mesh.get_editor_property('static_materials')]
        settings = sm.get_nanite_settings(mesh)
        enabled = settings.get_editor_property('enabled')
        # OS est rendu avec les deux faïences. Ne pas modifier les matériaux moteur.
        for mat in slots:
            if not mat or not mat.get_path_name().startswith('/Game/'):
                continue
            parent = mat
            while isinstance(parent, u.MaterialInstanceConstant):
                parent = parent.get_editor_property('parent')
            if parent.get_editor_property('blend_mode') not in (u.BlendMode.BLEND_OPAQUE, u.BlendMode.BLEND_MASKED):
                raise ValueError('Matériau incompatible ' + path)
            if write:
                usage(mat, u.MaterialUsage.MATUSAGE_NANITE)
        if write and not enabled:
            # Préserver intégralement le repli pour les PC sans Nanite et la collision.
            settings.set_editor_property('enabled', True)
            settings.set_editor_property('fallback_relative_error', 0.0)
            settings.set_editor_property('fallback_percent_triangles', 1.0)
            sm.set_nanite_settings(mesh, settings, True)
            save(mesh)
            enabled = sm.get_nanite_settings(mesh).get_editor_property('enabled')
            assert enabled, path
        n += int(enabled)
    u.log(f'VISUEL47 Nanite={n}/{len(paths)}')
    if write:
        assert n == len(paths)


def personnages(write):
    sk = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    for name in ('Brebis', 'Paysan', 'Maraichere', 'Orta', 'Garde', 'Fusilier', 'Sipahi', 'Chevalier'):
        obj = assets.load_asset(f'{base}/Units46/{name}/SkeletalMeshes/{name}')
        assert isinstance(obj, u.SkeletalMesh), name
        before = sk.get_num_verts(obj, 0)
        if write and sk.get_lod_count(obj) == 1:
            # Réduction UE réservée aux LOD dérivés. LOD 0 et les os ne sont pas édités.
            if not sk.regenerate_lod(obj, 3, False, False):
                raise RuntimeError(name)
            sizes = [sk.get_num_verts(obj, i) for i in range(3)]
            assert before == sizes[0] and sizes[0] > sizes[1] > sizes[2] > 0, sizes
            save(obj)
        counts = [sk.get_num_verts(obj, i) for i in range(sk.get_lod_count(obj))]
        u.log(f'VISUEL47 {name} sommets={counts}')


def prairie():
    dest = base + '/Prairie47'
    path = dest + '/SM_Touffe'
    if not assets.does_asset_exist(path):
        # Un bouquet peu coûteux, opaque et sans vent, hauteur en cm.
        file = root/'Saved'/'SM_Touffe.obj'
        rng = random.Random(4701)
        with file.open('w', encoding='ascii') as f:
            for i in range(22):
                a = rng.uniform(0, 2*math.pi)
                r = 28*math.sqrt(rng.random())
                x, y = r*math.cos(a), r*math.sin(a)
                w, h = rng.uniform(1.05, 2.45), rng.uniform(10, 25)
                dx, dy = math.cos(a), math.sin(a)
                for vx, vy, vz in ((x-dy*w, y+dx*w, 0), (x+dy*w, y-dx*w, 0), (x+dx*9+4, y+dy*9, h)):
                    f.write(f'v {vx:.4f} {vy:.4f} {vz:.4f}\n')
                f.write('vt 0 0\nvt 1 0\nvt 0.5 1\n')
                j = 3*i+1
                f.write(f'f {j}/{j} {j+1}/{j+1} {j+2}/{j+2}\n')
        task = u.AssetImportTask()
        for k, val in dict(filename=str(file), destination_path=dest, automated=True, save=True).items():
            task.set_editor_property(k, val)
        tools.import_asset_tasks([task])
    mesh = assets.load_asset(path)
    assert isinstance(mesh, u.StaticMesh)
    ns = sm.get_nanite_settings(mesh)
    if ns.get_editor_property('enabled'):
        ns.set_editor_property('enabled', False)
        sm.set_nanite_settings(mesh, ns, True)
    sm.remove_collisions(mesh)
    mpath = dest + '/M_Herbe'
    mat = assets.load_asset(mpath) if assets.does_asset_exist(mpath) else tools.create_asset('M_Herbe', dest, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided', True)
    mat.set_editor_property('tangent_space_normal', False)
    def expr(kind, x, y, **kw):
        e = lib.create_material_expression(mat, getattr(u, 'MaterialExpression'+kind), x, y)
        for k, v in kw.items():
            e.set_editor_property(k, v)
        return e
    def connect(a, b, slot):
        assert lib.connect_material_expressions(a, '', b, slot)
    color = expr('LinearInterpolate', -400, 0)
    for i, rgb in enumerate(((.085, .139, .032), (.38, .32, .102))):
        connect(expr('Constant3Vector', -760, i*150, constant=u.LinearColor(*rgb, 1)), color, 'AB'[i])
    connect(expr('PerInstanceRandom', -740, 330), color, 'Alpha')
    # Normale monde identique sur les deux faces. UE ne retourne que la normale tangente.
    normal = expr('Constant3Vector', -360, 460, constant=u.LinearColor(0, 0, 1, 1))
    # Après import OBJ, V=1 à la racine. Nuancer le pied de chaque brin sans texture.
    ramp = expr('LinearInterpolate', -400, -320)
    connect(expr('Constant', -750, -460, r=1.18), ramp, 'A')
    connect(expr('Constant', -750, -330, r=.51), ramp, 'B')
    height = expr('ComponentMask', -750, -190, r=False, g=True, b=False, a=False)
    connect(expr('TextureCoordinate', -1050, -180, coordinate_index=0), height, '')
    connect(height, ramp, 'Alpha')
    tinted = expr('Multiply', -180, -100)
    connect(color, tinted, 'A')
    connect(ramp, tinted, 'B')
    for pin, value in [('BASE_COLOR', tinted), ('NORMAL', normal), ('ROUGHNESS', expr('Constant', -400, 290, r=.91))]:
        assert lib.connect_material_property(value, '', getattr(u.MaterialProperty, 'MP_'+pin))
    usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    lib.recompile_material(mat)
    save(mat)
    mesh.set_material(0, mat)
    save(mesh)
    u.log('VISUEL47 prairie ' + str(mesh.get_bounds().box_extent))

    # Les anciennes lisières, fleurs, berges et roseaux sont des triangles sans UV.
    # Leur normale monde reste orientée vers le ciel, quelle que soit la face visible.
    lpath = dest + '/M_Lisieres48'
    mat = assets.load_asset(lpath) if assets.does_asset_exist(lpath) else tools.create_asset('M_Lisieres48', dest, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided', True)
    mat.set_editor_property('tangent_space_normal', False)
    tint = expr('LinearInterpolate', -120, 0)
    connect(expr('VertexColor', -540, 0), tint, 'A')
    connect(expr('Constant3Vector', -540, 190, constant=u.LinearColor(.32, .31, .092, 1)), tint, 'B')
    connect(expr('Constant', -540, 340, r=.24), tint, 'Alpha')
    normal = expr('Constant3Vector', -240, 560, constant=u.LinearColor(0, 0, 1, 1))
    for pin, value in [('BASE_COLOR', tint), ('NORMAL', normal), ('ROUGHNESS', expr('Constant', -240, 730, r=.94))]:
        assert lib.connect_material_property(value, '', getattr(u.MaterialProperty, 'MP_'+pin))
    lib.recompile_material(mat)
    save(mat)
    u.log('HERBE48 lisieres OK')


if apply or '-prairie47' in args:
    prairie()
if apply or '-materiaux47' in args:
    for name in ('faience30', 'importUnits46'):
        runpy.run_path(str(root/'Tools'/(name+'.py')), run_name='__main__')
    for name in ('M_FaienceCypres', 'M_Faience'):
        usage(assets.load_asset(base+'/Batiments30/'+name), u.MaterialUsage.MATUSAGE_NANITE)
architecture(apply or '-nanite47' in args)
personnages(apply or '-lod47' in args)
u.log('VISUEL47 FIN')

"""Construit quatre cartes de contrôle dans une session de l'éditeur UE."""
import json
import math
from pathlib import Path
import struct
import traceback
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
ART = ROOT / "SourceArt"
SCENE = json.loads((ART / "scene.json").read_text(encoding="utf-8"))
SAVE = ROOT / "Saved" / "SeuilU2"
SAVE.mkdir(parents=True, exist_ok=True)
REPORT = SAVE / "import.json"
CONTENT = "/Game/SeuilU2"
LEVEL = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
V = ue.Vector
R = ue.Rotator


def calibration():
    # Une pyramide décentrée révèle les axes et l'échelle de l'importeur.
    path = SAVE / "Axes.glb"
    points = [(0, 1, 3), (2, 1, 3), (2, 1, 5), (0, 1, 5), (1, 3, 4)]
    order = [0, 1, 2, 0, 2, 3, 0, 4, 1, 1, 4, 2, 2, 4, 3, 3, 4, 0]
    binary = b"".join(struct.pack("<3f", *points[i]) for i in order)
    data = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}],
            "nodes": [{"mesh": 0}], "meshes": [{"name": "Axes", "primitives": [
            {"attributes": {"POSITION": 0}}]}], "buffers": [{"byteLength": len(binary)}],
            "bufferViews": [{"buffer": 0, "byteLength": len(binary), "target": 34962}],
            "accessors": [{"bufferView": 0, "componentType": 5126, "type": "VEC3",
                           "count": len(order), "min": [0, 1, 3], "max": [2, 3, 5]}]}
    blob = json.dumps(data).encode()
    blob += b" " * (-len(blob) % 4)
    path.write_bytes(struct.pack("<4sIII4s", b"glTF", 2, len(binary)+len(blob)+28,
                                 len(blob), b"JSON") + blob +
                     struct.pack("<I4s", len(binary), b"BIN\0") + binary)
    return path


def foundation(path):
    # Le feuillage déborde sous la semelle. Rechercher la dalle dans le GLB
    # au lieu de poser le point le plus bas du buisson sur le terrain.
    with path.open('rb') as f:
        length = struct.unpack('<4sIII4s', f.read(20))[3]
        doc = json.loads(f.read(length))
    for part in doc["meshes"][0]["primitives"]:
        if doc["materials"][part["material"]]["name"].endswith("_Paving"):
            position = doc["accessors"][part["attributes"]["POSITION"]]
            return -float(position["min"][1]) - .025
    return 0.0


def model(path):
    dest = CONTENT + "/Modeles/" + path.stem
    meshes = []
    if ASSETS.does_directory_exist(dest):
        meshes = [a for a in map(ASSETS.load_asset, ASSETS.list_assets(dest))
                  if isinstance(a, ue.StaticMesh)]
    if not meshes:
        ue.log("SEUIL Import " + str(path.name))
        task = ue.AssetImportTask()
        for key, value in {"filename": str(path), "destination_path": dest, "automated": True,
                           "save": True, "replace_existing": False}.items():
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        meshes = [a for a in task.get_objects() if isinstance(a, ue.StaticMesh)]
    if len(meshes) != 1:
        raise RuntimeError(f"{path.name} : {len(meshes)} maillages importés au lieu d'un")
    mesh = meshes[0]
    if not mesh.get_editor_property("static_materials"):
        raise RuntimeError(f"Matériaux manquants sur {path.name}")
    return mesh


def basis():
    centre = model(calibration()).get_bounds().origin
    coords = (centre.x, centre.y, centre.z)
    scale = abs(coords[2]) / 2.0
    if scale < 0.0001 or coords[2] <= 0:
        raise RuntimeError(f"Pivot d'import inattendu {coords}")
    orientation = [round(v / scale) for v in coords[:2]]
    if sorted(map(abs, orientation)) != [1, 4]:
        raise RuntimeError(f"Repère glTF imprévu {coords}")
    def project(x, y, z):
        return V(*[math.copysign(100.0, k) * (x if abs(k)==1 else z)
                   for k in orientation], y * 100.0)
    return project, 100.0/scale, orientation


def actor(cls, name, location, rotation):
    a = ACTORS.spawn_actor_from_class(cls, location, rotation)
    if a is None:
        raise RuntimeError("Création impossible pour " + name)
    a.set_actor_label(name)
    return a


def light():
    actor(ue.SkyAtmosphere, "Atmosphere", V(0,0,0), R())
    sun = actor(ue.DirectionalLight, "Soleil", V(0,0,3000), R(pitch=-39, yaw=-54))
    dl = sun.get_component_by_class(ue.DirectionalLightComponent)
    dl.set_mobility(ue.ComponentMobility.MOVABLE)
    dl.set_editor_property("atmosphere_sun_light", True)
    dl.set_editor_property("light_source_angle", 2.7)
    dl.set_intensity(5.9)
    dl.set_light_color(ue.LinearColor(1.0, .894, .764, 1.0))
    sky = actor(ue.SkyLight, "Ciel", V(0,0,1900), R())
    sl = sky.get_component_by_class(ue.SkyLightComponent)
    sl.set_mobility(ue.ComponentMobility.MOVABLE)
    sl.set_intensity(2.15)
    sl.set_editor_property("real_time_capture", True)


def run():
    report = {"ready": False, "maps": [], "models": {}}
    REPORT.write_text(json.dumps(report), encoding="utf-8")
    project, factor, orientation = basis()
    report.update(axes=orientation, factor=factor)
    meshes = {}
    floors = {}
    manifest = json.loads((ART/"manifest.json").read_text(encoding="utf-8"))
    heights = {item["name"]: item["size_m"][1] for item in manifest["models"]}
    for name in sorted({p[0] for p in SCENE["actors"]}):
        m = model(ART/(name+".glb"))
        meshes[name] = m
        floors[name] = foundation(ART/(name+".glb"))
        metres = m.get_bounds().box_extent.z * factor * .02
        if name in heights and abs(metres-heights[name]) > .05:
            raise RuntimeError(f"Échelle invalide pour {name} ({metres:.3f} m)")
        report["models"][name] = {"height": metres, "asset": m.get_path_name(), "floor_m": floors[name]}
    for key, (position, aim, fov) in SCENE["cameras"].items():
        path = CONTENT+"/Cartes/"+key
        if ASSETS.does_asset_exist(path):
            raise RuntimeError("La carte existe déjà. Conservation de " + path)
        if not LEVEL.new_level(path):
            raise RuntimeError("Création impossible " + path)
        for i, (name, x, z, degrees) in enumerate(SCENE["actors"]):
            node = actor(ue.StaticMeshActor, f"{name}_{i:02}", project(x,floors[name],z), R(yaw=degrees))
            comp = node.get_component_by_class(ue.StaticMeshComponent)
            comp.set_static_mesh(meshes[name])
            node.set_editor_property("tags", [ue.Name(name), ue.Name(f"Unit{i:03}")])
            if name in ("Guard","GuardB","GuardC","Worker","Cannon","Rider"):
                comp.set_mobility(ue.ComponentMobility.MOVABLE)
            size = factor * (1.0+.037*math.sin(1.717*i) if name.startswith("Guard") or name=="Worker" else (0.75+.39*abs(math.sin(i*12.3)) if name=="Cypress" else 1.0))
            node.set_actor_scale3d(V(size,size,size))
        actor(ue.PlayerStart, 'Depart', project(-40, 4, -39), R())
        light()
        pos, target = project(*position), project(*aim)
        rot = ue.MathLibrary.find_look_at_rotation(pos, target)
        cam = actor(ue.CameraActor, "Vue_"+key, pos, rot)
        cam.set_editor_property("auto_activate_for_player", ue.AutoReceiveInput.PLAYER0)
        lens = cam.get_component_by_class(ue.CameraComponent)
        lens.set_field_of_view(fov)
        post = lens.get_editor_property("post_process_settings")
        for prop, value in {"auto_exposure_min_brightness": 0.0, "auto_exposure_max_brightness": 0.0,
                            "auto_exposure_bias": .09, "bloom_intensity": .17,
                            "vignette_intensity": .29, "motion_blur_amount": 0.0}.items():
            post.set_editor_property("override_"+prop, True)
            post.set_editor_property(prop, value)
        lens.set_editor_property("post_process_settings", post)
        ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(pos, rot)
        if not LEVEL.save_current_level():
            raise RuntimeError("Sauvegarde impossible " + path)
        report["maps"].append(path)
        ue.log("SEUIL carte sauvegardée " + path)
    report["ready"] = True
    REPORT.write_text(json.dumps(report,indent=2),encoding="utf-8")
    ue.log("SEUIL_READY")


try:
    run()
except Exception:
    REPORT.write_text(json.dumps({"ready":False, "message":traceback.format_exc()}), encoding="utf-8")
    ue.log_error(traceback.format_exc())
    raise

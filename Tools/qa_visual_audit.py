"""Audit en lecture seule. Python externe pour les PNG, Python Unreal pour les assets."""
import argparse
import json
import os
import re
from pathlib import Path
import struct
import subprocess
import sys
from datetime import datetime

try:
    import unreal as ue
except ImportError:
    ue = None

ROOT = Path(__file__).resolve().parents[1]
BASE = "/Game/SeuilU2/"
SPECS = {
    # répertoire, matériaux, taille, convention source, BaseColor, Normal, ORM ou Roughness
    "Soldats": ("Units46", ["M_Peaux"], 2048, "OpenGL", "Couleur", "Relief", "Patine"),
    "Corniches": ("Relief45", ["M_Calcaire", "M_Gres"], 1024, "DirectX", "Strates_D", "Strates_N", "Strates_R"),
    "Rives": ("Relief45", ["M_Limon"], 1024, "DirectX", "Limon_D", "Limon_N", "Limon_R"),
}
SKINS = "Orta Fusilier Garde Sipahi Chevalier Brebis Paysan Maraichere".split()
STATIC = {
    "Batiments30/OS_01_1": ["Batiments30/M_FaienceCypres"],
    **{"Relief45/"+n: ["Relief45/M_Gres", "Relief45/M_Calcaire"] for n in ("Aiguille", "Banc", "Corniche")},
}


def sets():
    for label, (folder, mats, size, normal, color, relief, masks) in SPECS.items():
        prefix = folder + "/"
        orm = folder == "Units46"
        channels = {"BASE_COLOR": [prefix+color, "RGB"], "NORMAL": [prefix+relief, "RGB"],
                    "ROUGHNESS": [prefix+masks, "G" if orm else "R"],
                    "METALLIC": [prefix+masks, "B"] if orm else 0,
                    "AMBIENT_OCCLUSION": [prefix+masks, "R"] if orm else 1}
        yield label, channels, [prefix+m for m in mats], size, normal


def issue(report, path, detail, level="error"):
    report["issues"].append({"level": level, "asset": path, "detail": detail})


def inspect_pixels(report, key, role, image, target):
    info = {"format": image.format, "mode": image.mode, "size": list(image.size),
            "ranges": image.convert("RGB").getextrema()}
    report["sources"][key] = info
    if image.format != "PNG" or image.mode != ("L" if role == "R" else "RGB"):
        issue(report, key, "Format ou nombre de canaux inattendu")
    if image.size != (target, target):
        issue(report, key, f"Résolution attendue {target}²")
    if role == "ORM":
        from PIL import ImageChops
        ao, rough, metal = image.convert("RGB").split()
        lo, hi = metal.getextrema()
        if lo > 64 or hi < 180 or any(not ImageChops.difference(metal, x).getbbox() for x in (rough, ao)):
            issue(report, key, "Séparation métal/textile absente ou canal dupliqué")
        if any(min(c.getextrema()) == max(c.getextrema()) for c in (ao, rough)):
            issue(report, key, "Masque AO ou rugosité uniforme", "review")
    if role == "N" and info["ranges"][2][0] < 120:
        issue(report, key, "Z négatif ou convention tangentielle à vérifier", "review")


def policy(role):
    return {"D": "TC_DEFAULT", "N": "TC_NORMALMAP", "ORM": "TC_MASKS", "R": "TC_MASKS"}[role]


def check_texture(report, key, info, role, size, normal):
    if info["size"] != [size, size]:
        issue(report, key, f"Dimensions UE différentes de {size}²")
    if info["compression"] != policy(role) or info["srgb"] != (role == "D"):
        issue(report, key, "Compression ou espace couleur incorrect")
    if role == "N" and info["flip_green"] != (normal == "OpenGL"):
        issue(report, key, "Canal vert inversé par rapport à la convention source " + normal)


def inspect_sets(report, reader):
    for label, channels, mats, size, normal in sets():
        report["sets"][label] = dict(channels=channels, materials=mats, normal_source=normal)
        for pin, role in (("BASE_COLOR", "D"), ("NORMAL", "N"),
                          ("ROUGHNESS", "ORM" if channels["METALLIC"] else "R")):
            key = channels[pin][0]
            try:
                reader(report, key, role, size, normal)
            except Exception as exc:
                issue(report, key, str(exc))


def source(report, key, role, size, normal):
    from PIL import Image
    path = ROOT / "SourceArt" / (key+".png")
    with Image.open(path) as image:
        inspect_pixels(report, key, role, image, size)


def load(key, cls):
    path = BASE + key
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    if not assets.does_asset_exist(path):
        raise ValueError("Asset manquant " + path)
    obj = assets.load_asset(path)
    if not isinstance(obj, cls) or obj.get_name() != key.split("/")[-1]:
        raise ValueError("Nom ou classe incorrecte " + path)
    return obj


def texture(report, key, role, size, normal):
    # La ressource GPU peut encore être le substitut 32² pendant la compilation.
    data = ue.get_editor_subsystem(ue.EditorAssetSubsystem).find_asset_data(BASE + key)
    dimensions = str(data.get_tag_value("Dimensions")).lower()
    tex = load(key, ue.Texture2D)
    prop = tex.get_editor_property
    comp = prop("compression_settings")
    info = dict(srgb=prop("srgb"), compression=comp.name,
                size=[int(d) for d in dimensions.split('x')],
                format=str(data.get_tag_value("Format") or "inconnu"),
                flip_green=prop("flip_green_channel") if role == "N" else None)
    report["textures"][key] = info
    check_texture(report, key, info, role, size, normal)


def graph(report, key, channels):
    mat = load(key, ue.Material)
    lib = ue.MaterialEditingLibrary
    result = report["materials"][key] = {}
    for pin, slot in channels.items():
        prop = getattr(ue.MaterialProperty, "MP_"+pin)
        node = lib.get_material_property_input_node(mat, prop)
        if not node:
            result[pin] = None
            if isinstance(slot, (list, str)):
                issue(report, key, pin + " déconnecté")
            continue
        result[pin] = entry = dict(node=node.get_class().get_name())
        if not isinstance(slot, list):
            if isinstance(slot, int):
                issue(report, key, f"{pin} connecté au lieu de la constante {slot}", "review")
            continue
        pending, seen, textures = [node], set(), set()
        while pending:
            expr = pending.pop()
            if not expr or expr.get_path_name() in seen:
                continue
            seen.add(expr.get_path_name())
            if isinstance(expr, ue.MaterialExpressionTextureBase):
                tex = expr.get_editor_property("texture")
                if tex:
                    textures.add(tex.get_path_name().split(".")[0])
            else:
                pending.extend(lib.get_inputs_for_material_expression(mat, expr))
        entry["textures"] = sorted(textures)
        if BASE + slot[0] not in textures:
            issue(report, key, pin+" ne reçoit pas "+slot[0])
        if slot[1] != "RGB":
            if isinstance(node, ue.MaterialExpressionTextureSample):
                channel = str(lib.get_material_property_input_node_output_name(mat, prop))
                entry["channel"] = channel
                if channel != slot[1]:
                    issue(report, key, pin+" mauvais canal "+channel)
            else:
                issue(report, key, pin+" via shader personnalisé, contrôler le canal "+slot[1], "review")


def check_mesh(report, key, info):
    if not info["lods"] or any(n <= 0 for n in info["vertices"]):
        issue(report, key, "LOD vide")
    if info["skeletal"]:
        if not info["skeleton"]:
            issue(report, key, "Squelette absent")
        if info["lods"] < 3:
            issue(report, key, "Cible V47 de trois LOD non atteinte", "review")
        if any(a <= b for a, b in zip(info["vertices"], info["vertices"][1:])):
            issue(report, key, "LOD sans réduction du nombre de sommets", "review")
    elif info.get("moving"):
        if info["lods"] < 2:
            issue(report, key, "Coque mobile sans LOD de réduction", "error")
        elif any(a <= b for a, b in zip(info["vertices"], info["vertices"][1:])):
            issue(report, key, "Vérifier la simplification des LOD de la coque", "review")
    elif not info["nanite"]:
        issue(report, key, "Nanite désactivé sur le décor")


def mesh(report, key, materials=None, *, moving=False):
    skeletal = materials is None
    obj = load(key, ue.SkeletalMesh if skeletal else ue.StaticMesh)
    sub = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem if skeletal else ue.StaticMeshEditorSubsystem)
    count = sub.get_lod_count(obj)
    info = report["meshes"][key] = dict(skeletal=skeletal, lods=count)
    if skeletal:
        sk = obj.get_editor_property("skeleton")
        info.update(skeleton=sk.get_path_name() if sk else None,
                    vertices=[sub.get_num_verts(obj, i) for i in range(count)])
    else:
        info.update(moving=moving, nanite=sub.get_nanite_settings(obj).get_editor_property("enabled"),
                    vertices=[sub.get_number_verts(obj, i) for i in range(count)], materials={})
        slots = [slot.material_interface for slot in obj.get_editor_property("static_materials")]
        info["slots"] = [s.get_path_name() if s else None for s in slots]
        if not slots or not all(slots):
            issue(report, key, "Slot vide, vérifier la substitution en jeu", "review")
        targets = {name: load(name, ue.Material) for name in materials}
        for slot in slots:
            if slot and slot.get_path_name().startswith("/Game/"):
                targets.setdefault(slot.get_path_name().split(".")[0].removeprefix(BASE), slot)
        for name, mat in targets.items():
            parent = mat
            while isinstance(parent, ue.MaterialInstanceConstant):
                parent = parent.get_editor_property("parent")
            mode = parent.get_editor_property("blend_mode")
            flag = ue.MaterialEditingLibrary.has_material_usage(mat, ue.MaterialUsage.MATUSAGE_NANITE)
            info["materials"][name] = dict(nanite=flag, blend=mode.name)
            if (not moving or info["nanite"]) and (not flag or mode not in (ue.BlendMode.BLEND_OPAQUE, ue.BlendMode.BLEND_MASKED)):
                issue(report, name, "Usage ou transparence incompatible avec la cible Nanite")
    check_mesh(report, key, info)


# Contrat de campagne. Les clés des ressources sont relatives à /Game/SeuilU2.
GALATA_FIXED = ("Cites/Galata", "Port/Courtine", "Port/Bastion", "Port/MaisonOcre",
                "Port/MaisonRose", "Port/MaisonSaule", "Port/MaisonBleue")
GALATA_HULLS = ("Arsenal/GalereAmirale", "Port/Felouque")


def galata_sources(report):
    """Contrôle des sources et des chemins uniquement, sans déduire Nanite du GLB."""
    sites = (ROOT/"Content/Vallees/Sites.csv").read_text(encoding="utf-8-sig").splitlines()
    if "3,69,23,Galata" not in sites:
        issue(report, "Sites.csv", "Tour absente du repère local (69,23) de la carte 3")
    for item in (*GALATA_FIXED, *GALATA_HULLS):
        key = item+"/StaticMeshes/"+item.split("/")[-1]
        try:
            src = ROOT/"SourceArt"/(item+".glb")
            with src.open("rb") as stream:
                magic, version, length, size, kind = struct.unpack("<4sIII4s", stream.read(20))
                if (magic, version, length, kind) != (b"glTF", 2, src.stat().st_size, b"JSON") or size > length-20:
                    raise ValueError("En-tête GLB invalide")
                scene = json.loads(stream.read(size))
            primitives = [p for m in scene["meshes"] for p in m["primitives"]]
            faces = 0
            for p in primitives:
                if p.get("mode", 4) != 4:
                    raise ValueError("Primitive non triangulée")
                count = scene["accessors"][p.get("indices", p["attributes"]["POSITION"])]["count"]
                if not count or count % 3:
                    raise ValueError("Primitive vide ou incomplète")
                faces += count//3
            if not faces:
                raise ValueError("Aucune face")
            report["sources"][key] = dict(triangles=faces, materials=len(scene.get("materials", [])),
                                          moving=item in GALATA_HULLS)
        except (OSError, ValueError, KeyError, IndexError, struct.error) as exc:
            issue(report, item, str(exc))
    for key in ["M_Relief", *report["sources"]]:
        path = ROOT/"Content/SeuilU2"/(key+".uasset")
        if not path.is_file() or path.stat().st_size < 256:
            issue(report, key, "Import absent, vide ou pointeur LFS")
    report["chain"] = dict(component="Chaine50", material=BASE+"M_Relief", geometry="FGeometrie",
                           anchors_grid=[[132, 50], [132, 58]], validation="capture requise")


def galata_editor(report):
    for item in (*GALATA_FIXED, *GALATA_HULLS):
        key = item+"/StaticMeshes/"+item.split("/")[-1]
        try:
            mesh(report, key, [], moving=item in GALATA_HULLS)
        except Exception as exc:
            issue(report, key, str(exc))
    try:
        mat = load("M_Relief", ue.MaterialInterface)
        report["chain_material"] = mat.get_path_name()
    except Exception as exc:
        issue(report, "M_Relief", str(exc))


def empty():
    return dict(sets={}, textures={}, sources={}, materials={}, meshes={}, issues=[])


def editor():
    report = empty()
    report["engine"] = ue.SystemLibrary.get_engine_version()
    if os.environ.get("SEUIL_QA_GALATA") == "1":
        galata_editor(report)
    else:
        inspect_sets(report, texture)
        graphs = {m: pins for _, pins, mats, _, _ in sets() for m in mats}
        graphs["Batiments30/M_FaienceCypres"] = dict(BASE_COLOR="proc", METALLIC="proc", ROUGHNESS="proc",
                                                  NORMAL=None, AMBIENT_OCCLUSION=None)
        units = {"Units46/"+n+"/SkeletalMeshes/"+n: None for n in SKINS}
        for fn, items in [(graph, graphs), (mesh, {**units, **STATIC})]:
            for key, args in items.items():
                try:
                    fn(report, key, args)
                except Exception as exc:
                    issue(report, key, f"{fn.__name__}: {exc}")
    out = Path(os.environ["SEUIL_QA_REPORT"])
    out.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    ue.log("QA_VISUAL " + str(out))


def verify_import(report, log):
    for key, tex in report["textures"].items():
        expected = "BC5" if tex["compression"] == "TC_NORMALMAP" else "DXT1"
        if tex["format"] != expected:
            issue(report, key, f"Format Windows {tex['format']} différent du témoin {expected}", "review")
    report["startup_automation_errors"] = log.count("LogAutomationTest: Error:")
    for line in log.splitlines():
        if re.search(r"Log(?:Material\w*|Python): (?:Warning|Error):", line):
            issue(report, "editor.log", line, "error" if ": Error:" in line else "review")


def campaign_log(path):
    """Accepter aussi le témoin V48, qui précède le marqueur de la mission."""
    log = path.read_text(encoding="utf-8-sig", errors="replace")
    if not all(token in log for token in ("RTS_MODE siege=1", "RTS_TEST 1 civ=0 map=3", "LogExit: Exiting.")):
        raise ValueError(f"{path} : journal de campagne incomplet")
    messages = [line for line in log.splitlines()
                if re.search(r"LogMaterial\w*:\s*(?:Warning|Error):", line, re.I)]
    missing = sorted(set(re.findall(r"Material (/Game/\S+) missing usage flag Nanite", log, re.I)))
    print(json.dumps(dict(log=str(path), halage="HALAGE50 zones=6" in log,
                          material_messages=len(messages), missing_nanite_count=len(missing),
                          missing_nanite=missing, details=messages), ensure_ascii=False, indent=2))
    return int(bool(messages))


def compare(report, before):
    if not before.get("meshes"):
        raise ValueError("Le témoin doit provenir d'un audit Unreal complet")
    for key, old in before["meshes"].items():
        now = report["meshes"].get(key)
        if not now:
            issue(report, key, "Modèle du témoin manquant")
        elif now.get("skeletal"):
            if now["lods"] < old["lods"]:
                issue(report, key, "Perte de LOD depuis le témoin")
            if now.get("vertices", [])[:1] != old.get("vertices", [])[:1]:
                issue(report, key, "Nombre de sommets du LOD0 modifié", "review")
            if now.get("skeleton") != old.get("skeleton"):
                issue(report, key, "Changement de squelette", "review")


def self_test():
    from PIL import Image
    r = empty()
    wrong = dict(size=[512, 512], compression="TC_DEFAULT", srgb=True, flip_green=False)
    check_texture(r, "normal", wrong, "N", 2048, "OpenGL")
    assert len(r["issues"]) == 3
    im = Image.new("RGB", (4, 4), (240, 100, 0))
    im.format = "PNG"
    inspect_pixels(r, "mask", "ORM", im, 4)
    assert any("Séparation" in e["detail"] for e in r["issues"])
    check_mesh(r, "decor", dict(skeletal=False, lods=1, vertices=[100], nanite=False))
    assert "Nanite" in r["issues"][-1]["detail"]
    r["meshes"]["unit"] = dict(skeletal=True, lods=1)
    compare(r, {"meshes": {"unit": {"lods": 3}}})
    assert "Perte" in r["issues"][-1]["detail"]
    print("OK : inversion, dimensions, compression, masque métal, Nanite, perte de LOD")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--editor", type=Path, default=Path("D:/epic games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"))
    parser.add_argument("--galata", action="store_true", help="Campagne 1453, architecture et coques")
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--light-editor", action="store_true", help="Audit hors écran sans permutations DXR, pour ce processus seul")
    parser.add_argument("--strict", action="store_true", help="Bloquer également les vérifications manuelles")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--sources", action="store_true", help="PNG seuls, sans Unreal")
    group.add_argument("--self-test", action="store_true")
    group.add_argument("--campaign-log", type=Path, help="Inventaire LogMaterial d’une capture de campagne")
    args = parser.parse_args()
    if args.campaign_log:
        return campaign_log(args.campaign_log)
    if args.self_test:
        self_test()
        return 0
    if args.sources and args.baseline:
        parser.error("--baseline exige un audit complet")
    folder = ROOT/"Saved"/"QAVisual"/datetime.now().strftime("audit-%Y%m%d-%H%M%S-%f")
    folder.mkdir(parents=True)
    report = empty()
    if not args.sources:
        path = folder/"unreal.json"
        cmd = [str(args.editor), str(ROOT/"RoyaumesDuSeuil.uproject"), "/Engine/Maps/Entry",
               "-ExecutePythonScript="+Path(__file__).resolve().as_posix(), "-unattended", "-RenderOffscreen", "-nosound",
               "-nop4", "-NoLiveCoding", "-NoSaveConfig", "-abslog="+str(folder/"editor.log")]
        if args.light_editor:
            cmd.append("-ini:Engine:[/Script/Engine.RendererSettings]:r.RayTracing=False,"
                       "[/Script/Engine.RendererSettings]:r.SkinCache.CompileShaders=0")
        print(folder, flush=True)
        result = subprocess.run(cmd, env=dict(os.environ, SEUIL_QA_REPORT=str(path),
                                              SEUIL_QA_GALATA=str(int(args.galata))), cwd=ROOT,
                                timeout=600, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        if not path.exists():
            raise RuntimeError(f"Audit Unreal incomplet, voir {folder/'editor.log'}")
        report = json.loads(path.read_text(encoding="utf-8"))
        verify_import(report, (folder/"editor.log").read_text(encoding="utf-8-sig", errors="replace"))
        if result.returncode:
            issue(report, "Unreal", f"Code de sortie {result.returncode}, consulter editor.log")
        if args.baseline:
            compare(report, json.loads(args.baseline.read_text(encoding="utf-8")))
    if args.galata:
        galata_sources(report)
    else:
        inspect_sets(report, source)
    report["profile"] = "galata" if args.galata else "vallee"
    report["scope"] = "sources" if args.sources else "sources+unreal"
    path = folder/"audit.json"
    path.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    print(path, len(report["sources"]), "GLB," if args.galata else "PNG,", len(report["meshes"]), "maillages")
    for item in report["issues"]:
        print(*item.values())
    return int(any(args.strict or item["level"] == "error" for item in report["issues"]))


if ue is not None and os.environ.get("SEUIL_QA_REPORT"):
    editor()
elif __name__ == "__main__":
    sys.exit(main())

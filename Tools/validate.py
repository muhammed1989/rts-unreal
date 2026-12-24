"""Contrôle des sources de l'essai. Python 3, bibliothèque standard."""
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
art = ROOT / "SourceArt"


def check(path):
    raw = path.read_bytes()
    magic, version, total, length, label = struct.unpack_from("<4sIII4s",raw)
    assert (magic,version,total,label) == (b"glTF",2,len(raw),b"JSON"),path
    model = json.loads(raw[20:20+length])
    size, tag = struct.unpack_from("<I4s",raw,20+length)
    assert tag == b"BIN\0" and size+length+28 == total
    data = memoryview(raw)[28+length:]
    assert len(model["meshes"]) == 1 and len(model["nodes"]) == 1
    assert model["nodes"][0]["mesh"] == 0
    for view in model["bufferViews"]:
        assert 0 < view.get("byteOffset",0)+view["byteLength"] <= size
    for image in model.get("images",[]):
        view = model["bufferViews"][image["bufferView"]]
        start = view.get("byteOffset",0)
        assert image["mimeType"] == "image/png" and data[start:start+8] == b"\x89PNG\r\n\x1a\n"
    triangles = 0
    for primitive in model["meshes"][0]["primitives"]:
        assert primitive.get("mode",4)==4
        assert primitive["material"] < len(model["materials"])
        vertices = model["accessors"][primitive["attributes"]["POSITION"]]["count"]
        count = vertices
        if "indices" in primitive:
            acc = model["accessors"][primitive["indices"]]
            view = model["bufferViews"][acc["bufferView"]]
            start = view.get("byteOffset",0)+acc.get("byteOffset",0)
            count = acc["count"]
            kind = "<" + {5121:"B",5123:"H",5125:"I"}[acc["componentType"]]
            elements = struct.iter_unpack(kind, data[start:start+count*struct.calcsize(kind)])
            assert max(index for index, in elements) < vertices
        assert count>0 and count%3==0
        triangles += count//3
    return triangles


def run():
    config=json.loads((ROOT/"RoyaumesDuSeuil.uproject").read_text(encoding="utf-8"))
    assert config["EngineAssociation"]=="5.9"
    game=(ROOT/"Config/DefaultGame.ini").read_text(encoding="utf-8")
    assert "ProjectName=Les Royaumes du Seuil" in game.splitlines()
    assert "Les Royaumes du Seuil" in config["Description"]
    scene=json.loads((art/"scene.json").read_text(encoding="utf-8"))
    manifest=json.loads((art/"manifest.json").read_text(encoding="utf-8"))
    expected={m["name"]:m["triangles"] for m in manifest["models"]}
    expected["Coast"]=93677
    assert check(art/"Parvis.glb")==9312
    for name in ("Terre","Terre_N"):
        assert (art/(name+".png")).read_bytes()[:8]==b"\x89PNG\r\n\x1a\n"
    assert len(expected)==13
    assert set(expected)=={row[0] for row in scene["actors"]}
    assert len(scene["cameras"])==4
    for name in sorted(expected):
        count=check(art/(name+".glb"))
        assert expected[name]==count, name
        print(name,count)
    for file in (ROOT/"Tools").glob("*.py"):
        compile(file.read_bytes(),str(file),"exec")
    print("OK",len(scene["actors"]),"instances",len(scene["cameras"]),"cameras")


if __name__=="__main__":
    run()

"""Mesures CSV de la Vallée des Cyprès et de la campagne de Galata."""
import argparse
from datetime import datetime
import json
import math
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "Builds/U41Nanite/Windows/RoyaumesDuSeuil/Binaries/Win64/RoyaumesDuSeuil.exe"
VIEWS = {"Proche": 1, "Large": 4}
QUERIES = (
    "r.ScreenPercentage", "r.ScreenPercentage.Default", "r.AntiAliasingMethod",
    "r.Shadow.Virtual.Enable", "r.Shadow.Virtual.MaxPhysicalPages",
    "r.Shadow.Virtual.ResolutionLodBiasDirectional", "r.Shadow.Virtual.ResolutionLodBiasLocal",
    "r.Lumen.DiffuseIndirect.Allow", "r.Lumen.HardwareRayTracing", "r.RayTracing.Enable",
    "r.SkeletalMeshLODBias", "r.SkinCache.Mode", "r.Nanite", "r.VSync", "t.MaxFPS",
)
CAMPAIGN = "Halage50"
FRAMES, WARMUP = 360, 120


def metrics(path):
    # CsvProfiler ajoute les nouveaux compteurs à droite, parfois après la chauffe.
    # Les événements UE peuvent dépasser 128 Kio et contenir des guillemets libres.
    fields = ("FrameTime", "GPUTime", "GameThreadTime", "RenderThreadTime")
    with path.open(encoding="utf-8-sig") as src:
        first = next(src, "").strip().split(",")
        if first[0] != "EVENTS":
            raise ValueError(f"{path} : en-tête CsvProfiler invalide")
        header = first
        lines = []
        for line in src:
            if line.startswith("EVENTS,"):
                header = line.rstrip("\r\n").split(",")
                if header[:len(first)] != first:
                    raise ValueError(f"{path} : colonnes réordonnées pendant la capture")
            elif line.strip() and not line.startswith("[HasHeaderRowAtEnd]"):
                lines.append(line)
    if len(lines) != FRAMES:
        raise ValueError(f"{path} : {len(lines)} images, attendu {FRAMES}")
    if "FrameTime" not in header:
        raise ValueError(f"{path} : FrameTime absent")
    positions = {x: header.index(x) for x in fields if x in header}
    kept = []
    for frame, line in enumerate(lines[WARMUP:], WARMUP+1):
        row = line.rstrip("\r\n").rsplit(",", len(header)-1)
        if len(row) < len(first) or len(row) <= positions["FrameTime"]:
            raise ValueError(f"{path} : image {frame} incomplète")
        kept.append({name: float(row[index]) for name, index in positions.items() if index < len(row)})
    result = {"frames": len(kept), "warmup": WARMUP}
    for key in fields:
        values = sorted(frame.get(key, 0) for frame in kept)
        if any(not math.isfinite(x) or x <= 0 for x in values):
            if key == "FrameTime":
                raise ValueError("Durée d'image invalide")
            result[key] = None
            continue
        result[key] = {"median_ms": round(statistics.median(values), 3),
                       "p95_ms": round(values[math.ceil(.95*len(values))-1], 3)}
        if key == "FrameTime":
            result["fps"] = round(1000/statistics.mean(values), 2)
    return result


def command(view, dest, overlay, reference=False, game=GAME):
    cmds = list(QUERIES)
    if overlay:
        cmds.extend(["stat fps", "stat unit", "stat gpu"])
    scene = ["-Campagne", "-VueHalage50"] if view == CAMPAIGN else ["-Units46="+str(VIEWS[view])]
    timing = (["-benchmark", "-benchmarkseconds=4", "-fps=30"] if reference else
              [f"-csvCaptureFrames={FRAMES}", "-csvGpuStats", "-csvCompression=0", "-ExitAfterCsvProfiling"])
    return [str(game), "-EssaiRTS", "-Peuple=0", "-SansHUD", *scene,
            "-windowed", "-ResX=1600", "-ResY=900", "-unattended", "-NoSplash", "-NoLiveCoding",
            "-NoSaveConfig", "-nosound", "-NoVSync", "-RenderOffscreen",
            "-PhotoRTS="+dest.with_suffix(".png").as_posix(), "-abslog="+dest.with_suffix(".log").as_posix(),
            *timing,
            "-ExecCmds="+",".join(cmds)]


def collect(dest, overlay, started, reference=False, game=GAME):
    log = dest.with_suffix(".log").read_text(encoding="utf-8-sig", errors="replace")
    campaign = dest.name == CAMPAIGN
    markers = ([r"\bRTS_MODE siege=1\b", r"\bRTS_TEST 1 civ=0 map=3\b",
                r"\bHALAGE50 zones=6 points=193\b", r"\bHALAGE50 jalon=8/12 verrou=1\b"] if campaign else
               [r"\bRTS_TEST 1 civ=0 map=0\b"])
    if (not all(re.search(pattern, log) for pattern in markers) or "RTS_TEST 0" in log
            or re.search(r"HALAGE50 .*ECHEC", log)):
        raise RuntimeError("Scène témoin non confirmée dans le journal")
    png = dest.with_suffix(".png")
    with png.open("rb") as src:
        if src.read(8) != b"\x89PNG\r\n\x1a\n":
            raise ValueError(f"{png} : format incorrect")
        src.read(8)
        if struct.unpack(">II", src.read(8)) != (1600, 900):
            raise ValueError(f"{png} : résolution différente du témoin")
    if not reference:
        matches = re.findall(r"Writing CSV to file\s*:\s*([^\r\n]+\.csv)", log)
        if len(matches) != 1:
            raise RuntimeError("CSV non identifié de façon unique dans le journal")
        csv_path = (game.parent / matches[0]).resolve()
        expected = (game.parents[2]/"Saved/Profiling/CSV").resolve()
        if csv_path.parent != expected or csv_path.stat().st_mtime < started-2:
            raise RuntimeError(f"CSV hors session : {csv_path}")
        copy = dest.with_suffix(".csv")
        shutil.copyfile(csv_path, copy)
    settings = {}
    for key in QUERIES:
        values = re.findall(re.escape(key)+r'\s*=\s*"([^"]*)"', log, flags=re.I)
        settings[key] = values[-1] if values else None
    warnings = [x for x in log.splitlines() if re.search(r"LogMaterial\w*:\s*(?:Warning|Error):", x, re.I)]
    metadata = {k: v for k, v in re.findall(r'LogCsvProfiler: Display: Metadata set : (\w+)="([^"]*)"', log)
                if k in ("gpu", "gpudriver", "rhiname", "rhifeaturelevel", "buildversion", "config", "os")}
    return dict(view=dest.name, reference=reference, settings=settings, platform=metadata,
                material_messages=warnings, stats_overlay=overlay,
                metrics=None if overlay or reference else metrics(copy))


def compare(before, after):
    """Refuser les paires non comparables. Delta positif = plus de temps par image."""
    a, b = [json.loads(p.read_text(encoding="utf-8")) for p in (before, after)]
    for run in (a, b):
        if run.get("view") != CAMPAIGN or not run.get("metrics") or run["material_messages"] or run.get("exit_status", 0):
            raise ValueError("Deux mesures Halage50 sans incident de sortie ni erreur matériau sont requises")
        if run["metrics"]["frames"] != FRAMES-WARMUP or run["metrics"]["warmup"] != WARMUP:
            raise ValueError("Fenêtre de mesure différente")
        if not run["platform"].get("gpu") or not run["settings"].get("r.ScreenPercentage"):
            raise ValueError("GPU ou résolution interne non identifié")
    if a["platform"] != b["platform"] or a["settings"] != b["settings"]:
        raise ValueError("Plateforme ou réglages différents, refaire les mesures à profil constant")
    result = {}
    for key in ("FrameTime", "GPUTime", "GameThreadTime", "RenderThreadTime"):
        old, new = a["metrics"][key], b["metrics"][key]
        result[key] = ({field: round(new[field]-old[field], 3) for field in ("median_ms", "p95_ms")}
                       if old and new else None)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    task = parser.add_mutually_exclusive_group(required=True)
    task.add_argument("--read", type=Path, nargs="+", help="Résumer des CSV existants, sans lancer le jeu")
    task.add_argument("--run", choices=["avant", "apres"])
    task.add_argument("--dry-run", action="store_true", help="Afficher uniquement les commandes")
    task.add_argument("--compare", nargs=2, type=Path, metavar=("AVANT", "APRES"),
                      help="Delta après moins avant en ms, deux JSON Halage50")
    parser.add_argument("--view", choices=[*VIEWS, CAMPAIGN])
    parser.add_argument("--reference", action="store_true", help="Photo du halage au pas fixe, sans mesure")
    parser.add_argument("--game", type=Path, default=GAME, help="Binaire Win64 de test sous Saved")
    parser.add_argument("--stats", action="store_true", help="Diagnostic uniquement, sans score")
    args = parser.parse_args()
    if args.read or args.compare:
        if args.stats or args.view or args.reference or args.game != GAME:
            parser.error("Les analyses hors ligne ne prennent pas les options de lancement")
    if args.compare:
        print(json.dumps(compare(*args.compare), indent=2))
        return 0
    if args.read:
        for path in args.read:
            print(path, json.dumps(metrics(path)))
        return 0
    if args.reference and (args.view != CAMPAIGN or args.stats):
        parser.error("--reference exige --view Halage50 sans --stats")
    game = args.game.resolve()
    if game != GAME.resolve() and (not game.is_relative_to((ROOT/"Saved").resolve()) or game.name != GAME.name
                                   or game.parent.parts[-2:] != ("Binaries", "Win64")):
        parser.error("--game exige le binaire Win64 du projet sous Saved")
    label = (args.run or "simulation") + ("-photo" if args.reference else "-stats" if args.stats else "-mesure")
    folder = ROOT/"Saved"/"QAVisual"/(label+datetime.now().strftime("-%Y%m%d-%H%M%S-%f"))
    failed = False
    if args.run:
        if not game.is_file():
            raise FileNotFoundError(game)
        folder.mkdir(parents=True)
        print(folder, flush=True)
    for view in ([args.view] if args.view else VIEWS):
        dest = folder/view
        cmd = command(view, dest, args.stats, args.reference, game)
        print(subprocess.list2cmdline(cmd), flush=True)
        if args.dry_run:
            continue
        started = time.time()
        # UE peut produire un CSV complet puis échouer en fermeture. Conserver
        # les diagnostics, mais interdire la validation de cette exécution.
        process = subprocess.run(cmd, cwd=game.parent, check=False, timeout=300,
                                 creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        if process.returncode:
            print("Sortie Unreal", process.returncode, "— diagnostic uniquement")
            failed = True
        result = collect(dest, args.stats, started, args.reference, game)
        result.update(command=cmd, binary_mtime=game.stat().st_mtime, exit_status=process.returncode)
        dest.with_suffix(".json").write_text(json.dumps(result, indent=2), encoding="utf-8")
        print(view, result["metrics"], "messages matériau", len(result["material_messages"]))
        failed |= bool(result["material_messages"])
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())

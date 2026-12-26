"""Deux vues fixes du paquet installé. Mesures CSV ou diagnostic avec compteurs."""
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


def command(view, dest, overlay):
    cmds = list(QUERIES)
    if overlay:
        cmds.extend(["stat fps", "stat unit", "stat gpu"])
    return [str(GAME), "-EssaiRTS", "-Peuple=0", "-SansHUD", "-Units46="+str(VIEWS[view]),
            "-windowed", "-ResX=1600", "-ResY=900", "-unattended", "-NoSplash", "-NoLiveCoding",
            "-NoSaveConfig", "-nosound", "-NoVSync", "-RenderOffscreen",
            "-PhotoRTS="+dest.with_suffix(".png").as_posix(), "-abslog="+dest.with_suffix(".log").as_posix(),
            f"-csvCaptureFrames={FRAMES}", "-csvGpuStats", "-csvCompression=0", "-ExitAfterCsvProfiling",
            "-ExecCmds="+",".join(cmds)]


def collect(dest, overlay, started):
    log = dest.with_suffix(".log").read_text(encoding="utf-8-sig", errors="replace")
    if not re.search(r"\bRTS_TEST 1 civ=0 map=0\b", log):
        raise RuntimeError("Scène témoin non confirmée dans le journal")
    png = dest.with_suffix(".png")
    with png.open("rb") as src:
        if src.read(8) != b"\x89PNG\r\n\x1a\n":
            raise ValueError(f"{png} : format incorrect")
        src.read(8)
        if struct.unpack(">II", src.read(8)) != (1600, 900):
            raise ValueError(f"{png} : résolution différente du témoin")
    matches = re.findall(r"Writing CSV to file\s*:\s*([^\r\n]+\.csv)", log)
    if len(matches) != 1:
        raise RuntimeError("CSV non identifié de façon unique dans le journal")
    csv_path = (GAME.parent / matches[0]).resolve()
    expected = (GAME.parents[2]/"Saved/Profiling/CSV").resolve()
    if csv_path.parent != expected or csv_path.stat().st_mtime < started-2:
        raise RuntimeError(f"CSV hors session : {csv_path}")
    copy = dest.with_suffix(".csv")
    shutil.copyfile(csv_path, copy)
    settings = {}
    for key in QUERIES:
        values = re.findall(re.escape(key)+r'\s*=\s*"([^"]*)"', log, flags=re.I)
        settings[key] = values[-1] if values else None
    warnings = [x for x in log.splitlines() if re.search(r"LogMaterial\w*: (Warning|Error):", x)]
    metadata = {k: v for k, v in re.findall(r'LogCsvProfiler: Display: Metadata set : (\w+)="([^"]*)"', log)
                if k in ("gpu", "gpudriver", "rhiname", "rhifeaturelevel", "buildversion", "config", "os")}
    return dict(settings=settings, platform=metadata, material_messages=warnings, stats_overlay=overlay,
                metrics=None if overlay else metrics(copy))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    task = parser.add_mutually_exclusive_group(required=True)
    task.add_argument("--read", type=Path, nargs="+", help="Résumer des CSV existants, sans lancer le jeu")
    task.add_argument("--run", choices=["avant", "apres"])
    task.add_argument("--dry-run", action="store_true", help="Afficher uniquement les commandes")
    parser.add_argument("--view", choices=VIEWS)
    parser.add_argument("--stats", action="store_true", help="Diagnostic uniquement, sans score")
    args = parser.parse_args()
    if args.read:
        if args.stats or args.view:
            parser.error("--read ne prend ni --stats ni --view")
        for path in args.read:
            print(path, json.dumps(metrics(path)))
        return 0
    label = (args.run or "simulation") + ("-stats" if args.stats else "-mesure")
    folder = ROOT/"Saved"/"QAVisual"/(label+datetime.now().strftime("-%Y%m%d-%H%M%S-%f"))
    failed = False
    if args.run:
        if not GAME.is_file():
            raise FileNotFoundError(GAME)
        folder.mkdir(parents=True)
        print(folder, flush=True)
    for view in ([args.view] if args.view else VIEWS):
        dest = folder/view
        cmd = command(view, dest, args.stats)
        print(subprocess.list2cmdline(cmd), flush=True)
        if args.dry_run:
            continue
        started = time.time()
        subprocess.run(cmd, cwd=GAME.parent, check=True, timeout=300,
                       creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        result = collect(dest, args.stats, started)
        result.update(command=cmd, binary_mtime=GAME.stat().st_mtime)
        dest.with_suffix(".json").write_text(json.dumps(result, indent=2), encoding="utf-8")
        print(view, result["metrics"], "messages matériau", len(result["material_messages"]))
        failed |= bool(result["material_messages"])
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())

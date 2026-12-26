"""Audit local de la banque PCM, des appels UE et des prises -Ouvriers -Audio41."""
import argparse
import array
import csv
import glob
import hashlib
import json
import math
from pathlib import Path
import re
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
BANK = ROOT / "Content/SonsPrives"
MANIFEST = ROOT / "Builds/U41Nanite/Windows/Manifest_UFSFiles_Win64.txt"
SRC = ROOT / "Source/Seuil"
ROLES = ("koylu", "koylu_kadin", "piyade", "okcu", "sipahi", "reis")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read(path):
    return path.read_text(encoding="utf-8-sig")


def roster():
    # Même concaténation et tri que ChargerPeuples dans Regles.cpp.
    parts = [read(ROOT / "Content" / rel).splitlines()
             for rel in ("Rules/Peuples.csv", "Osmanli/Nations37.csv")]
    rows = sorted(csv.DictReader(parts[0] + parts[1]), key=lambda r: int(r["Ordre"]))
    names = [r["Nom"] for r in rows]
    require(rows and all(int(r["Ordre"]) == i and names[i] for i, r in enumerate(rows))
            and len(set(names)) == len(rows) and names[0] == "Ottomans", "Registre des peuples incohérent")
    return names


def measure(data, n, key):
    require(n in (1, 2) and len(data) and not len(data) % (2 * n), f"{key} taille/canaux")
    require(data[:4] not in (b"RIFF", b"OggS", b"fLaC") and not data.startswith(b"version https://git-lfs"),
            f"{key} en-tête incompatible avec du PCM brut")
    samples = array.array("h", data)
    if sys.byteorder == "big":
        samples.byteswap()
    peak = max(max(samples), -min(samples))
    for channel in range(n):
        signal = samples[channel::n]
        require(max(signal) != min(signal), f"{key} canal {channel} constant ou muet")
    rms = math.sqrt(sum(x * x for x in samples) / len(samples))
    return dict(seconds=len(samples) / (n * 48000), channels=n,
                rms=20 * math.log10(rms / 32768), peak=20 * math.log10(peak / 32768),
                limit=samples.count(32767) + samples.count(-32768))


def bank(verbose):
    levels, hashes = {}, {}
    for row in csv.reader(read(BANK / "index.csv").splitlines()):
        require(len(row) == 2 and re.fullmatch(r"[a-zA-Z0-9_-]+", row[0]), f"Index invalide {row}")
        key, channels = row
        require(key.casefold() not in {k.casefold() for k in levels}, f"Clé en double {key}")
        data = (BANK / (key + ".pcm")).read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        require(digest not in hashes, f"Contenu en double {hashes.get(digest)} et {key}")
        hashes[digest] = key
        v = levels[key] = measure(data, int(channels), key)
        if verbose or v["limit"] or v["rms"] < -40:
            print(f"{key} {channels} can. {v['seconds']:.2f} s RMS {v['rms']:.1f} dBFS "
                  f"crête {v['peak']:.1f} dBFS limites {v['limit']}")
    theme = "Ouverture48"
    require(theme not in levels, "Le thème est chargé hors index")
    raw = (BANK / (theme + ".pcm")).read_bytes()
    require(hashlib.sha256(raw).hexdigest() not in hashes, "Ouverture dupliquée dans la banque")
    v = measure(raw, 2, theme)
    require(v["seconds"] == 48 and not v["limit"], "Durée du thème ou saturation à vérifier")
    print(f"Ouverture48 hors index, stéréo {v['seconds']:.2f} s, "
          f"RMS {v['rms']:.1f} dBFS, crête {v['peak']:.1f} dBFS")
    files = {f.stem for f in BANK.glob("*.pcm")} - {theme}
    require(levels and files == set(levels), f"PCM non indexés {sorted(files - set(levels))}")
    print(f"{len(levels)} PCM distincts, {sum(x['channels']==1 for x in levels.values())} mono, "
          f"{sum(x['channels']==2 for x in levels.values())} stéréo, "
          f"{sum(x['limit'] for x in levels.values())} échantillon(s) à la limite numérique")
    return levels


def voice_keys(code):
    # Lire les sélecteurs de clips C++ sans exécuter le contenu du dépôt.
    route = code.split("void AFrontHUD::Reponse(")[-1].split("void AFrontHUD::EcouterImpacts41")[0]
    route = re.sub(r"\s+", "", route)
    require('FString::Printf(TEXT("%s_%02d"),*Genre,Clip),1,' in route and
            'Clip=1+(Alternance++%2);' in route, "Réexaminer le sélecteur de voix")
    choices = dict(re.findall(r"if\(OrdreSon==(\d+)\)Clip=([^;]+);", route))
    require(set(choices) == set("1234567"), "Ordres sonores à réexaminer")
    keys = set()
    for role in ROLES:
        require(f'TEXT("{role}")' in route, "Rôle absent " + role)
        worker = role in ROLES[:2]
        ids = {1, 2}
        flags = {f'Genre=="{r}"': r == role for r in ROLES}
        flags.update({"Femme": role == "koylu_kadin", "P.Ouvrier": worker})
        for order, value in choices.items():
            if not worker and int(order) > 2:
                continue
            while "?" in value:
                key, number, value = re.split("[?:]", value, maxsplit=2)
                require(key in flags, "Sélecteur inconnu " + key)
                if flags[key]:
                    value = number
                    break
            ids.add(int(value))
        keys.update(f"{role}_{index:02d}" for index in ids)
        print(f"{role} " + ", ".join(f"{n:02d}" for n in sorted(ids)))
    return keys


def routing(levels, names, verbose):
    sound = read(SRC / "Sons.cpp")
    require(re.search(r"Piste\s*==\s*1\s*&&\s*Civ\s*!=\s*0", sound),
            "Protection des voix turques à réexaminer")
    flat = re.sub(r"\s+", "", sound)
    for check in ('Canaux.Add(TEXT("Ouverture48"),2)', 'Jouer(TEXT("Ouverture48"),0,',
                  'Civ==0?TEXT("hucum"):TEXT("savur")', 'P.Modele=="GuardB"&&!P.Fusil?TEXT("okcu")'):
        require(check in flat, "Vérifier le routage " + check)
    helper = re.sub(r"\s+", "", read(SRC / "VoixVillage49.h"))
    for check in ('Nom==TEXT("Maraichere"))returntrue', 'Nom==TEXT("Paysan"))returnfalse',
                  'returnIndex%2==0', 'if(Tour%2==0)returnPremiere'):
        require(check in helper, "Vérifier la correspondance modèle/voix " + check)
    require("VoixVillage49::Voix(Sel,Jeu.Pions,Unites46,Alternance)" in flat and
            "VoixVillage49::Maraichere(I,Unites46)" in flat, "Vérifier le lien des voix avec les modèles")
    voices = voice_keys(sound)
    code = "\n".join(read(SRC / path) for path in ("Sons.cpp", "Frontiere.cpp"))
    code = re.sub(r"//[^\n]*", "", code)
    # Inclut les variantes de ternaires, les impacts préparés et les sons synthétiques.
    sources = re.search(r'Sources\s*=\s*\{([^}]+)\}', sound)
    require(sources, "Liste des sources de combat absente")
    layers = set(re.findall(r'TEXT\("(\w+)"\)', sources[1]))
    require(layers == {"celik", "savur", "kalkan", "ok", "top", "boru"},
            "Liste des sources de combat à réexaminer")
    for key in layers | voices:
        require(key in levels and levels[key]["channels"] == 1, "Source mono absente " + key)
    generated = set(re.findall(r'Composer\(TEXT\("(\w+)"\)', sound)) | {"sonnaille"}
    require(not generated.intersection(levels), "Conflit entre noms générés et PCM")
    direct, notices = set(), set()
    for expr, track, gain in re.findall(r'\bJouer\(([^;]*?),\s*(\d+)\s*,\s*([^;]+?)\);', code):
        if "FString::Printf" in expr:
            if verbose:
                print("Piste", track, "gain", gain, "répliques dynamiques")
            continue
        keys = set(re.findall(r'TEXT\("(\w+)"\)', expr))
        direct.update(keys)
        if track == "1":
            notices.update(keys)
        if verbose:
            print("Piste", track, "gain", gain, "clés", sorted(keys))
    used = (direct | layers | voices) - generated - {"Ouverture48"}
    require(used <= levels.keys(), f"Références absentes {sorted(used - levels.keys())}")
    notices -= voices  # koylu_02 est également utilisé à la naissance.
    common = used - voices - notices - {"hucum"}
    require(not re.search(r'Jouer\(\s*TEXT\("hucum"\)\s*,\s*2', code),
            "Cri ottoman sur la piste commune")
    print(f"{len(used)} PCM référencés, {len(levels)-len(used)} en réserve, "
          f"{len(generated)} sons dérivés ou synthétiques non comptés comme fichiers")
    print("Communs", ", ".join(sorted(common)))
    if verbose:
        print("En réserve", ", ".join(sorted(levels.keys()-used)))
    print("Civilisation | répliques unités | autres piste 1 | PCM communs")
    for idx, name in enumerate(names):
        print(name, len(voices) if not idx else 0, len(notices) if not idx else 0,
              len(common), sep=" | ")
    return voices | notices | {"hucum"}


def originals(source, levels):
    """Refaire le décodage de sons17.py en mémoire, sans modifier la banque privée."""
    sys.path.insert(0, str(ROOT / "Saved/AudioTools"))
    import miniaudio
    directory = source / "assets/audio"
    checked = set()

    def compare(key, data, channels):
        require(key in levels and key not in checked and levels[key]["channels"] == channels
                and data == (BANK / (key + ".pcm")).read_bytes(), "Écart à la source " + key)
        checked.add(key)

    for path in directory.glob("*.wav"):
        with wave.open(str(path), "rb") as wav:
            require(wav.getsampwidth() == 2 and wav.getframerate() == 48000, "Format WAV " + path.name)
            data = wav.readframes(wav.getnframes())
            if path.stem == "sancak":
                require(wav.getnchannels() == 1, "sancak devrait être mono")
                for key, clip in json.loads(read(source / "data/sancak.json")).items():
                    start = clip["start"]
                    compare(key, data[start:start + clip["length"]], 1)
            else:
                compare(path.stem, data, wav.getnchannels())
    for path in (directory / "sancak2").glob("*.mp3"):
        audio = miniaudio.decode_file(str(path), nchannels=1, sample_rate=48000)
        compare(path.stem, audio.samples.tobytes(), 1)
    require(checked == levels.keys(), f"Originaux manquants {sorted(levels.keys()-checked)}")
    print(f"{len(checked)} prises identiques après décodage des originaux")


def check_manifest(path, levels):
    entries = {line.split("\t")[0].replace("\\", "/").split("/SonsPrives/")[-1]
               for line in read(path).splitlines() if "/SonsPrives/" in line.replace("\\", "/")}
    expected = {"index.csv", "Ouverture48.pcm"} | {key + ".pcm" for key in levels}
    require(expected <= entries, f"Manifeste UFS incomplet {sorted(expected - entries)}")
    print(f"Manifeste UFS avec thème, index et {len(levels)} PCM de la banque")


def voice_similarity(data, role):
    """Chercher la prise de sélection dans le mix stéréo, sans supposer son délai d’entrée."""
    import numpy as np
    mix = np.frombuffer(data, dtype="<i2").reshape(-1, 2).mean(axis=1)
    clip = np.fromfile(BANK / (role + "_01.pcm"), dtype="<i2").astype(float)
    clip -= clip.mean()
    m = len(clip)
    require(len(mix) >= m, "Mix trop court pour la corrélation")
    n = 1 << (len(mix) + m - 2).bit_length()
    fft = np.fft.rfft(mix, n) * np.fft.rfft(clip[::-1], n)
    corr = np.fft.irfft(fft, n)[m-1:len(mix)]
    energy = np.r_[0., (mix*mix).cumsum()]
    norm = np.sqrt(np.maximum(1., energy[m:] - energy[:-m]) * (clip*clip).sum())
    return float(np.max(np.abs(corr) / norm))


def read_mix(path):
    with wave.open(str(Path(path).with_suffix(".wav")), "rb") as wav:
        require(wav.getframerate() == 48000 and wav.getsampwidth() == 2 and
                wav.getnchannels() == 2, f"Format de sortie inattendu {path}")
        data = wav.readframes(wav.getnframes())
        require(len(data) == 4 * wav.getnframes(), f"Capture tronquée {path}")
    v = measure(data, 2, path)
    require(v["seconds"] > 2 and v["rms"] > -70, f"Capture vide ou écourtée {path}")
    require(v["limit"] == 0, f"Échantillon à pleine échelle {path}")
    return data, f"{v['seconds']:.3f} s, RMS {v['rms']:.1f} dBFS, crête {v['peak']:.1f} dBFS"


def stereo_check(data, name):
    """Les captures déterministes commencent à l’échantillon zéro de la musique."""
    import numpy as np
    mix = np.frombuffer(data, dtype="<i2").reshape(-1, 2)
    src = np.fromfile(BANK / (name + ".pcm"), dtype="<i2", count=mix.size).reshape(-1, 2)
    require(mix.shape == src.shape, f"Référence trop courte {name}")
    scores = [np.corrcoef(src[:, ch], mix[:, ch])[0, 1] for ch in range(2)]
    require(all(score > .995 for score in scores), f"Mix différent de {name} à décalage nul {scores}")
    return f", {name} G/D {scores[0]:.7f}/{scores[1]:.7f}"


def voices_check(data, expected):
    result = ""
    for role in ROLES[:2]:
        score = voice_similarity(data, role)
        result += f", corrélation {role} {score:.3f}"
        require((score > .35) == (expected == role), f"Présence de voix à vérifier {role} ({score:.3f})")
    return result


def extra_checks(worker, menu):
    for path in (worker, menu):
        if not path:
            continue
        txt = read(path)
        require("LogExit: Exiting." in txt and
                not re.search(r"RTS_SON \S+ actif=0|RTS_TEST 0|: (?:Fatal )?Error:", txt), f"Échec audio {path}")
        data, summary = read_mix(path)
        if path == worker:
            require("-Ouvriere49" in txt and "RTS_TEST 1 civ=0 " in txt and
                    "RTS_SON koylu_kadin_01 actif=1" in txt and "RTS_SON koylu_01 actif=1" not in txt,
                    f"Journal de maraîchère incohérent {path}")
            summary += voices_check(data, "koylu_kadin")
        else:
            require("-Ecoute48" in txt and txt.count("OUVERTURE48 active=1") == 1, f"Ouverture absente {path}")
            summary += stereo_check(data, "Ouverture48")
        print(path.name, summary)


def check_logs(patterns, names, levels, reserved, waves, correlate):
    seen = set()
    for pattern in patterns:
        paths = sorted(glob.glob(pattern))
        require(paths, "Aucun journal pour " + pattern)
        for path in paths:
            txt = read(Path(path))
            match = re.search(r'\bRTS_TEST 1 civ=(\d+) map=\d+', txt)
            require(match and "-Ouvriers" in txt and "LogExit: Exiting." in txt, "Scénario incomplet " + path)
            civ = int(match[1])
            require(civ < len(names) and re.search(rf'-Peuple={civ}\b', txt), "Civilisation inattendue " + path)
            require(f"AUDIO41 fichiers={len(levels)} invalides=0 sources=6" in txt and
                    not re.search(r"RTS_SON \S+ actif=0|RTS_TEST 0|: (?:Fatal )?Error:", txt), "Échec audio " + path)
            active = set(re.findall(r"RTS_SON (\w+) actif=1 octets=[1-9]\d*", txt))
            require("village" in active, "Fond musical absent " + path)
            require(not (active & reserved) if civ else
                    "koylu_01" in active and "koylu_kadin_01" not in active, "Voix incohérente " + path)
            summary = ""
            if waves:
                data, summary = read_mix(path)
                if correlate:
                    summary += voices_check(data, None if civ else "koylu")
                    if civ:
                        summary += stereo_check(data, "village")
            print(names[civ], ", ".join(sorted(active)), summary)
            seen.add(civ)
    require(len(seen) == len(names), f"Journaux manquants {sorted(set(range(len(names))) - seen)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--detail", action="store_true", help="Durées, niveaux, gains et clés non utilisées")
    parser.add_argument("--origin", type=Path, help="Comparer les PCM aux enregistrements locaux Godot (miniaudio)")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--sources", action="store_true", help="Ignorer le manifeste avant export")
    group.add_argument("--manifest", type=Path, help="Manifeste UFS à vérifier, sinon installation si présente")
    parser.add_argument("--logs", nargs="+", help="Journaux -Ouvriers -Audio41 de toutes les civilisations")
    parser.add_argument("--waves", action="store_true", help="Vérifier aussi les WAV à côté des journaux")
    parser.add_argument("--correlate", action="store_true", help="Chercher la voix de sélection dans les WAV avec NumPy")
    parser.add_argument("--worker", type=Path, help="Journal et WAV de la maraîchère -Ouvriere49 (NumPy)")
    parser.add_argument("--menu", type=Path, help="Journal et WAV du thème -Ecoute48 (NumPy)")
    args = parser.parse_args()
    if args.correlate and not args.waves:
        parser.error("--correlate nécessite --waves")
    if args.waves and not args.logs:
        parser.error("--waves nécessite --logs")
    names = roster()
    levels = bank(args.detail)
    reserved = routing(levels, names, args.detail)
    if args.origin:
        originals(args.origin, levels)
    if args.sources:
        print("Contrôle du manifeste désactivé")
    elif args.manifest or MANIFEST.exists():
        check_manifest(args.manifest or MANIFEST, levels)
    else:
        print("Manifeste local absent, vérification des sources uniquement")
    if args.logs:
        check_logs(args.logs, names, levels, reserved, args.waves, args.correlate)
    if args.worker or args.menu:
        extra_checks(args.worker, args.menu)
    elif not args.logs:
        print("Aucun essai en jeu dans cette exécution")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError, ImportError, wave.Error, csv.Error, EOFError) as error:
        sys.exit(f"Échec du contrôle audio — {error}")

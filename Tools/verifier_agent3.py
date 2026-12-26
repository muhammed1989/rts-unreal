"""Vérification après exécution avec -EssaiRTS -Agent3 -Audio41 -Vallee=0 -Peuple=0."""
import csv
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
content = root / 'Content'
log = Path(sys.argv[1]) if len(sys.argv)>1 else root / 'Saved/Nanite41-Vallee.log'
errors = []
pcm = content / 'SonsPrives'
with (pcm/'index.csv').open(encoding='utf-8-sig', newline='') as stream:
    sounds = list(csv.reader(stream))
if not sounds:
    errors.append('Index PCM vide')
for name, channels in sounds:
    path = pcm / (name + '.pcm')
    if not path.is_file() or not path.stat().st_size or int(channels) < 1 or path.stat().st_size % (2*int(channels)):
        errors.append(str(path))

# Les poussières et fumées du jeu utilisent M_Relief. Vérifier également les
# références littérales hors champ, puis les chemins dynamiques dans le journal.
refs = set()
for file in (root/'Source/Seuil').iterdir():
    if file.suffix in ('.h','.cpp','.inl'):
        refs.update(re.findall(r'"/Game/((?:\w+/)+(?:M_|T_|NS_|P_|S_)\w+)\.\w+"',file.read_text(encoding='utf-8-sig')))
for ref in sorted(refs):
    path = content / (ref+'.uasset')
    if not path.is_file() or path.stat().st_size<256:
        errors.append(str(path))
for ref in ('SeuilU2/M_Relief','SeuilU2/Batiments30/M_FaienceCypres'):
    if ref not in refs:
        errors.append('Référence absente '+ref)

text = log.read_text(encoding='utf-8-sig',errors='replace')
nanite = set()
if f'AUDIO41 fichiers={len(sounds)} invalides=0' not in text:
    errors.append('Audit audio en jeu absent ou incomplet')
if not re.search(r'LogExit: Exiting\.|Log file closed,', text):
    errors.append('Journal incomplet')
for token in ('AGENT3_CASERNE OK Ottomans','AGENT3_CASERNE OK Français','RTS_TEST 1 Agent3',
              'AGENT3_VALLEE ciel=1 brume=1 volume=1','AGENT3_MATIERE M_FaienceCypres'):
    if token not in text:
        errors.append('Preuve absente '+token)
for line in text.splitlines():
    # Échouer aussi sur les substitutions de matériau, même si le fichier existe.
    flag = re.search(r'LogMaterial: Warning: Material /Game/([\w/]+)\.\w+ missing usage flag Nanite!',line)
    if flag:
        asset = content / (flag[1]+'.uasset')
        if not asset.is_file() or asset.stat().st_size<256:
            errors.append(str(asset))
        nanite.add(flag[1])
        errors.append("Usage Nanite absent "+flag[1])
        continue
    if re.search(r"LogMaterial: Warning: .*?(missing usage flag|default material will be used|failed to compile)|Warning: .*missing usage flag Nanite", line, re.I):
        errors.append(line)
        continue
    issue = re.search(r"missing|fail(?:ed|ure)|not found|can't find|couldn.t find|invalid|unable to load|does not exist|absent|introuvable",line,re.I)
    media = re.search(r'/Game/|SonsPrives|\.pcm\b|\.uasset|texture|material|Niagara|SoundWave|particle|/Content/Seuil',line,re.I)
    if (re.search(r': (?:Fatal )?Error:|RTS_DATA_MISSING|RTS_TEST 0 Agent3',line,re.I)
        or (issue and media and re.search(r'Warning:|LogStreaming:|LogLinker:|LogTemp:',line,re.I))):
        errors.append(line)

print(f'{len(sounds)} PCM, {len(refs)} références directes, {len(errors)} erreur(s) ou preuve(s) absente(s)')
print(f'{len(nanite)} matériau(x) avec avertissement Nanite et risque de substitution')
for error in errors:
    print(error)
sys.exit(int(bool(errors)))

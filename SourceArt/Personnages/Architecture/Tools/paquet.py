"""Copie limitée au catalogue artistique et aux fichiers de la galerie."""
import json,shutil,sys,zipfile
from pathlib import Path
src=Path(__file__).resolve().parents[1]
repo=src.parent/'Atlas'/'Recherche'/'Publication'/'SourceArt'/'Personnages'
def copy(folder,rel):
    base=src.parent/folder
    a=base/rel
    assert a.is_file(),a
    b=repo/folder/rel
    b.parent.mkdir(parents=True,exist_ok=True)
    if not b.exists() or a.stat().st_mtime_ns>b.stat().st_mtime_ns or a.stat().st_size!=b.stat().st_size:shutil.copy2(a,b)
files=[m['fichier'] for m in json.loads((src/'Manifest.json').read_text('utf8'))['modeles']]
assert len(set(files))==2151
files+=['EA.png','EB.png','.gitattributes','Manifest.json','Catalogue.js','Batiments.csv','Verification.json']
files+=[str(f.relative_to(src)) for f in (src/'Tools').iterdir() if f.suffix in ('.js','.py')]
if '--maillages' not in sys.argv:
    files+=['README.md','Galerie.html','galerie.js']
    for f in ('Atlas.html','Tools/atlas.js','Tools/page.html','Tools/fiches.py','README.md','Fiches.md'):copy('Atlas',f)
for f in files:copy('Architecture',f)
print(len(files),'fichiers du lot architectural',flush=True)
if '--zip' in sys.argv:
    zfile=src.parent/'Architecture-du-Seuil.zip'
    with zipfile.ZipFile(zfile,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
        for f in files:z.write(src/f,Path('Architecture')/f)
    with zipfile.ZipFile(zfile) as z:assert z.testzip()==None
    print(zfile.stat().st_size)

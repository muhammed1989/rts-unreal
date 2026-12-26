from peuples import ROOT
import json,shutil,sys,zipfile
from pathlib import Path
src=ROOT/'Recherche'/'Publication'/'SourceArt'/'Personnages'/'Atlas'
def copy(rel):
    a=ROOT/rel
    assert a.is_file(),a
    b=src/rel
    b.parent.mkdir(parents=True,exist_ok=True)
    if not b.exists() or a.stat().st_mtime_ns>b.stat().st_mtime_ns or a.stat().st_size!=b.stat().st_size:shutil.copy2(a,b)
models=json.loads((ROOT/'Modeles.json').read_text('utf8'))
for key,m in models.items():
    copy(m['chemin'])
    copy('Vision/'+key+'.js')
    if 'Selle' not in key and 'Caparacon' not in key:copy('Planches/'+key+'.png')
copy('.gitattributes')
if '--partiel' not in sys.argv:
    for s in ['Atlas.html','modele.js','Vision/index.js','Unites.csv','Generique.csv','Batiments.csv','Registre.json','Modeles.json','README.md','Fiches.md']:
        copy(s)
    for f in (ROOT/'Tools').iterdir():
        if f.suffix in ('.js','.py','.html'):copy(f.relative_to(ROOT))
    if '--zip' in sys.argv:
        with zipfile.ZipFile(ROOT.parent/'Atlas-du-Seuil.zip','w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
            for file in sorted(src.rglob('*')):
                if file.is_file():
                    z.write(file,Path('Atlas')/file.relative_to(src),compress_type=zipfile.ZIP_STORED if file.suffix=='.png' else zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(ROOT.parent/'Atlas-du-Seuil.zip') as z:assert z.testzip()==None
print(len(models),'modèles copiés')

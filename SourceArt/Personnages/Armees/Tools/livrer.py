"""Correspondances du projet et archive portable. Exécuter après les contrôles."""
from roles import *
import zipfile,json
reg=json.loads((ROOT/'manifest.json').read_text(encoding='utf-8'))
codes={row['code']:row for row in reg['characters']}
san=Path.home()/'Downloads/Sancak_4_Detay.zip'
if san.exists():
    with zipfile.ZipFile(san) as z:
        old=[x.split(';')[0] for x in z.read('San4/Birimler.csv').decode('utf-8-sig').splitlines() if x.startswith('C')]
    matches=[[8,9,11,12,13,14,10,30,15,16],[19,20,21,12,23,24,25,30,27,28],
             [31,32,33,36,37,40,41,30,42,45],[49,50,51,52,53,54,55,56,58,59]]
    with (ROOT/'Sancak.csv').open('w',encoding='utf-8-sig',newline='') as f:
        out=csv.writer(f,delimiter=';')
        out.writerow(['ancienne_entree','code','role_artistique','glb'])
        for name,num in zip(old,sum(matches,[]),strict=True):
            age=int(name[1])
            code=f'OT{num:02}_A{age}'
            out.writerow([name,code,codes[code]['nom'],f'GLB/OT/{age}/{code}.glb'])
table=Path('C:/Jeux/RTS-Unreal/Content/Osmanli/Empire30.csv')
if table.is_file():
  with (ROOT/'Empire30.csv').open('w',encoding='utf-8-sig',newline='') as f:
    out=csv.writer(f,delimiter=';')
    out.writerow(['ligne_jeu','unite_jeu','code','role_artistique','glb'])
    mapping={1:1,2:8,8:35,9:25,10:61,14:18,15:7,18:39,19:60,20:42,21:57,31:20,32:21,
             33:34,34:51,35:38,36:46,37:17,38:47,39:6,40:48,41:62}
    for r in csv.DictReader(table.open(encoding='utf-8-sig')):
        if r['Genre'] not in ('Unite','Navire'):continue
        n=int(r['Name'])
        code=f"OT{mapping[n]:02}_A{r['Age']}"
        out.writerow([n,r['Nom'],code,codes[code]['nom'],f"GLB/OT/{r['Age']}/{code}.glb"])
    assert len(mapping)==22
assert len(codes)==467 and len(set(v['signature'] for v in codes.values()))==467
for code,row in codes.items():
    folder=ROOT/'GLB'/row['civ']/str(row['age'])
    assert (folder/(code+'.glb')).is_file() and (ROOT/'Vision'/(code+'.js')).is_file()
    if row['monture']:
        assert (folder/(row['monture']+'.glb')).is_file()
        assert (ROOT/'Vision'/(row['civ']+str(row['age'])+'_'+row['monture']+'.js')).is_file()
assert len(list((ROOT/'Planches').glob('*.png')))==467
assert len(list((ROOT/'Blender').glob('*.blend')))==12
assert (ROOT/'README.md').exists()
dest=ROOT.parent/'Empires-Personnages.zip'
with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z:
    for f in ROOT.rglob('*'):
        if not f.is_file() or f.name in ['test.png','essai.html'] or f.suffix in ['.log','.pyc','.blend1']:continue
        z.write(f,f.relative_to(ROOT.parent),compress_type=zipfile.ZIP_STORED if f.suffix in ('.png','.blend') else zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(dest) as z:
    assert z.testzip() is None
    print(len(z.namelist()),dest,dest.stat().st_size)

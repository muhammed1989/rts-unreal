"""Lot de rendu UE et registre des plans existants. Argument : dossier DirectionArtistique."""
from pathlib import Path
import csv, hashlib, json, struct, sys, zlib
from Livrees44 import convert

# Même ordre que FLivrees44::Genre. Alias pour les traditions sans équivalent direct.
roles = ["capitale","logis maison camp nef","caserne mercenaires","marche fete","fort donjon campRoyal tente tour","ecurie","quai",
         "", "palais citadelle donjon fort campRoyal tour", "moulin paturage betail chasse maison champ",
         "tir","atelier","abbaye mosquee temple eglise sanctuaire stupa cathedrale basilique grandeMosquee",
         "college academie forge","forge","bois camp logis","mine pierres forge logis","tour","bastion tour"]
src=Path(sys.argv[1])/'Architecture'
out=Path(__file__).resolve().parents[1]/'Content/Osmanli/Styles48'
out.mkdir(parents=True,exist_ok=True)
data=json.loads((src/'Manifest.json').read_text(encoding='utf8'))['modeles']
with (src/'Batiments.csv').open(encoding='utf-8-sig') as f:
    labels={r['Code']:r for r in csv.DictReader(f,delimiter=';')}
codes=sorted({x['civilisation'] for x in data})
assert len(codes)==25
all_rows=['style;index;code;age;nom;plan']
names=[]
for idx,civ in enumerate(codes,1):
    entries=[x for x in data if x['civilisation']==civ]
    names.append(labels[entries[0]['code']]['Civilisation'])
    pack=bytearray()
    for j,x in enumerate(entries):
        name=labels[x['code']]['Nom']
        path=src/x['fichier']
        assert hashlib.sha256(path.read_bytes()).hexdigest()==x['sha256']
        raw=convert(path,{'fr':1,'hr':2,'en':3,'by':4,'mo':5,'ay':6}.get(civ,0))
        v,i=struct.unpack_from('<ii',raw)
        assert v>=3 and len(raw)==8+13*v+2*i and i==x['triangles']*3
        buf=zlib.compress(raw,5)
        assert zlib.decompress(buf)==raw
        pack+=struct.pack('<iii',1000+j,len(buf),len(raw))+buf
        all_rows.append(f"{idx};{j};{x['code']};{x['age']};{name};{x['plan']}")
    # Les clés 0..183 contiennent les indices de correspondance par fonction et âge.
    table=[]
    for typ,role in enumerate(roles):
        preferred=role.split()
        candidates=[(j,x) for j,x in enumerate(entries) if x['plan'] in preferred]
        if not candidates or typ==7:
            candidates=[(j,x) for j,x in enumerate(entries) if x['id']==entries[-1]['id']]
        for age in range(1,5):
            best=min(candidates,key=lambda t:(preferred.index(t[1]['plan']) if t[1]['plan'] in preferred else 0,abs(t[1]['age']-age)))
            table.append(best[0]+1000)
    (out/f'{idx}.bin').write_bytes(struct.pack('<76i',*table)+pack)
    print(civ,len(entries),len(pack),flush=True)
assert len(all_rows)==2152
(out/'Index.csv').write_text('\n'.join(all_rows)+'\n',encoding='utf8')
(out/'Styles.txt').write_text('\n'.join(names)+'\n',encoding='utf8')

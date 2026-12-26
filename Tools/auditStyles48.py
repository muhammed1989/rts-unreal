"""Contrôle des 2 151 modèles livrés et des correspondances par âge. Aucune écriture."""
import argparse, csv, hashlib, struct, zlib
from pathlib import Path
from collections import Counter

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--dossier',default='Builds/U41Nanite/Windows')
args = parser.parse_args()
src=root/'Content/Osmanli/Styles48'
out=root/args.dossier/'RoyaumesDuSeuil/Content/Osmanli/Styles48'
names=(src/'Styles.txt').read_text(encoding='utf8').splitlines()
with (src/'Index.csv').open(encoding='utf8') as stream:
    rows=list(csv.DictReader(stream,delimiter=';'))
assert len(set(names))==25 and len(rows)==len({r['code'] for r in rows})==2151
for f in src.iterdir():
    assert hashlib.sha256(f.read_bytes()).digest()==hashlib.sha256((out/f.name).read_bytes()).digest(), f
counts=Counter()
for style,name in enumerate(names,1):
    raw=(out/f'{style}.bin').read_bytes()
    keys=struct.unpack_from('<76i',raw)
    offset=304
    records=[r for r in rows if int(r['style'])==style]
    for j,r in enumerate(records):
        key,size,length=struct.unpack_from('<iii',raw,offset)
        assert j==int(r['index'])==key-1000 and 0<size and 0<length<8000000
        data=zlib.decompress(raw[offset+12:offset+12+size])
        nv,ni=struct.unpack_from('<ii',data)
        assert len(data)==length==8+13*nv+ni*2 and 3<=nv<=65535 and ni>=3 and ni%3==0
        assert max(v for v, in struct.iter_unpack('<H',data[8+13*nv:]))<nv
        offset+=size+12
        counts[r['age']]+=1
    assert offset==len(raw) and all(0<=k-1000<len(records) for k in keys)
    assert all(int(records[keys[i]-1000]['age'])==i+1 for i in range(4))
    print(style,name,len(records),len(set(keys)))
print('Styles',len(names),'modèles',len(rows),'âges',sorted(counts.items()))

"""Vérification d'une exécution -EssaiRTS -SiegeFX, dossier des captures en argument."""
import re
import sys
import struct
from pathlib import Path

root = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'Saved'
log = (root/'TestSiege.log').read_text(encoding='utf-8',errors='replace')
assert 'SIEGE43 variantes=66' in log and 'niagara=1 voile=1' in log, "Contenu absent"
assert not re.search(r'(Fatal error|LogMaterial: (Warning|Error)|Assertion failed)',log), "Vérifier le journal"
phases = re.findall(r'SIEGE43 id=(\d+) pv=(\d+)/1200 phase=(\d) scaleZ=([\d.]+)',log)
assert [(int(h),int(p)) for _,h,p,_ in phases]==[(1100,0),(900,1),(480,2),(0,3)],phases
assert len({(i,z) for i,_,_,z in phases})==1 and float(phases[0][3])>0,phases
flags=re.findall(r'SIEGE43 collision=(\d) nav=(\d) cache=(\d) echelle=([\d.]+)',log)
assert [''.join(row[:3]) for row in flags]==['110','110','001','001'],flags
assert all(row[3]==phases[0][3] for row in flags), flags
for name,pv,phase in [('75',900,1),('40',480,2),('Collapse',0,3),('Ruins',0,3)]:
    f=root/f'Siege_{name}.png'
    data=f.read_bytes()
    assert data.startswith(b'\x89PNG\r\n\x1a\n') and len(data)>10000
    m=re.search(r'SIEGE43 '+re.escape(f.name)+r' phase=(\d+) PV=(\d+) fumee=(\d+) fragments=(\d+) Niagara=(\d+)',log)
    assert m, f
    state,h,smoke,chunks,dust=map(int,m.groups())
    assert state==phase and h==pv and smoke>0 and (pv or (chunks and dust)),m.groups()
    print(f.name,struct.unpack('>II',data[16:24]),m.groups())
print('SIEGE43 OK',phases)

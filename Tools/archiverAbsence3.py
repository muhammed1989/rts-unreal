"""Archivage local hors moteur. N'écrit que dans un nouveau dossier Saved/QAVisual."""
import argparse,collections,datetime,hashlib,json,re,shutil,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
saved=root/'Saved'
qa=saved/'QAVisual'
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('audit',type=Path,help='audit.json complet de la vallée')
parser.add_argument('--baseline',type=Path,default=qa/'audit-20261226-142807-553206/audit.json')
parser.add_argument('--logs',nargs='*',type=Path,default=[])
args=parser.parse_args()
def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))
old,new=read(args.baseline),read(args.audit)
if not all(r.get('scope')=='sources+unreal' and r.get('profile','vallee')=='vallee' for r in (old,new)):
    parser.error("Deux audits complets du même profil sont requis")
output=qa/datetime.datetime.now().strftime('absence3-%Y%m%d-%H%M%S-%f')
output.mkdir()
def save(name,data):
    (output/name).write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
def inspect(text):
    history=[]; materials=[]; failures=[]
    lines=text.splitlines()
    # La série historique suit le diagnostic TextureGraph à la frame zéro.
    stamp=re.compile(r'^\[[\d.:-]+\]\[\s*0\]LogAutomationTest: Error: Condition failed$')
    alert=re.compile(r'LogMaterial\w*:\s*(?:Warning|Error):',re.I)
    start=-1
    for i,line in enumerate(lines):
        if alert.search(line): materials.append([i+1,line])
        if start<0 and i and 'LogTextureGraph: Warning: serialize Var v-1: NOT FOUND for None' in lines[i-1] and stamp.fullmatch(line):
            start=i
        if start>=0 and 0<=i-start<18 and stamp.fullmatch(line):
            history.append([i+1,line])
        elif re.search(r'(?:\w+:\s*(?:Fatal|Error):|Fatal error|HALAGE50 .*ECHEC|RTS_TEST 0)',line,re.I):
            failures.append([i+1,line])
    return dict(history=history,materials=materials,failures=failures,
        nanite=sorted(set(re.findall(r'Material (/Game/\S+) missing usage flag Nanite',text,re.I))),
        vsm_overflow=len(re.findall(r'page pool overflow',text,re.I)))
fixture='LogTextureGraph: Warning: serialize Var v-1: NOT FOUND for None\n'+'[2026.01.01-00.01.02:003][  0]LogAutomationTest: Error: Condition failed\n'*19
test=inspect(fixture+'LogMaterial: Warning: W\nLogMaterialInstance: Error: E\n')
assert [len(test[k]) for k in ('history','materials','failures')]==[18,2,2]
delta={}
for group,keys in [('meshes',('lods','vertices','nanite','skeleton')),('textures',('format','size','compression','srgb','flip_green'))]:
    for k in sorted(old[group].keys()|new[group].keys()):
        for field in keys:
            a,b=[r[group].get(k,{}).get(field) for r in (old,new)]
            if a!=b: delta[f'{k}/{field}']=[a,b]
save('derive.json',delta)
paths={'V47':args.baseline.with_name('editor.log'),'actuel':args.audit.with_name('editor.log')}
for path in args.logs:
    name=path.stem
    if name in paths: parser.error('Nom de journal en double')
    paths[name]=path
summary={}
for name,path in paths.items():
    raw=path.read_bytes()
    record=inspect(raw.decode('utf-8-sig',errors='replace'))
    if name in ('V47','actuel'):
        shutil.copyfile(path.with_name('audit.json'),output/(name+'.json'))
    (output/(name+'.log')).write_bytes(raw)
    for k in ('history','materials','failures','nanite'):
        save(name+'-'+k+'.json',record[k])
    summary[name]={k:len(v) if isinstance(v,list) else v for k,v in record.items()}
    summary[name]['sha256']=hashlib.sha256(raw).hexdigest()
    print(name,*(f'{k}={v}' for k,v in summary[name].items() if k!='sha256'))
save('bilan.json',summary)
save('formats.json',collections.Counter(x['format'] for x in new['textures'].values()))
print('Dérives',len(delta),output)
with zipfile.ZipFile(output.with_suffix('.zip'),'x',compression=zipfile.ZIP_DEFLATED) as z:
    for p in sorted(output.iterdir()):z.write(p,p.name)
with zipfile.ZipFile(output.with_suffix('.zip')) as z:
    assert z.testzip() is None
raise SystemExit(int(bool(delta) or any(t['materials'] or t['failures'] or t['vsm_overflow'] for t in summary.values()) or
                     any(summary[k]['history']!=18 for k in ('V47','actuel')) or
                     any(x['level']=='error' for x in new['issues'])))

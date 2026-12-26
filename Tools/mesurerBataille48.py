"""Après Controle48.ps1 -Serie Bataille, mesurer 480 images sans la phase de chargement."""
import json,re
import qa_visual_benchmark as qa
qa.FRAMES=600
for level in (1,2,3):
    prefix=qa.ROOT/f'Saved/V48-Bataille{level}'
    log=prefix.with_suffix('.log').read_text(encoding='utf-8-sig',errors='replace')
    steps=[tuple(map(int,m)) for m in re.findall(r'BATAILLE48 image=(\d+) tour=(\d+) vivants=(\d+) visibles=(\d+) pv=(\d+) coups=(\d+)',log)]
    assert 'BATAILLE48 debut=240' in log and steps[-1][0]>=540
    assert max(x[3] for x in steps)>120 and steps[-1][5]>steps[0][5] and steps[-1][4]<steps[0][4]
    assert f'GI={level} ombres={level} feuillage={level}' in log
    m=qa.metrics(prefix.with_suffix('.csv'))
    print(level,json.dumps(m),'début et fin',steps[0],steps[-1])

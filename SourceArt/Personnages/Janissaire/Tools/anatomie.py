from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'SourceArt'
pts, groups = [], {}
for line in (ART/'base.obj').read_text().splitlines():
    if line.startswith('v '):
        pts.append(list(map(float, line.split()[1:4])))
    elif line.startswith('g '):
        faces = groups.setdefault(line.split()[1], [])
    elif line.startswith('f '):
        faces.append([int(token.split('/')[0])-1 for token in line.split()[1:]])
pts = np.array(pts)
for line in (ART/'male.target').read_text().splitlines():
    if line and line[0].isdigit():
        i, *delta = line.split()
        pts[int(i)] += np.array(delta, float)

def joint(name):
    return pts[np.unique(groups['joint-l-'+name])].mean(axis=0)

if __name__ == '__main__':
    for name in groups:
        if name.startswith('joint-l-') and 'toe' not in name:
            print(name, joint(name[8:]).round(3))

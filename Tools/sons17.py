"""Local-only import of the owner's Godot recordings. No network access."""
from pathlib import Path
import sys, json, wave
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Saved/AudioTools'))
import miniaudio
src=Path(sys.argv[1]) if len(sys.argv)>1 else root.parent/'MonRTS'
bank=src/'assets/audio'
out=root/'Content/SonsPrives'
out.mkdir(exist_ok=True)
manifest=[]
def save(name,raw,n):
    assert raw and len(raw)%(2*n)==0
    (out/(name+'.pcm')).write_bytes(raw)
    manifest.append(f'{name},{n}')
for f in sorted(bank.glob('*.wav')):
    with wave.open(str(f)) as w:
        assert w.getsampwidth()==2 and w.getframerate()==48000
        data=w.readframes(w.getnframes())
        if f.stem=='sancak':
            for key,clip in json.loads((src/'data/sancak.json').read_text('utf8')).items():
                a=clip['start']
                save(key,data[a:a+clip['length']],1)
        else: save(f.stem,data,w.getnchannels())
for f in sorted((bank/'sancak2').glob('*.mp3')):
    save(f.stem,miniaudio.decode_file(str(f),nchannels=1,sample_rate=48000).samples.tobytes(),1)
assert len(set(manifest))==len(manifest)
(out/'index.csv').write_text('\n'.join(manifest),'utf8')
print(len(manifest),'sons')

import numpy as np
from PIL import Image
from pathlib import Path
rng=np.random.default_rng(815)
n=1024
def field(k):
    m=rng.normal(size=(k,k)).astype('f')
    return np.array(Image.fromarray(np.tile(m,(3,3))).resize((n*3,n*3),Image.Resampling.BICUBIC))[n:2*n,n:2*n]
a,b,c,d,e,f=[field(k) for k in (4,13,39,95,239,489)]
h=a*.26+b*.22+c*.18+d*.16+e*.19+f*.23
v=185+h*58+np.clip((e+f-1.6)*46,0,45)+rng.normal(0,14,(n,n))
rgb=np.stack([v+b*9,v+a*4,v-c*7],axis=-1)
base=Path(__file__).resolve().parents[1]/'SourceArt'
Image.fromarray(np.clip(rgb,26,255).astype('uint8')).save(base/'Terre.png')
dy,dx=np.gradient(h)
normal=np.stack([-dx,dy,np.ones_like(h)],axis=-1)
normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
Image.fromarray(np.uint8(127.5+127.5*normal)).save(base/'Terre_N.png')

"""Transparent UMG icons rendered directly from the original U30 mesh definitions."""
from pathlib import Path
import numpy as np
from PIL import Image
from architecture30 import make

folder=Path(__file__).resolve().parents[1]/'Content/Osmanli'


def render(m, side=512):
    # Orthogonal camera, 33° elevation, front and west wall visible.
    eye=np.array([-.53,.73,.60])
    eye/=np.linalg.norm(eye)
    right=np.cross(eye,[0.,0.,1.])
    right/=np.linalg.norm(right)
    p=np.array(m.v)@np.column_stack([right,np.cross(right,eye)*-1,eye])
    p[:,:2]-=.5*(p[:,:2].max(axis=0)+p[:,:2].min(axis=0))
    p[:,:2]=p[:,:2]*(side*.46/np.abs(p[:,:2]).max())+side/2
    faces=np.array([(f[0],f[i-1],f[i],j) for j,f in enumerate(m.f) for i in range(2,len(f))])
    tri=p[faces[:,:3]]
    # Compute light in the unscaled world frame.
    vertices=np.array(m.v)[faces[:,:3]]
    normal=np.cross(vertices[:,1]-vertices[:,0],vertices[:,2]-vertices[:,0])
    normal/=np.maximum(1e-9,np.linalg.norm(normal,axis=1))[:,None]
    normal*=np.sign(normal@eye)[:,None]
    brightness=.70+.53*np.maximum(0.,normal@np.array([.59,.32,.74]))
    colors=np.clip(np.array(m.c)[faces[:,3]]*brightness[:,None],0,255).astype('uint8')
    rgba=np.zeros((side*side,4),'uint8')
    depth=np.full(side*side,-np.inf)
    lo=np.ceil(tri[:,:,:2].min(axis=1)).astype(int)
    wh=np.maximum(0,np.floor(tri[:,:,:2].max(axis=1)).astype(int)-lo+1)
    sizes=wh.prod(axis=1)
    # Batch by projected area to keep peak memory bounded on large walls.
    ends=np.searchsorted(np.cumsum(sizes),np.arange(0,sizes.sum(),140000))
    for start,end in zip(ends,[*ends[1:],len(sizes)]):
        if start==end: continue
        count=sizes[start:end]
        ids=np.repeat(np.arange(start,end),count)
        offset=np.arange(len(ids))-np.repeat(np.cumsum(count)-count,count)
        y,x=np.divmod(offset,wh[ids,0])
        x+=lo[ids,0]
        y+=lo[ids,1]
        a=tri[start:end,0]
        u=tri[start:end,1]-a
        v=tri[start:end,2]-a
        det=u[:,0]*v[:,1]-u[:,1]*v[:,0]
        keep=np.abs(det)>1.e-7
        det[~keep]=1
        i=ids-start
        dx=x-a[i,0]
        dy=y-a[i,1]
        s=(dx*v[i,1]-dy*v[i,0])/det[i]
        t=(dy*u[i,0]-dx*u[i,1])/det[i]
        valid=keep[i] & (s>=-1.e-6) & (t>=-1.e-6) & (s+t<=1.000001)
        z=(a[i,2]+s*u[i,2]+t*v[i,2])[valid]
        pix=(x+side*y)[valid]
        np.maximum.at(depth,pix,z)
        hit=depth[pix]==z
        rgba[pix[hit],:3]=colors[ids[valid][hit]]
        rgba[pix[hit],3]=255
    return Image.fromarray(rgba.reshape(side,side,4)).resize((256,256),Image.Resampling.LANCZOS)


if __name__=='__main__':
    folder.mkdir(exist_ok=True,parents=True)
    for n in range(1,18):
        for age in range(3 if n==17 else 1,5):
            out=folder/f'OS_{n:02}_{age}.png'
            icon=render(make(n,age))
            assert icon.getbbox() and icon.getpixel((0,0))[3]==0
            icon.save(out)
        print(n,flush=True)

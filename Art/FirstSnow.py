"""Wind-carved snow and roof deposits for the return survey.

No photographs. A periodic exposed surface with two scales of wind ripples
and finer grains makes a continuous normal/roughness set. Real footprints
in the separately credited Drift set are confined to the marked path.
"""
from pathlib import Path
import argparse
import numpy as np
from scipy import ndimage as ndi

from MeshKit import grid_faces, normalized, write_mesh, write_new
from Weather import png_bytes


def ramp(x, low, high):
    q=np.clip((x-low)/(high-low),0,1)
    return q*q*(3-2*q)


def fine_snow(folder):
    side=1024
    rng=np.random.default_rng(5760)

    def noise(h,w):
        data=ndi.gaussian_filter(rng.normal(size=(side,side)),(h,w),mode='wrap')
        return (data-data.mean())/data.std()

    v,u=np.meshgrid(np.arange(side)/side,np.arange(side)/side,indexing='ij')
    wind=noise(52,106)
    streak=noise(5.2,27.)
    scud=noise(19,61)
    furrow=noise(1.94,3.8)
    ice=noise(.48,.69)
    burr=np.cos(np.pi*2*(4*u+11*v)+1.373*wind+scud*.619)
    shelf=ramp(burr+.14*streak,-.42,.95)
    depth=(wind*.82+scud*.37+shelf*.298+streak*.072+furrow*.033+ice*.013)
    # Metres of relief at a physical repeat of 3.2 m.
    gy,gx=(np.roll(depth,-1,i)-np.roll(depth,1,i) for i in (0,1))
    n=normalized(np.stack((-gx*2.35,gy*2.35,np.ones_like(depth)),axis=-1))
    dust=np.clip(.943+wind*.029+streak*.021+ice*.032+furrow*.023+shelf*.009,.71,1.)
    base=dust[...,None]*np.array([.914,.941,.965])
    rough=np.clip(.882+.048*furrow-.062*shelf-.119*np.maximum(ice-1.6,0),.43,1)
    shell=np.clip(.958+.017*ice+streak*.023+scud*.014,.75,1)
    mask=np.stack((shell,rough,np.zeros_like(shell)),axis=-1)
    for name,pixels in [('Base',base),('Normal',n*.5+.5),('Mask',mask)]:
        path=folder/('Rime_'+name+'.png')
        values=np.rint(np.clip(pixels,0,1)*255)
        print(path.name,write_new(path,png_bytes(values))[:14])


def cap(folder,name,left,right,ridge,z,max_y,gradient,seed,mono=False):
    """Shed, gables and defrosted areas around the two flues."""
    rng=np.random.default_rng(seed)
    nx=int((right-left)/.085)+1
    ny=int(max_y/.079)+1
    arrays=[]
    for sign in ([1] if mono else [-1,1]):
        gap=.018 if mono else .015
        u,v=np.meshgrid(np.linspace(left+gap,right-gap,nx),np.linspace(gap,max_y-gap,ny))
        x=u
        y=ridge+v*sign
        top=z-gradient*v
        wind=ndi.gaussian_filter(rng.normal(size=x.shape),(3.,7.4))
        feather=ndi.gaussian_filter(rng.normal(size=x.shape),(2.93,1.05))
        footprint=wind/wind.std()*.024+feather/feather.std()*.014
        thickness=.076+footprint+np.sin(x*2.7+v*.54)*.018
        edge=np.minimum(np.minimum(u-left,right-u),np.minimum(max_y-v,v))
        if not mono:
            # Snow piles against the tubular guard and slips off the leeward slope.
            thickness+=np.exp(-np.square((v-max_y*.839)/.211))*.079
            thickness-=np.maximum(0,(v-max_y*.81)*.115)
            thickness+=np.cos((u-left)*np.pi*2/.458)*.009
            thickness+=(.013 if sign<0 else -.006)
            if name=='LodgeSnow':
                chimney=((x+4.08)**2*1.04+(y+2.73)**2)**.5
            else:
                chimney=((x-2.169)**2+(y+2.64)**2)**.5
            thickness-=.141*(1-ramp(chimney,.356,.837))
        thickness=thickness.clip(.017,.168)*ramp(edge,.031,.243) + .008
        # The leading edge melts into the iron skin rather than floating over it.
        height=top+thickness
        dy,dx=np.gradient(height,y[:,0],x[0])
        normal=normalized(np.stack((-dx,-dy,np.ones_like(x)),axis=-1))
        xyz=np.stack((x,y,height),axis=-1)
        uv=np.stack((x,v*np.sqrt(1+gradient**2)),axis=-1)
        triangles=grid_faces(x.shape)
        if sign<0:triangles=triangles[:,[0,2,1]]
        arrays.append((xyz.reshape((-1,3)),normal.reshape((-1,3)),uv.reshape((-1,2)),triangles))
    vertices,normals,coords,triangles=arrays[0]
    if not mono:
        b,n,t,q=arrays[1]
        triangles=np.concatenate([triangles,q+len(vertices)])
        vertices=np.concatenate([vertices,b])
        normals=np.concatenate([normals,n])
        coords=np.concatenate([coords,t])
    write_mesh(folder,name,vertices,triangles,coords,normals,['RoofDrift'],nanite=True,distance_field=False)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    folder=parser.parse_args().folder
    fine_snow(folder/'Textures')
    cap(folder/'Meshes','LodgeSnow',-5.941,5.941,0.,6.18,4.679,.772,1978)
    cap(folder/'Meshes','PostSnow',-2.974,2.974,-1.829,3.71,2.147,.71,496)
    cap(folder/'Meshes','ShedSnow',-2.665,2.665,-2.282,2.566,4.733,-.0224,887,True)

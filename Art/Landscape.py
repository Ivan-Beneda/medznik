"""Bake the playable ground, two concentric relief meshes and two water surfaces."""
from pathlib import Path
import argparse
import numpy as np
from Basin import Basin, ROOT, COUNT, RADIUS, STEP, coordinates, ease, noise
from Camp import stamp, report, creek_level, creek_x
from MeshKit import write_new, normalized, sheet


def terrain(x, y, z, step, trail=0, edge=None):
    dy,dx = np.gradient(z,step)
    slope = np.hypot(dx,dy)
    normal = normalized(np.stack((-dx,-dy,np.ones_like(z)),axis=-1))
    # Material weight painted into vertices. Wide geology bands hold up in
    # the distance, smaller flecks around the shoreline break up close shots.
    ridge = noise(x,y,54,820)*.31+noise(x,y,16,805)*.17
    rock = np.maximum(ease(.26,.64,slope+ridge*.42),
                      ease(46,235,z+ridge*180))
    if edge is not None:
        beach = 1-ease(.5,5.6,edge+noise(x,y,7,790)*2.1)
        rock = np.maximum(rock,beach)
        rock = np.maximum(rock,ease(.38,.93,noise(x,y,11.4,808)+ridge)*.73)
    stone = rock.clip(0,1)
    # Snowpack is concentrated in sheltered high hollows.
    drift = ease(390,640,z+95*noise(x,y,44,42)+ridge*115-slope*160)
    if step>1:
        # Lingering snow in cool, concave gullies. Slope and lee exposure
        # matter more than a uniform elevation threshold this early in autumn.
        from scipy import ndimage as ndi
        hollow = ndi.gaussian_filter(z,48/step)-z
        north = np.clip((dy-dx)*.74,-1,1)
        remnant = (z+2.35*hollow+63*north+61*noise(x,y,38,443)
                    +48*ridge-156*np.maximum(0,slope-.38))
        drift = np.maximum(drift,ease(280,416,remnant)*ease(115,262,z))
    value = np.clip(.7 + noise(x,y,22.7,99)*.2 + noise(x,y,5.4,442)*.12 + ridge*.24,.16,1)
    color = np.stack((np.broadcast_to(trail,z.shape),stone,drift,value),axis=-1)
    # UVs in real metres, offset by height to avoid vertical stretch on
    # the large cut faces. All neighbouring sectors share border coordinates.
    uv = np.stack((x+.056*z,y+.078*z),axis=-1)
    return normal,color,uv


def border(z,ratio):
    idx = np.arange(z.shape[0])
    for edge in (z[0,:],z[-1,:],z[:,0],z[:,-1]):
        edge[:] = np.interp(idx,idx[::ratio],edge[::ratio])


def extend(h, previous, ratio):
    small = previous[::ratio,::ratio]
    center = len(h)//2
    delta = len(small)//2
    h[center-delta:center+delta+1,center-delta:center+delta+1] = small


def surround(folder,basin,previous,inner,span,step,ratio,name):
    x,y = coordinates(span,step)
    z = basin.heights(x,y)
    if name=='Summits':
        from Crags import breaks
        z=breaks(x,y,z)
    extend(z, previous, ratio)
    border(z,6)
    normal,color,uv = terrain(x,y,z,step)
    mid_x = np.abs(x[:-1,:-1]+step/2)
    mid_y = np.abs(y[:-1,:-1]+step/2)
    include = (mid_x>inner)|(mid_y>inner)
    sheet(folder,name,'Range',x,y,z,normal,color,uv,include,nanite=False,distance=False)
    return z


def water(folder,name,kind,x,y,level,ground,mask):
    dy,dx = np.gradient(level,STEP)
    n = normalized(np.stack((-dx,-dy,np.ones_like(dx)),axis=-1))
    depth = ease(-.23,3.8,level-ground)
    littoral = 1-ease(-.07,.72,level-ground)
    pigment = np.stack((depth,littoral,noise(x,y,4.4,3)*.35+.5,np.ones_like(depth)),axis=-1)
    uv = np.stack((x,y),axis=-1)
    include = mask[:-1,:-1]|mask[:-1,1:]|mask[1:,:-1]|mask[1:,1:]
    sheet(folder,name,kind,x,y,level,n,pigment,uv,include,nanite=False,distance=False)


def relief(folder,fields):
    basin = Basin()
    x,y = coordinates()
    z,path,water_kind,distance,edge = stamp(basin)
    report(z,water_kind,distance)
    # Raw sample arrays are immutable world art, separate from player saves.
    for name,payload in (
        ('Height.raw',np.rint(z*100).astype('<i2').tobytes()),
        ('Surface.raw',np.stack((np.rint(path*255),water_kind),axis=-1).astype('u1').tobytes())
    ):
        digest=write_new(fields/name,payload)
        print(name,len(payload),digest)
    n,c,uv=terrain(x,y,z,STEP,path,edge)
    for row in range(4):
        for col in range(4):
            cut = np.s_[row*256:row*256+257,col*256:col*256+257]
            sheet(folder,f'Basin{row}{col}','Earth',x[cut],y[cut],z[cut],n[cut],c[cut],uv[cut],nanite=False)
    shoulders = surround(folder,basin,z,RADIUS,720,2,4,'Shoulder')
    digest=write_new(fields/'Shoulder.raw',np.rint(shoulders*10).astype('<i2').tobytes())
    print('Shoulder.raw',shoulders.shape,digest)
    surround(folder,basin,shoulders,720,3840,12,6,'Summits')
    lake = (edge<2) & (z<.35) & (y<99)
    water(folder,'Pleso','Lake',x,y,np.zeros_like(z),z,lake)
    stream = (abs(x-creek_x(y))<2.1)&(y>=97)&(y<=148)
    water(folder,'Tailrace','Stream',x,y,creek_level(y),z,stream)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('--fields',type=Path,default=ROOT.parent / 'Content/Survey/Land')
    parser.add_argument('--outer-only',action='store_true')
    args=parser.parse_args()
    if args.outer_only:
        basin=Basin()
        shoulders=basin.heights(*coordinates(720,2))
        border(shoulders,6)
        surround(args.folder,basin,shoulders,720,3840,12,6,'Summits')
    else:
        relief(args.folder,args.fields)

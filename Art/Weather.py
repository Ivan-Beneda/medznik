"""Generate the spherical sky receiver and a repeatable, wind-biased ripple map."""
import argparse
import struct
import zlib
from pathlib import Path
import numpy as np
from MeshKit import write_mesh, grid_faces, normalized, write_new


def firmament(folder):
    # The bright October disc sits at u=.60022, v=.393799 on the source
    # panorama. Its centre in this frame drives the shadow direction.
    x = np.linspace(0, 1, 257)
    y = np.linspace(.00003,.99997,129)
    u,v = np.meshgrid(x,y)
    phi,theta = u * 2*np.pi,(.5-v)*np.pi
    p = np.stack((np.cos(phi)*np.cos(theta),np.sin(phi)*np.cos(theta),np.sin(theta)),axis=-1)
    uv = np.stack((u,v),axis=-1).reshape((-1,2))
    write_mesh(folder,'Firmament',p,grid_faces(u.shape),uv,-p.reshape((-1,3)),
               ['Sky'],distance_field=False)


def png_bytes(array):
    h,w,channels=array.shape
    def chunk(tag, body):
        return struct.pack('>I',len(body))+tag+body+struct.pack('>I',zlib.crc32(tag+body))
    channel_code={3:2,4:6}[channels]
    data=b''.join(b'\0'+row.tobytes() for row in array.astype('u1'))
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,channel_code,0,0,0))
            +chunk(b'IDAT',zlib.compress(data,8))+chunk(b'IEND',b''))


def ripples(folder):
    # Build slopes from a tileable, directional power spectrum. Tangent X
    # points east, the small crosswind harmonics keep the lake from reading
    # like a single repeated set of straight lines in grazing light.
    size=1024
    noise=np.random.default_rng(71972).normal(size=(size,size))
    fy,fx=np.meshgrid(np.fft.fftfreq(size)*size,np.fft.rfftfreq(size)*size,indexing='ij')
    a=fx*.81+fy*.59
    b=fy*.81-fx*.59
    radius=np.sqrt(a*a+6.6*b*b)
    envelope=np.clip((radius-1.6)/3.1,0,1)/np.maximum(8,radius)**2.12
    envelope*=np.exp(-.0029*radius)
    spectrum=np.fft.rfft2(noise)*envelope
    dx=np.fft.irfft2(1j*fx*spectrum)
    dy=np.fft.irfft2(1j*fy*spectrum)
    amplitude=np.sqrt((dx*dx+dy*dy).mean())/.26
    slopes=normalized(np.stack((-dx,dy,np.ones_like(dx)*amplitude),axis=-1))
    normal=np.rint((slopes+1)*127.5).clip(0,255)
    print('Ripple',write_new(folder/'Ripple_Normal.png',png_bytes(normal)))


def spindrift(folder):
    # Two incomplete bands over the cirque, cut by the actual terrain. Wind
    # moves the noise field on a long cylindrical surface, not on the HUD.
    from scipy import ndimage as ndi
    rng=np.random.default_rng(591)
    rows,cols=512,2048
    back=rng.normal(size=(rows,cols))
    y=np.linspace(-1,1,rows,endpoint=False)[:,None]
    x=np.arange(cols)[None,:]*np.pi*2/cols
    def layer(radius,stretch):
        data=ndi.gaussian_filter(back,(radius,radius*stretch),mode='wrap')
        return (data-data.mean())/data.std()
    macro=layer(42,1.9)
    soft=layer(14,2.1)
    small=layer(4,1.4)
    vapor=layer(1.7,1.5)
    lift=.17*np.sin(3*x+.53)+.13*np.cos(5*x-1.6)+.072*macro
    profile=np.exp(-((y-lift)*2.31)**2)
    raw=macro*.21+soft*.15+small*.084+vapor*.028
    alpha=np.clip((profile*.68+raw-.28)*1.59,0,1)*np.clip(4.4*(1-abs(y)),0,1)
    light=np.clip(.76+raw*.16-y*.14,.55,.99)
    data=np.stack((light*.93,light*.96,light,alpha),axis=-1)
    print('Scud',write_new(folder/'Textures'/'Scud.png',png_bytes(np.rint(data*255))))
    rings=[]
    for r,level,stretch,shift in ((1460,265,176,.0),(2920,562,278,.58)):
        u,v=np.meshgrid(np.linspace(0,1,385),np.linspace(0,1,6))
        a=u*2*np.pi
        radius=r+np.sin(3*a+shift)*102
        base=level+np.sin(a*4+shift*11)*18+np.sin(a*9+shift)*9
        xyz=np.stack((radius*np.cos(a),radius*np.sin(a),base+stretch*(.5-v)),axis=-1)
        n=np.stack((-np.cos(a),-np.sin(a),np.zeros_like(u)),axis=-1)
        uv=np.stack((u*2+shift,v),axis=-1)
        rings.append((xyz.reshape((-1,3)),n.reshape((-1,3)),uv.reshape((-1,2)),grid_faces(u.shape)))
    p,n,uv,faces=(np.concatenate([rings[0][i],rings[1][i]+(len(rings[0][0]) if i==3 else 0)])
                  for i in range(4))
    write_mesh(folder/'Meshes','Spindrift',p,faces,uv,n,['Haze'],distance_field=False)


def grain(folder):
    # A pair of crossed feathered strips. Width and exposure length come
    # from the particle trace. The same surface serves rain and first snow.
    points,triangles,uv,normals,rgba=[],[],[],[],[]
    for k in range(2):
        i=len(points)
        e=.1
        for u,v in [(0,0),(-e,-e),(e,-e),(e,e),(-e,e)]:
            points.append((u,0,v) if not k else (0,u,v))
            uv.append((u/.2+.5,v/.2+.5))
            normals.append((0,-1,0) if not k else (1,0,0))
            value=1 if u==v==0 else .03
            rgba.append((value,value,value,1))
        triangles.extend((i,i+1+j,i+1+(j+1)%4) for j in range(4))
    write_mesh(folder,'Grain',points,triangles,uv,normals,['Squall'],colors=rgba,distance_field=False)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('--precipitation',action='store_true',help='Only rebuild the particle surface')
    args=parser.parse_args()
    grain(args.folder/'Meshes')
    if not args.precipitation:
        firmament(args.folder/'Meshes')
        ripples(args.folder/'Textures')
        spindrift(args.folder)

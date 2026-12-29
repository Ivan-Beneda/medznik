"""Small offline mesh writer for Unreal's editor-only import commandlet.

The transient stream contains centimetre positions and indexed wedges with
normals, UVs and optional colour at the source vertex. It is never packaged.
"""
from pathlib import Path
import hashlib
import re
import struct
import numpy as np


def write_new(path: Path, payload):
    path.parent.mkdir(parents=True,exist_ok=True)
    digest = hashlib.sha256(payload).hexdigest()
    if not path.exists():
        with path.open('xb') as f:
            f.write(payload)
    if path.stat().st_size != len(payload) or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f'Verify the existing file before replacing {path.name}.')
    return digest


def write_mesh(folder, name, xyz, triangles, uv, normals, labels, material_ids=0, colors=None,
               nanite=False, distance_field=True, authored_winding=False):
    """World coordinates are X, Y, Z in metres. Convert winding only once."""
    positions = np.asarray(xyz,dtype=np.float32).reshape((-1,3))
    faces = np.asarray(triangles,dtype=np.int32).reshape((-1,3))
    duplicates = np.asarray(uv,dtype=np.float32)
    smooth = np.asarray(normals,dtype=np.float32)
    nv, nt = len(positions), len(faces)
    if not 3 <= nv <= 2_000_000 or not 1 <= nt <= 1_000_000:
        raise ValueError('Mesh size')
    if not len(labels) or len(labels)>48 or any(not re.fullmatch('[a-zA-Z0-9_]{1,31}',s) for s in labels):
        raise ValueError('Material slots')
    if np.min(faces)<0 or np.max(faces)>=nv:
        raise ValueError('Triangle index')
    if not all(np.isfinite(a).all() for a in (positions,duplicates,smooth)):
        raise ValueError('Invalid geometry')
    # Blender and the numerical terrain use conventional outward normals.
    # UE front-face winding is the reverse in the coordinates we export.
    order = [0,1,2] if authored_winding else [0,2,1]
    packet = np.empty(nt,dtype=[('slot','<u4'),('corners','<u4',(3,)),
                                ('normal','<f4',(3,3)),('uv','<f4',(3,2))])
    packet['slot'] = material_ids
    if np.max(packet['slot']) >= len(labels):
        raise ValueError('Invalid material slot')
    packet['corners'] = faces[:,order]
    packet['normal'] = (smooth[packet['corners']] if smooth.ndim==2 else smooth[:,order])
    packet['uv'] = (duplicates[packet['corners']] if duplicates.ndim==2 else duplicates[:,order])
    assert packet.dtype.itemsize == 76
    flags = int(nanite) | (int(not distance_field)<<1) | (int(colors is not None)<<2)
    chunks = [struct.pack('<5I',0x31474250,nv,nt,len(labels),flags)]
    chunks.extend(s.encode('ascii').ljust(32,b'\0') for s in labels)
    chunks.append((positions*100).astype('<f4').tobytes())
    if colors is not None:
        colors = np.asarray(colors).reshape((nv,4))
        chunks.append(np.rint(np.clip(colors,0,1)*255).astype('u1').tobytes())
    chunks.append(packet.tobytes())
    data = b''.join(chunks)
    digest = write_new(Path(folder)/(name+'.mesh'),data)
    print(f'{name:20s} {nv:8d} vertices {nt:8d} triangles {digest[:14]}',flush=True)
    return digest


def normalized(v):
    return v / np.maximum(1e-10,np.linalg.norm(v,axis=-1,keepdims=True))


def grid_faces(shape, mask=None):
    rows,cols = shape
    q = np.arange(rows*cols).reshape((rows,cols))[:-1,:-1]
    if mask is not None:
        q = q[mask]
    q = q.reshape((-1,))
    return np.concatenate([np.stack((q,q+1,q+cols+1),axis=1),
                           np.stack((q,q+cols+1,q+cols),axis=1)])


def sheet(folder,name,kind,x,y,z,normals,rgba,coords,accept=None,nanite=True,distance=True):
    faces = grid_faces(z.shape,accept)
    pos = np.stack((x,y,z),axis=-1).reshape((-1,3))
    norm = normals.reshape((-1,3))
    rgba = rgba.reshape((-1,4))
    uv = coords.reshape((-1,2))
    if accept is not None:
        used,index = np.unique(faces.ravel(),return_inverse=True)
        pos,norm,rgba,uv=pos[used],norm[used],rgba[used],uv[used]
        faces=index.reshape((-1,3))
    return write_mesh(folder,name,pos,faces,uv,norm,[kind],colors=rgba,
                      nanite=nanite,distance_field=distance)

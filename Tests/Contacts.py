"""Check the real transformed vertices of generated stone meshes against the field."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
import struct
import numpy as np


def interpolate(grid,x,y,spacing):
    center=len(grid)//2
    a,b=np.clip(x/spacing+center,0,len(grid)-1.001),np.clip(y/spacing+center,0,len(grid)-1.001)
    i,j=a.astype(np.int32),b.astype(np.int32)
    u,v=a-i,b-j
    return (grid[j,i]*(1-np.maximum(u,v))+grid[j+1,i+1]*np.minimum(u,v)
            +grid[j,i+1]*np.maximum(0,u-v)+grid[j+1,i]*np.maximum(0,v-u))


def transform(parts,xyz):
    a=parts[:,3:6].T*np.pi/180.
    cy,cp,cr=np.cos(a)
    sy,sp,sr=np.sin(a)
    x=parts[:,6,None]*xyz[:,0]
    y=parts[:,7,None]*xyz[:,1]
    z=parts[:,8,None]*xyz[:,2]
    # UE FRotator matrix, including its roll convention.
    return (parts[:,0,None]+(cp*cy)[:,None]*x+(sr*sp*cy-cr*sy)[:,None]*y-(cr*sp*cy+sr*sy)[:,None]*z,
            parts[:,1,None]+(cp*sy)[:,None]*x+(sr*sp*sy+cr*cy)[:,None]*y+(cy*sr-cr*sp*sy)[:,None]*z,
            parts[:,2,None]+sp[:,None]*x-(sr*cp)[:,None]*y+(cr*cp)[:,None]*z)


def run(data,folder,table):
    ground=np.fromfile(data/'Height.raw',dtype='<i2').reshape((1025,1025))*.01
    outer=np.fromfile(data/'Shoulder.raw',dtype='<i2').reshape((721,721))*.1
    rocks=defaultdict(list)
    with table.open() as f:
        for name,*fields in csv.reader(f):
            rocks[name].append(tuple(map(float,fields)))
    total,fail=0,0
    if len(rocks)!=11: raise ValueError('Missing species in contact report')
    for name,instances in rocks.items():
        raw=(folder/(name+'.mesh')).read_bytes()
        magic,nv,nt,ns,flags=struct.unpack_from('<5I',raw)
        if magic!=0x31474250 or ns!=1: raise ValueError('Unexpected mesh header')
        points=np.frombuffer(raw,dtype='<f4',count=nv*3,offset=20+ns*32).reshape((-1,3))*.01
        parts=np.asarray(instances)
        below=[]
        gaps=[]
        for start in range(0,len(parts),70):
            group=parts[start:start+70]
            x,y,z=transform(group,points)
            terrain=interpolate(ground,x,y,.5)
            outside=(abs(x)>256)|(abs(y)>256)
            if np.any(outside):
                terrain[outside]=interpolate(outer,x[outside],y[outside],2.)
            diff=z-terrain
            below.extend((diff<0).mean(axis=1))
            gaps.extend(np.min(diff,axis=1))
        count=int(np.sum(np.asarray(gaps)>.001))
        total+=len(parts)
        fail+=count
        print(name,len(parts),'smallest embedded fraction %.3f'%min(below),
              'highest foot relative to field %.3f m'%max(gaps),'floating',count)
        if count:
            print(parts[np.argmax(gaps),:3])
    print('Analysed',total,'placements, floating',fail)
    if fail: raise SystemExit(1)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('field',type=Path)
    args.add_argument('meshes',type=Path)
    args.add_argument('report',type=Path)
    options=args.parse_args()
    run(options.field,options.meshes,options.report)

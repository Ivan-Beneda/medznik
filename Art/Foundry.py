"""Physical mesh drafting for the Medznik field kit. Run in Blender background mode.

Metres, X east, Y south, Z up. A part can have multiple surface slots. Bevels
are measured in metres and the same UV density follows a rail around bends.
Blender supplies sharp-edge splitting, stable loop triangulation and normals.
"""
from pathlib import Path
import math
from math import cos, sin, tau, pi, sqrt, radians
import random
import sys
import bpy
import bmesh
from mathutils import Vector, Matrix, Euler, Quaternion
import numpy as np
from MeshKit import write_mesh

X,Y,Z = Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1))
ZERO = Vector((0,0,0))
WHITE = (1,1,1,1)


def workshop():
    """Only save explicit products. No edits to any open Blender document."""
    if not bpy.app.background or bpy.data.filepath:
        raise RuntimeError('Use blender --background --factory-startup --disable-autoexec')
    args = sys.argv[sys.argv.index('--')+1:]
    return Path(args[0]),args[1:]


def basis(direction, up=Z, twist=0.):
    axis = Vector(direction).normalized()
    if axis.length_squared < .5:
        raise ValueError('Zero length')
    guide = Vector(up).normalized()
    if abs(axis.dot(guide)) > .999:
        guide = Y if abs(axis.dot(Y))<.96 else X
    side = guide.cross(axis).normalized()
    if twist:
        side = Quaternion(axis,twist) @ side
    return axis,side,axis.cross(side).normalized()


def frame(rotation):
    if rotation is None:
        return X,Y,Z
    if isinstance(rotation,(Euler,Matrix,Quaternion)):
        transform = rotation
    else:
        transform = Euler(rotation).to_matrix()
    return transform @ X, transform @ Y, transform @ Z


def lerp(a,b,t):
    return a+(b-a)*t


def rectangle(a,b,corner):
    r = min(corner,a*.83,b*.83)
    if r<.000001:
        return [(a,-b),(a,b),(-a,b),(-a,-b)]
    return [(a,-b+r),(a,b-r),(a-r,b),(-a+r,b),(-a,b-r),(-a,-b+r),(-a+r,-b),(a-r,-b)]


class Part:
    def __init__(self,name,seed=1978):
        self.name=name
        self.rng=random.Random(seed)
        self.vertices=[]
        self.faces=[]
        self.uv=[]
        self.color=[]
        self.slots=[]
        self.groups=[]
        self.smooth=[]

    def v(self,point,rgba=WHITE):
        self.vertices.append(tuple(point))
        self.color.append(rgba)
        return len(self.vertices)-1

    def face(self,ids,uv,dye,smooth=False):
        if len(ids)<3 or len(ids)!=len(uv):
            raise ValueError('Mismatched polygon')
        if dye not in self.slots:
            self.slots.append(dye)
        self.faces.append(tuple(ids))
        self.groups.append(self.slots.index(dye))
        self.smooth.append(bool(smooth))
        self.uv.extend(uv)

    def panel(self,pa,pb,pc,pd,dye,uv=((0,1),(1,1),(1,0),(0,0)),rgba=None):
        pts=[pa,pb,pc,pd]
        if rgba is None:
            rgba=[WHITE]*4
        self.face([self.v(p,c) for p,c in zip(pts,rgba)],uv,dye)

    def solid(self,a,b,width,height,dye,edge=0.,up=Z,roll=0.,phase=None,scale=1.,end=None):
        """Straight prism, optionally with 45-degree arrises and end grain."""
        a,b = Vector(a),Vector(b)
        axis,u,v = basis(b-a,up,roll)
        length=(b-a).length
        inset=min(edge,width*.18,height*.18,length*.2)
        profile=rectangle(width*.5,height*.5,inset)
        n=len(profile)
        start=phase if phase is not None else (self.rng.random(),self.rng.random())
        points=[]
        if inset>.000001:
            sample=[(0,-inset*.62),(inset,0),(length-inset,0),(length,-inset*.62)]
        else:
            sample=[(0,0),(length,0)]
        for t,trim in sample:
            radii=(1+trim*2/width,1+trim*2/height)
            points.append([self.v(a+axis*t+u*(s*radii[0])+v*(q*radii[1])) for s,q in profile])
        def uv(l,p):
            return start[0]+l*scale,start[1]+p*scale
        for k in range(len(points)-1):
            t0,t1=sample[k][0],sample[k+1][0]
            prev,nxt=points[k],points[k+1]
            p=0
            for i in range(n):
                j=(i+1)%n
                q=p+math.dist(profile[i],profile[j])
                self.face((prev[i],prev[j],nxt[j],nxt[i]),
                          [uv(t0,p),uv(t0,q),uv(t1,q),uv(t1,p)],dye)
                p=q
        faceuv=[uv(s,q) for s,q in profile]
        self.face(points[0][::-1],faceuv[::-1],end or dye)
        self.face(points[-1],faceuv,end or dye)

    def box(self,center,size,dye,edge=0.,rotate=None,**kw):
        axis,_,up=frame(rotate)
        x,y,z=size
        c=Vector(center)
        self.solid(c-axis*x*.5,c+axis*x*.5,y,z,dye,edge,up,**kw)

    def lathe(self,base,direction,profile,dye,n=24,caps=True,scale=1.,smooth=True,
              roll=0.,phase=None,up=Z):
        """Turn a radial profile. Each row is axial distance, radius, optional
        material for the wall heading toward the next row."""
        c=Vector(base)
        axis,u,v=basis(direction,up,roll)
        trig=[(cos(tau*i/n),sin(tau*i/n)) for i in range(n)]
        rings=[]
        if phase is None:
            phase=(self.rng.random(),self.rng.random())
        length=0.
        for k,row in enumerate(profile):
            t,r=row[:2]
            if r<=0:
                raise ValueError('Positive radii required')
            rings.append([self.v(c+axis*t+u*(a*r)+v*(b*r)) for a,b in trig])
            if not k: continue
            prev=profile[k-1]
            run=length+math.dist((t,r),prev[:2])
            mat=prev[2] if len(prev)>2 else dye
            circumference=tau*(r+prev[1])*.5*scale
            for i in range(n):
                j=(i+1)%n
                ui,uj=phase[0]+i*circumference/n,phase[0]+(i+1)*circumference/n
                bottom,top=phase[1]+length*scale,phase[1]+run*scale
                self.face((rings[k-1][i],rings[k-1][j],rings[k][j],rings[k][i]),
                          [(ui,bottom),(uj,bottom),(uj,top),(ui,top)],mat,smooth)
            length=run
        if caps:
            for k,reverse in [(0,True),(-1,False)]:
                r=profile[k][1]
                uv=[(phase[0]+a*r*scale,phase[1]+b*r*scale) for a,b in trig]
                self.face(rings[k][::-1] if reverse else rings[k],uv[::-1] if reverse else uv,dye,False)

    def pin(self,a,b,r,dye,n=16,rb=None,edge=0.,caps=True,smooth=True,**kw):
        a,b=Vector(a),Vector(b)
        span=(b-a).length
        if span<.00001:
            raise ValueError('Short rod')
        rb=r if rb is None else rb
        bevel=min(r*.7,rb*.7,edge,span*.21)
        profile=([(0,r-bevel),(bevel,r),(span-bevel,rb),(span,rb-bevel)]
                 if bevel>1e-6 else [(0,r),(span,rb)])
        self.lathe(a,b-a,profile,dye,n,caps,smooth=smooth,**kw)

    def collar(self,c,axis,inner,outer,width,dye,n=36,edge=0.):
        h=width/2
        e=min(edge,(outer-inner)*.35,h*.55)
        if e>1e-6:
            profile=[(-h,outer-e),(-h+e,outer),(h-e,outer),(h,outer-e),
                     (h,inner+e),(h-e,inner),(-h+e,inner),(-h,inner+e),(-h,outer-e)]
        else:
            profile=[(-h,outer),(h,outer),(h,inner),(-h,inner),(-h,outer)]
        self.lathe(c,axis,profile,dye,n,False)

    def torus(self,c,axis,r,thick,dye,n=32,steps=8):
        profile=[(thick*sin(tau*i/steps),r+thick*cos(tau*i/steps)) for i in range(steps+1)]
        self.lathe(c,axis,profile,dye,n,False)

    def oval(self,c,radii,dye,n=16,rings=9,rotate=None,scale=1.):
        cx=Vector(c)
        u,v,w=frame(rotate)
        u,v,w=u*radii[0],v*radii[1],w*radii[2]
        layers=[]
        for j in range(1,rings):
            pitch=pi*(j/rings-.5)
            row=[]
            for i in range(n):
                a=tau*i/n
                p=cx+(u*cos(a)+v*sin(a))*cos(pitch)+w*sin(pitch)
                row.append(self.v(p))
            layers.append(row)
        bottom,top=self.v(cx-w),self.v(cx+w)
        width=tau*.5*(radii[0]+radii[1])*scale
        height=pi*radii[2]*scale
        def uv(i,j): return i/n*width,j/rings*height
        for i in range(n):
            k=(i+1)%n
            self.face((bottom,layers[0][k],layers[0][i]),[uv(i+.5,0),uv(i+1,1),uv(i,1)],dye,True)
            for j in range(1,rings-1):
                self.face((layers[j-1][i],layers[j-1][k],layers[j][k],layers[j][i]),
                          [uv(i,j),uv(i+1,j),uv(i+1,j+1),uv(i,j+1)],dye,True)
            self.face((layers[-1][i],layers[-1][k],top),[uv(i,rings-1),uv(i+1,rings-1),uv(i+.5,rings)],dye,True)

    def sweep(self,points,radii,dye,n=8,caps=True,up=Z,scale=1.):
        """A narrow pipe, hose or cable with parallel-transported cross sections."""
        p=list(map(Vector,points))
        if not isinstance(radii,(list,tuple,np.ndarray)):
            radii=[radii]*len(p)
        rings=[]
        run=0.
        guide=Vector(up)
        for k,pt in enumerate(p):
            tangent=(p[min(k+1,len(p)-1)]-p[max(0,k-1)]).normalized()
            axis,u,v=basis(tangent,guide)
            guide=v
            row=[]
            for i in range(n):
                a=tau*i/n
                row.append(self.v(pt+radii[k]*(u*cos(a)+v*sin(a))))
            rings.append(row)
            if k:
                nxt=run+(p[k]-p[k-1]).length*scale
                w=tau*radii[k]*scale/n
                for i in range(n):
                    j=(i+1)%n
                    self.face((rings[k-1][i],rings[k-1][j],row[j],row[i]),
                              [(i*w,run),((i+1)*w,run),((i+1)*w,nxt),(i*w,nxt)],dye,True)
                run=nxt
        if caps:
            for k in (0,-1):
                uv=[(radii[k]*cos(tau*i/n)*scale,radii[k]*sin(tau*i/n)*scale) for i in range(n)]
                self.face(rings[k][::-1] if k==0 else rings[k],uv[::-1] if k==0 else uv,dye)

    def finish(self,folder,nanite=True,distance=True,angle=46):
        if not self.faces:
            raise ValueError('Empty mesh')
        # Construct only this part. We never enumerate a pre-existing scene.
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.vertices,[],self.faces)
        mesh.update(calc_edges=True)
        for name in self.slots:
            mat=bpy.data.materials.get(name) or bpy.data.materials.new(name)
            mesh.materials.append(mat)
        mesh.polygons.foreach_set('material_index',np.asarray(self.groups,dtype=np.int32))
        mesh.polygons.foreach_set('use_smooth',np.asarray(self.smooth,dtype='?'))
        layer=mesh.uv_layers.new(name='Surface')
        layer.uv.foreach_set('vector',np.asarray(self.uv,dtype=np.float32).reshape(-1))
        if mesh.validate(verbose=False,clean_customdata=False):
            raise ValueError('Blender repaired mesh '+self.name)
        mesh.set_sharp_from_angle(angle=radians(angle))
        mesh.update()
        mesh.calc_loop_triangles()
        obj=bpy.data.objects.new(self.name,mesh)
        bpy.context.scene.collection.objects.link(obj)
        def values(data,key,dtype,stride):
            a=np.empty(len(data)*stride,dtype=dtype)
            data.foreach_get(key,a)
            return a.reshape(-1,stride)
        points=values(mesh.vertices,'co',np.float32,3)
        tris=values(mesh.loop_triangles,'vertices',np.int32,3)
        corners=values(mesh.loop_triangles,'loops',np.int32,3)
        normals=values(mesh.corner_normals,'vector',np.float32,3)[corners]
        coords=values(layer.uv,'vector',np.float32,2)[corners]
        slots=values(mesh.loop_triangles,'material_index',np.int32,1).ravel()
        colors=None if all(c==WHITE for c in self.color) else np.asarray(self.color,dtype=float)
        # Discard zero-area wedges instead of passing invalid tangent bases
        # through to the editor. Count and bound removals for the artist.
        a,b,c=points[tris[:,0]],points[tris[:,1]],points[tris[:,2]]
        valid=np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-10
        missing=valid.size-int(valid.sum())
        if missing:
            print(self.name,'zero-area triangles',missing)
            if missing>max(4,len(tris)//1000):
                raise ValueError('Degenerate profile')
        return write_mesh(folder,self.name,points,tris[valid],coords[valid],normals[valid],
                          self.slots,slots[valid],colors,nanite=nanite,distance_field=distance)

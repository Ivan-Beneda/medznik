"""Granite, fractured blocks and scree, made in Blender with repeatable joints."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import Part, workshop, np, bmesh, Vector
from MeshKit import normalized


def noise3(p, freq, seed):
    field = np.random.default_rng(seed).uniform(-1,1,(47,47,47))
    f = p * np.asarray(freq)
    base = np.floor(f).astype(np.int32)
    d = f - base
    d = d*d*(3-2*d)
    result = np.zeros(len(f))
    for corner in range(8):
        shift = np.array([(corner>>i)&1 for i in range(3)])
        weight = np.prod(np.where(shift,d,1-d),axis=1)
        result += weight * field[tuple(((base+shift)%47).T)]
    return result


def joint(p, n, shift, fray):
    x = p @ normalized(np.array(n,dtype=float)) + shift + fray*.055
    return np.exp(-np.power(np.abs(x)*27,1.35))


def boulder(folder, name, seed, size, steps, cliff=False):
    rock=Part(name,seed)
    rng=np.random.default_rng(seed)
    # Start with a closed manifold and retain its adjacency at all UV seams.
    bm=bmesh.new()
    bmesh.ops.create_icosphere(bm,subdivisions=steps,radius=1)
    bm.verts.ensure_lookup_table()
    bm.verts.index_update()
    p=normalized(np.array([tuple(v.co) for v in bm.verts]))
    triangles=np.array([tuple(v.index for v in face.verts) for face in bm.faces])
    bm.free()

    normals=np.concatenate((np.eye(3),-np.eye(3),normalized(rng.normal(size=(10,3)))))
    normals=normalized(normals+rng.normal(0,.14,normals.shape))
    distances=rng.uniform(.72,1.15,len(normals))
    # A softened intersection of half-spaces. Stone breaks on preferred
    # directions instead of looking like a uniformly crumpled sphere.
    power=21 if cliff else 12
    planes=(p @ normals.T)/distances
    radius=np.power(np.sum(np.maximum(planes,0)**power,axis=1),-1/power)
    p*=radius[:,None]
    coarse=noise3(p,(1.9,1.6,2.1),seed+11)
    strata=noise3(p,(4.1,3.8,14),seed+21)
    chips=noise3(p,12,seed+22)
    fault=noise3(p,(3,3,7),seed+12)
    bite=joint(p,[.94,.09,-.29],.17,fault)*.54
    bite+=joint(p,[-.27,.28,1],-.32,coarse)*.62
    bite+=joint(p,[.42,1,.04],.56,fault)*.71
    variation=coarse*.13+strata*(.042 if cliff else .021)+chips*.032
    p*= (1+variation-bite*(.15 if cliff else .097))[:,None]
    p[:,0]+=p[:,2]*rng.uniform(-.31,.28)+.065*coarse
    p[:,1]+=p[:,2]*rng.uniform(-.23,.26)
    p[:,2]+=.088*strata+.038*coarse if cliff else .045*coarse
    shadow=np.clip(.76+coarse*.16+chips*.19-bite*.57+strata*.12,.16,1)
    deposits=np.clip(.04+np.maximum(0,p[:,2]+.16)*.44+(.55*fault+.53*coarse+.25*chips),0,1)
    lichen=np.clip((.55*strata+.63*fault+chips-.43)*.84,0,1)
    wear=np.clip(.14+.72*np.maximum(0,p[:,2]-.26)+chips*.17,0,1)
    p*=np.asarray(size)*.5
    p[:,2]+=size[2]*(.157 if cliff else .194)
    for i,point in enumerate(p):
        rock.v(point,(deposits[i],lichen[i],wear[i],shadow[i]))

    q=p[triangles]
    normal=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
    # Dominant-axis UVs with a small shear, in real surface metres.
    major=np.argmax(abs(normal),axis=1)
    for k,index in enumerate(triangles):
        dim=major[k]
        i,j=(dim+1)%3,(dim+2)%3
        if dim==1: i,j=0,2
        a=q[k,:,i]+q[k,:,dim]*.113
        b=q[k,:,j]+q[k,:,dim]*.085
        rock.face(index,list(zip(a,b)),'Fissure' if cliff else 'Boulder',True)
    return rock.finish(folder,nanite=steps>=4,distance=steps>=4,angle=58 if cliff else 67)


if __name__=='__main__':
    folder,selected=workshop()
    pieces=[
        ('Talon',701,(1.52,1.12,1.37),5,False),
        ('Knuckle',702,(1.18,.87,.61),5,False),
        ('Chisel',718,(2.14,1.62,1.58),5,False),
        ('Plate',710,(2.54,1.30,.64),5,False),
        ('Bastion',752,(5.66,3.82,5.25),6,True),
        ('Rampart',753,(12.48,7.26,14.61),6,True),
        ('Needle',777,(5.72,5.13,13.43),6,True),
        ('Curtain',824,(19.9,11.8,23.9),6,True),
        ('Shingle',730,(.24,.17,.13),3,False),
        ('Scree',746,(.42,.25,.29),3,False),
        ('Cobble',751,(.12,.08,.096),3,False),
    ]
    for spec in pieces:
        if not selected or spec[0] in selected:
            boulder(folder,*spec)

"""Three mountain conifer habits and grazing meadow. Run in Blender 5.3."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import Part, workshop, np, X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians


def bearing(a):
    return X*cos(a)+Y*sin(a)


def spray(m,start,tip,wing,kind,width,light,wind=.55,bow=.02,roll=0.,fold=.11,cheap=False):
    """Fold a branch photograph substitute around the growing stem.

    Vertex data: warmth, gust phase, deflection, local occlusion. All cutouts
    come from the original vector sprays drawn by BranchCards.cjs.
    """
    direction=(tip-start).normalized()
    side=(wing-direction*direction.dot(wing)).normalized()
    if side.length<.5:
        _,side,_=basis(direction)
    if roll: side=Quaternion(direction,roll)@side
    axis=direction.cross(side).normalized()
    q=m.rng.randrange(4)
    warm=m.rng.uniform(.09,.92)
    phase=m.rng.uniform(.10,.99)
    base_u=.5*(q%2)
    base_v=.5*(q//2)
    rows=[0,1] if cheap else [0,.48,1]
    cols=[-1,1] if cheap else [-1,0,1]
    grid=[]
    uv=[]
    for t in rows:
        center=start+(tip-start)*t+Z*(4*t*(1-t)*bow)
        ids=[]
        row=[]
        for s in cols:
            p=center+side*(s*width*.5)-axis*(abs(s)*fold*width)
            shade=np.clip(light*(.67+.34*t+abs(s)*.043),.19,1)
            ids.append(m.v(p,(warm,phase,wind*(.19+.81*t*t),shade)))
            row.append((base_u+.25+s*.2465,base_v+.4965-t*.493))
        grid.append(ids)
        uv.append(row)
    for k in range(len(rows)-1):
        for i in range(len(cols)-1):
            ids=(grid[k][i],grid[k][i+1],grid[k+1][i+1],grid[k+1][i])
            st=[uv[k][i],uv[k][i+1],uv[k+1][i+1],uv[k+1][i]]
            m.face(ids,st,kind,True)


def trunk(m,height,radius,lean,bend,near):
    rings=[]
    sections=11 if near else 6
    level=[-.032,0,.034,.09,.16,.28,.4,.52,.65,.76,.85,.93,.975,1]
    if not near: level=[-.03,.09,.41,.72,1]
    def at(t):
        return lean*(t*t*height)+bend*(sin(4.6*t)*t*height)+Z*(height*t)
    ridges=[m.rng.uniform(.87,1.14) for _ in range(sections)]
    for k,t in enumerate(level):
        size=radius*((max(.004,1-t))**.81+max(0,.068-t)*5.51)
        center=at(t)
        rings.append([m.v(center+bearing(tau*i/sections+.062*k)*size*ridges[i]) for i in range(sections)])
        if k:
            for i in range(sections):
                j=(i+1)%sections
                a,b=level[k-1]*height,t*height
                w=radius*tau/sections
                m.face((rings[k-1][i],rings[k-1][j],rings[k][j],rings[k][i]),
                       [(a,w*i),(a,w*(i+1)),(b,w*(i+1)),(b,w*i)],'Bark',True)
    if near:
        for i in range(7):
            a=2.38*i+.11
            start=at(.054)
            knee=bearing(a)*radius*1.65+Z*.057
            root=bearing(a+.19)*radius*3.1-Z*.16
            m.sweep([start,knee,root],[radius*.37,radius*.46,radius*.14],'Bark',6,False)
        for i in range(17):
            t=m.rng.uniform(.065,.34)
            dx=bearing(i*2.424)*m.rng.uniform(.29,1.18)
            lift=Z*m.rng.uniform(-.27,.13)
            start=at(t)
            end=start+dx+lift
            m.pin(start,end,.029,'OldTwig',6,rb=.009)
            if i%2==0:
                m.pin(start+dx*.61,end+Z*.19,.013,'OldTwig',5,rb=.003)
    return at


def tree(folder,name,seed,larch,near,height):
    m=Part(name,seed)
    rng=m.rng
    kind='LarchLeaf' if larch else 'SpruceLeaf'
    lean=bearing(rng.random()*tau)*rng.uniform(.012,.091)
    bend=bearing(rng.random()*tau)*rng.uniform(.009,.027)
    origin=trunk(m,height,height*(.016 if larch else .019),lean,bend,near)
    lifts=(.31 if larch else .156)+rng.uniform(-.08,.04)
    levels=(24 if larch else 25) if near else 14
    whorl=rng.random()*tau
    for level in range(levels):
        v=level/levels
        whorl+=rng.uniform(1.13,2.38)
        count=rng.randint(3,5) if larch else rng.randint(4,6)
        for arm in range(count):
            if larch and rng.random()<.13: continue
            t=lifts+(1-lifts)*(v+rng.uniform(-.43,.34)/levels)
            origin_pt=origin(t)
            angle=whorl+arm*tau/count+rng.uniform(-.29,.29)
            outward=bearing(angle)
            side=bearing(angle+pi/2)
            canopy=(1-v)**.68
            if larch:
                canopy*=.82+.27*sin(v*4.4)
            reach=(height*.19*canopy+.18)*rng.uniform(.71,1.36)
            def branch(s):
                swing=.085*sin(4*s+v)*s
                lift=(.24*v-.19 if not larch else .34*v-.17)+.18*s*s
                return origin_pt+reach*(outward*s+side*swing+Z*(lift*s-.11*sin(s*pi)))
            at_end=branch(1.)
            light=rng.uniform(.66,1.07)*(.74+.29*v)
            if near:
                radius=height*.00295*(1-v*.65)
                m.sweep([origin_pt,branch(.44),branch(.83)],[radius,radius*.6,radius*.17],
                        'OldTwig',5,False)
                fork_count=4 if larch else 5
                for j in range(fork_count):
                    sign=1 if (j+arm)%2 else -1
                    s=.17+.66*(j+rng.random()*.72)/fork_count
                    base=branch(s)
                    side_length=reach*rng.uniform(.135,.27)
                    tip=(branch(min(1.13,s+.35))+side*sign*side_length+
                         Z*rng.uniform(-.28,.13)*reach*(1 if larch else 1.53))
                    width=reach*rng.uniform(.32,.54)
                    roll=sign*rng.uniform(-.47,.73)+rng.uniform(-.22,.39)
                    spray(m,base,tip,side,kind,width,light,rng.uniform(.55,.93),
                          bow=reach*rng.uniform(-.046,.03),roll=roll,fold=.16)
                spray(m,branch(.57),at_end+outward*reach*.124+Z*.10,side,kind,
                      reach*.48,light*1.14,.91,.053,roll=rng.uniform(-.57,.57))
                if not larch and level%3==0:
                    spray(m,branch(.3),branch(.79)-Z*reach*.26,outward,kind,reach*.52,
                          light*.84,.65,.024,roll=.41)
            else:
                start=origin_pt
                for turn in [-.63,.66]:
                    tip=at_end+side*turn*reach*.27+Z*(.035*reach)
                    spray(m,start,tip,side,kind,reach*.78,light,.61,roll=turn,fold=0.,cheap=True)
    for j in range(9):
        a=j*2.44
        spray(m,origin(.93),origin(1.02)+bearing(a)*.23,bearing(a+1.57),kind,
              .42,.97,.95,roll=.46,cheap=not near)
    m.finish(folder,nanite=False,distance=False,angle=56)


def dwarf(folder,name,seed,radius,dense):
    m=Part(name,seed)
    rng=m.rng
    for i in range(19 if dense else 12):
        direction=i*2.371+rng.uniform(-.21,.21)
        out=bearing(direction)
        side=Z.cross(out)
        s=radius*(.21+.79*(i%7)/6)*rng.uniform(.83,1.12)
        h=radius*rng.uniform(.46,.79)*(1-.24*s/radius)
        base=out*.14-Z*.19
        elbow=out*s*.37+Z*.018
        shoulder=out*s*.74+side*rng.uniform(-.18,.18)+Z*h*.62
        tip=out*s+Z*h
        m.sweep([base,elbow,shoulder,tip],[.047,.034,.021,.009],'Bark',5,False)
        n=6 if dense else 4
        for k in range(n):
            t=rng.uniform(.12,.97)
            start=elbow.lerp(shoulder,t)
            end=(shoulder.lerp(tip,t)+out*rng.uniform(.02,.24)
                 +side*rng.uniform(-.31,.31)+Z*rng.uniform(.09,.41))
            spray(m,start,end,side,'DwarfLeaf',radius*rng.uniform(.287,.51),
                  rng.uniform(.73,1.07),.51,.019,roll=rng.uniform(-1.3,1.3),cheap=not dense)
        for k in range(2):
            spray(m,shoulder,tip+Z*.27,side,'DwarfLeaf',radius*.36,1.08,.51,
                  roll=.73 if k else -.60,cheap=not dense)
    m.finish(folder,nanite=False,distance=False)


def meadow(folder,name,seed):
    m=Part(name,seed)
    rng=m.rng
    for i in range(8):
        angle=i*2.37
        outward=bearing(angle)
        side=Z.cross(outward)
        base=outward*rng.uniform(.018,.19)-Z*.064
        tip=base+Z*rng.uniform(.22,.51)+outward*rng.uniform(.013,.18)
        spray(m,base,tip,side,'SedgeLeaf',rng.uniform(.26,.39),rng.uniform(.81,1.1),
              .73,.015,roll=rng.uniform(-.24,.24),cheap=True)
    m.finish(folder,nanite=False,distance=False)


if __name__=='__main__':
    folder,selected=workshop()
    for name,args in {
        'LarchA':(113,True,True,12.85),'LarchB':(921,True,True,8.74),
        'SpruceA':(712,False,True,10.62),'SpruceB':(634,False,True,7.58),
        'LarchSlope':(463,True,False,10.6),'SpruceSlope':(514,False,False,9.87)
    }.items():
        if not selected or name in selected: tree(folder,name,*args)
    for name,args in {'MugoA':(136,1.27,True),'MugoB':(824,.78,True),'MugoSlope':(126,1.24,False)}.items():
        if not selected or name in selected: dwarf(folder,name,*args)
    if not selected or 'Sedge' in selected: meadow(folder,'Sedge',642)

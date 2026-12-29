"""Physical evidence in the doorway and at the moved survey stake."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import screw,flitch,upright,plate,disk,rivet,bulb,crate,pinwheel,print_face


def tread(m,p,angle,style):
    v=pinwheel(radians(angle))
    print_face(m,p,Z.cross(v),v,.189,.378,style)


def scatter(m,p,count,spread,dust=False):
    for i in range(count):
        u=pinwheel(m.rng.random()*tau)
        s=m.rng.random()**.79*spread
        r=m.rng.uniform(.0018,.0081)
        n=p+u*s+Z*r*.2
        if dust or i%3==0:
            m.oval(n,(r,r*.75,r*.577),m.rng.choice(['Tar','Iron','Chink','Creosote']),5,4)
        else:
            d=pinwheel(m.rng.random()*tau)
            m.solid(n,n+d*(r*3.71),r*.23,.0012,m.rng.choice(['Hewn','AgedPine','OldPlank']))


def witness(folder):
    m=Part('Corridor')
    print_face(m,Vector((0,.079,.0016)),X,-Y,10.521,7.636,'Scuff')
    for x,y,z,a,d in [
        (6.71,.091,.005,184,'MudHint'),(6.042,-.13,.004,194,'MudSole'),
        (5.551,.077,.006,178,'MudHeel'),(4.892,-.121,.019,183,'MudSole'),
        (4.38,.096,.018,188,'MudHint'),(3.683,-.179,.019,204,'MudSole'),
        (3.034,-.121,.005,219,'MudSole'),(2.66,-.533,.006,227,'MudHeel'),
        (2.275,-.977,.005,257,'MudSole'),(2.493,-1.543,.005,281,'MudHint'),
        (2.39,-2.047,.005,264,'MudSole'),(2.744,-2.122,.005,273,'MudHint')]:
        tread(m,Vector((x,y,z)),a,d)
    m.finish(folder,False,False)
    m=Part('OutsideHeel')
    for x,y,a,d in [(-.583,-.22,17,'MudSole'),(-.623,.094,8,'MudHeel'),(-1.248,.323,19,'MudHint')]:
        tread(m,Vector((x,y,.013)),a,d)
    m.finish(folder,False,False)
    m=Part('Plaster')
    for x,y in [(-.627,.196),(-.398,.153),(-.296,-.152),(-.591,.341)]:
        scatter(m,Vector((x,y,.009)),31,.103)
    for i in range(13):
        p=pinwheel(i*tau/13)
        m.oval(p*m.rng.uniform(.264,.41)+Z*.008,
               (.051,.039,.037),m.rng.choice(['Granite','Slab','GreyRock']),9,5,
               rotate=(m.rng.random(),.11,i*.659))
    m.finish(folder,False,False)


def jacket(m,p):
    # A heavy canvas smock, cut in overlapping panels. The belt is missing.
    rings=[(.002,.295,.084),(.082,.303,.096),(.236,.247,.097),
           (.431,.238,.091),(.625,.263,.083),(.738,.309,.074),
           (.809,.221,.042),(.882,.096,.029),(.906,.061,.021)]
    loops=[]
    for j,(z,w,d) in enumerate(rings):
        row=[]
        for i in range(36):
            a=2*pi*i/36
            n=.011*sin(8*a+.27*j)+.007*cos(11*a-.71*j)
            t=p+X*(cos(a)*(w+n))+Y*(sin(a)*(d+n))+Z*(z+n*(1-j*.081))
            row.append(m.v(t))
        loops.append(row)
    for j in range(len(rings)-1):
        for i in range(36):
            k=(i+1)%36
            m.face((loops[j][i],loops[j][k],loops[j+1][k],loops[j+1][i]),
                   [(i*.04,j*.076),((i+1)*.04,j*.076),((i+1)*.04,(j+1)*.076),(i*.04,(j+1)*.076)],
                   'Canvas' if j<7 else 'Wool',True)
    m.sweep([p+Vector(v) for v in [(0,-.093,.027),(.007,-.115,.206),
             (.024,-.104,.423),(.037,-.093,.652),(.02,-.04,.869)]],.013,'Wool',9)
    for i in range(4):
        rivet(m,p+X*(.009+.009*i)+Z*(.18+i*.16)-Y*.116,-Y,.009,'Brass')
    for s in (-1,1):
        m.sweep([p+X*x*s+Y*y+Z*z for x,y,z in [(.169,0,.771),(.258,-.017,.722),
                 (.318,-.016,.583),(.34,-.039,.475),(.315,-.053,.327),(.31,-.081,.169)]],
                 [.068,.073,.071,.077,.063,.048],'Canvas',15)
        m.pin(p+X*s*.31-Y*.081+Z*.129,p+X*s*.31-Y*.081+Z*.206,.052,'Wool',14)
        q=p+X*s*.126-Y*.103+Z*.283
        m.box(q,(.156,.027,.161),'Canvas',.003,rotate=(.041,0,s*.035))
        m.box(q+Z*.071-Y*.021,(.161,.011,.061),'Wool',.002)
        rivet(m,q-Y*.029+Z*.066,-Y,.008,'Brass')


def boot(m,p):
    for z,r,h,dye in ((.033,.069,.036,'Bakelite'),(.071,.077,.051,'Leather')):
        m.oval(p+Z*z,(r,.151,h),dye,18,8)
    m.oval(p+Z*.113+Y*.037,(.072,.081,.109),'Leather',18,12)
    m.collar(p+Z*.183+Y*.044,Z,.042,.076,.067,'Strap',22,.006)
    disk(m,p+Z*.202+Y*.044,Z,.046,.006,'Number')
    for j in range(4):
        q=p-Y*(.106-j*.018)+Z*(.098+.019*j)
        for k in (-1,1):
            m.pin(q+X*.046*k,q-X*.047*k+Y*.019+Z*.018,.003,'Ash',6)


def threshold(folder):
    m=Part('EntryMat',997)
    p=Vector((3.987,.014,.006))
    u=pinwheel(.024)
    v=-Z.cross(u)
    m.solid(p-u*.875,p+u*.875,1.039,.01,'Canvas',.001)
    print_face(m,p+Z*.0066,u,v,1.746,1.038,'Runner')
    for i in range(109):
        for k in (-1,1):
            q=p+u*k*.872+v*(i-54)*.00939
            m.sweep([q,q+u*k*.021+v*m.rng.uniform(-.002,.002),
                     q+u*k*m.rng.uniform(.039,.075)+v*m.rng.uniform(-.011,.011)-Z*.003],
                    .003,m.rng.choice(['Canvas','AgedPine','Wool']),5)
    for x,y in [(2.63,-.566),(5.011,.228),(5.907,.016),(2.42,-1.978)]:
        scatter(m,Vector((x,y,.004)),61,.213)
    # Someone marked the handover form in red and dropped the pencil.
    q=Vector((2.347,-.275,.011))
    u=pinwheel(-.711)
    m.pin(q-u*.116,q+u*.078,.009,'Poppy',6,smooth=False)
    m.pin(q+u*.078,q+u*.101,.009,'PineLight',6,rb=.002,smooth=False)
    m.pin(q+u*.101,q+u*.107,.002,'Graphite',6,rb=.0007)
    # Boot rail, coat hooks, key tags and wet field jacket.
    for z in (.164,1.871):
        flitch(m,Vector((1.496,3.719,z)),X,2.079,.089,.129,'PineBoard',.007)
    for j in range(6):
        x=.608+.354*j
        p=Vector((x,3.689,1.861))
        m.sweep([p,p-Y*.123-Z*.022,p-Y*.149+Z*.004,p-Y*.15+Z*.081],.012,'Brass',10)
        m.oval(p-Y*.15+Z*.081,(.019,.019,.019),'PaleGold',10,5)
        screw(m,p+Z*.021-Y*.016,-Y,.008)
    jacket(m,Vector((.961,3.541,.949)))
    for k in (-1,1):boot(m,Vector((.907+.091*k,3.546,.004)))
    p=Vector((1.665,3.534,1.827))
    m.torus(p,Y,.059,.006,'Brass',22,6)
    for j in range(3):
        q=p+X*(j-1)*.029-Z*.043
        m.pin(q,q-Z*.116,.008,'Chrome',10)
        m.box(q+X*.013-Z*.097,(.031,.017,.021),'Brass',.002)
    m.box(p-Z*.084-Y*.016+X*.063,(.087,.012,.121),'Poppy',.004,rotate=(0,.21,0))
    m.finish(folder,False,True)


if __name__=='__main__':
    dest,_=workshop()
    witness(dest)
    threshold(dest)

"""Physical timber, sign and mechanical details, shared only within Šeré pleso."""
from Foundry import Part, X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Waymarks import rivet,disk,pinwheel


def print_face(m,c,right,up,w,h,dye):
    # Right and up are the visitor's screen axes. The survey uses south-positive Y.
    a,b=right*w*.5,up*h*.5
    m.panel(c-a-b,c-a+b,c+a+b,c+a-b,dye,((0,1),(0,0),(1,0),(1,1)))


def plate(m,center,n,w,h,name,bolts=True,up=Z,depth=.016):
    q=Vector(center)
    side=n.cross(up).normalized()
    m.solid(q-side*w*.5,q+side*w*.5,depth,h,'DarkSteel',min(.007,depth*.34),up=up)
    print_face(m,q+n*(depth*.5+.0024),side,up,w-.008,h-.008,name+'Ink')
    if bolts:
        r=min(.013,h*.047)
        for i in (-1,1):
            for k in (-1,1):
                at=q+side*((w*.5-r*2.9)*k)+up*((h*.5-r*2.9)*i)+n*(depth*.5+.002)
                rivet(m,at,n,r)


def flitch(m,c,u,w,d,h,dye='Siding',edge=.008):
    m.solid(c-u*(w*.5),c+u*(w*.5),d,h,dye,edge,end='CutEnd')


def upright(m,c,h,sx,sy,dye='Creosote',edge=.006):
    m.solid(c-Z*h*.5,c+Z*h*.5,sx,sy,dye,edge,up=Y,end='CutEnd')


def screw(m,at,n,r=.006,mat='Bolt'):
    disk(m,at+n*(r*.19),n,r,r*.49,mat,12)
    _,u,v=basis(n,Z,m.rng.uniform(-1.3,1.3))
    m.solid(at+n*(r*.45)-u*r*.74,at+n*(r*.45)+u*r*.74,r*.19,r*.058,'Number',up=n)


def bulb(m,base,r=.097,mat='PineGreen',cage='Brass'):
    # Skirt, socket, flexible upper fitting and blown glass.
    scaled=r/.097
    def pos(t): return base+Z*t*scaled
    def profile(rows): return [(a*scaled,b*scaled) for a,b in rows]
    m.lathe(base,-Z,profile([(-.117,.035),(-.052,.049),(-.01,.075),(.028,.202),
                              (.034,.218),(.049,.218),(.05,.208),(.033,.193),(-.003,.064)]),
            mat,36,False)
    disk(m,pos(.062),Z,.057*scaled,.063*scaled,cage)
    m.oval(pos(-.072),(r*.82,r*.82,r*1.04),'Filament',18,12)
    for i in range(6):
        u=pinwheel(i*tau/6)
        m.sweep([pos(-.025)+u*(r*1.1),pos(-.149)+u*r,pos(-.199)+u*(r*.66),pos(-.222)],
                .0039*scaled,cage,6)
    m.torus(pos(-.14),Z,.103*scaled,.0045*scaled,cage,24,6)


def inset(m,center,out,w,h,opening,dye,depth=.205,rows=16,base=0):
    """Horizontal boards. Opening coordinates use the facade's reading direction."""
    p=Vector(center)
    u=out.cross(Z)
    step=h/rows
    for j in range(rows):
        z=base+step*(j+.5)
        gap=[(-w*.5,w*.5)]
        for x,a,low,high in opening:
            if not low<=z<=high: continue
            left=x-a*.5
            right=x+a*.5
            gap=[piece for l,r in gap for piece in ((l,min(r,left)),(max(l,right),r))
                 if piece[1]>piece[0]+.02]
        for x0,x1 in gap:
            mat=dye if isinstance(dye,str) else m.rng.choice(dye)
            at=p+u*((x0+x1)*.5)+Z*z+out*m.rng.uniform(-.0024,.0024)
            m.solid(at-u*((x1-x0)*.5),at+u*((x1-x0)*.5),depth,step+.003,mat,
                    .008,end='CutEnd')
    for x,a,low,high in opening:
        for i in (-1,1):
            q=p+u*(x+i*a*.5)
            m.solid(q+Z*(low-.071),q+Z*(high+.081),.114,depth+.025,
                    'AgedPine',.009,up=out)
        for z in ([low,high] if low>.01 else [high]):
            flitch(m,p+u*x+Z*z,u,a+.18,depth+.08,.126,'AgedPine',.007)


def sash(m,glass,center,n,width,height,shutters=False):
    """Double leaf sash, muntins and a weather-tight sill, viewed from either side."""
    p=Vector(center)
    u=n.cross(Z)
    a=width*.5
    b=height*.5
    print_face(glass,p+n*.004,u,Z,width-.032,height-.032,'Pane')
    for offset in (-a,0,a):
        q=p+u*offset
        m.solid(q-Z*b,q+Z*b,.072 if offset else .114,.124,'Ivory',.004,up=n)
    for offset in (-b,.109,b):
        flitch(m,p+Z*offset,u,width,.122,.069 if offset!=.109 else .046,'Ivory',.004)
    for i in (-1,1):
        for k in (-1,1):
            q=p+u*(a*i)+n*(.114*k)
            m.solid(q-Z*(b+.07),q+Z*(b+.07),.148,.043,'Jade',.006,up=n)
            for s in (-1,1):
                screw(m,q+Z*s*b*.76+n*k*.022,n*k,.0064,'Brass')
        flitch(m,p+Z*b+n*.129*i,u,width+.29,.054,.143,'Jade',.006)
        flitch(m,p-Z*b+n*.137*i,u,width+.31,.184,.078,'PineGreen',.006)
        flitch(m,p+Z*(b+.077)+n*.141*i,u,width+.37,.196,.035,'Flashing',.002)
        for s in (-1,1):
            q=p+u*s*.027+n*.067*i-Z*.177
            disk(m,q,n,.023,.013,'Brass',18)
            m.pin(q+n*.022*i,q+Z*.107+n*.029*i,.008,'Brass',10)
    if shutters:
        for s in (-1,1):
            q=p+u*(a+.316)*s+n*.151
            for i in range(4):
                t=q+u*(i-1.5)*.117
                m.solid(t-Z*(b-.015),t+Z*(b-.015),.117,.035,'Jade',.003,up=n)
            for z in (-.43,.43):
                flitch(m,q+n*.03+Z*z,u,.474,.051,.071,'PineGreen',.004)
                for k in (-1,1):
                    rivet(m,q+n*.055+Z*z+u*k*.15,n,.008)
            m.solid(q-u*.181-Z*.388+n*.026,q+u*.181+Z*.388+n*.026,.073,.043,'PineGreen',.005,up=n)


def trestle(m,x0,x1,y0,y1,z=.822):
    """Pine tabletop with wall rail, stretchers, two framing brackets and flush screws."""
    for x in (x0+.118,x1-.118):
        for y in (y0+.104,y1-.104):
            upright(m,Vector((x,y,(z-.06)*.5)),z-.06,.088,.093,'AgedPine')
            screw(m,Vector((x,y+.048,z-.147)),Y)
            screw(m,Vector((x,y+.048,z-.093)),Y)
        m.solid((x,y0+.096,.189),(x,y1-.096,.189),.046,.102,'Hewn',.004)
    for y in (y0+.105,y1-.105):
        flitch(m,Vector(((x0+x1)*.5,y,z-.122)),X,x1-x0-.164,.065,.132,'PineBoard')
    flitch(m,Vector(((x0+x1)*.5,(y0+y1)*.5,.201)),X,x1-x0-.14,.063,.096,'AgedPine')
    count=5
    pitch=(y1-y0)/count
    for j in range(count):
        y=y0+pitch*(j+.5)
        flitch(m,Vector(((x0+x1)*.5,y,z-.034)),X,x1-x0,pitch-.001,.068,
               ['AgedPine','PineBoard','PineBoard','AgedPine','Varnish'][j],.004)
        for x in (x0+.118,x1-.118):
            screw(m,Vector((x,y,z)),Z,.0068)


def crate(m,center,size,worn='AgedPine',brace=True,metal='Iron'):
    c=Vector(center)
    w,d,h=size
    for n,w1,d1 in ((X,d,w),(-X,d,w),(Y,w,d),(-Y,w,d)):
        u=n.cross(Z)
        p=c+n*(d1*.5-.042)
        for j in range(4):
            q=p+Z*((j-1.5)*h*.25)
            flitch(m,q,u,w1-.052,.035,h*.25-.002,worn,.003)
        for i in (-1,1):
            t=p+u*(w1*.5-.061)*i+n*.027
            m.solid(t-Z*h*.49,t+Z*h*.49,.068,.033,metal,.004,up=n)
            for k in (-1,1):
                rivet(m,t+n*.017+Z*k*h*.39,n,.006)
        if brace and w1>d1:
            m.solid(p+n*.028-u*(w1*.5-.094)-Z*h*.39,
                    p+n*.028+u*(w1*.5-.094)+Z*h*.39,.068,.031,'Hewn',.005,up=n)
    for k in range(5):
        flitch(m,c+Z*(h*.5-.013)+Y*((k-2)*d*.19),X,w-.038,d*.19-.001,.033,worn,.003)


def roof(m,x0,x1,y,ridge,half,slope,pitch=.46,metal=('RedLead','Oxide','RedLead')):
    """Standing seams, ridge flashing and folded verge strips. X along ridge."""
    count=max(5,round((x1-x0)/pitch))
    width=(x1-x0)/count
    for i in (-1,1):
        slope_dir=(Y*i-Z*slope).normalized()
        normal=(Z+Y*(slope*i)).normalized()
        length=half*(1+slope**2)**.5
        a=Vector((x0,y,ridge))
        for k in range(count):
            top=a+X*(width*(k+.5))
            m.solid(top,top+slope_dir*length,width+.001,.053,m.rng.choice(metal),.003,up=normal)
        for k in range(count+1):
            top=a+X*(width*k)+normal*.034
            m.solid(top,top+slope_dir*length,.023,.067,'RedLead',.003,up=normal)
        q=a+slope_dir*length-normal*.078
        m.solid(q,q+X*(x1-x0),.094,.171,'Jade',.008)
        for x in (x0,x1):
            top=Vector((x,y,ridge))-Z*.084
            m.solid(top,top+slope_dir*(length+.057),.096,.171,'PineGreen',.006)
    m.pin((x0-.064,y,ridge+.026),(x1+.064,y,ridge+.026),.089,'RedLead',12,edge=.007)


def stove_pipe(m,x,y,z0,z1):
    m.pin((x,y,z0),(x,y,z1),.115,'DarkSteel',28)
    for z in (z0+.11,z1-.27,z1-.05):
        disk(m,Vector((x,y,z)),Z,.121,.056,'Flashing')
    for s in (-1,1):
        m.box((x+.094*s,y,z1+.071),(.026,.026,.153),'Iron',.002)
    m.lathe(Vector((x,y,z1)),Z,[(.091,.232),(.113,.226),(.198,.031),(.202,.012)],
            'Flashing',24)

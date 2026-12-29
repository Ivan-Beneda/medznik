"""A timber survey station above the lake. Metre coordinates at the floor datum."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop, Part, X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import (screw,flitch,upright,inset,sash,plate,disk,rivet,bulb,roof,
                     stove_pipe,crate,trestle,pinwheel)


def station(folder):
    m=Part('Foundation',2)
    for n,w,d in ((X,7.94,10.72),(-X,7.94,10.72),(Y,10.72,7.94),(-Y,10.72,7.94)):
        u=n.cross(Z)
        for level in range(3):
            previous=-w*.5
            while previous<w*.5-.005:
                stop=min(w*.5,previous+m.rng.uniform(.39,.84))
                if w*.5-stop<.26: stop=w*.5
                q=n*(d*.5-.068+m.rng.uniform(-.015,.009))+Z*(-.655+.226*level)
                dye=m.rng.choice(['Slab','Granite','GreyRock'])
                m.solid(q+u*(previous+.004),q+u*(stop-.004),.245,.217,dye,.036)
                previous=stop
        flitch(m,n*(d*.5-.073)-Z*.026,u,w,.248,.18,'Creosote',.013)
    # Seasonally shrinking planks across the joists, each with a separate phase.
    for j in range(42):
        y=(j-20.5)*.186
        seam=m.rng.choice([-2.64,-1.80,.26,1.08,1.89,2.7])
        for a,b in ((-5.31,seam),(seam,5.31)):
            m.solid((a+.0007,y,-.0215),(b-.0007,y,-.0215),.1854,.043,
                    m.rng.choice(['FloorHoney','FloorHoney','FloorOak','FloorWorn']),.0015,
                    phase=(a*.94+.531*m.rng.random(),y*.892+.026*m.rng.random()),scale=.94)
        for x in (-5.06,seam-.069,seam+.069,5.06):
            rivet(m,Vector((x,y+.042,0)),Z,.0046,'DarkSteel')
    m.box((0,0,-.071),(10.56,7.81,.084),'Creosote')
    for j in range(33):flitch(m,Vector((0,(j-16)*.24,2.86)),X,10.66,.241,.077,'AgedPine',.004)
    for i in range(-4,5):
        m.solid((i*1.14,-3.92,2.754),(i*1.14,3.92,2.754),.153,.191,'Siding',.009)
        for k in (-1,1):
            m.solid((i*1.14,k*3.86,2.27),(i*1.14,k*3.22,2.745),.122,.132,'Siding',.007)
    m.finish(folder)

    m=Part('Cabin',4)
    glass=Part('LodgeGlass')
    pitch=2.88/16
    for n,w,d,windows in (
        (Y,10.68,7.904,[(-3.41,1.39),(-.39,1.39),(3.36,1.39)]),
        (-Y,10.68,7.904,[(.67,1.62),(-2.87,1.37)]),
        (X,7.94,10.646,[(-2.52,1.11)]),
        (-X,7.94,10.646,[(.93,1.23)]),
    ):
        wall=n*d*.5
        u=n.cross(Z)
        openings=[(x,width,pitch*5,pitch*13) for x,width in windows]
        if n==X: openings.append((0,1.92,0,pitch*13))
        inset(m,wall,n,w,2.88,openings,['Siding','Siding','Siding','Umber'])
        for x,width in windows:
            sash(m,glass,wall+u*x+Z*pitch*9,n,width,8*pitch,n==Y or n==-X)
        for z in (.12,2.71):
            flitch(m,wall+Z*z+n*.091,u,w+.24,.129,.124,'Creosote',.006)
        for s in (-1,1):
            q=wall+u*s*(w*.5-.038)+n*.123
            m.solid(q-Z*.057,q+Z*2.88,.18,.082,'PineGreen',.009,up=n)
            for k in range(6):rivet(m,q+n*.047+Z*(.18+k*.49),n,.011)
    for x in (-5.31,5.31):
        for y in (-3.903,3.903):
            upright(m,Vector((x,y,1.44)),2.97,.245,.233,'Siding')
            for j in range(8):
                u=Y if j%2 else X
                flitch(m,Vector((x,y,.17+.36*j)),u,.697,.217,.187,'Umber',.014)
    # Sliding entrance leaves the passage unobstructed when open.
    for k in (-1,1):
        m.solid((5.347,.942*k,0),(5.347,.942*k,2.39),.142,.268,'Jade',.009,up=X)
        m.box((5.418,.942*k,1.18),(.135,.077,2.23),'Ivory',.004)
        for i in range(3):screw(m,Vector((5.49,.942*k,.37+.80*i)),X,.011)
    m.solid((5.344,-1.093,2.334),(5.344,1.093,2.334),.281,.118,'Jade',.009)
    m.solid((5.345,-.937,.009),(5.345,.937,.009),.287,.038,'Flashing',.004)
    m.solid((5.513,-2.974,2.384),(5.513,1.095,2.384),.081,.087,'DarkSteel',.005)
    for i in range(6):
        y=1.006-.75*i
        flitch(m,Vector((5.445,y,2.384)),X,.181,.143,.134,'PineGreen',.004)
        rivet(m,Vector((5.54,y,2.385)),X,.023)
    plate(m,(5.433,1.589,1.64),X,.731,.187,'Station')
    plate(m,(1.478,4.087,1.725),Y,1.19,.309,'Entry')
    # Perforated sheet register over a high floor-level vent.
    for x in (-3.37,3.42):
        m.box((x,4.078,.448),(.724,.059,.243),'DarkSteel',.007)
        for i in range(6):
            m.box((x,4.127,.356+i*.036),(.69,.056,.019),'Flashing',.003,rotate=(-.27,0,0))
    m.finish(folder)
    glass.finish(folder,False,False)

    m=Part('LodgeDoor',13)
    for i in range(13):
        y=(i-6)*.149
        m.solid((0,y,.031),(0,y,2.304),.149,.066,'Jade',.003,up=X)
    for s in (-1,1):
        m.solid((.047*s,.91,.042),(.047*s,.91,2.29),.099,.044,'PineGreen',.006,up=X)
        m.solid((.047*s,-.91,.042),(.047*s,-.91,2.29),.099,.044,'PineGreen',.006,up=X)
        for z in (.133,1.043,2.152):
            m.solid((.047*s,-.924,z),(.047*s,.924,z),.063,.139,'PineGreen',.005)
            for q in (-.81,-.32,.19,.81):rivet(m,Vector((.081*s,q,z)),X*s,.012)
        for z in (.207,1.113):
            m.solid((.046*s,-.86,z),(.046*s,.86,z+.746),.052,.128,'PineGreen',.004)
        n=X*s
        at=Vector((.069*s,.683,1.091))
        for t in (0,.244):
            disk(m,at+Z*t,n,.042,.032,'Brass')
            m.pin(at+Z*t,at+n*.075+Z*t,.014,'Brass',12)
        m.pin(at+n*.071-Z*.012,at+n*.071+Z*.256,.018,'Brass',12,edge=.005)
        disk(m,at-Z*.137,n,.028,.024,'PaleGold')
    plate(m,(.092,0,1.69),X,1.192,.301,'Station')
    for y in (-.67,.67):
        m.box((.037,y,2.284),(.059,.102,.278),'DarkSteel',.008)
        disk(m,Vector((.057,y,2.379)),X,.081,.039,'Iron')
        rivet(m,Vector((.077,y,2.379)),X,.019,'Zinc')
    m.finish(folder,False,True)


def gables(folder):
    m=Part('Eaves',9)
    ridge=6.18
    pitch=.772
    for s in (-1,1):
        # Lap siding mounts just behind each timber arch.
        x=s*5.294
        for i in range(-20,21):
            y=i*.194
            h=ridge-2.821-pitch*abs(y)
            m.solid((x,y,2.782),(x,y,2.83+h),.198,.099,'OldPlank',.004,up=X)
            m.solid((x+s*.059,y+.096,2.783),(x+s*.059,y+.096,2.833+h),.029,.034,'Jade',.003,up=X)
        m.solid((x+s*.125,-4.26,2.867),(x+s*.125,4.26,2.867),.154,.19,'PineGreen',.006)
        m.solid((x+s*.128,-4.27,2.739),(x+s*.128,4.27,2.739),.164,.036,'Ivory',.003)
        for side in (-1,1):
            m.solid((x+s*.091,0,6.108),(x+s*.091,side*4.371,2.717),.181,.194,'PineGreen',.005)
            m.solid((x+s*.14,0,5.131),(x+s*.14,side*3.199,2.855),.12,.13,'PineGreen',.005)
        plate(m,(x+s*.238,0,3.659),X*s,2.75,.692,'Lodge')
        m.box((x+s*.139,0,4.812),(.122,.725,.68),'DarkSteel',.013)
        for j in range(8):
            m.box((x+s*.197,0,4.53+.081*j),(.126,.706,.046),'Jade',.004,rotate=(0,.315*s,0))
        for j in (-1,1):
            m.box((x+s*.223,.39*j,4.815),(.103,.061,.743),'Ivory',.004)
            m.box((x+s*.223,0,4.815+.348*j),(.093,.851,.053),'Ivory',.003)
    for s in (-1,1):
        for j in range(17):
            x=-5.665+j*.708
            m.solid((x,0,6.029),(x,s*4.596,2.474),.107,.159,'Siding',.008)
        for j in range(7):
            y=s*(3.92+.113*j)
            z=ridge-pitch*abs(y)-.063
            m.box((0,y,z),(11.74,.146,.043),'AgedPine',.004,rotate=(-s*.657,0,0))
    roof(m,-5.941,5.941,0,ridge,4.679,pitch)
    for k in (-1,1):
        # Tubular snow guards, brackets and half-round gutter.
        for shift in (-.066,.054):
            m.pin((-5.78,k*4.104,3.172+shift),(5.78,k*4.104,3.172+shift),.022,'Flashing',12)
        for j in range(12):
            x=-5.5+j*1.0
            m.solid((x,k*4.119,2.93),(x,k*4.119,3.265),.039,.028,'Iron',.004)
            m.solid((x,k*4.071,3.204),(x,k*3.879,3.204),.032,.024,'Iron',.002)
        for j in range(9):
            a=pi*(1+j/9);b=a+pi/9
            y0=k*(4.763+.091*cos(a));y1=k*(4.763+.091*cos(b))
            z0=2.494+.082*sin(a);z1=2.494+.082*sin(b)
            m.box((0,(y0+y1)/2,(z0+z1)/2),(11.97,.037,.012),'Flashing',
                  rotate=(k*(a+pi*.5+pi/18),0,0))
        p=X*(-4.84)
        m.sweep([p+Y*k*y+Z*z for y,z in [(4.763,2.449),(4.763,2.318),(4.721,2.262),
                 (4.219,2.061),(4.162,2.003),(4.162,.121),(4.192,.056),(4.347,-.034)]],
                 .065,'Flashing',18)
        for z in (.51,1.35,1.95):
            disk(m,p+Y*k*4.162+Z*z,Z,.071,.052,'DarkSteel')
    # Dressed chimney, cap, radio antenna and guy wires.
    m.box((-4.08,-2.73,5.211),(.519,.627,2.709),'GreyRock',.018)
    for j in range(23):
        z=4.18+j*.109
        for x in (-1,1):
            for i in (-1,1):
                m.box((-4.08+.245*x,-2.73+i*.152,z),(.107,.306,.102),'Chamotte',.009)
                m.box((-4.08+.12*x,-2.73+i*.321,z),(.24,.1,.102),'Chamotte',.007)
    m.box((-4.08,-2.73,6.656),(.762,.853,.121),'GreyRock',.009)
    stove_pipe(m,-4.08,-2.73,6.612,7.3)
    p=Vector((3.667,-.24,6.0))
    m.pin(p,p+Z*2.713,.043,'Flashing',12,rb=.022)
    for i in range(5):
        q=p+Z*(1.747+.225*i)
        m.pin(q-Y*(.735-.068*i),q+Y*(.735-.068*i),.011,'Flashing',10)
    for i in (-1,1):
        m.pin(p+Z*1.594,p-X*1.728+Y*i*1.715-Z*1.291,.006,'Cable',8)
    m.finish(folder)
    steam=Part('Flue')
    for j in range(6):
        heading=j*pi/6
        u=pinwheel(heading)
        for i in range(12):
            v=pi*(i+.5)/12
            low=i/12
            high=(i+1)/12
            def path(t,edge):
                side=edge*(.075+2.17*t)
                return (u*side + X*(t*t*6.13) - Y*(.045+t*1.37) + Z*(t*4.02))
            for s in (-1,1):
                def fade(t): return (1,1,1,.21*(1-t*t))
                steam.panel(path(low,s),path(low,0),path(high,0),path(high,s),'Plume',
                    uv=((.35+j*.055,.65-low),(.43+j*.055,.65-low),(.43+j*.055,.65-high),(.35+j*.055,.65-high)),
                    rgba=[(1,1,1,0),fade(low),fade(high),(1,1,1,0)])
    steam.finish(folder,False,False)


def porch(folder):
    m=Part('Porch',7134)
    for j in range(32):
        y=(j-15.5)*.177
        flitch(m,Vector((6.44,y,-.031)),X,2.154,.176,.062,'OldPlank',.004)
        for x in (5.819,7.319):
            rivet(m,Vector((x,y,0)),Z,.007,'Iron')
    for x in (5.821,6.49,7.32):
        m.solid((x,-2.849,-.138),(x,2.849,-.138),.18,.172,'Creosote',.009)
    m.solid((7.454,-2.809,-.102),(7.454,2.809,-.102),.149,.147,'Hewn',.009)
    m.solid((7.614,-1.246,-.15),(7.614,1.246,-.15),.246,.112,'OldPlank',.006)
    for i in (-1,1):
        for x in (5.729,7.303):
            upright(m,Vector((x,2.729*i,1.146)),3.075,.127,.148,'Siding')
            disk(m,Vector((x,2.729*i,.074)),Z,.111,.117,'Iron',12)
            rivet(m,Vector((x+.067,2.729*i,.89)),X,.014)
        for x in (5.752,7.298):
            m.solid((x,2.729*i,2.039),(x,1.953*i,2.546),.117,.112,'Hewn',.006)
        m.solid((7.31,2.729*i,2.021),(6.691,2.729*i,2.512),.123,.125,'Hewn',.006)
        for z in (.125,.959,2.506):
            flitch(m,Vector((6.49,2.729*i,z)),X,2.159,.169,.113,'Jade' if z<1 else 'Siding',.005)
        for j in range(9):
            x=5.864+.161*j
            upright(m,Vector((x,2.729*i,.545)),.73,.074,.068,'Jade',.005)
            rivet(m,Vector((x,2.769*i,.866)),Y*i,.008)
    for x in (5.752,7.298):
        m.solid((x,-2.861,2.576),(x,2.861,2.576),.164,.15,'Siding',.006)
    for j in range(13):
        y=-3+j*.5
        m.solid((5.24,y,2.913),(7.754,y,2.606),.091,.131,'AgedPine',.004)
        m.solid((5.286,y,3.02),(7.831,y,2.706),.501,.059,'RedLead',.003)
        m.solid((5.286,y+.242,3.071),(7.831,y+.242,2.754),.024,.062,'Oxide',.002)
    m.solid((7.804,-3.25,2.663),(7.804,3.25,2.663),.083,.174,'Jade',.007)
    # A caged light suspended under the roof, with its conduit.
    m.pin((6.633,0,2.617),(6.633,0,2.894),.015,'Cable',10)
    bulb(m,Vector((6.633,0,2.517)),.084,'RedLead')
    m.sweep([Vector((5.426,-3.275,2.853)),Vector((5.471,-2.69,2.824)),
             Vector((6.633,-.23,2.781)),Vector((6.633,0,2.628))],.012,'Cable')
    m.finish(folder)


def shed(folder):
    m=Part('Shed',865)
    for n,w,d in ((X,3.88,4.48),(-X,3.88,4.48),(-Y,4.43,3.83)):
        inset(m,n*d*.5,n,w,2.387,[],['Hewn','OldPlank','OldPlank'],depth=.153,rows=12)
    for x in (-2.232,2.232):
        for y in (-1.84,1.863):
            upright(m,Vector((x,y,1.114)),2.701,.196,.188,'Creosote')
        m.solid((x,1.905,1.827),(x,1.302,2.379),.144,.156,'Hewn',.006)
        m.solid((x,1.912,1.774),(.78*x,1.912,2.301),.144,.156,'Hewn',.006)
    for y in (-1.849,0,1.907):
        flitch(m,Vector((0,y,2.369)),X,4.735,.167,.174,'Siding')
    for i in range(10):
        x=-2.307+i*.513
        m.solid((x,-2.208,2.471),(x,2.353,2.578),.105,.149,'Siding',.006)
    for i in range(12):
        x=-2.471+i*.449
        m.solid((x,-2.282,2.566),(x,2.451,2.672),.451,.057,'Iron',.003)
        m.solid((x+.217,-2.282,2.591),(x+.217,2.451,2.697),.022,.069,'Flashing',.003)
    flitch(m,Vector((0,2.411,2.589)),X,5.414,.085,.134,'PineGreen')
    plate(m,(0,2.485,2.441),Y,1.115,.554,'Storage')
    trestle(m,-1.107,1.154,-1.856,-.769)
    for x in (-1.666,1.661):
        for i in range(2):
            crate(m,(x,-1.317,.277+i*.544),(.926,.877,.54),'Hewn')
    for x in (-.82,-.66,-.5):
        m.pin((x,-1.427,.823),(x+.15,-1.779,2.156),.032,'AgedPine',12,rb=.021)
        m.box((x+.15,-1.779,2.12),(.104,.086,.167),'Orange',.006)
    # Small coil of rope, regulators, electric lamp and replacement fuse.
    for i in range(5):
        m.torus(Vector((.677,-1.173,.842+.025*i)),Z,.185,.014,'Strap',36,8)
    m.sweep([Vector((.857,-1.145,.914)),Vector((.917,-.811,.833)),Vector((.918,-.748,.792)),
             Vector((.901,-.661,.485))],.012,'Strap')
    for x in (-.319,-.178):
        m.pin((x,-1.237,.822),(x,-1.237,1.139),.059,'Enamel',16,edge=.01)
        disk(m,Vector((x,-1.237,1.132)),Z,.058,.031,'Brass',18)
    m.box((0,-1.131,.909),(.208,.229,.173),'Poppy',.014)
    plate(m,(0,-1.012,.913),Y,.119,.118,'Danger',False)
    p=Vector((.269,-.974,.842))
    m.lathe(p,Z,[(-.021,.067),(.012,.091),(.052,.073),(.069,.05),(.242,.05),(.286,.085),(.301,.09)],
            'Enamel',24)
    disk(m,p+Z*.303,Z,.083,.012,'Milk')
    m.collar(p+Z*.299,Z,.078,.099,.063,'Brass',24,.004)
    m.sweep([p+X*x+Z*z for x,z in [(-.069,.264),(-.115,.322),(-.055,.416),
             (.06,.417),(.113,.318),(.073,.264)]],.008,'DarkSteel')
    m.finish(folder)


if __name__=='__main__':
    dest,_=workshop()
    station(dest)
    gables(dest)
    porch(dest)
    shed(dest)

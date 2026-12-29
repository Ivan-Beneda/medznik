"""Freestanding survey marks. Wing extents match World/Sight.h in metres."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import Part, workshop, np, X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians


def pinwheel(a):
    return X*cos(a)+Y*sin(a)


def rivet(m,at,normal,r=.009,mat='Bolt'):
    m.pin(at-normal*.001,at+normal*(r*.69),r,mat,n=8,edge=r*.17,smooth=False)


def disk(m,at,normal,r,width,dye,n=32):
    m.pin(at-normal*width*.5,at+normal*width*.5,r,dye,n=n,edge=min(.006,width*.21))


def inscription(m,char,center,width,height,u,v,material,depth):
    strokes={
        'A':[[(-.49,-.5),(-.08,.48),(.08,.48),(.49,-.5)],[(-.30,-.084),(.31,-.084)]],
        'B':[[(-.37,-.5),(-.37,.5),(.17,.5),(.37,.37),(.37,.14),(.2,0),(-.36,0)],
             [(.19,0),(.41,-.14),(.41,-.36),(.21,-.5),(-.37,-.5)]],
        'C':[[(.41,.29),(.27,.47),(-.18,.47),(-.41,.28),(-.41,-.27),(-.18,-.47),(.23,-.47),(.41,-.27)]],
        '2':[[(-.43,.30),(-.24,.5),(.21,.5),(.43,.32),(.43,.13),(-.43,-.43),(-.43,-.5),(.47,-.5)]],
        '4':[[(.23,-.5),(.23,.49),(.13,.49),(-.45,-.14),(-.45,-.22),(.47,-.22)]],
    }
    for line in strokes[char]:
        points=[center+u*(width*x)+v*(height*y) for x,y in line]
        for a,b in zip(points,points[1:]):
            m.solid(a,b,width*.156,depth,material,up=u.cross(v))


def marker(folder,name,letter):
    m=Part(name,703+ord(letter))
    m.lathe(ZERO,Z,[(-.20,.42),(.008,.44),(.038,.41)],'GreyRock',28)
    disk(m,Z*.042,Z,.287,.012,'DarkSteel',44)
    disk(m,Z*.052,Z,.256,.013,'Brass',44)
    disk(m,Z*.061,Z,.238,.008,'Whitewash',48)
    m.collar(Z*.066,Z,.186,.194,.003,'Number',44)
    for i in range(32):
        u=pinwheel(tau*i/32)
        m.solid(u*(.176 if i%4==0 else .197)+Z*.068,u*.229+Z*.068,
                .009 if i%4==0 else .005,.002,'Number')
    for i in range(4):
        rivet(m,pinwheel(pi*.25+i*pi*.5)*.271+Z*.051,Z,.012,'PaleGold')
    inscription(m,letter,Z*.071,.16,.205,X,-Y,'Number',.006)
    # The post is beside the tripod foot rather than in the optical path.
    p={'A':(-.96,1.31,0),'B':(1.33,1.12,0),'C':(-1.04,-1.23,0)}[letter]
    p=Vector(p)
    m.pin(p-Z*.44,p+Z*1.07,.062,'Hewn',12,rb=.058)
    for t in [.14,.58,.67,1.02]:
        disk(m,p+Z*t,Z,.066,.055,'Orange' if t<.58 else 'Whitewash',16)
    m.box(p+Z*.91,(.335,.046,.362),'DarkSteel',.012)
    for sign in (-1,1):
        m.box(p+Y*(.026*sign)+Z*.911,(.305,.008,.332),'Stripe',.003)
        inscription(m,letter,p+Y*(.033*sign)+Z*.911,.182,.207,X*sign,Z,'Number',.004)
        for side in (-1,1):
            rivet(m,p+Y*(.031*sign)+Z*1.046+X*(.12*side),Y*sign,.009)
    m.finish(folder)


def rubble(m,seed,radius,height,layer):
    count=9-layer
    for i in range(count):
        a=(i+.47*layer)*tau/count
        u=pinwheel(a)*radius
        center=u+Z*height
        lean=m.rng.uniform(-.18,.17)
        m.oval(center,(radius*.49,radius*.53,.17),m.rng.choice(['GreyRock','Slab','Granite']),
               n=9,rings=5,rotate=(lean,.23,a))


def target(folder,name,seed,z,width,half,accent):
    m=Part(name,seed)
    center=Z*z
    if name=='SignalPost':
        m.pin(-Z*.62,center+Z*(half+.08),.124,'Hewn',16,rb=.089)
        for i in range(3):
            u=pinwheel(i*tau/3+.21)
            base=u*1.21-Z*.16
            tip=u*.112+Z*3.74
            m.solid(base,tip,.125,.11,'Weathered',.012)
            m.pin(u*1.08+Z*.22,u*1.08-Z*.36,.11,'Iron',10)
            m.pin(u*1.82-Z*.03,u*.14+Z*4.25,.011,'Cable',8)
            m.pin(u*1.82-Z*.26,u*1.82+Z*.18,.038,'Iron',10)
            m.solid(u*.835+Z*1.10,Z*1.1,.083,.074,'Creosote',.007)
        for i in range(8):
            disk(m,Z*(3.46+.137*i),Z,.135,.134,'Whitewash' if i%2 else 'Orange',18)
    elif name=='HighCairn':
        for layer in range(6):
            rubble(m,seed,.60-layer*.064,.04+.217*layer,layer)
        m.pin(-Z*.25,center+Z*half,.092,'Creosote',12)
        for i in range(5):
            disk(m,Z*(1.71+.20*i),Z,.097,.192,'Whitewash' if i%2 else 'Number',16)
    else:
        m.pin(center-Z*2.35,center+Z*half,.085,'DarkSteel',14)
    # Orthogonal, double-faced vanes. The dark centre line is shared by
    # every target. Blade outline and finish identify the other three.
    for i in range(4):
        d=pinwheel(i*pi*.5)
        side=Z.cross(d)
        m.solid(center+d*.082,center+d*width,.047,half*2,accent,.009,up=Z)
        m.solid(center+d*.093,center+d*(width-.011),.062,half*.44,'Stripe',.004)
        m.solid(center+d*.101,center+d*(width-.02),.069,.053,'Number',.002)
        for sign in (-1,1):
            edge=center+Z*(sign*(half-.043))
            m.solid(edge+d*.11,edge+d*width,.061,.079,'Number',.003)
            base=center+d*.117+Z*(half*.46*sign)
            end=center+d*(width-.068)+Z*(half*.46*sign)
            if name in ('SignalPost','HighCairn'):
                base+=Z*(half*.255*sign)
                end-=Z*(half*.168*sign)
            m.solid(base,end,half*.114,.061,'Stripe' if name!='HighCairn' else 'Number',.004,up=side)
            for s in (-1,1):
                for r in (.19,width-.076):
                    rivet(m,center+d*r+Z*((half-.046)*sign)+side*s*.032,side*s,.017)
        m.solid(center+d*(width-.052)-Z*half,center+d*(width-.052)+Z*half,.081,.072,
                'Number',.004,up=d)
    for i in range(9):
        disk(m,center+Z*((i-4)*.154),Z,.147,.152,
             'Number' if i==4 else 'Stripe' if i in (3,5) else accent,20)
    m.collar(center+Z*.74,Z,.094,.157,.052,'DarkSteel',20,.007)
    disk(m,center+Z*.79,Z,.127,.062,'Bolt',20)
    m.oval(center+Z*.861,(.111,.111,.094),'SignalLamp',16,8)
    m.finish(folder)


def corners(folder):
    stone=Part('OldStone',338)
    stone.box((0,0,-.071),(.459,.483,.295),'Slab',.047,rotate=(.026,.03,-.12))
    stone.box((0,0,.047),(.348,.348,.084),'GreyRock',.031)
    disk(stone,Z*.092,Z,.129,.025,'Brass',40)
    disk(stone,Z*.108,Z,.109,.012,'DarkSteel',40)
    disk(stone,Z*.115,Z,.047,.006,'Number',34)
    for k in (-1,1):
        disk(stone,X*.095*k+Z*.119,Z,.0037,.008,'Bolt',12)
    for k in range(4): rivet(stone,pinwheel(k*pi*.5+.785)*.116+Z*.108,Z,.009,'Brass')
    stone.finish(folder)
    rock=Part('OldCover',270)
    rock.oval((-.009,0,.141),(.321,.338,.145),'Slab',11,6,rotate=(.08,-.13,.53))
    rock.oval((-.16,.083,.148),(.195,.204,.114),'GreyRock',10,5,rotate=(.03,.21,.03))
    rock.finish(folder)
    new=Part('NewStone',308)
    new.box((0,0,.289),(.433,.446,.991),'Granite',.019)
    new.box((0,0,.741),(.446,.464,.155),'Orange',.013)
    new.box((0,0,.824),(.351,.367,.037),'Zinc',.012)
    disk(new,Z*.836,Z,.145,.036,'DarkSteel',36)
    disk(new,Z*.854,Z,.062,.007,'Number',24)
    for k in (-1,1):
        disk(new,X*.095*k+Z*.857,Z,.0037,.012,'Bolt',12)
    for a in range(4):
        d=pinwheel(a*pi/2)
        u=d.cross(Z)
        new.solid(d*.227+Z*.268-u*.16,d*.227+Z*.268+u*.16,.008,.228,'Whitewash',.004)
        for x,c in ((-.066,'2'),(.066,'4')):
            inscription(new,c,d*.235+u*x+Z*.27,.092,.139,u,Z,'Number',.005)
    new.finish(folder)


if __name__=='__main__':
    folder,selected=workshop()
    for code in ('A','B','C'):
        if not selected or 'Station'+code in selected: marker(folder,'Station'+code,code)
    for spec in [
        ('SignalPost',123,5.35,1.22,.72,'Orange'),
        ('DriveVane',225,10.60,1.08,.61,'Royal'),
        ('EastVane',322,11.40,1.20,.69,'Yellow'),
        ('HighCairn',424,3.65,.95,.59,'Whitewash')
    ]:
        if not selected or spec[0] in selected: target(folder,*spec)
    if not selected or 'Corners' in selected: corners(folder)

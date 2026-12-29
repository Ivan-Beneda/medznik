"""Freight cableway. The yellow cage and traveller are independent of both terminal frames."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import screw,flitch,upright,plate,disk,rivet,bulb,crate,pinwheel
from Furniture import telephone


def wheel(m,p,n,r,width,dye='Iron',count=8,rim='DarkSteel'):
    a,u,v=basis(n)
    m.collar(p,n,r*.819,r*.986,width,dye,n=44,edge=.011)
    m.collar(p,n,r*.964,r,width*.605,rim,n=44,edge=.003)
    disk(m,p,n,r*.226,width*1.14,dye,28)
    for i in range(count):
        principal=u*cos(tau*i/count)+v*sin(tau*i/count)
        m.solid(p+principal*r*.194,p+principal*r*.859,
                r*.127,width*.65,dye,.007,up=n)
        for k in (-1,1):
            rivet(m,p+principal*r*.901+n*width*.5*k,n*k,min(.017,r*.039),'Bolt')
    for s in (-1,1):
        m.collar(p+n*s*width*.621,n,r*.082,r*.154,width*.16,'Brass',n=24,edge=.004)
        disk(m,p+n*s*width*.633,n,r*.074,width*.255,'Bolt',20)


def i_beam(m,a,b,side,size,dye):
    a=Vector(a);b=Vector(b)
    axis,u,v=basis(b-a,side)
    m.solid(a,b,size*.184,size*.86,dye,0.,up=v)
    for k in (-1,1):
        q=v*k*size*.413
        m.solid(a+q,b+q,size*.91,size*.151,dye,0.,up=v)


def console(m,p):
    m.box(p+Z*.66,(.879,.326,1.31),'Enamel',.023)
    m.box(p+Z*.118,(.965,.412,.267),'DarkSteel',.018)
    m.box(p+Z*1.269,(.974,.451,.084),'PineGreen',.013)
    m.box(p+Z*.894-Y*.171,(.799,.052,.596),'Flashing',.011)
    m.box(p+Z*.874-Y*.207,(.756,.036,.539),'PineGreen',.007)
    for s in (-1,1):
        for k in (-1,1):
            screw(m,p+X*.346*s+Z*(.878+.246*k)-Y*.228,-Y,.009)
        q=p+X*.208*s+Z*.963-Y*.226
        disk(m,q,Y,.099,.063,'DarkSteel',34)
        disk(m,q-Y*.034,Y,.081,.013,'Milk',28)
        for i in range(-4,5):
            u=X*sin(i*.36)+Z*cos(i*.36)
            m.solid(q-Y*.041+u*.059,q-Y*.041+u*.076,.004,.001,'Number',up=Y)
        m.solid(q-Y*.045,q-Y*.045+Z*.055+X*.026*s,.007,.002,'Poppy',up=Y)
        disk(m,q-Y*.047,Y,.007,.003,'Bolt',12)
        q=p+X*.229*s+Z*.737-Y*.226
        disk(m,q,Y,.058,.039,'Iron',26)
        disk(m,q-Y*.036,Y,.046,.032,'Running' if s<0 else 'Poppy',22)
    at=p+Z*.784-Y*.244
    disk(m,at,Y,.086,.055,'Bakelite',24)
    m.pin(at,at-Y*.143+Z*.154,.017,'Chrome',14)
    m.pin(at-Y*.143-X*.072+Z*.154,at-Y*.143+X*.072+Z*.154,.031,'Poppy',18,edge=.008)
    plate(m,p-Y*.173+Z*.428,-Y,.256,.256,'Danger',False)
    for s in (-1,1):
        t=p+X*s*.271+Z*.141
        m.sweep([t,t+X*s*.246+Z*.1,t+X*s*.26+Z*.23,
                 t+X*s*.271+Z*.76,t+X*s*.26+Z*.825,t+X*s*.176+Z*.848],.029,'Cable',10)


def terminal(folder,east):
    m=Part('EastTower' if east else 'WestTower',418+east)
    a=1.678 if east else 2.349
    b=1.574 if east else 1.852
    top=9.06 if east else 8.64
    colour='Jade' if east else 'Oxide'
    dimension=1 if east else -1
    # Lower docking pad. Open north passage for boarding, clear east-west span for transit.
    m.box((0,0,-.099),(a*2+.319,b*2+.316,.224),'GreyRock',.031)
    m.box((0,0,.026),(2.21,2.489,.029),'DarkSteel',.009)
    for j in range(24):
        flitch(m,Vector((0,-1.046+.083*j,.049)),X,2.115,.037,.019,'Flashing',.002)
    for s in (-1,1):
        m.solid((s*1.158,-1.726,.029),(s*1.158,.972,.029),.099,.028,'Yellow',.003)
        for k in (-1,1):
            p=Vector((a*s,b*k,0))
            m.box(p+Z*.233,(.522,.53,.74),'GreyRock',.031)
            m.box(p+Z*.641,(.46,.453,.089),'DarkSteel',.007)
            i_beam(m,p+Z*.683,p+Z*(top+.41),X,.223,colour)
            for x in (-1,1):
                for y in (-1,1):rivet(m,p+X*x*.16+Y*y*.167+Z*.685,Z,.028,'Iron')
            for z in (.781,1.124,2.15,3.55,5.63,7.63,top+.121):
                m.box(p+Z*z,(.253,.253,.099),'DarkSteel' if z>1 else 'Yellow',.006)
                for n in (X*s,Y*k):rivet(m,p+n*.125+Z*z,n,.022,'Zinc')
            for z in (1.493,1.853):
                m.box(p+Z*z,(.23,.222,.187),'Stripe' if z>1.5 else 'Poppy',.006)
    # Front and rear braces are outside the operator's path.
    for sign in (-1,1):
        levels=[2.318,4.314,6.31,top+.214]
        for j,z in enumerate(levels):
            p=Y*b*sign+Z*z
            i_beam(m,p-X*(a+.11),p+X*(a+.108),Z,.194,colour)
            if j:
                for s in (-1,1):
                    q=Y*b*sign+Z*(levels[j-1]+.09)
                    m.solid(q+X*(a-.091)*s+Y*.037*s,p-X*(a-.091)*s+Y*.037*s,
                            .063,.087,'DarkSteel',.005,up=Y)
                    t=Y*b*sign+Z*((z+levels[j-1])*.5)
                    disk(m,t,Y,.129,.135,'Iron',14)
                    rivet(m,t+Y*sign*.068,Y*sign,.025,'Brass')
    for s in (-1,1):
        for z in (2.31,top+.212):
            i_beam(m,(a*s,-b,z),(a*s,b,z),Z,.192,colour)
        # Back of the frame carries a rung ladder and weather-resistant cable tray.
        for j in range(30):
            z=.342+j*.271
            m.pin((a*s,b+.043,z),(s*(a-.502),b+.043,z),.018,'Zinc',12)
        m.pin((s*(a-.487),b+.043,.074),(s*(a-.487),b+.043,top+.347),.031,'Flashing',14)
        m.pin((s*(a-.627),b+.034,.16),(s*(a-.627),b+.034,top+.327),.047,'DarkSteel',14)
    # The rail crosses the centre of a kingpost above the traveller.
    for j in (-1,1):
        t=X*.466*j+Z*(top+.476)
        i_beam(m,t-Y*(b+.117),t+Y*(b+.117),Z,.212,colour)
        for k in (-1,1):
            m.solid(t+Y*b*k,t+X*j*.713+Y*b*k-Z*.91,.091,.101,'Iron',.005,up=Y)
    m.box((0,0,top+.677),(1.389,1.326,.184),'DarkSteel',.023)
    disk(m,Z*(top+.781),Z,.34,.222,'Iron')
    for i in range(4):
        u=pinwheel(pi*.25+i*pi*.5)
        m.solid(u*.762+Z*(top+.722),Z*(top+1.175),.063,.055,colour,.006)
    for k in (-1,1):
        y=k*(b+.031)
        p=Vector((0,y,top-.618))
        i_beam(m,p-X*.96,p+X*.96,Z,.131,'Iron')
        for s in (-1,1):
            m.solid(p+X*.831*s,p+X*.831*s+Z*.843,.094,.093,colour,.006)
        wheel(m,p+Z*.094,Y,.452,.151,'Flashing',8)
    # Small pulley hood, in a different colour on the two banks.
    for k in range(8):
        y=-1.293+k*.37
        m.box((dimension*(a*.562),y,top+.695),(.908,.374,.07),colour,.003,rotate=(0,-dimension*.113,0))
        m.box((dimension*(a*.562),y+.177,top+.727),(.923,.029,.056),'Flashing',.002,rotate=(0,-dimension*.113,0))
    plate(m,(0,-b-.149,2.851),-Y,1.538,.754,'East' if east else 'West')
    plate(m,(0,b+.157,2.863),Y,1.538,.754,'East' if east else 'West')
    # Offset drive switchboard, weatherproof wall telephone, inspection gauge.
    console(m,Vector((-1.207,-b+.051,0)))
    m.box((1.253,-b+.051,.594),(.757,.511,1.176),'PineGreen',.012)
    m.box((1.253,-b+.051,1.192),(.813,.656,.077),'OldPlank',.006)
    rx=Part('EastExchange' if east else 'WestExchange',273)
    telephone(rx,ZERO)
    rx.finish(folder)
    m.box((1.25,-b+.373,1.638),(.899,.075,.903),'Jade',.006)
    m.box((1.25,-b+.022,2.081),(.946,.843,.07),'Iron',.008,rotate=(-.108,0,0))
    # Motor and belt guard on the far edge. The flywheel is a moving component.
    m.box((0,b-.191,.294),(2.21,.734,.584),'GreyRock',.014)
    m.lathe(X*.413+Y*(b-.209)+Z*.916,X,
            [(-.445,.267),(-.376,.299),(.312,.298),(.424,.222),(.448,.147)],'Enamel',32)
    for j in range(21):
        disk(m,X*(.063+j*.032)+Y*(b-.209)+Z*.916,X,.314,.016,'PineGreen',28)
    for s in (-1,1):
        m.solid((s*.899,b-.414,.538),(s*.899,b-.414,1.481),.166,.149,'Iron',.008)
        disk(m,X*.899*s+Y*(b-.414)+Z*1.481,Y,.131,.219,'Brass',24)
    m.pin((-1.12,b-.415,1.481),(1.12,b-.415,1.481),.045,'Chrome',18)
    for s in (-1,1):
        y=b-.678
        m.pin((-.45+s*.452,y,1.31),(-.447+s*.418,y,top-.542),.017,'Cable',10)
    m.solid((-1.19,b-.177,2.124),(1.176,b-.177,2.124),.652,.081,'Iron',.007)
    for x in (-1,1):
        p=Vector((x*(a-.096),-b-.085,2.514))
        m.solid(p,p-Y*.359,.066,.062,'DarkSteel',.006)
        disk(m,p-Y*.291+Z*.056,Z,.098,.101,'Chrome',18)
        m.oval(p-Y*.291+Z*.161,(.083,.083,.125),'Running' if x<0 else 'Stopped',16,9)
    m.finish(folder)


def mechanics(folder):
    m=Part('Flywheel')
    wheel(m,ZERO,Y,.457,.141,'Oxide',8,'Chrome')
    disk(m,ZERO,Y,.087,.164,'Bakelite',20)
    m.finish(folder,False,True)
    # Height profile and rope spacing match World/Route.h.
    x=Vector((237,-88,0))
    u=x.normalized()
    v=Z.cross(u)
    m=Part('Ropes')
    for d,drop,radius in ((0,0,.044),(.866,.49,.023),(-1.166,-.164,.018)):
        points=[]
        for i in range(101):
            t=i*.01
            z=(37.66-11.34)*t-13.6*t*(1-t)-drop*(1+4*t*(1-t))
            points.append(x*t+Z*z+v*d)
        m.sweep(points,radius,'Cable' if d else 'DarkSteel',10)
    m.finish(folder,False,False)

    # The traveller runs tangent to the cable. The hanging car stays vertical.
    m=Part('Traveller')
    for x in (-.43,.43):
        p=X*x+Z*.171
        wheel(m,p,Y,.17,.13,'Flashing',6)
        for s in (-1,1):
            m.solid(p+Y*s*.13,p+Y*s*.13-Z*.37,.096,.043,'Oxide',.006,up=Y)
            rivet(m,p+Y*s*.152,Y*s,.03,'Brass')
    for i in (-1,1):m.solid((-.54,.133*i,-.135),(.54,.133*i,-.135),.058,.113,'DarkSteel',.007)
    m.box((0,0,-.221),(.968,.437,.141),'Oxide',.009)
    disk(m,-Z*.312,Z,.133,.129,'Chrome',30)
    m.finish(folder,False,True)
    m=Part('Suspension')
    for k in (-1,1):
        q=X*.191*k
        m.pin(q,q-Z,.022,'Cable',14)
        m.pin(q+Y*.072,q+Y*.072-Z,.018,'Flashing',12)
    m.finish(folder,False,False)
    m=Part('Cage')
    m.box((0,0,-.042),(1.618,1.402,.079),'DarkSteel',.01)
    for i in range(9):flitch(m,Vector((0,(i-4)*.152,-.012)),X,1.577,.15,.044,'OldPlank',.003)
    for i in (-1,1):
        for k in (-1,1):
            p=X*.749*i+Y*.646*k
            m.solid(p-Z*.18,p+Z*2.381,.063,.071,'Yellow',.006)
            for z in (.12,.93,2.191):
                m.box(p+Z*z,(.091,.089,.111),'DarkSteel',.004)
                for n in (X*i,Y*k):rivet(m,p+n*.047+Z*z,n,.013)
            m.solid(p+Z*2.373,X*.183*i+Z*2.881,.05,.077,'DarkSteel',.005)
        for z in (.083,.552,1.031,2.32):
            m.solid((.75*i,-.673,z),(.75*i,.673,z),.058,.069,'Yellow',.004)
        for j in range(9):
            y=(j-4)*.127
            m.pin((.754*i,y,.113),(.754*i,y,1.014),.012,'DarkSteel',10)
        m.solid((-.794,.655*i,2.342),(.794,.655*i,2.342),.079,.077,'Yellow',.005)
        m.solid((-.815,.668*i,-.093),(.815,.668*i,-.093),.093,.165,'Oxide',.006)
    for z in (.111,.559,1.023):
        m.solid((-.778,.665,z),(.778,.665,z),.067,.072,'Yellow',.004)
    for j in range(11):
        x=(j-5)*.136
        m.pin((x,.656,.141),(x,.656,.985),.013,'DarkSteel',10)
    m.solid((-.269,0,2.899),(.269,0,2.899),.164,.142,'Iron',.008)
    for i in (-1,1):
        rivet(m,X*.186*i+Z*2.967,Z,.034,'Chrome')
        m.solid((.732*i,.638,2.263),(.732*i,.351,2.038),.057,.054,'Yellow',.005)
    plate(m,(0,.608,.563),-Y,.253,.253,'Danger',False)
    m.finish(folder,False,True)
    m=Part('CageDoor')
    for z in (.0,.093):
        flitch(m,Z*z,X,1.491,.058,.057,'Yellow',.006)
    for i in range(-5,6):
        m.box((.123*i,0,.046),(.047,.062,.141),'Bakelite',.002,rotate=(0,.397,0))
    m.finish(folder,False,True)


if __name__=='__main__':
    dest,_=workshop()
    terminal(dest,False)
    terminal(dest,True)
    mechanics(dest)

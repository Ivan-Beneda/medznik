"""Shore, timber crossing, water turbine and spring instruments. All units in metres."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import screw,flitch,upright,plate,disk,rivet,bulb,crate,pinwheel,print_face,roof,inset,sash
from Cableway import wheel


def crossing(folder,pier):
    m=Part('Jetty' if pier else 'Crossing',724+int(pier))
    a=11.39 if pier else 10.22
    b=1.008 if pier else 1.503
    count=105 if pier else 94
    pitch=a*2/count
    # Planks and iron dogs across four longitudinal stringers.
    for i in range(count):
        x=-a+pitch*(i+.5)
        z=-.042+m.rng.uniform(-.003,0)
        e=b+m.rng.uniform(.064,.091)
        m.solid((x,-e,z),(x,e,z),pitch-.004,.084,
                m.rng.choice(['Hewn','OldPlank','AgedPine','OldPlank','Creosote']),.004)
        for k in (-1,1):
            rivet(m,Vector((x+.036*k,k*(b-.163),z+.043)),Z,.0095,'Iron')
    for k in (-1,1):
        for f in (.39,.88):
            flitch(m,Vector((0,k*b*f,-.238)),X,a*2,.193,.318,'Creosote')
        for z in (.148,1.017):
            flitch(m,Vector((0,k*b,z)),X,a*2,.127,.108,'OldPlank' if pier else 'Jade')
        for i in range(13):
            x=(i-6)*(a-.211)/6
            p=X*x+Y*b*k
            if (i%2==0):
                m.pin(p-Z*(6.78 if pier else 4.586),p+Z*1.179,.122,'Creosote',12,rb=.096)
                disk(m,p+Z*1.154,Z,.104,.045,'Flashing',14)
                disk(m,p+Z*.79,Z,.113,.087,'Whitewash' if pier else 'Poppy',14)
                m.solid(p-Z*.408,p+Z*.89,.139,.127,'Hewn',.009,up=Y)
                m.solid(p-Z*.564,p-Y*b*k-Z*.564,.202,.299,'OldPlank',.012)
            else:
                upright(m,p+Z*.443,1.168,.124,.119,'Hewn',.006)
            for z in (.143,1.019):rivet(m,p+Z*z-Y*k*.124,-Y*k,.015)
            if i<12:
                to=p+X*(a-.211)/6
                if pier:
                    points=[lerp(p,to,j/9)+Z*(.675-.106*sin(pi*j/9)) for j in range(10)]
                    m.sweep(points,.016,'Strap')
                else:
                    for side in (-1,1):
                        m.solid(p+Y*side*.029+Z*(.573+side*.399),
                                to+Y*side*.029+Z*(.573-side*.399),.048,.079,'Hewn',.004,up=Y)
                if i%2==0:
                    m.solid(p-Z*1.704,to-Z*.342,.122,.113,'Creosote',.007)
                    m.solid(to-Z*.342,to+X*(a-.211)/6-Z*1.704,.122,.113,'Creosote',.007)
    if pier:
        flitch(m,X*(a-.078)+Z*.737,Y,b*2,.127,.084,'Hewn')
        # Numbered freight crate and copper manifest clip on the lake side.
        q=Vector((8.031,.578,0))
        crate(m,q+Z*.416,(1.107,.606,.826),'PineBoard',True,'Iron')
        plate(m,q-Y*.311+Z*.577,-Y,.484,.241,'Supplies',False)
        p=q-X*.143+Z*.851
        m.box(p,(.386,.44,.026),'Leather',.003)
        print_face(m,p+Z*.015,-X,Y,.343,.412,'LedgerInk')
        m.box(p+Y*.165+Z*.019,(.175,.041,.016),'Brass',.002)
        for j in range(6):
            m.torus(X*(8.291+.018*j)+Y*.572+Z*(.851+.027*j),Z,.161,.015,'Strap')
        for k in (-1,1):
            p=X*(k*2.821)+Y*-1.085+Z*.684
            m.torus(p,Y,.362,.069,'Orange',44,12)
            for i in range(4):
                t=pi*.25+i*pi*.5
                d=Z*sin(t)+X*cos(t)
                m.pin(p+d*.363+(X*sin(t)-Z*cos(t))*.052,p+d*.363-(X*sin(t)-Z*cos(t))*.052,
                      .072,'Ivory',16,edge=.003)
            m.torus(p,Y,.468,.011,'Strap',44,8)
            m.pin(p+Z*.391,p+Y*.121+Z*.341,.021,'Iron',10)
    m.finish(folder)


def skiff(folder):
    m=Part('Skiff',88)
    # Bronze rowlocks, clinker laps and a tucked rope fender.
    stations=[(-2.282,.204,.174),(-1.708,.611,.084),(-1.071,.741,.03),
              (.13,.779,.005),(1.136,.641,.093),(1.822,.331,.164),(2.358,.029,.325)]
    for s in (-1,1):
        for i in range(1,len(stations)):
            a,b=stations[i-1:i+1]
            def sample(section,j):
                x,w,h=section
                f=j/6
                return X*x+Y*w*s*(.17+.83*f**.53)+Z*(-.208+f*.714+h)
            for j in range(6):
                p,q,r,t=sample(a,j),sample(b,j),sample(b,j+1),sample(a,j+1)
                mat='Maroon' if j<2 else 'Jade' if j==5 else 'OldPlank'
                m.panel(p,q,r,t,mat)
                m.panel(t,r,q,p,'AgedPine')
                m.pin(t,r,.018 if j<5 else .042,'Ivory' if j==5 else mat,10)
            if s==1:
                x,w,h=a
                xx,ww,hh=b
                p=X*x+Z*(-.208+h)
                r=X*xx+Z*(-.208+hh)
                m.panel(p-Y*w*.17,r-Y*ww*.17,r+Y*ww*.17,p+Y*w*.17,'Hewn')
                m.panel(p+Y*w*.17,r+Y*ww*.17,r-Y*ww*.17,p-Y*w*.17,'Hewn')
    for i in (-1,1):
        x=-.174+.852*i
        m.solid((x,-.65,.343),(x,.65,.343),.273,.041,'AgedPine',.006)
        m.pin((x,.407,.124),(x,.407,.335),.037,'Hewn',10)
    for y in (-.287,.195):
        m.pin((-1.71,y,.424),(1.038,y,.426),.024,'PineBoard',14)
        flitch(m,Vector((1.222,y,.426)),X,.51,.168,.026,'PineBoard',.005)
    m.box((-2.277,0,.419),(.046,.391,.526),'OldPlank',.006)
    m.pin((2.361,0,.002),(2.361,0,.884),.048,'Hewn',14)
    m.finish(folder,False,True)


def gauge(m,p):
    m.box(p-Z*.538-Y*.089,(.468,.268,1.143),'Enamel',.014)
    disk(m,p,Y,.254,.133,'DarkSteel',48)
    m.collar(p+Y*.076,Y,.208,.246,.048,'Brass',n=56,edge=.004)
    print_face(m,p+Y*.074,X,Z,.435,.435,'SluiceInk')
    for j in range(8):
        a=tau*j/8
        screw(m,p+Y*.104+(X*cos(a)+Z*sin(a))*.228,Y,.009,'Chrome')
    disk(m,p+Y*.098,Y,.037,.086,'Brass',24)
    disk(m,p+Y*.137,Y,.021,.017,'Number',16)
    q=p-Z*.484+Y*.11
    m.pin(q-Y*.108,q+Y*.168,.049,'Iron',18)
    plate(m,p-Z*.863+Y*.053,Y,.327,.16,'Power',False)


def control(folder):
    m=Part('HandWheel',47)
    wheel(m,ZERO,Y,.241,.039,'Poppy',6,'Poppy')
    m.pin(X*.202+Y*.001,Y*.106+X*.202,.019,'Bakelite',14,edge=.0031)
    disk(m,Y*.105+X*.202,Y,.014,.006,'Chrome',16)
    disk(m,Y*.035,Y,.042,.022,'Brass',28)
    for i in range(6):
        a=tau*i/6
        screw(m,Y*.047+(X*cos(a)+Z*sin(a))*.031,Y,.0052,'Bolt')
    m.finish(folder,False,True)
    m=Part('ScaleHand')
    m.solid(-Z*.061,Z*.17,.014,.006,'Poppy',.001,up=Y)
    m.solid(-Z*.046,Z*.104,.027,.005,'Poppy',.001,up=Y)
    disk(m,ZERO,Y,.027,.009,'Poppy',20)
    m.finish(folder,False,False)
    m=Part('SluiceBox',27)
    # Relative to the bridge deck at the intake, looking north.
    q=Vector((0,-1.207,1.382))
    gauge(m,q)
    m.solid((0,-1.309,-.409),(0,-1.309,1.416),.27,.18,'Iron',.009)
    m.solid((-.29,-1.257,.201),(.28,-1.257,.201),.179,.094,'Flashing',.005)
    m.sweep([q+Vector((x,y,z)) for x,y,z in [(0,-.183,-.391),(.317,-.183,-.391),
             (.396,-.312,-.391),(.521,-.748,-.416),(.692,-1.065,-.547),
             (1.721,-1.08,-.694),(2.078,-1.233,-.783)]],.047,'Iron',14)
    m.finish(folder)
    spring(folder)


def spring(folder):
    # The field instrument is a local assembly in XZ. Y faces its user.
    # A separate moving handle, stream, visible silt and liquid surface are
    # fitted by Waterworks.cpp for each of the three graduated cylinders.
    m=Part('Pump',107)
    m.box((0,0,.026),(1.119,.946,.119),'GreyRock',.031)
    m.box((0,-.051,.26),(.86,.619,.425),'Jade',.019)
    m.box((0,-.101,.765),(.753,.453,.766),'Enamel',.022)
    for k in (-1,1):
        p=X*k*.351-Z*.061-Y*.207
        m.pin(p,p+Z*2.186,.042,'DarkSteel',16)
        m.pin(p+Z*.302,p+Z*1.771,.047,'RedLead',20)
        disk(m,p+Z*1.095,Z,.053,.138,'OptBrass',18)
        m.solid(p+Z*.928,p+Z*.919+Y*.598,.061,.061,'Iron',.006)
        m.solid(p+Z*.713,p+Z*.871+Y*.496,.043,.051,'Iron',.005)
        m.solid(p+Z*1.661,p+Z*1.661+Y*.589,.048,.048,'Flashing',.004)
        m.box((k*.318,.216,1.278),(.039,.344,.622),'Enamel',.005)
    m.box((0,.079,1.299),(.663,.095,.624),'Enamel',.009)
    m.box((0,.132,1.307),(.579,.024,.529),'Milk',.005)
    m.box((0,.242,.995),(.683,.387,.096),'DarkSteel',.009)
    m.box((0,.229,1.636),(.714,.404,.048),'Jade',.006)
    m.box((0,.212,.789),(.775,.331,.172),'Enamel',.013)
    m.box((0,.237,.875),(.686,.263,.047),'DarkSteel',.005)
    for j in range(32):
        m.box((.0211*(j-15.5),.255,.902),(.014,.229,.016),'OptChrome',.002)
    for i in (-1,0,1):
        a=X*(.171*i)+Y*.295+Z*1.133
        # Contrasting strips behind each tube give sediment a clear edge.
        m.box(a-Y*.136+Z*.146,(.128,.013,.356),'Pearl',.0024)
        for k in (-1,1):m.box(a-Y*.124+X*(k*.057)+Z*.146,(.007,.014,.339),'OptArc',.002)
        for j in range(18):
            r=a-Z*.012+Z*(j*.019)+Y*(-.119)
            m.box(r,(.114,.0022,.0033),'OptBlack')
        # Volumetric scale, marks on the glass, physical target band.
        label=a+X*.063+Y*.035+Z*.150
        m.box(label-Y*.007,(.046,.012,.332),'OptSoot',.002)
        print_face(m,label+Y*.0005,X,Z,.043,.32337,'SamplerInk')
        for k in (-1,1):screw(m,label+Z*(k*.161),Y,.0024,'OptBrass')
        for j in range(21):
            p=a+Z*(.015*j)+Y*.038+X*.024
            m.box(p,(.016 if j%5 else .026,.0014,.00145),'OptBlack' if j!=15 else 'Poppy')
        for t in (.203,.247):
            m.torus(a+Z*t,Z,.0368,.00121,'Poppy',32,6)
        # Clamped cast base, drain underneath, retaining claw and pipe.
        disk(m,a-Z*.044,Z,.027,.093,'OptChrome',32)
        disk(m,a-Z*.057,Z,.032,.017,'OptBrass',32)
        disk(m,a-Z*.016,Z,.042,.022,'OptRubber',32)
        disk(m,a-Z*.004,Z,.047,.009,'Brass',32)
        for k in (-1,1):
            m.pin(a+X*(k*.041)-Z*.005,a+X*(k*.041)+Z*.317,.00275,'Chrome',10)
            disk(m,a+X*(k*.041)+Z*.322,Z,.0057,.011,'Brass',8)
        m.collar(a+Z*.318,Z,.032,.046,.013,'OptChrome',36,.002)
        for j in range(i+2):
            # One, two and three engraved strokes double as colour-free IDs.
            m.box(a+X*(.012*(j-(i+1)*.5))+Y*.001-Z*.114,(.005,.014,.036),'Pearl',.0009)
        q=a+Z*.382
        d=m.rng.uniform(-.004,.003)
        m.sweep([q+Vector(v) for v in [(d,-.419,-.419),(d,-.398,-.09),(.0,-.317,.016),
                 (.0,-.095,.016),(.0,-.038,.001),(.0,-.003,-.012)]],.013,'OptBrass',19)
        m.lathe(q,Z,[(-.036,.009),(-.019,.011),(-.012,.02),(.014,.024),(.046,.016),
                     (.054,.016)],'Brass',28)
        disk(m,q-Z*.038,Z,.0074,.005,'OptRubber',16)
        disk(m,q+Y*.018,Y,.018,.018,'OptChrome',10)
        disk(m,q+Y*.032,Y,.011,.015,'OptSoot',14)
        # Upper tubing and joints continue to the back of the gauge.
        rb=a-Y*.409+Z*.419
        m.pin(rb,rb-Z*1.155,.017,'Bronze',16)
        disk(m,rb-Z*.291,Z,.021,.047,'Flashing',14)
        c=a-Z*.473
        m.lathe(c,Z,[(.003,.045),(.014,.048),(.151,.046),(.165,.026),
                     (.179,.017),(.204,.017)],'Bottle',18)
        disk(m,c+Z*.091,Z,.049,.062,'Sheet',18)
        disk(m,c+Z*.21,Z,.026,.014,'Brass',16)
    for k in (-1,1):
        for h in (1.001,1.577):
            screw(m,Y*.389+X*(k*.318)+Z*h,Y,.008,'OptChrome')
    plate(m,(0,-.112,1.867),Y,.801,.394,'Spring')
    m.box((0,-.136,2.129),(1.071,.742,.106),'RedLead',.013,rotate=(-.112,0,0))
    m.finish(folder)

    m=Part('Tap')
    disk(m,ZERO,Y,.016,.018,'OptBrass',24)
    m.solid(-X*.048,X*.047,.018,.016,'Poppy',.0036)
    for i in (-1,1):
        m.oval(X*(i*.042),(.019,.011,.013),'Poppy',15,9)
    screw(m,Y*.009,Y,.0075,'OptChrome')
    m.finish(folder,False,False)

    # Glass and liquid use independent translucent layers. One litre in a
    # 300 mm span has a nominal inner radius of 32.57 mm.
    m=Part('Vessel')
    m.lathe(ZERO,Z,[(0,.0349),(.004,.0362),(.306,.0362),(.312,.0374),
            (.315,.0366),(.315,.0326),(.303,.0326),(.004,.0326)],'Borosilicate',44,False)
    m.torus(Z*.311,Z,.035,.0026,'Borosilicate',44,9)
    m.finish(folder,False,False)
    m=Part('Suspended')
    m.lathe(ZERO,Z,[(.0,.0325),(.295,.0325),(.3,.0324),(.298,.029),
                    (.297,.021)],'SampleFluid',40)
    m.finish(folder,False,False)
    m=Part('Silt')
    m.lathe(ZERO,Z,[(0,.0317),(.235,.032),(.259,.030),(.276,.021),(.282,.011)],'Sediment',28)
    for j in range(57):
        t=tau*m.rng.random()
        r=.027*m.rng.random()**.5
        p=Vector((cos(t)*r,sin(t)*r,m.rng.uniform(.25,.283)))
        m.oval(p,(.0022,.0031,.017),'Sediment' if j%2 else 'Sheet',7,5)
    m.finish(folder,False,False)
    m=Part('Runlet')
    m.lathe(ZERO,-Z,[(0,.0063),(.036,.0051),(.103,.004),(.149,.0037),
                     (.216,.0036),(.295,.0033),(.346,.003)],'JetGlass',13)
    m.finish(folder,False,False)




def wheelhouse(folder):
    m=Part('Wheelhouse',587)
    # Transient framework at the inflow. Coordinates relative to the intake deck.
    for x in (.873,3.966,6.746):
        for y in (-2.116,-5.867):
            m.box((x,y,-1.843),(.544,.623,4.533),'GreyRock',.044)
            upright(m,Vector((x,y,1.153)),2.396,.227,.232,'Creosote')
            m.solid((x-.179,y,.363),(x+.18,y,.363),.292,.143,'DarkSteel',.007)
    for y in (-1.995,-5.962):
        flitch(m,Vector((3.838,y,2.241)),X,6.769,.169,.227,'Siding')
        for x in (.893,3.911,6.729):
            m.solid((x,y,1.46),(x+(-.749 if x>4 else .789),y,2.238),.127,.127,'Hewn',.009)
    for x in (3.987,6.741):
        m.solid((x,-6.198,-1.529),(x,-1.718,-1.529),.419,.458,'Creosote',.011)
        m.pin((x-.414,-3.968,-1.312),(x+.414,-3.968,-1.312),.227,'Iron',24)
    m.pin((2.285,-3.968,-1.312),(7.181,-3.968,-1.312),.116,'DarkSteel',22)
    for i in range(11):
        x=.534+i*.662
        m.solid((x,-6.337,2.583),(x,-1.632,2.492),.085,.134,'Hewn',.005)
        m.solid((x,-6.337,2.674),(x,-1.632,2.58),.665,.063,'Oxide',.002)
        m.solid((x+.326,-6.337,2.716),(x+.326,-1.632,2.625),.024,.071,'RedLead',.002)
    m.box((2.341,-3.909,-1.846),(2.972,3.806,3.988),'GreyRock',.018)
    m.box((2.361,-3.919,1.048),(2.658,2.988,1.793),'Jade',.024)
    for j in range(13):
        m.box((2.347,-2.39,.682+j*.079),(2.186,.104,.042),'PineGreen',.004,rotate=(-.167,0,0))
    plate(m,(2.328,-2.296,1.477),Y,1.382,.653,'Power')
    plate(m,(3.386,-2.296,.857),Y,.413,.413,'Danger',False)
    m.sweep([Vector(v) for v in [(3.424,-3.614,.705),(3.935,-3.61,.705),
             (4.257,-3.791,.714),(4.421,-4.05,.678),(4.598,-4.582,.554),
             (5.446,-5.98,.327),(5.512,-6.376,-.606)]],.129,'Iron',22)
    for j in range(5):disk(m,Vector((3.716+.052*j,-3.61,.705)),X,.161,.021,'Flashing',22)
    m.finish(folder)

    m=Part('Turbine',134)
    for k in (-1,1):
        wheel(m,X*.883*k,X,1.794,.108,'Creosote',12,'Iron')
        m.collar(X*.903*k,X,1.762,1.91,.132,'Iron',52,.006)
    for j in range(24):
        a=tau*j/24
        u=Y*cos(a)+Z*sin(a)
        v=Y*sin(a)-Z*cos(a)
        p=u*1.753
        m.solid(p-X*.876,p+X*.876,.094,.392,'OldPlank',.009,up=u)
        m.solid(p-X*.878-u*.177+v*.061,p+X*.878-u*.177+v*.061,.157,.046,'Hewn',.007,up=u)
        for k in (-1,1):
            rivet(m,p+X*.824*k+u*.199,u,.016)
    m.finish(folder,False,True)


if __name__=='__main__':
    dest,single=workshop()
    if not single:
        crossing(dest,True)
        crossing(dest,False)
        skiff(dest)
        wheelhouse(dest)
    control(dest)

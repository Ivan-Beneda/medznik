"""Mechanical model for the imaginary T-7 instrument shown at a station.

The table rotates in the horizontal plane. The telescope bends about the
transverse trunnion axis. The annular scale is UV-registered in real degrees.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp,workshop
from Joinery import print_face

BLACK='OptSoot'
FEET='OptRubber'
PAINT='OptCeramic'
DARK='OptJade'
ALLOY='OptChrome'
GOLD='OptBrass'
RED='OptCoral'


def direction(a):
    return Y*sin(a)-X*cos(a)


def screw(m,p,d,r=.002):
    axis,side,up=basis(d,twist=m.rng.random()*pi)
    m.pin(p-axis*.00038,p+axis*.00093,r,ALLOY,14,edge=.00032)
    tip=p+axis*.00097
    m.solid(tip-side*(r*.69),tip+side*(r*.69),.00029,.00021,BLACK,up=d)


def knurl(m,c,d,r,w,base=BLACK,high=FEET,count=48,span=.00072):
    m.pin(c-d*(w*.5),c+d*(w*.5),r,base,48,edge=.00078)
    _,a,b=basis(d)
    for k in range(count):
        q=cos(tau*k/count)*a+sin(tau*k/count)*b
        p=c+q*r
        m.solid(p-d*(w*.396),p+d*(w*.396),span,span*.81,high,.00011,up=q)


def turned(m,c,a,r,w,mat):
    m.pin(c-a*(w*.5),c+a*(w*.5),r,mat,48,edge=.00071)


def scale(folder):
    m=Part('HorizontalCircle',872)
    m.lathe(ZERO,Z,[(-.096,.099),(-.095,.108),(-.093,.109),
            (-.076,.086),(-.074,.085),(-.072,.083)],GOLD,168)
    # Row ends lie half a degree beyond a whole degree mark, so that
    # a multiple of ten cannot be clipped by the UV seam.
    for row in range(2):
        def tick(i,lower):
            p=direction(radians(-5.5+row*180+i))
            return p*(.1097 if lower else .0867)-Z*(.093 if lower else .076)
        for k in range(180):
            l,r=k/180,(k+1)/180
            t,b=(row+.018)*.5,(row+.982)*.5
            m.panel(tick(k,True),tick(k,False),tick(k+1,False),tick(k+1,True),
                    'GraduationInk',((l,b),(l,t),(r,t),(r,b)))
    m.collar(-Z*.094,Z,.101,.1108,.0028,GOLD,180,.0004)
    m.collar(-Z*.075,Z,.08,.087,.0023,ALLOY,150,.00035)
    m.finish(folder,False,False)


def tripod(folder):
    m=Part('Vernier',209)
    # Surveyor's levelling head and fixed read-out bridge.
    m.lathe(ZERO,Z,[(-.178,.047),(-.161,.082),(-.153,.093),(-.141,.093),
        (-.137,.077),(-.123,.067),(-.121,.079),(-.109,.081),(-.107,.097),
        (-.105,.106),(-.099,.106),(-.097,.097)],DARK,108)
    for i in range(3):
        q=direction(tau*i/3+pi/3)
        knob=.073*q-.126*Z
        turned(m,knob,Z,.013,.039,GOLD)
        knurl(m,knob,Z,.021,.013,BLACK,BLACK,48,.0012)
        m.solid(.295*q-.632*Z,.072*q-.153*Z,.036,.047,'PineBoard',.005,up=q)
        m.solid(.123*q-.244*Z,.073*q-.154*Z,.041,.052,ALLOY,.004,up=q)
        m.collar(.077*q-.157*Z,q,.004,.012,.019,GOLD,14,.001)
    for y in (-.042,.042):
        m.box((- .065,y,-.021),(.015,.021,.096),PAINT,.004)
    m.lathe(ZERO,Z,[(-.073,.052),(-.071,.079),(-.069,.085),
        (-.063,.085),(-.061,.079),(-.059,.078),(-.055,.073)],DARK,120)
    m.collar(-Z*.065,Z,.08,.086,.0054,ALLOY,120,.00074)
    # A red witness edge indicates the current bearing on the engraved circle.
    p=-X*.083-Z*.071
    m.box(p,(.019,.025,.007),BLACK,.0012)
    for k in (-1,1):
        screw(m,p+Y*(k*.008)+Z*.0035,Z,.0024)
    m.solid(p-Z*.001,p-X*.0094-Z*.007,.0031,.0026,RED,.00025)
    m.box((-.075,0,-.045),(.013,.083,.027),BLACK,.0022)
    print_face(m,Vector((-.0818,0,-.045)),Y,Z,.078,.025,'SerialInk')
    for s in (-1,1):
        side=Y*s
        # The cast thread guard and support fork wrap the transverse axle.
        p=side*.059
        m.solid(p-Z*.066,p-Z*.018,.047,.079,PAINT,.007,up=X)
        m.solid(p-Z*.048,p+Z*.009,.046,.069,PAINT,.006,up=X)
        turned(m,p,side,.036,.044,PAINT)
        turned(m,p+.026*side,side,.032,.012,BLACK)
        turned(m,p+.033*side,side,.029,.006,ALLOY)
        turned(m,p+.037*side,side,.027,.005,DARK)
        for i in range(6):
            a=tau*i/6
            screw(m,p+.0396*side+(X*cos(a)+Z*sin(a))*.023,side)
        if s>0:
            turned(m,.105*side,side,.012,.022,ALLOY)
            knurl(m,.119*side,side,.023,.02,BLACK,FEET,64,.00136)
            turned(m,.13*side,side,.019,.004,ALLOY)
        else:
            turned(m,.101*side,side,.021,.009,GOLD)
            turned(m,.107*side,side,.017,.007,BLACK)
            m.box((-.04,-.083,0),(.059,.026,.043),DARK,.004)
            turned(m,Vector((-.08,-.083,0)),X,.018,.024,GOLD)
            knurl(m,Vector((-.096,-.083,0)),X,.019,.019)
            turned(m,Vector((-.108,-.083,0)),X,.014,.006,ALLOY)
            glass=Vector((-.112,-.083,0))
            turned(m,glass,X,.012,.003,'OptViolet')
            m.collar(glass-X*.002,X,.012,.015,.006,BLACK,36,.0006)
        screw(m,Vector((-.04,s*.059,-.035)),-X,.003)
    # Tangent adjustment, lock, and two graduated spirit level windows.
    p=Vector((-.053,.088,-.045))
    m.box(p,(.054,.031,.028),DARK,.004)
    turned(m,p-X*.022,X,.013,.042,ALLOY)
    knurl(m,p-X*.048,X,.017,.02,BLACK,FEET,42,.001)
    turned(m,p-X*.059,X,.013,.006,ALLOY)
    turned(m,p-X*.064,X,.009,.005,DARK)
    screw(m,p-X*.0664,-X,.0035)
    turned(m,p+Z*.017,Z,.008,.01,GOLD)
    m.solid(p+Z*.022,p+Z*.022+Y*.037,.012,.008,RED,.001)
    q=Vector((-.054,-.074,-.039))
    m.box(q,(.041,.039,.026),DARK,.005)
    turned(m,q+Z*.013,Z,.017,.003,GOLD)
    turned(m,q+Z*.015,Z,.014,.003,'OptArc')
    m.torus(q+Z*.017,Z,.008,.00072,BLACK,32,6)
    m.oval(q+Z*.017,(.0056,.0056,.0017),'Whitewash',20,8)
    m.finish(folder,False,False)


def telescope(folder):
    m=Part('Eyepiece',268)
    m.lathe(ZERO,X,[(-.12,.021),(-.109,.027),(-.084,.028),
        (-.071,.031),(-.063,.032),(-.049,.032),(-.044,.034),
        (.057,.034),(.063,.036),(.111,.036),(.127,.04),
        (.144,.04),(.152,.042)],DARK,84)
    turned(m,Y*0,Y,.018,.122,GOLD)
    turned(m,-X*.041,X,.035,.01,PAINT)
    m.collar(-X*.067,X,.029,.034,.005,GOLD,80,.001)
    m.collar(X*.065,X,.032,.038,.006,ALLOY,72,.0008)
    knurl(m,X*.089,X,.038,.036,BLACK,FEET,100,.00136)
    m.collar(X*.111,X,.032,.038,.005,GOLD,72,.0008)
    m.collar(X*.161,X,.039,.043,.028,BLACK,80,.0011)
    turned(m,X*.156,X,.039,.007,'OptViolet')
    # Rear focus, rubber hood with a scuffed lip and a recessed coated lens.
    turned(m,-X*.101,X,.029,.026,PAINT)
    m.collar(-X*.114,X,.026,.03,.004,ALLOY,84,.00056)
    knurl(m,-X*.127,X,.032,.023,BLACK,FEET,92,.00113)
    m.collar(-X*.138,X,.024,.032,.004,GOLD,84,.00045)
    m.lathe(ZERO,X,[(-.153,.022),(-.15,.027),(-.127,.027)],BLACK,80)
    for i in range(3):
        m.torus(-X*(.143+.0031*i),X,.0272,.00138,FEET,84,8)
    m.lathe(-X*.148,-X,[(0,.027),(.005,.029),(.009,.034),
        (.014,.038),(.018,.038),(.021,.036),(.021,.031),(.019,.029),
        (.012,.026),(.008,.021),(.003,.019)],FEET,92,False)
    m.collar(-X*.151,X,.0164,.021,.008,GOLD,80,.00081)
    m.collar(-X*.155,X,.0159,.019,.003,BLACK,84,.00038)
    m.oval(-X*.153,(.0032,.0167,.0167),'OptViolet',40,24)
    for index in range(2):
        m.sweep([Vector((-.1562,.011*cos(a),.011*sin(a))) for a in
                 [1.01+.64*index+.037*i for i in range(17)]],.00049,'OptArc',7)
    # Open, non-magnifying quick sight on the barrel.
    m.box((.013,0,.037),(.18,.011,.008),BLACK,.0015)
    m.collar(-X*.063+Z*.047,X,.0064,.0084,.0068,BLACK,24,.00046)
    m.box((.098,0,.044),(.005,.0027,.012),BLACK,.00024)
    m.oval((.098,0,.048),(.002,.002,.0017),RED,10,5)
    m.finish(folder,False,False)


def imprint(m,c,n,dye):
    side=n.cross(Z)
    r=.101
    points=[]
    for i in range(120):
        angle=-tau*i/120
        a,b=cos(angle),sin(angle)
        points.append((m.v(c+(side*a+Z*b)*r),(.5+.5*a,.5-.5*b)))
    center=m.v(c)
    for i in range(120):
        a,b=points[i],points[(i+1)%120]
        m.face((center,a[0],b[0]),((.5,.5),a[1],b[1]),dye)


def stamp(folder,first):
    m=Part('FirstStamp' if first else 'LaterStamp',308+(1 if first else 7))
    dye=GOLD if first else ALLOY
    name='First' if first else 'Later'
    turned(m,ZERO,X,.112,.017,dye)
    for i in range(119):
        q=Y*cos(tau*i/119)+Z*sin(tau*i/119)
        m.solid(q*.112-X*.006,q*.112+X*.006,.0025,.0011,dye,.00038,up=q)
    for side in (-1,1):
        normal=X*side
        m.collar(normal*.0081,X,.100,.109,.004,dye,104,.00061)
        m.torus(normal*.009,X,.108,.00155,dye,96,7)
        imprint(m,normal*.0091,normal,name+('SealInk' if side<0 else 'DateInk'))
        for k in (-1,1):
            p=normal*.009+Y*(k*.095)
            turned(m,p,normal,.0058,.0018,BLACK)
            m.collar(p+normal*.001,X,.0048,.0071,.0022,dye,20,.00033)
    # A retaining pawl on the outer edge catches the lock in the stone base.
    m.box((.0,0.,-.111),(.009,.037,.008),dye,.0016)
    m.finish(folder,False,False)


if __name__=='__main__':
    dest,_=workshop()
    scale(dest)
    tripod(dest)
    telescope(dest)
    stamp(dest,True)
    stamp(dest,False)

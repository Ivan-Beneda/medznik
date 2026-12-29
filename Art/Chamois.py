"""Carve a winter coat, forelegs, hooked horns and expressive facial details.

Profile dimensions are artistic approximations in metres. Only the hard details
and ear flaps are separate parts. Pelt fuses the lofts into one skinned volume.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp,np
from Pelt import dress


UMBRA=Vector((.029,.021,.015))
STRIPE=Vector((.018,.012,.007))
BONE=Vector((.497,.361,.237))


def gate(z,a,b):
    v=max(0,min(1,(z-a)/(b-a)))
    return v*v*(3-2*v)

def tinted(m,color):
    f=m.rng.uniform(.887,1.119)
    return (*(color*f),1)


def loft(m,rows,dye,paint,axis=X,u=Y,v=Z,n=38,uvscale=1.97,caps=True):
    # Rows are (distance, transverse offset, vertical offset, width and height radii).
    rings=[]
    for j,(t,y,z,w,h) in enumerate(rows):
        section=[]
        for i in range(n):
            angle=tau*i/n
            a,b=cos(angle),sin(angle)
            contour=sin(9*angle+j*.415)*.006+sin(7*angle-j*.021)*.004
            p=axis*t+u*(y+w*a*(1+contour))+v*(z+h*b*(1+contour))
            c=paint(t,a,b,p)
            section.append(m.v(p,tinted(m,c)))
        rings.append(section)
    for k in range(len(rows)-1):
        p,q=rings[k:k+2]
        du=rows[k][0]*uvscale
        dv=rows[k+1][0]*uvscale
        for i in range(n):
            j=(i+1)%n
            m.face((p[i],p[j],q[j],q[i]),[(du,i/n),(du,(i+1)/n),(dv,(i+1)/n),(dv,i/n)],dye,True)
    if caps:
        for i in (0,-1):
            order=list(range(n))
            if i==0:order.reverse()
            m.face([rings[i][k] for k in order],[(cos(k*tau/n),sin(k*tau/n)) for k in order],dye)


def trunk():
    def skin(*args):
        return UMBRA  # Temporary working shade before voxel carving.
    m=Part('Buck',788)
    loft(m,[(-.529,0,.652,.03,.063),(-.513,0,.65,.082,.104),
        (-.475,0,.64,.119,.15),(-.413,0,.637,.15,.174),(-.344,0,.64,.167,.177),
        (-.302,0,.63,.183,.182),(-.239,0,.619,.169,.186),(-.159,0,.614,.158,.197),
        (-.059,0,.605,.155,.209),(.028,0,.601,.159,.219),(.123,0,.598,.17,.223),
        (.217,0,.612,.174,.213),(.279,0,.629,.168,.199),(.342,0,.636,.146,.183),
        (.397,0,.655,.131,.143),(.438,0,.659,.084,.089),(.466,0,.668,.047,.045)],
        'Fleece',skin,n=52)
    # A short brush centred over the rump.
    m.sweep([Vector(v) for v in [(-.468,0,.722),(-.51,0,.746),(-.551,0,.732),
            (-.571,0,.706),(-.581,0,.664)]],[.032,.042,.034,.027,.009],'Fleece',14)
    yield m
    m=Part('Throat',179)
    axis=Vector((.685,0,.728)).normalized()
    loft(m,[(-.131,0,0,.097,.119),(-.092,0,0,.117,.15),(.022,0,0,.131,.163),
        (.094,0,.003,.121,.149),(.171,0,.013,.105,.139),(.25,0,.012,.093,.132),
        (.319,0,.01,.079,.114),(.367,0,0,.071,.089),(.409,0,-.013,.051,.056)],
        'Fleece',skin,axis,Y,axis.cross(Y),n=44)
    yield m
    m=Part('Head',28)
    loft(m,[(-.103,0,.009,.021,.034),(-.076,0,.014,.056,.065),
        (-.04,0,.017,.074,.084),(.01,0,.013,.087,.102),(.036,0,.01,.091,.108),
        (.069,0,.008,.088,.104),(.095,0,-.004,.079,.097),(.127,0,-.016,.071,.091),
        (.151,0,-.026,.061,.084),(.186,0,-.037,.053,.073),(.219,0,-.048,.049,.063),
        (.243,0,-.055,.046,.048),(.264,0,-.062,.037,.036),(.271,0,-.066,.022,.021)],
        'Fleece',skin,n=54,uvscale=3.12)
    yield m
    # Top and bottom widths differ on each limb. The thigh is substantially
    # deeper than the cannon. Overlaps are intentional, not rendered seams.
    for name,rows in [
        ('UpperFore',[(-.121,0,0,.024,.041),(-.075,0,0,.056,.073),(-.029,0,0,.071,.092),
           (.021,0,0,.079,.114),(.103,0,0,.063,.092),(.159,0,0,.039,.066),
           (.21,0,0,.037,.041),(.245,0,0,.019,.024)]),
        ('UpperHind',[(-.119,0,0,.024,.046),(-.075,0,0,.059,.096),(.005,0,0,.077,.131),
           (.064,0,0,.076,.135),(.128,0,0,.071,.116),(.199,0,0,.044,.068),
           (.239,0,0,.041,.056),(.274,0,0,.017,.024)]),
        ('LowerFore',[(-.039,0,0,.022,.029),(.009,0,0,.039,.049),(.069,0,0,.036,.042),
            (.142,0,0,.026,.033),(.196,0,0,.023,.026),(.229,0,0,.027,.03),(.243,0,0,.019,.022)]),
        ('LowerHind',[(-.037,0,0,.028,.032),(.027,0,0,.039,.062),(.101,0,0,.035,.057),
            (.168,0,0,.021,.041),(.221,0,0,.022,.033),(.261,0,0,.029,.035),(.287,0,0,.018,.019)]),
        ('Cannon',[(-.021,0,0,.022,.022),(.004,0,0,.027,.031),(.047,0,0,.023,.025),
            (.13,0,0,.016,.023),(.176,0,0,.022,.027),(.201,0,0,.026,.024),(.214,0,0,.016,.021)])
    ]:
        m=Part(name,98+len(name))
        loft(m,rows,'Fleece',skin,-Z,Y,X,n=21)
        yield m


def details(folder):
    m=Part('Muzzle',28)
    m.oval((.258,0,-.048),(.033,.048,.027),'WetNose',22,12,rotate=(0,.132,0))
    m.oval((.234,0,-.087),(.039,.042,.013),'Dewclaw',24,9)
    m.oval((.257,0,-.095),(.015,.028,.007),'WetNose',16,8)
    for k in (-1,1):
        m.oval((.278,k*.026,-.044),(.014,.011,.006),'Pupil',16,8,rotate=(0,.227,k*.082))
        m.sweep([Vector((x,k*y,z)) for x,y,z in
                 [(.164,.042,-.079),(.197,.047,-.082),(.226,.044,-.086),
                  (.247,.039,-.085),(.269,.011,-.085)]],.0024,'WetNose',7)
        eye=Vector((.085,k*.075,.027))
        m.oval(eye,(.026,.015,.022),'WetNose',22,13)
        m.oval(eye+Y*k*.009+X*.006,(.017,.009,.016),'Iris',18,12)
        m.oval(eye+Y*k*.017+X*.006,(.012,.003,.004),'Pupil',18,8)
        m.oval(eye+Y*k*.017+X*.013+Z*.007,(.0026,.0019,.0026),'Pearl',10,6)
        brow=[eye+Vector((.031*cos(a),k*.005,.024*sin(a))) for a in [0,.5,.89,1.35,1.91,2.52,pi]]
        m.sweep(brow,[.002,.003,.004,.005,.004,.003,.002],'Dewclaw',7)
        # Horn base rings and a hooked taper away from the animal's eye.
        points=[Vector((x,y*k,z)) for x,y,z in [(.016,.039,.079),(.024,.048,.131),
                (.041,.058,.218),(.05,.063,.272),(.049,.064,.305),(.041,.064,.326),
                (.028,.065,.336),(.011,.065,.339),(-.003,.064,.334),(-.016,.063,.322),
                (-.022,.062,.304),(-.019,.06,.287)]]
        m.sweep(points,[.023,.022,.019,.016,.014,.012,.011,.01,.009,.008,.006,.0017],'Antler',16)
        for j in range(13):
            p=lerp(points[0],points[2],.109+.061*j)
            m.torus(p,points[2]-points[0],.0229-j*.00025,.0013,'Dewclaw',14,5)
    m.finish(folder,False,True)

    for k in (-1,1):
        def ear(t,a,b,p):
            return lerp(UMBRA,BONE,gate(t,.021,.063)*gate(b,.19,.834))
        m=Part('EarR' if k==1 else 'EarL',34+k)
        axis=Vector((-.069,.091*k,.107)).normalized()
        _,u,v=basis(axis,X)
        loft(m,[(-.013,0,0,.013,.012),(.021,0,0,.023,.013),
            (.058,0,.004,.032,.011),(.095,0,.006,.028,.01),
            (.128,0,.013,.013,.008),(.149,0,.014,.003,.002)],
            'Fleece',ear,axis,u,v,n=17)
        m.finish(folder,False,False)
    m=Part('Hoof')
    m.pin((0,0,.008),(.023,0,-.036),.024,'Dewclaw',14,rb=.027)
    for k in (-1,1):
        m.oval((.033,.014*k,-.045),(.049,.014,.027),'Dewclaw',14,9,rotate=(0,.231,k*.071))
        m.oval((.034,.014*k,-.065),(.042,.014,.006),'WetNose',14,7)
        m.oval((-.021,.011*k,-.019),(.007,.006,.013),'Antler',12,7,rotate=(0,.21,0))
    m.finish(folder,False,False)


if __name__=='__main__':
    dest,only=workshop()
    if not only or 'Chamois' in only:
        dress(dest,{m.name:m for m in trunk()})
    if not only or 'details' in only:
        details(dest)

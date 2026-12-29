"""Remote records office, wildlife observation hut and trail markers."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import screw,flitch,upright,plate,disk,rivet,bulb,crate,pinwheel,print_face,roof,inset,sash
from Furniture import telephone,mug
from Traces import boot


def office(folder):
    # A small mountain archive, bolted shut, with an external telephone
    # exchange and a public register in a weatherproof hatch.
    m=Part('ArchiveHut',612)
    glass=Part('ArchiveGlass')
    p=-Y*1.829
    m.box(p-Z*.354,(5.239,3.124,.812),'GreyRock',.031)
    for n,w,d in ((Y,5.113,3.096),(-Y,5.113,3.096),(X,3.096,5.113),(-X,3.096,5.113)):
        q=p+n*d*.5
        windows=[] if n!=Y else [(-1.819,.871)]
        apertures=[(x,width,.912,2.088) for x,width in windows]
        inset(m,q,n,w,2.527,apertures,['Jade','Jade','PineGreen'],.145,13)
        for x,width in windows:
            sash(m,glass,q+X*x+Z*1.486,n,width,1.176)
        for z in (.131,2.282):
            flitch(m,q+n*.081+Z*z,n.cross(Z),w+.135,.064,.076,'Ivory',.004)
        for k in (-1,1):
            t=q+n.cross(Z)*(w*.5-.026)*k+n*.086
            m.solid(t,t+Z*2.514,.099,.091,'Ivory',.006,up=n)
            for j in range(4):rivet(m,t+n*.045+Z*(.212+.699*j),n,.011)
    for k in (-1,1):
        for j in range(17):
            t=p+X*2.539*k+Y*((j-8)*.181)
            m.solid(t+Z*2.447,t+Z*(3.624-abs(j-8)*.127),.184,.128,'Jade',.003,up=X)
        m.solid(p+X*2.554*k-Y*1.577+Z*2.439,p+X*2.554*k+Y*1.577+Z*2.439,.168,.139,'Ivory',.006)
    for i in range(-4,5):
        for k in (-1,1):
            m.solid(p+X*.696*i+Z*3.569,p+X*.696*i+Z*2.166+Y*1.963*k,.121,.113,'Siding',.007)
    roof(m,-2.974,2.974,-1.829,3.71,2.147,.71,.386,('Flashing','DarkSteel','DarkSteel'))
    for i in range(7):
        x=1.695+(i-3)*.153
        m.solid((x,-.179,.093),(x,-.179,2.091),.156,.069,'OldPlank',.004,up=Y)
    for z in (.278,1.92):flitch(m,Vector((1.696,-.122,z)),X,1.153,.069,.081,'Creosote')
    for s in (-1,1):upright(m,Vector((1.697+.564*s,-.114,1.089)),2.054,.123,.119,'Ivory',.004)
    flitch(m,Vector((1.707,-.093,1.123)),X,1.419,.085,.139,'Maroon')
    for x in (1.114,2.279):rivet(m,Vector((x,-.043,1.121)),Y,.019,'Brass')
    # Near the telephone, field carbon copies filed in numbered slots.
    m.box((-.086,-.191,1.317),(1.741,.117,1.453),'Siding',.016)
    plate(m,(.033,-.074,1.909),Y,1.114,.557,'Archive')
    m.box((-.061,.028,.861),(1.987,.476,.089),'OldPlank',.006)
    telephone(m,Vector((.435,.073,.906)))
    for i in range(4):
        x=-.77+i*.206
        m.box((x,-.026,1.183),(.184,.212,.53),'PineGreen',.009)
        for j in range(8):
            w=.166+m.rng.random()*.013
            q=Vector((x,-.028,.989+j*.056))
            m.box(q,(w,.235,.047),'Varnish',.003)
            m.box(q+Y*.114,(w*.689,.018,.036),'Brass',.002)
            m.box(q+Y*.125,(w*.51,.013,.022),'Sheet',.001)
            disk(m,q+Y*.138,Y,.009,.012,'DarkSteel',12)
    q=Vector((-.424,.169,.925))
    m.box(q,(.39,.257,.038),'Sheet',.004)
    print_face(m,q+Z*.022,Y,X,.242,.333,'LedgerInk')
    m.box((-.32,.097,1.529),(.302,.398,.073),'Siding',.005)
    m.box((-.319,.113,1.495),(.249,.341,.021),'Filament',.003)
    for i in (-1,1):
        x=i*.923
        m.solid((x,-.109,.937),(x,-.109,1.849),.071,.054,'Siding',.004)
        m.solid((x,-.108,1.538),(x,.249,2.012),.075,.061,'Siding',.004)
    m.box((0,.082,2.056),(2.017,.736,.094),'Oxide',.006,rotate=(-.083,0,0))
    # Antenna, ceramic stand-offs, chimney and a tray full of split logs.
    m.pin((-2.34,-2.016,2.04),(-2.34,-2.016,5.981),.038,'Flashing',16,rb=.023)
    for i in range(4):
        m.pin((-2.34,-2.511,5.131+i*.269),(-2.34,-1.526,5.131+i*.269),.014,'Iron',10)
    p=Vector((2.169,-2.64,2.642))
    m.pin(p,p+Z*1.921,.131,'DarkSteel',26)
    disk(m,p+Z*1.896,Z,.173,.089,'Iron')
    for s in (-1,1):
        m.pin(p+Z*1.9+X*s*.121,p+Z*2.107+X*s*.121,.011,'Flashing',10)
    disk(m,p+Z*2.104,Z,.244,.034,'Flashing')
    m.finish(folder)
    glass.finish(folder,False,False)


def lens(m,p,length=.294):
    m.lathe(p,-Y,[(-.07,.041),(-.048,.053),(-.036,.051),(.039,.042),
            (.051,.044),(.082,.045),(.089,.047),(.149,.047),
            (length-.061,.073),(length-.016,.077),(length,.076)],'DarkSteel',28)
    for t,r in ((-.041,.054),(.016,.047),(.074,.05),(length-.022,.078)):
        disk(m,p-Y*t,Y,r,.012,'Brass',28)
    disk(m,p-Y*(length+.002),Y,.063,.003,'Bottle',32)
    disk(m,p+Y*.071,Y,.034,.003,'Bakelite',26)
    for j in range(26):
        a=tau*j/26
        t=p+X*cos(a)*.046+Z*sin(a)*.046
        m.pin(t-Y*.091,t-Y*.139,.002,'Bolt',6)


def alcove(folder):
    m=Part('Lookout',733)
    # Shoulder-height observation slit on the meadow side.
    for i in (-1,1):
        for j in (-1,1):
            upright(m,Vector((i*1.518,-1.02+j*.68,1.083)),2.819,.126,.133,'Creosote')
        for k in range(13):
            m.solid((i*1.52,-1.715,.112+.178*k),(i*1.52,-.274,.112+.178*k),.097,.178,'Hewn',.009)
        flitch(m,Vector((0,-1.02+i*.684,2.25)),X,3.466,.154,.122,'Siding')
        m.solid((i*1.49,-.347,1.619),(i*.907,-.347,2.246),.113,.113,'OldPlank',.006)
    for i in range(13):
        if i not in (7,8,9):
            flitch(m,Vector((0,-1.684,.106+.188*i)),X,3.158,.102,.189,'Hewn')
    for i in range(8):
        x=-1.582+i*.452
        m.solid((x,-1.967,2.179),(x,.043,2.497),.456,.073,'DarkSteel',.003)
        m.solid((x+.201,-1.967,2.218),(x+.201,.043,2.529),.021,.067,'Flashing',.002)
    for y in (-1.308,-.706):
        flitch(m,Vector((0,y,.548)),X,2.924,.242,.069,'OldPlank')
        for i in (-1,1):
            upright(m,Vector((1.143*i,y,.226)),.614,.147,.147,'Creosote')
    flitch(m,Vector((0,-1.476,1.271)),X,2.941,.389,.072,'OldPlank')
    plate(m,(0,-.093,2.154),Y,1.112,.556,'Blind')
    crate(m,(-.933,-.692,.809),(.846,.479,.47),'Hewn')
    for i in (-1,1):
        p=Vector((-.956+i*.119,-.669,1.058))
        boot(m,p)
        # Strap-on teeth with a visible heel clasp.
        m.box(p+Z*.083,(.191,.046,.017),'Zinc',.004)
        for s in (-1,1):
            m.box(p+X*.091*s+Z*.043,(.018,.268,.044),'Flashing',.003)
            for j in range(5):m.box(p+X*.091*s+Y*(j-2)*.049+Z*.023,(.017,.019,.05),'Brass',.002)
    mug(m,Vector((.416,-1.459,1.307)))
    for i in (-1,1):lens(m,Vector((-.142+i*.079,-1.411,1.384)),.267)
    m.box((-.142,-1.521,1.381),(.099,.087,.048),'DarkSteel',.009)
    # A rolled emergency blanket and waxed bag.
    m.box((.68,-.743,.837),(.787,.372,.482),'Canvas',.041)
    m.box((.689,-.744,1.012),(.803,.413,.18),'Wool',.021)
    for i in (-1,1):m.box((.68+i*.234,-.529,.891),(.056,.026,.441),'Strap',.006)
    m.pin((.381,-.758,1.239),(.97,-.758,1.239),.142,'Blanket',24,edge=.031)
    m.finish(folder)
    m=Part('Cache',183)
    p=ZERO
    m.pin(p-Z*.417,p+Z*1.291,.118,'Hewn',14)
    for z in (.28,.346,.872):disk(m,p+Z*z,Z,.123,.051,'Orange' if z!=.346 else 'Ivory',16)
    m.box((0,0,1.129),(.687,.443,.315),'Jade',.018)
    m.box((0,-.178,1.533),(.701,.083,.526),'OldPlank',.009)
    plate(m,(0,-.106,1.578),Y,.543,.269,'Optic')
    m.box((0,0,1.297),(.651,.427,.051),'Leather',.004)
    for k in (-1,1):
        m.box((k*.287,0,1.326),(.038,.416,.072),'Brass',.004)
        m.box((k*.25,.229,1.228),(.051,.037,.113),'Brass',.003)
    lens(m,Vector((0,.138,1.379)))
    m.finish(folder)


def pathposts(folder):
    for i,name in enumerate(('TrailA','TrailB','TrailC','TrailHut','TrailMill','TrailPeak')):
        m=Part(name,396+i)
        tint='Ivory' if i<3 else 'Jade'
        m.pin(-Z*.412,Z*1.996,.072,'Hewn',12,rb=.068)
        for j in range(3):
            disk(m,Z*(.916+.109*j),Z,.076,.114,('Whitewash','Poppy','Whitewash')[j],16)
        m.pin(Z*1.942,Z*2.022,.081,'DarkSteel',12,rb=.028)
        p=Z*1.587+Y*.113
        flitch(m,p,X,1.184,.061,.377,tint,.009)
        plate(m,p+Y*.039,Y,1.127,.281,name)
        for k in (-1,1):rivet(m,p-Y*.039+X*.039*k,-Y,.018,'Brass')
        m.finish(folder)


if __name__=='__main__':
    dest,_=workshop()
    office(dest)
    alcove(dest)
    pathposts(dest)

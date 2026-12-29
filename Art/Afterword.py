"""The valley after four different rulings. Build with an empty Blender scene."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,Vector,sin,cos,tau,pi
from Joinery import plate,disk,rivet,flitch,trestle,crate,print_face
from Waymarks import inscription


def grounded(folder):
    """The winch is silent. The lower cradle carries the old cable in coils."""
    m=Part('Dismantled',705)
    # Cable on timber dunnage, with short coils bound against unwinding.
    for sign in (-1,1):
        m.box((sign*.394,0,.131),(.146,1.63,.153),'AgedPine',.009,rotate=(0,0,.047*sign))
    for k in range(13):
        for j in range(3):
            z=.222+k*.029
            radius=.676-.039*j+m.rng.uniform(-.0038,.0038)
            m.torus(Vector((.011*cos(k*1.217),.012*sin(k*.871),z)),Z,radius,.0151,'Cable',54,7)
    for k in range(4):
        direction=X*cos(.47+k*pi*.5)+Y*sin(.47+k*pi*.5)
        for offset in (-.021,.021):
            m.sweep([direction*r+Z*z+direction.cross(Z)*offset for r,z in
                     [(.569,.211),(.57,.583),(.594,.609),(.671,.604),(.703,.576),
                      (.704,.206),(.676,.183),(.584,.193),(.569,.211)]],.006,'Zinc',7)
    # Bar in the empty doorway, a flour sack and torn end of the tie.
    for sign in (-1,1):
        m.box((sign*.66,-1.56,.669),(.111,.145,1.31),'AgedPine',.008)
        m.box((sign*.66,-1.56,.083),(.361,.352,.099),'DarkSteel',.006)
        m.solid((sign*.66,-1.508,1.1),(sign*.66,-.814,.086),.073,.092,'Creosote',.005)
    m.box((0,-1.706,1.141),(1.691,.128,.213),'Ivory',.004)
    for k in range(9):
        x=(k-4)*.177
        m.solid((x-.058,-1.774,1.044),(x+.063,-1.774,1.236),.079,.011,'Poppy',up=-Y)
    for x in (-.38,.38):
        m.pin((x,-1.795,.884),(x,-1.795,1.118),.006,'Cable',6)
        rivet(m,Vector((x,-1.799,1.118)),-Y,.012)
    plate(m,(0,-1.811,.711),-Y,1.097,.379,'Closure')
    # The coarse seam and gathered corners of the final sack.
    p=Vector((.135,-.976,.058))
    m.oval(p+Z*.213,(.254,.147,.298),'Canvas',26,15,rotate=(0,.157,.21))
    for x in (-.12,.12):
        m.oval(p+X*x+Z*.068,(.173,.157,.115),'Canvas',14,8,rotate=(.17,-x,.256))
    m.sweep([p+X*x+Z*z for x,z in [(.031,.379),(.064,.506),(.078,.574),(.114,.623)]],
            [.115,.063,.052,.109],'Canvas',17)
    m.torus(p+X*.078+Z*.564,Z,.057,.009,'Leather',19,6)
    m.sweep([p+Vector(v) for v in [(.07,-.066,.571),(.027,-.117,.545),
            (-.051,-.135,.478),(-.052,-.161,.346)]],.004,'Ivory',7)
    m.finish(folder,False,False)


def supply(folder):
    m=Part('Dispensary',27)
    # Leave the passenger boarding strip clear on the centreline.
    q=Vector((.61,-1.479,.025))
    for i in range(2):
        t=q+Z*(.168+i*.347)
        crate(m,t,(.409,.34,.336),worn='PineBoard',brace=False)
        plate(m,t-Y*.188,-Y,.321,.176,'Supply',False,depth=.009)
    for i in range(3):
        at=q+Z*.706+X*((i-1)*.117)
        m.lathe(at,Z,[(-.007,.043),(.003,.051),(.118,.05),(.131,.036),(.154,.024)],'Bottle',18)
        m.collar(at+Z*.071,Z,.05,.052,.064,'Sheet',19)
        disk(m,at+Z*.161,Z,.027,.028,'Maroon',18)
    for j in range(2):
        t=Vector((-.582,-1.519+j*.382,.037))
        m.lathe(t,Z,[(-.018,.142),(.012,.158),(.319,.156),(.367,.112),(.384,.098)],'Flashing',28)
        for z in (.023,.287):m.torus(t+Z*z,Z,.156,.008,'Zinc',24,6)
        disk(m,t+Z*.389,Z,.107,.033,'DarkSteel',24)
        m.sweep([t+Y*(.137*cos(a))+Z*(.312+.233*sin(a)) for a in [k*pi/12 for k in range(13)]],
                .009,'Brass',8)
    m.finish(folder,False,False)
    # White lead seal, a twisted wire and a punched number at the west drive.
    m=Part('LeadSeal',887)
    p=Vector((-1.207,-2.131,1.263))
    m.pin(p+Y*.151,p-Y*.043,.019,'DarkSteel',12)
    m.torus(p-Y*.027,Y,.029,.006,'Iron',18,6)
    for phase in (0,pi):
        path=[p+Vector((.082*cos(a)+.002*cos(22*a+phase),-.031-.084*sin(a)+.002*sin(22*a+phase),
                        -.141-.173*sin(a))) for a in [k*tau/56 for k in range(57)]]
        m.sweep(path,.003,'Iron',7)
    center=p-Y*.121-Z*.308
    disk(m,center,-Y,.082,.021,'Stripe',36)
    for shift,ch in [(.028,'2'),(-.028,'4')]:
        inscription(m,ch,center+X*shift-Y*.013,.042,.063,-X,Z,'Number',.002)
    m.finish(folder,False,False)


def proposed(folder):
    m=Part('UpperRoute',208)
    p=Vector((-.382,.388,0))
    m.solid(p-Z*.59,p+Z*1.461,.096,.092,'PineBoard',.005)
    m.box(p+Z*1.269,(.115,.107,.339),'Ivory',.006)
    for n in range(3):
        m.box(p+Z*(1.171+.103*n),(.121,.112,.053),'Enamel',.002)
    normal=Vector((-.58,.814,0)).normalized()
    plate(m,p+normal*.106+Z*.822,normal,.459,.459,'SurveyPeg')
    m.pin(p+Z*1.431,p+Z*1.633,.019,'Brass',12)
    # Angled rag and a thread disappearing into the cairn.
    points=[]
    for k in range(11):
        u=k/10
        base=p+X*(u*.451)+Y*(.044*sin(7.*u)+.061*u)+Z*(1.521-.051*u)
        points.append((base+Z*(.081-.051*u),base-Z*(.065-.029*u)))
    for i in range(10):
        a,b=points[i]
        c,d=points[i+1]
        m.panel(a,b,d,c,'Enamel')
        m.panel(c,d,b,a,'Enamel')
    m.sweep([p+Z*.472,p+Vector((.18,-.21,.348)),Vector((.462,.19,.246))],.006,'Ivory',8)
    m.finish(folder,False,False)


def hearing(folder):
    m=Part('SealedFile',988)
    # Mounted on the boards next to the file drawers. The phone stays clear.
    c=Vector((1.626,-.091,1.462))
    m.box(c,(.609,.05,.721),'PineBoard',.008)
    print_face(m,c+Y*.0265,X,Z,.543,.687,'InquiryInk')
    for x in (-.23,.23):
        for z in (-.282,.282):
            disk(m,c+X*x+Z*z+Y*.029,Y,.012,.008,'Brass',11)
    # Two folded sheets, tied in their actual board file with red cord.
    q=Vector((-.455,.178,.966))
    for dz,mat in [(0,'Jade'),(.011,'Sheet'),(.017,'Stripe'),(.023,'Sheet'),(.031,'Jade')]:
        m.box(q+Z*dz,(.554,.275,.008),mat,.002,rotate=(0,0,.021))
    for k in (-1,1):
        q1=q+X*.136*k
        for sign in (-1,1):
            m.sweep([q1+X*(.004*sign)+Y*y+Z*z for y,z in
                     [(-.126,-.007),(-.146,.001),(-.146,.033),
                      (-.131,.04),(.13,.04),(.146,.032),(.146,-.006)]],
                     .003,'Poppy',7)
    for n in (-1,1):
        m.sweep([q+X*(.136+.059*cos(a)*n-.062*n)+Y*(.022*sin(a))+Z*(.046+.019*sin(a*.5))
                 for a in [k*tau/14 for k in range(15)]],.003,'Poppy',7)
    m.finish(folder,False,False)


if __name__=='__main__':
    dest,only=workshop()
    for model in (grounded,supply,proposed,hearing):
        if not only or model.__name__ in only:
            model(dest)

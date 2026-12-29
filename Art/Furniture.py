"""Equipment, textiles and furniture of the field station."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop, Part, X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import (screw,flitch,upright,inset,sash,plate,disk,rivet,bulb,crate,
                     trestle,pinwheel,print_face)


def telephone(m,p):
    """Portable switchboard. Four circuits, crank magneto, removable lid, coiled lead."""
    m.box(p+Z*.141,(.559,.325,.277),'PineGreen',.013)
    m.box(p+Z*.276,(.566,.336,.037),'Enamel',.006)
    m.box(p+Z*.301,(.51,.31,.027),'Bakelite',.006)
    # Punched hinge and open lid with wiring legend.
    hinge=p-Y*.156+Z*.302
    for s in (-1,1):
        m.pin(hinge+X*.137*s,hinge+X*.263*s,.008,'Brass',12)
        m.box(p+X*s*.247+Y*.161+Z*.143,(.049,.016,.278),'Brass',.002)
        for z in (.037,.238):screw(m,p+X*s*.247+Y*.171+Z*z,Y,.006)
        for k in (-1,1):
            m.box(p+X*.259*s+Y*.15*k+Z*.043,(.064,.052,.086),'DarkSteel',.005)
    m.box(hinge+Z*.166,(.566,.037,.342),'PineGreen',.009)
    m.box(hinge+Z*.173+Y*.018,(.527,.009,.308),'Enamel',.003)
    plate(m,hinge+Z*.196+Y*.026,Y,.451,.226,'Console',False)
    for i in range(4):
        x=-.159+i*.106
        q=p+X*x+Y*.034+Z*.314
        disk(m,q,Z,.029,.018,'Brass',24)
        disk(m,q+Z*.009,Z,.019,.012,'Bakelite',22)
        direction=-Y*.022+Z*.061
        m.pin(q,q+direction,.0074,'Chrome',10)
        m.oval(q+direction,(.014,.014,.017),'Poppy' if i==3 else 'Milk',12,7)
        m.box(q+Y*.062,(.067,.038,.007),'Milk',.001)
        for j in range(i+1):
            m.box(q+Y*.062+Z*.004+X*(j-i*.5)*.009,(.004,.024,.002),'Number')
        lamp=p+X*x+Y*.168+Z*.182
        disk(m,lamp,Y,.029,.018,'Chrome',24)
        m.oval(lamp+Y*.011,(.023,.012,.023),'RedLamp' if i==1 else 'Bottle',14,7)
        m.box(lamp-Z*.073,(.063,.008,.023),'Milk',.002)
    for s in (-1,1):
        m.box(p+X*(s*.081)+Y*.176+Z*.053,(.039,.019,.043),'Iron',.002)
        rivet(m,p+X*(s*.081)+Y*.185+Z*.063,Y,.008,'Brass')
    m.sweep([p+X*x+Y*y+Z*.053 for x,y in [(-.081,.18),(-.081,.217),(-.062,.236),
             (.062,.236),(.081,.217),(.081,.18)]],.009,'Bakelite',10)
    pivot=p+X*.29+Z*.148
    disk(m,pivot,X,.049,.043,'Brass',24)
    m.pin(pivot,pivot+X*.062,.012,'Chrome',12)
    m.solid(pivot+X*.061,pivot+X*.061+Y*.083+Z*.031,.018,.012,'Chrome',.002,up=X)
    arm=pivot+X*.061+Y*.083+Z*.031
    m.pin(arm,arm+X*.089,.014,'Bakelite',14,edge=.005)
    # Curved handset with earpiece grille and padded cradle.
    for s in (-1,1):
        m.box(p+X*.148*s-Y*.065+Z*.354,(.018,.092,.087),'Enamel',.004)
        for t in (-1,1):
            m.pin(p+X*.148*s+Y*(-.065+t*.041)+Z*.38,
                  p+X*.148*s+Y*(-.065+t*.041)+Z*.438,.011,'Bakelite',12)
    center=p-Y*.065+Z*.435
    points=[center+X*(.191*u)+Z*(.017-.021*u*u) for u in (-1,-.82,-.5,0,.5,.82,1)]
    m.sweep(points,[.034,.029,.023,.021,.023,.029,.034],'Bakelite',14)
    for s in (-1,1):
        q=center+X*.202*s
        m.lathe(q,Z,[(-.095,.049),(-.087,.057),(-.071,.059),(-.067,.049,'DarkSteel'),
            (-.061,.048),(-.054,.05),(-.052,.046),(-.041,.039),(-.012,.037),
            (.011,.034),(.026,.026),(.03,.017)],'Bakelite',24)
        for r in (.018,.033):m.torus(q-Z*.095,Z,r,.002,'Number',24,6)
    # A tapered helix in front of the desk. Kept off the collision path.
    lead=[center-X*.235,center-X*.321+Y*.042,center-X*.338+Y*.136-Z*.073]
    for i in range(157):
        a=tau*i/7.8
        t=i/156
        lead.append(p+X*(-.348+.013*cos(a))+Y*(.171+.018*sin(a))+
                    Z*(.342-.313*t))
    lead.extend([p-X*.327+Y*.256+Z*.017,p-X*.251+Y*.284+Z*.016,p-Y*.012-X*.303+Z*.049])
    m.sweep(lead,.0041,'Bakelite',8)
    m.sweep([p-X*.12-Y*.162+Z*.109,p-X*.16-Y*.254+Z*.046,
             p-X*.244-Y*.401+Z*.022,p-X*.255-Y*.691+Z*.069],.0064,'Cable',8)


def equipment(m,p):
    """Theodolite case. Two leather hinges, riveted cap and folded field record."""
    m.box(p+Z*.032,(.813,.581,.063),'Enamel',.014)
    m.box(p+Z*.133,(.801,.566,.21),'Enamel',.012)
    m.box(p+Z*.244,(.796,.56,.029),'Leather',.004)
    m.box(p+Z*.257,(.752,.528,.017),'Number',.003)
    for s in (-1,1):
        m.box(p+Y*s*.281+Z*.24,(.817,.021,.031),'Brass',.003)
        m.box(p+X*s*.397+Z*.241,(.018,.559,.034),'Brass',.003)
        for k in (-1,1):
            q=p+X*s*.366+Y*k*.264
            m.box(q+Z*.045,(.096,.07,.092),'DarkSteel',.011)
            m.box(q+Z*.2,(.093,.064,.073),'Brass',.007)
            rivet(m,q+Y*k*.036+Z*.191,Y*k,.008,'Chrome')
            rivet(m,q+Y*k*.036+Z*.035,Y*k,.008,'Chrome')
        m.box(p+Y*.291+X*s*.263+Z*.161,(.063,.026,.153),'Brass',.006)
        m.box(p+Y*.309+X*s*.263+Z*.171,(.047,.013,.087),'Silvery',.003)
        rivet(m,p+Y*.319+X*s*.263+Z*.161,Y,.008,'DarkSteel')
        disk(m,p+Y*.299+X*s*.119+Z*.125,Y,.032,.031,'Brass',16)
        m.pin(p+Y*.297+X*s*.119+Z*.125,p+Y*.357+X*s*.119+Z*.125,.009,'Brass',12)
    m.pin(p-X*.127+Y*.351+Z*.125,p+X*.127+Y*.351+Z*.125,.019,'Leather',18,edge=.005)
    # Slightly past vertical, resting on the stop chains.
    hinge=p-Y*.265+Z*.245
    v=Z*cos(.237)-Y*sin(.237)
    n=Y*cos(.237)+Z*sin(.237)
    lid=hinge+v*.296
    m.solid(lid-X*.407,lid+X*.407,.073,.586,'Enamel',.014,up=v)
    m.solid(lid-X*.377+n*.041,lid+X*.377+n*.041,.016,.538,'Leather',.004,up=v)
    m.solid(lid-X*.352+n*.057,lid+X*.352+n*.057,.018,.496,'Canvas',.003,up=v)
    for s in (-1,1):
        q=lid+n*.068+X*s*.312
        m.solid(q-v*.267,q+v*.267,.051,.016,'Strap',.004,up=n)
        m.pin(hinge+X*s*.396+v*.326,hinge+X*s*.396+Y*.273,.0041,'Brass',8)
        m.pin(hinge+X*s*.194,hinge+X*s*.324,.019,'Brass',14)
        for k in (-1,1):rivet(m,q+v*k*.223+n*.008,n,.006,'Chrome')
    plate(m,lid+n*.073+v*.109,n,.543,.133,'Station',True,v,.008)
    for i in range(3):
        q=lid+n*.091-v*.114+X*(i-1)*.142
        m.solid(q-v*.099,q+v*.099,.102,.056,'Leather',.008,up=n)
        m.solid(q-v*.01+n*.034,q+v*.09+n*.034,.105,.019,'Strap',.007,up=n)
        rivet(m,q+n*.042+v*.017,n,.012,'Brass')
    for s in (-1,1):
        m.box(p+X*s*.32+Z*.288,(.09,.49,.047),'Canvas',.009)
    m.pin(p-X*.291-Y*.221+Z*.356,p-X*.291+Y*.186+Z*.356,.062,'DarkSteel',32,edge=.008)
    for y in (-.123,-.072,.066,.136):
        disk(m,p-X*.291+Y*y+Z*.357,Y,.068,.025,'Brass',24)
    for y in (-.149,.148):
        m.box(p+X*.314+Y*y+Z*.312,(.103,.064,.059),'Strap',.009)
    for x in (.287,.319,.35):
        m.pin(p+X*x-Y*.191+Z*.347,p+X*x+Y*.189+Z*.347,.011,'Chrome',10)


def mug(m,p,dye='Milk'):
    m.lathe(p,Z,[(.001,.041),(.006,.051),(.103,.057),(.107,.056),
        (.107,.053),(.101,.052),(.011,.046),(.01,.012)],dye,28)
    m.torus(p+Z*.106,Z,.055,.003,'Biro',28,6)
    disk(m,p+Z*.089,Z,.052,.004,'Leather',28)
    m.sweep([p+X*x+Z*z for x,z in [(.048,.089),(.067,.093),(.081,.086),(.084,.049),
             (.081,.032),(.073,.021),(.048,.025)]],.006,'Milk',8)


def drafting(m,p):
    # Bent brass drawing compass, open to the distance in the log.
    at=p+X*.016-Y*.043+Z*.019
    for s in (-1,1):
        b=at+Y*.205+X*s*.078
        m.solid(at,b,.019,.016,'Brass',.003)
        m.pin(b,b+Y*.024,.004,'Chrome',8,rb=.0013)
    disk(m,at,Z,.024,.029,'Brass',20)
    screw(m,at+Z*.016,Z,.009)
    m.pin(at-Y*.067,at,.008,'Number',10)
    # Boxwood straightedge and millimetre scales.
    u=(X*.25+Y).normalized()
    v=Z.cross(u)
    at=p-X*.296+Z*.008
    m.solid(at-u*.265,at+u*.265,.038,.011,'PineLight',.002)
    for i in range(51):
        q=at+u*(i-25)*.01+v*.018+Z*.006
        m.solid(q,q-v*(.019 if i%5==0 else .009),.0014,.0005,'Number')
    for i in range(3):
        q=p+X*(.144+.027*i)+Y*.111+Z*(.011+.003*i)
        u=(Y+X*.049*i).normalized()
        m.pin(q-u*.181,q+u*.031,.008,('Poppy','Biro','Yellow')[i],6,smooth=False)
        m.pin(q+u*.031,q+u*.058,.008,'PineLight',6,rb=.002,smooth=False)
        m.pin(q+u*.058,q+u*.061,.002,'Graphite',6,rb=.0007)


def lamp(m,p):
    # Adjustable spring lamp. The warm point source sits below the shade.
    m.lathe(p,Z,[(0,.108),(.007,.15),(.021,.15),(.029,.121),
            (.039,.082),(.042,.041),(.104,.027)],'Enamel',32)
    a=p+Z*.106
    b=p-X*.149+Z*.512-Y*.089
    c=p+X*.218+Z*.737
    for q in (a,b,c):
        disk(m,q,Y,.039,.068,'Brass',20)
        screw(m,q+Y*.035,Y,.013)
    for q,r in ((a,b),(b,c)):
        for s in (-1,1):
            m.solid(q+Y*s*.025,r+Y*s*.025,.026,.018,'Enamel',.003,up=Y)
        along,u,v=basis(r-q)
        m.sweep([q+(r-q)*(.2+.54*i/160)+(u*cos(i*.873)+v*sin(i*.873))*.013
                 for i in range(161)],.0024,'Bolt',6)
    m.lathe(c,-Z,[(-.059,.028),(-.05,.049),(.048,.049),
            (.064,.066),(.122,.141),(.157,.151),(.161,.143,'Milk'),
            (.078,.062,'Milk'),(.037,.042)],'Enamel',36,False)
    m.oval(c-Z*.11,(.049,.049,.065),'Filament',18,9)
    m.pin(c+Z*.044,c+Z*.104,.019,'Bakelite',16)
    m.sweep([p+Vector(v) for v in [(-.06,.01,.024),(-.238,.01,.013),
            (-.355,-.243,.008),(-.346,-.356,-.061),(-.341,-.397,-.776)]],.005,'Cable',8)


def clock(m,p):
    disk(m,p,Y,.214,.073,'DarkSteel',42)
    print_face(m,p+Y*.0371,X,Z,.396,.396,'ClockInk')
    m.collar(p+Y*.045,Y,.194,.218,.019,'Brass',56,.003)
    disk(m,p+Y*.047,Y,.0075,.012,'Chrome',16)
    for i,(angle,length) in enumerate(((237,.107),(313,.155),(69,.172))):
        tip=p+Y*(.039+.002*i)
        u=X*sin(radians(angle))+Z*cos(radians(angle))
        m.solid(tip-u*.032,tip+u*length,.012-i*.004,.002,'Poppy' if i==2 else 'Number',up=Y)


def room(folder):
    desk=Part('Desk',772)
    trestle(desk,-2.047,1.391,-3.779,-2.761)
    equipment(desk,Vector((-.083,-3.111,.822)))
    lamp(desk,Vector((-1.501,-3.349,.822)))
    drafting(desk,Vector((.819,-3.156,.824)))
    mug(desk,Vector((-1.716,-2.914,.822)))
    # Profile map above the work surface. Pinned to a dark fibreboard.
    plate(desk,(.788,-3.784,1.821),Y,1.294,.647,'TimberLine',True)
    plate(desk,(-.338,-3.79,1.951),Y,.436,.547,'Calendar',True)
    for k in range(3):
        at=Vector((-1.102,-3.049,.846+.036*k))
        u=pinwheel(-.226+k*.167)
        desk.solid(at-u*.327,at+u*.327,.382,.034,'Sheet' if k!=1 else 'Canvas',.002)
        if k==2:
            print_face(desk,at+Z*.0181,u,-Z.cross(u),.593,.343,'TimberLineInk')
    for s in (-1,1):
        p=Vector((.443,-3.652,.859+s*.008))
        desk.pin(p,p+X*.693,.04,'Sheet',22,edge=.003)
        for t in (0,.692):disk(desk,p+X*t,X,.024,.004,'AgedPine',20)
        disk(desk,p+X*.344,X,.043,.039,'Strap',20)
    # Pigeonholes underneath.
    for i in range(3):
        q=Vector((-1.479,-3.11,.412+i*.148))
        desk.box(q,(.834,.614,.139),'Siding',.008)
        desk.box(q+Y*.314,(.197,.016,.072),'Brass',.006)
        desk.box(q+Y*.326+Z*.009,(.149,.013,.024),'Sheet',.002)
        desk.sweep([q+Y*.321-X*.072,q+Y*.349-X*.072-Z*.019,
                    q+Y*.349+X*.072-Z*.019,q+Y*.321+X*.072],.008,'Brass')
    # Interior lamp cord and fuse line tacked below the ceiling.
    p=Vector((.071,.102,2.447))
    bulb(desk,p,.131)
    desk.pin(p+Z*.095,p+Z*.396,.007,'Cable',10)
    disk(desk,p+Z*.371,Z,.083,.061,'Milk')
    desk.sweep([p+Vector(v) for v in [(0,0,.387),(1.513,0,.377),
                (4.412,0,.39),(4.97,-.11,.374),(5.034,-.81,.33)]],.008,'Cable')
    desk.finish(folder)

    # Removed from the open case when the player starts surveying.
    m=Part('Notebook',966)
    p=Vector((-.118,-3.078,1.103))
    u=pinwheel(.078)
    v=-Z.cross(u)
    m.solid(p-u*.174,p+u*.174,.421,.036,'Leather',.006)
    m.solid(p-u*.165+Z*.021,p+u*.165+Z*.021,.414,.019,'Sheet',.003)
    print_face(m,p+Z*.032,u,v,.326,.403,'LedgerInk')
    for i in range(13):
        m.torus(p-u*.16+v*.0283*(i-6)+Z*.008,v,.028,.0027,'Brass',18,6)
    m.solid(p+u*.089-v*.215+Z*.039,p+u*.089+v*.215+Z*.039,.013,.007,'Poppy',.001)
    m.finish(folder,False,False)

    m=Part('Exchange',7)
    trestle(m,1.961,3.789,-3.798,-2.812)
    telephone(m,Vector((2.876,-3.146,.822)))
    mug(m,Vector((2.152,-3.237,.822)),'Enamel')
    clock(m,Vector((1.684,-3.786,2.181)))
    # Telecom supply cabinet and tapering cloth-covered wire.
    m.box((3.864,-3.721,1.602),(.366,.151,.583),'Enamel',.014)
    plate(m,(3.864,-3.638,1.631),Y,.199,.199,'Danger',False)
    for j in range(4):
        p=Vector((3.740+.079*j,-3.747,1.361))
        disk(m,p,Z,.033,.194,'Brass',16)
        m.sweep([p-Z*.083,p-Z*.156-X*.008,p-Z*.171-X*.048,
                 p-Z*.174-X*(.25+.031*j),p-Z*.263-X*(.491+.032*j),
                 p-Z*.438-X*(.604+.026*j)],.0072,'Cable',8)
    for i in range(7):
        w=.031+.018*m.rng.random()
        h=.27+.087*m.rng.random()
        p=Vector((2.117+i*.063,-3.619,.822+h*.5))
        m.box(p,(w,.222,h),m.rng.choice(['PineGreen','Leather','Strap','Royal','Canvas']),.003)
        m.box(p+Y*.112-Z*h*.17,(w*.78,.006,h*.23),'Sheet',.001)
        for j in (0,1):m.box(p+Y*.114+Z*h*(.31+.041*j),(w,.004,.004),'PaleGold')
    m.finish(folder)


def heater(folder):
    m=Part('Stove',438)
    p=Vector((-4.08,-2.734,0))
    m.box(p+Z*.023,(1.285,1.205,.047),'GreyRock',.012)
    for s in (-1,1):
        for k in (-1,1):
            m.pin(p+X*s*.412+Y*k*.389+Z*.039,p+X*s*.355+Y*k*.342+Z*.246,.043,'DarkSteel',14,rb=.03)
    m.box(p+Z*.54,(.89,.811,.765),'DarkSteel',.037)
    for z in (.178,.836,.913):
        m.box(p+Z*z,(.96,.892,.053),'Iron',.009)
        m.solid(p-X*.506+Z*z+Y*.41,p+X*.506+Z*z+Y*.41,.046,.071,'DarkSteel',.009)
    for i in range(2):
        n=X if i==0 else Y
        u=n.cross(Z)
        q=p+Z*.556+n*(.444 if i==0 else .402)
        m.solid(q-u*.343,q+u*.343,.048,.429,'Iron',.017)
        m.solid(q-u*.293+n*.027,q+u*.293+n*.027,.038,.342,'Bakelite',.009)
        for s in (-1,1):
            t=q+u*.296*s
            for z in (-.18,.18):rivet(m,t+n*.031+Z*z,n,.013)
        for j in range(-4,5):
            for z in (-.167,-.112):
                t=q+u*j*.055+n*.054+Z*(z+.064)
                m.solid(t-Z*.018,t+Z*.018,.026,.008,'Embers',.002,up=n)
        arm=q+n*.088+Z*.027+u*.202
        disk(m,arm,n,.041,.092,'Brass')
        m.pin(arm+n*.041,arm+u*.138+n*.048,.013,'Chrome',12)
        m.pin(arm+u*.077+n*.046,arm+u*.169+n*.049,.022,'Bakelite',14,edge=.004)
    # A short elbow above the hotplate and cast-iron flue.
    m.sweep([p+Vector((x,y,z)) for x,y,z in [(0,-.17,.864),(0,-.17,1.321),
        (0,-.153,1.392),(0,-.08,1.504),(0,-.015,1.586),(0,0,1.689),(0,0,3.194)]],.118,'DarkSteel',24)
    for z in (1.702,2.186,2.643):
        disk(m,p+Z*z,Z,.123,.051,'Flashing')
    disk(m,p+Z*2.813,Z,.331,.031,'Iron',36)
    # A kettle, a baking plate and a poker.
    q=p+X*.194+Y*.197+Z*.951
    for i in range(4):m.torus(p-X*.181+Y*.122+Z*.941,Z,.05+i*.036,.006,'Chrome',28,6)
    m.lathe(q,Z,[(.001,.083),(.021,.11),(.123,.101),(.151,.073),(.151,.061)],'Enamel',24)
    m.lathe(q,Z,[(.151,.074),(.16,.063),(.176,.028),(.177,.018)],'Chrome',24)
    m.oval(q+Z*.182,(.022,.022,.021),'Number')
    m.sweep([q+Vector((x,0,z)) for x,z in [(-.09,.113),(-.11,.196),
        (-.093,.261),(-.052,.296),(.046,.296),(.085,.271),(.109,.201),(.086,.116)]],.011,'DarkSteel')
    m.sweep([q+Vector((x,0,z)) for x,z in [(.071,.058),(.132,.082),(.173,.113),(.207,.182),(.244,.194)]],
             [.04,.038,.034,.027,.024],'Enamel',14)
    m.pin(p+X*.486+Y*.473+Z*.059,p+X*.407+Y*.483+Z*.938,.012,'DarkSteel',10)
    m.torus(p+X*.405+Y*.483+Z*.973,Y,.047,.01,'DarkSteel',22,6)
    for j in range(3):
        for i in range(4-j):
            q=p+X*(-.214+i*.133+j*.063)+Y*.532+Z*(.107+.127*j)
            m.pin(q-X*.056,q+X*.063,.071,'Bark',10,rb=.065)
            disk(m,q+X*.064,X,.061,.003,'CutEnd',12)
    m.finish(folder)


def quilt(m,center,width,length,shade,seed,spread=.039):
    """Folded cover with a hanging front hem and arcing, stitched edges."""
    nx,ny=22,28
    rows=[]
    for j in range(ny+1):
        y=j/ny
        row=[]
        for i in range(nx+1):
            x=i/nx
            u=min(1.,x*1.206)
            drop=max(0.,x-.83)
            n=sin(9.7*x+1.83*y+seed)*cos(14.5*y-x)
            t=sin(23.*x+5*y+seed)+cos(29*y-7*x)
            tuft=.4+.34*n+.12*t
            corner=center+X*(width*(u-.5)+drop*.086)
            local=corner+Y*((y-.5)*length+n*.016)
            local+=Z*(spread*tuft-drop*1.39)
            row.append(m.v(local))
        rows.append(row)
    for j in range(ny):
        for i in range(nx):
            ind=(rows[j][i],rows[j][i+1],rows[j+1][i+1],rows[j+1][i])
            uv=[(x*width/nx,y*length/ny) for x,y in [(i,j),(i+1,j),(i+1,j+1),(i,j+1)]]
            m.face(ind,uv,'Blanket' if j in (2,4,23,25) else shade,True)
    for j in (0,ny):
        m.sweep([Vector(m.vertices[rows[j][i]]) for i in range(nx+1)],.009,'Pillow',6)


def bunks(folder):
    m=Part('Bunks',124)
    for k in range(2):
        p=Vector((-4.587,.457+2.068*k,0))
        for s in (-1,1):
            for j in (-1,1):
                u=p+X*s*.53+Y*j*.978
                m.pin(u-Z*.019,u+Z*2.231,.029,'PineGreen',16,edge=.006)
                disk(m,u+Z*2.203,Z,.034,.034,'Brass',16)
                m.pin(u+Z*.013,u+Z*.083,.037,'DarkSteel',14)
            for z in (.344,1.36,2.083):
                m.pin(p+Y*s*.979-X*.51+Z*z,p+Y*s*.979+X*.51+Z*z,.024,'Enamel',14)
                if z>1:
                    m.pin(p-X*.531-Y*s*.971+Z*z,p-X*.531+Y*s*.971+Z*z,.022,'PineGreen',14)
        for j in range(2):
            q=p+Z*(.303+.942*j)
            m.box(q,(1.061,1.936,.071),'Jade',.019)
            m.box(q+Z*.114,(1.039,1.896,.201),'Pillow',.034)
            m.oval(q-Y*.705+Z*.277,(.406,.216,.119),'Pillow',26,17,rotate=(0,.053,.141*k))
            quilt(m,q+Y*.224+Z*.218,1.073,1.375,'Wool' if j!=k else 'Canvas',k*31+j)
            m.pin(q+X*.515-Y*.978,q+X*.515+Y*.978,.024,'Enamel',14)
            for s in (-1,1):
                rivet(m,q+X*.54+Y*s*.977,X,.012,'Chrome')
        for s in (-1,1):
            m.pin(p+X*.563+Y*(.53+s*.179),p+X*.563+Y*(.53+s*.179)+Z*1.526,.018,'Flashing',12)
        for i in range(5):
            q=p+X*.563+Y*.53+Z*(.22+.256*i)
            m.pin(q-Y*.18,q+Y*.18,.015,'Flashing',12)
    # Storage bench and expedition kit opposite the measuring table.
    q=Vector((-.58,3.428,0))
    crate(m,q+Z*.28,(1.973,.698,.56),'AgedPine',False,'PineGreen')
    for j in (-1,1):
        m.box(q+X*j*.689-Y*.352+Z*.47,(.12,.024,.19),'Brass',.007)
        disk(m,q+X*j*.689-Y*.371+Z*.434,Y,.028,.023,'DarkSteel')
    roll=q+Y*.044+Z*.729+X*.39
    m.pin(roll-X*.378,roll+X*.378,.168,'Blanket',24,edge=.026)
    for s in (-1,1):
        disk(m,roll+X*.226*s,X,.17,.041,'Leather',24)
        for j in range(3):m.torus(roll+X*.38*s,X,.047+.036*j,.006,'Wool',24,6)
    pack=q-X*.507+Z*.821
    m.box(pack,(.526,.326,.503),'Canvas',.043)
    m.box(pack+Z*.194,(.569,.386,.168),'Wool',.024)
    for i in (-1,1):
        m.box(pack+X*.157*i-Y*.169-Z*.04,(.082,.031,.416),'Strap',.006)
        m.box(pack+X*.157*i-Y*.193+Z*.119,(.048,.025,.225),'Leather',.004)
        m.box(pack+X*.157*i-Y*.21+Z*.026,(.073,.024,.056),'Brass',.005)
    m.finish(folder)


if __name__=='__main__':
    dest,_=workshop()
    room(dest)
    heater(dest)
    bunks(dest)

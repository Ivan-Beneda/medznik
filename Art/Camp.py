"""Place game trails and foundations in the resampled terrain.

Run in the offline art workshop. The game reads only the resulting heightfield.
"""
import re
import numpy as np
from scipy import ndimage as ndi
from scipy.interpolate import CubicSpline
from Basin import Basin, ROOT, COUNT, RADIUS, STEP, coordinates, ease, noise, lerp

PLACES = {
    key: (int(sx),int(sy)) for key,sx,sy in
    re.findall(r'PLACE\((\w+), (-?\d+), (-?\d+)\)',
               (ROOT.parent / 'Source/Medznik/World/Places.inc').read_text(encoding='utf-8'))
}
# z, level radius, blend radius
PADS = {
    'Lodge':(11.25,8.5,16), 'Forecourt':(11.25,2.2,8.5),
    'Shed':(13.45,3.8,7.5), 'A':(7.5,3.5,8), 'B':(3.2,4.6,13),
    'C':(18.9,3.7,8), 'Signal':(1.95,2.4,6), 'Marker':(4.65,2.1,5.5),
    'Forgery':(9.4,3.0,6), 'Drive':(2.7,7.0,10.5), 'Intake':(2.52,4.5,9),
    'Trestle':(28.6,6.0,11), 'Spring':(16.8,3.8,7.5), 'Hide':(5.65,4.1,8),
    'Outpost':(6.15,5.4,9), 'Cairn':(2.7,3.4,6), 'Clearing':(19.45,2,6),
    'Ledge':(24.8,3,7), 'Scree':(25.15,3.6,8), 'Pier':(1.15,2.5,5.8),
}
# Hand-placed bends. Some boot tracks are narrower than the freight trail.
TRAILS = [
    (1.24, [(-210,151),(-192,133),(-188,115),(-169,111),'FirstView',(-139,86),
            (-127,80),(-121,74),'Forecourt']),
    (.86, [(-138,85),(-145,81),'Shed',(-146,66),(-141,60),(-135,57),(-130,54)]),
    (.98, ['Forecourt',(-121,60),(-130,54),(-126,43),(-116,36),'A']),
    (.8, ['Forecourt',(-118,59),(-109,57),(-103,51),'Pier']),
    (.84, ['A',(-99,36),(-99,43),'Pier']),
    (1.15, ['Forecourt',(-116,73),(-113,83),(-104,98),(-102,105),(-92,113),(-83,121),'Drive']),
    (.84, ['Pier',(-96,61),(-99,70),(-93,83),(-95,100),(-92,113)]),
    (1.35, ['Drive',(-61,126),(-49,120),(-41,116),'Intake',(-24,116),(-7,116),
            (8,118),(18,112),'B']),
    (1.05, ['B',(49,110),(56,102),(61,97),(71,91),(79,80),(85,68),(90,53),
            (105,51),(116,42),'Spring']),
    # A thin fishermen's trace in the lee of the east slope. It reaches
    # the survey path over the saddle, outside the unstable lakeside lip.
    (.69, ['B',(39,91),(40,75),(46,63),(47,53),(51,41),(63,35),(73,24),
           (82,21),(88,14),(96,9),(104,13),(113,7),(123,2),(131,-6)]),
    (1.05, ['Spring',(141,43),(152,38),'Trestle']),
    (.82, ['Trestle',(151,51),(157,62),(145,69),(148,77),'Scree',
           (119,95),(109,87),(95,92),(86,83),(79,80)]),
    (.96, ['Spring',(129,26),(137,14),(129,7),(131,-6),(125,-17),
           (128,-31),(117,-43),(121,-60),'Signal']),
    (1.02, ['Trestle',(165,20),(175,11),(167,-4),(179,-19),(171,-41),'Forgery',
            (177,-75),(173,-93),'Outpost']),
    (.78, ['Signal',(143,-79),(157,-71),'Forgery']),
    (1.16, ['Outpost',(156,-111),(146,-99),(136,-94),'Signal']),
    (1.12, ['Signal',(117,-94),(111,-108),(95,-112),(83,-121),'Cairn']),
    (.86, ['Cairn',(49,-112),(29,-109),(17,-115),(3,-109),(-12,-114),(-24,-112),'C']),
    (1.03, ['C',(-45,-109),(-65,-99),(-78,-87),(-89,-88),'Clearing']),
    (.96, ['Clearing',(-98,-62),(-107,-52),(-103,-37),(-111,-27),(-105,-17),
            (-106,-4),(-101,12),'A']),
    (.72, [(-126,43),(-142,29),(-143,17),(-154,8),(-154,-8),(-162,-20),'Hide']),
    (.69, ['Hide',(-137,-28),(-128,-34),(-112,-32),(-103,-37)]),
    (.68, ['Hide',(-157,-58),(-142,-81),(-131,-90),(-130,-109),(-112,-117),'Ledge']),
    (.67, ['Ledge',(-82,-133),(-60,-121),(-52,-113),(-45,-109)]),
]


def grid_xy(x, y):
    return int(round((x+RADIUS)/STEP)),int(round((y+RADIUS)/STEP))


def creek_x(y):
    return -31 + (y-116)*.24 + 1.0*np.sin((y-116)*.2)


def creek_level(y):
    return -.018 - np.maximum(0,y-98)*.031


def curve(points):
    p = np.array([PLACES[e] if isinstance(e,str) else e for e in points])
    distance = np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
    return CubicSpline(distance,p)(np.arange(0,distance[-1],.13))


def trail_distances():
    mask = np.zeros((COUNT,COUNT),dtype=np.float64)
    for width,points in TRAILS:
        p = np.rint((curve(points)+RADIUS)/STEP).astype(np.int32)
        mask[p[:,1],p[:,0]] = np.maximum(width,mask[p[:,1],p[:,0]])
    distance,indices = ndi.distance_transform_edt(mask==0,return_indices=True)
    widths = mask[tuple(indices)]
    return distance*STEP,widths


def patch_ground(z, x, y, site, height, reach, limit):
    a,b = PLACES[site]
    j,i = grid_xy(a,b)
    w = int(limit/STEP)+2
    box = np.s_[i-w:i+w+1,j-w:j+w+1]
    d = np.hypot(x[box]-a, y[box]-b)
    z[box] = lerp(height, z[box], ease(reach,limit,d))


def grade_approaches(z, x, y, d, widths):
    # Keep a continuous walkable shoulder on the designed network. Impose
    # height cones from nearby fixed foundations before easing steep edges.
    limit = .41
    target = np.where(d < 1.1, ndi.gaussian_filter(z,3), z)
    for name,(height,reach,_) in PADS.items():
        a,b = PLACES[name]
        j,i = grid_xy(a,b)
        w = int((reach+34)/STEP)
        box = np.s_[i-w:i+w+1,j-w:j+w+1]
        radius = np.hypot(x[box]-a, y[box]-b)
        half = np.maximum(0,(radius-reach))*limit
        bound = np.clip(target[box],height-half,height+half)
        target[box] = lerp(bound,target[box],ease(reach+18,reach+33,radius))
    # A packed dirt apron can be graded without flattening the surrounding
    # scree. Restrict envelopes to the trail corridor so a nearby cliff
    # cannot pull the whole path up to itself.
    valid = d < 2.45
    def envelope(source):
        value = np.where(valid,source,np.inf)
        for _ in range(34):
            nxt = ndi.minimum_filter(value,3)+limit*STEP
            m = (nxt<value)&valid
            if not np.any(m):
                break
            value[m] = nxt[m]
        return np.where(valid,value,source)
    cropped = (envelope(target) - envelope(-target))*.5
    nearest = ndi.distance_transform_edt(~(d<1.1),return_distances=False,return_indices=True)
    sloped = ndi.gaussian_filter(lerp(cropped,cropped[tuple(nearest)],ease(.7,1.9,d)),1.6)
    return lerp(z,sloped,1-ease(widths*.92,widths*4.8,d))


def settle(z, x, y, d, widths):
    # Reconnect sharp cut shoulders to the neighbouring slope. This soft
    # constraint has no influence on the lake, foundations or the outer DEM.
    gy,gx = np.gradient(z,STEP)
    grade = np.hypot(gx,gy)
    ridge = (grade>.64)&(d<9)
    active = ndi.maximum_filter(ridge,21)
    active &= (z>.42)&(abs(x)<218)&(abs(y)<165)
    active &= abs(x+31)+abs(y-116)>16
    for name,(_,reach,_) in PADS.items():
        a,b = PLACES[name]
        r=reach*(.42 if name in ('C','Clearing','Scree','Ledge','A','B') else .81)
        active &= (x-a)**2+(y-b)**2 > r*r
    # Eight directed edges per sample; the diagonal cap is longer by sqrt(2).
    steps = np.array([1,-1,COUNT,-COUNT,COUNT+1,COUNT-1,1-COUNT,-1-COUNT])
    scale = np.sqrt([1,1,1,1,2,2,2,2])
    cells = np.flatnonzero(active)
    neighbours = cells[:,None]+steps[None,:]
    slope_limit = .311+.28*ease(.94,widths+3.17,d)+.085*ease(4.5,9,d)
    bound = STEP * slope_limit.ravel()[cells,None] * scale
    target = z.ravel()[cells]
    work = z.ravel().copy()
    # Quadratic overrun and weak surface tension, tethered to the pre-cut relief.
    for _ in range(250):
        delta = work[neighbours]-work[cells,None]
        draw = delta - np.clip(delta,-bound,bound)*.974
        work[cells] += .11*draw.sum(axis=1) + .00147*(target-work[cells])
    return work.reshape(z.shape)


def stamp(basin):
    x,y = coordinates()
    s = basin.shore(x,y)
    z = basin.heights(x,y,s)
    d, widths = trail_distances()
    path = 1-ease(widths*.45,widths*1.35,d+noise(x,y,1.35,504)*.18)
    cut = 1-ease(widths*.82,widths*2.8,d)
    grade = ndi.gaussian_filter(z,5.5)
    z = lerp(z,grade,cut)
    z -= path*.067
    # Sparse small survey pads plus one level wooden lodge terrace.
    for name,pad in PADS.items():
        patch_ground(z,x,y,name,*pad)
    # A low berm over the old dry lakebed supports the fishermen's trace.
    shelf = ease(31,35,x)*(1-ease(49,54,x))*ease(70,80,y)*(1-ease(101,107,y))
    z = lerp(z,np.maximum(.46+noise(x,y,5.4,184)*.04,z),shelf*(1-ease(1.7,4.7,d)))
    z = grade_approaches(z,x,y,d,widths)
    # Timber footbridge over the narrow hand-shaped outlet channel.
    flat = np.maximum(abs(x+31)-9,abs(y-116)-1.9)
    z = lerp(z,2.52,1-ease(.1,6.5,flat))
    c = abs(x-creek_x(y))
    section = 1-ease(1.1,5.6,c)
    interval = ease(94,99,y)*(1-ease(150,160,y))
    z = lerp(z,creek_level(y) + np.clip((c-1.42)*.68,-.82,1.4),
             interval*np.maximum(section,1-ease(.9,2.85,c)))
    # Fine surface relief is weaker on marked trails and absent on footings.
    grit = noise(x,y,1.55,470)*.052+noise(x,y,.76,776)*.022
    z += grit*(1-path*.72)*ease(.05,.45,abs(z))
    for name,(height,reach,_) in PADS.items():
        patch_ground(z,x,y,name,height,reach*.76,reach+2.6)
    # Survey approach from the west terrace. Widen it gently around the door.
    flat = np.hypot(x+123,y-67)
    relief = np.clip(z,11.25-.33*np.maximum(0,flat-2.2),11.25+.33*np.maximum(0,flat-2.2))
    z = lerp(relief,z,ease(13,25,flat))
    z = lerp(z,ndi.gaussian_filter(z,1.45),(1-ease(.6,2.3,d))*ease(12,18,abs(x+31)+abs(y-116)))
    z = settle(z,x,y,d,widths)
    # The first approximation and walkable central mesh share their seam.
    index = np.arange(COUNT)
    for edge in (z[0,:],z[-1,:],z[:,0],z[:,-1]):
        edge[:] = np.interp(index,index[::4],edge[::4])
    stream = np.logical_and.reduce((y>=95, y<151, c<1.46, z<creek_level(y)+.18))
    lake = (z<0) & (s<2)
    water = np.where(stream,2,lake.astype(np.uint8))
    # Centimetre sampling is shared with the native line-of-sight queries.
    if abs(z).max()>327.66:
        raise ValueError('Terrain too high for the local field')
    z = np.rint(z*100)/100
    return z,path,water,d,s


def sample(z,x,y):
    # Every square is split northwest to southeast, matching the art mesh.
    x = np.clip((x+RADIUS)/STEP,0,COUNT-1.001)
    y = np.clip((y+RADIUS)/STEP,0,COUNT-1.001)
    i,j = np.floor(x).astype(int),np.floor(y).astype(int)
    a,b = x-i,y-j
    return (z[j,i]*(1-np.maximum(a,b))+z[j+1,i+1]*np.minimum(a,b)
            +z[j,i+1]*np.maximum(0,a-b)+z[j+1,i]*np.maximum(0,b-a))


def report(z, water, d):
    dy,dx = np.gradient(z,STEP)
    grade = np.hypot(dx,dy)
    x,y = coordinates()
    path = (d<.51) & ~((abs(x+31)<11)&(abs(y-116)<3))
    print('Trail grade median 95% maximum',np.quantile(grade[path],[.5,.95,1]))
    for name,(a,b) in PLACES.items():
        i,j = grid_xy(a,b)
        print(name, a,b, 'elevation', round(float(z[j,i]),2), 'water',water[j,i])
    for i in ('A','B','C'):
        a,b = PLACES[i]
        for j,h in [('Signal',5.35),('Drive',10.6),('Trestle',11.4),('Cairn',3.65)]:
            p,q = PLACES[j]
            along = np.linspace(.001,.999,1400)
            eye = float(sample(z,a,b))+1.59
            top = float(sample(z,p,q))+h
            t = eye+(top-eye)*along
            ground = sample(z,a+(p-a)*along,b+(q-b)*along)
            span = np.hypot(p-a,q-b)
            print(i,j, 'bearing %.2f elevation %.2f length %.1f minimum clearance %.2f' % (
                np.degrees(np.arctan2(p-a,b-q))%360,np.degrees(np.arctan2(top-eye,span)),
                span,np.min(t-ground)))

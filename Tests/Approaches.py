"""Independent checks for the trail cuts in the exported half-metre field."""
from pathlib import Path
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Art'))
from Camp import TRAILS, PADS, PLACES, STEP, coordinates, curve, sample, trail_distances


def check(folder):
    z = np.fromfile(folder/'Height.raw',dtype='<i2').reshape((1025,1025))*.01
    paint = np.fromfile(folder/'Surface.raw',dtype='u1').reshape((1025,1025,2))
    x,y = coordinates()
    wet = paint[:,:,1]
    d,_ = trail_distances()
    # Modelled wooden bridge and sluice cross the discharge independently.
    natural = (abs(x)<214)&(abs(y)<156)&(wet==0)&~((abs(x+31)<12)&(abs(y-116)<6))
    grade = np.hypot(*np.gradient(z,STEP))
    samples = grade[(d<4.)&natural]
    assert len(samples)>45000 and float(samples.max()) < .86, 'A shoulder would block walking.'
    print('Dry shoulder samples',len(samples),'steepest rise/run',round(float(samples.max()),4))
    total = 0.
    for width,knots in TRAILS:
        px,py = curve(knots).T
        height = sample(z,px,py)
        distance = np.r_[0,np.cumsum(np.hypot(np.diff(px),np.diff(py)))]
        total += float(distance[-1])
        slope = np.gradient(height,distance)
        bridge = (abs(px+31)<11)&(abs(py-116)<2.7)
        assert np.max(abs(slope[~bridge])) < .62, (width,knots)
        assert np.max(sample(wet,px[~bridge],py[~bridge])) == 0, 'Unbridged trail'
        assert np.min(sample(paint[:,:,0],px,py)) > 63, 'Broken trail marking'
    print('Centrelines',len(TRAILS),'combined length',round(total,1),'m')
    for name,(expected,radius,_) in PADS.items():
        px,py = PLACES[name]
        assert abs(float(sample(z,px,py))-expected) < .02, name
    print('Verified foundations',len(PADS))


if __name__ == '__main__':
    source = Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[1]/'Content/Survey/Land'
    check(source)

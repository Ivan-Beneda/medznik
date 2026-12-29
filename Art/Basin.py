"""A fictional glacial basin generated from the licensed relief crop.

Local units in metres. X increases east, Y increases south, Z increases up.
The horizontal and vertical scales are deliberate game design decisions.
"""
from pathlib import Path
import hashlib
import numpy as np
from scipy import ndimage as ndi

ROOT = Path(__file__).resolve().parent
HEIGHT_VERSION = '940bc4852db937297010c89d6b433bcd2171eacc71415745910f2deca227d09c'
STEP = .5
RADIUS = 256
COUNT = int(RADIUS * 2 / STEP) + 1
SHORE_RADIUS = 150


def ease(start, end, t):
    w = np.clip((t-start)/(end-start), 0, 1)
    return w*w*(3 - 2*w)


def lerp(a, b, t):
    return a + (b-a)*t


def noise(x, y, period, seed):
    lattice = np.random.default_rng(seed).uniform(-1, 1, (251, 251))
    return ndi.map_coordinates(lattice, [y/period, x/period], order=3, mode='grid-wrap')


def coordinates(radius=RADIUS, step=STEP):
    v = np.arange(-radius, radius+step/2, step)
    return np.meshgrid(v, v)


class Basin:
    def __init__(self):
        raw = (ROOT / 'Relief.raw').read_bytes()
        if hashlib.sha256(raw).hexdigest() != HEIGHT_VERSION:
            raise ValueError('Relief.raw differs from the credited crop')
        self.original = np.frombuffer(raw, dtype='<i2').reshape((785,969)).astype(np.float64)/10 - 1502.3

        # The lakebed is absent in a terrain overview. Isolate the contiguous
        # level water pixels, fill small holes and give the shallows a profile.
        x, y = coordinates(SHORE_RADIUS)
        level = self.dem(x, y, order=1)
        level = ndi.binary_closing(np.abs(level) < .24, iterations=10)
        areas, _ = ndi.label(ndi.binary_fill_holes(level))
        lake = areas == areas[len(y)//2, len(x)//2]
        if lake.sum() < 15000 or lake[0].any():
            raise ValueError('Could not locate level basin')
        signed = (ndi.distance_transform_edt(~lake)-ndi.distance_transform_edt(lake))*STEP
        self.edge = ndi.gaussian_filter(signed, 6) - 2.4

    def dem(self, x, y, order=3):
        # Recede the shoulders into the haze. This monotone radial remapping
        # keeps the measured paths at native spacing and does not fold slopes.
        distance = np.hypot(x,y)
        ring = np.maximum(0,distance-230)
        spread = 1 - .59*ring*ring/(ring+14)/np.maximum(distance,1)
        return ndi.map_coordinates(self.original, [311+y*spread/5.20, 432+x*spread/5.20],
                                   order=order, mode='reflect')

    def shore(self, x, y):
        coords = np.array([y+SHORE_RADIUS, x+SHORE_RADIUS])/STEP
        edge = ndi.map_coordinates(self.edge, coords, order=1, mode='nearest')
        return (edge + np.maximum(0, np.maximum(abs(x),abs(y))-SHORE_RADIUS)
                + noise(x,y,5.2,116)*1.0 + noise(x,y,1.9,517)*.27)

    def heights(self, x, y, shore=None):
        d = np.hypot(x,y)
        z = self.dem(x,y)
        z *= .62 + .25*ease(210,1190,d)
        z -= .18*np.maximum(0,z-42)*(1-ease(420,1220,d))
        far = ease(175, 880, d)
        # Exposed high ridges have less regular silhouettes than the source.
        ridge = (noise(x,y,142,982)*30 + noise(x,y,57,222)*12 + noise(x,y,17,412)*4)
        z += far * (ridge*ease(60,320,z) + 6*noise(x,y,66,402))
        z += (noise(x,y,8.0,720)*.42 + noise(x,y,2.4,229)*.13)*ease(0,5,abs(z))
        if shore is None:
            shore = self.shore(x,y)
        bottom = -7.8 + (noise(x,y,13.2,379)+noise(x,y,3.8,228)*.24)*.67
        shelf = np.maximum(shore*.29, bottom)
        # Blend toward the original bowl inland, preserving uneven banks.
        inner = lerp(shelf, np.maximum(z,1.1 + .27*noise(x,y,7.6,4)), ease(1.3,9,shore))
        return lerp(inner, z, ease(23,46,shore))

"""Scenographic detail for the outer range only. Coordinates in local metres."""
import numpy as np
from Basin import ease,noise


def breaks(x,y,z):
    # The physical world, the surveyed rays and the underlying elevation
    # arrays all end before this mesh. The seam at 720 m remains unchanged.
    boundary=ease(728,977,np.maximum(np.abs(x),np.abs(y)))
    height=ease(157,423,z)
    mountain=height*boundary
    # Two families of intersecting joints: long shoulders and oblique cuts.
    # Rotate locally using the parent valley's grade, not a regular grid.
    u=.794*x-.608*y+z*.193+noise(x,y,196,188)*34.
    v=.608*x+.794*y-z*.352+noise(x,y,145,192)*27.
    shoulder=noise(u*.643,v*1.36,134,871)
    joint=np.abs(noise(u*.83+v*.47,v*.69-u*.31,61,83))
    cleavage=np.abs(noise(u*.54,v*1.23,38,799))
    tilt=noise(u*.74-v*.5,v*.66+u*.44,28,187)
    bare=ease(-.61,.62,noise(x,y,448,92))
    macro=shoulder*23. + (joint-.48)*-27. + (.41-cleavage)*14.
    gouges=(.29-cleavage)*ease(.31,.52,joint)*-13. + tilt*4.9
    exposed=.42+.58*bare
    shift=np.clip(exposed*macro + (.7+.3*height)*gouges,-48.,51.)
    return z+mountain*shift

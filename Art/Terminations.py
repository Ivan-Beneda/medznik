"""Mechanical tail returns from both cable tangents into the protected headworks."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Foundry import workshop,Part,X,Y,Z,ZERO,Vector,Quaternion,basis,sin,cos,tau,pi,radians,lerp
from Joinery import screw,disk,rivet
from Cableway import wheel


def ends(folder):
    m=Part('Anchors')
    v=Z.cross(Vector((237,-88,0)).normalized())
    for y,h in ((.866,-.49),(-1.166,.164)):
        p=v*y+Z*h
        s=1 if y>0 else -1
        q=p-Y*s*.159
        disk(m,p,Y,.091,.341,'DarkSteel',20)
        disk(m,p,Y,.129,.114,'Zinc',20)
        disk(m,p+Y*s*.077,Y,.093,.039,'Iron',18)
        for k in (-1,1):
            t=X*(.468*k)+Y*(s*1.126)+Z*.513
            m.solid(p+Y*s*.094,t,.071,.056,'DarkSteel',.005)
        m.pin(q+Y*.213*s,p+Y*.549*s,.028,'Cable',10)
    m.finish(folder)


if __name__=='__main__':
    dest,_=workshop()
    ends(dest)

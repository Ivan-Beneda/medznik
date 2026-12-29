"""Extract only a local height overview. DMR 5.0 © ÚGKK SR, CC BY 4.0.

Input is the public 8 m overview prepared for Kóta, with elevations rounded
to decimetres. Output excludes geographic labels. The game's fictional local
coordinates, relief scaling and hand-shaped landforms are not navigation data.
"""
from pathlib import Path
import hashlib
import sys

KOTA = '09cf726f9adaf6c174af106cf623e844f29a597ca384c24ec4c10bb2b072ae74'
WIDTH = 969
HEIGHT = 785
LEFT = 432
TOP = 0


def main():
    source = Path(sys.argv[1]).read_bytes()
    if hashlib.sha256(source).hexdigest() != KOTA:
        raise ValueError('Please supply the documented Kóta terrain.bin revision.')
    part = bytearray()
    for row in range(TOP, TOP + HEIGHT):
        start = (1473 * row + LEFT) * 2
        part += source[start:start+WIDTH*2]
    target = Path(__file__).with_name('Relief.raw')
    if not target.exists():
        with target.open('xb') as output:
            output.write(part)
    if len(part) != WIDTH * HEIGHT * 2 or part != target.read_bytes():
        raise ValueError('Relief crop verification failed')
    print(len(part), hashlib.sha256(part).hexdigest())


if __name__ == '__main__':
    main()

"""Normalise two matching Medznik timing replays without exporting profiles.

Each raw decimal interval is retained. The human-readable take names become
consecutive numeric IDs. Never use a changed itinerary as a paired capture.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import re
import runpy

CHECK=runpy.run_path(str(Path(__file__).with_name('FrameCheck.py')))
TAKES=(
    'Catalogue','Autumn','Threshold','Case','Impression','Exchange','Chamois','Filter',
    'Transit','Governor','Fix','Lift','Passage','Spring','FieldNotes','Seal',
)
SAME=('result','step','page','stop','position','language','observations','finds',
      'verdict','restored','metres','simulated_seconds','input_events','motion_steps',
      'exposures','revision','scale','text','intervals','movie_frames','contacts')


def capture(folder,width,height,quality):
    base,fields,takes=CHECK['read'](folder)
    if base.name!='Rushes' or tuple(takes)!=TAKES:
        raise ValueError('Expected the 16-shot Rushes itinerary')
    if (int(fields['width']),int(fields['height']),int(fields['quality']))!=(width,height,quality):
        raise ValueError('Unexpected mode')
    if fields['intervals']!='1679' or int(fields['exposures'])!=0:
        raise ValueError('Check -Capture Timing')
    CHECK['proof'](folder)
    records=['take_id,frame,ms']
    with (base/'Intervals.csv').open(encoding='utf-8-sig',newline='') as f:
        for row in csv.DictReader(f):
            value=row['milliseconds']
            if re.fullmatch(r'[0-9]+\.[0-9]{5}',value) is None:
                raise ValueError('Unexpected interval precision')
            records.append(f"{TAKES.index(row['take'])+1},{int(row['frame'])},{value}")
    audio=base/'Field.s16le'
    with audio.open('rb') as f:
        stamp=hashlib.file_digest(f,'sha256').digest()
    body=('\n'.join(records)+'\n').encode('ascii')
    return tuple(fields[k] for k in SAME),takes,stamp,body


def pair(medium,high,output):
    left=capture(medium,1024,576,1)
    right=capture(high,1440,810,2)
    if left[:2]!=right[:2]:
        raise ValueError('Controller route, progress or shot timing changed')
    if left[2]!=right[2]:
        raise ValueError('Sound differs between the two runs')
    print('Matching route, take and sound offsets, and PCM samples')
    for index,name in enumerate(TAKES,1):
        first,count,_=left[1][name]
        print(index,name,'source start',first,'samples',count-4)
    output.mkdir(parents=True,exist_ok=False)
    for name,data in [('pacing-1024x576-q1.csv',left[-1]),('pacing-1440x810-q2.csv',right[-1])]:
        path=output/name
        with path.open('xb') as f:
            f.write(data)
        if path.read_bytes()!=data:
            raise IOError(name)
        print(name,len(data),hashlib.sha256(data).hexdigest())


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('medium',type=Path)
    args.add_argument('high',type=Path)
    args.add_argument('output',type=Path)
    ns=args.parse_args()
    pair(ns.medium,ns.high,ns.output)

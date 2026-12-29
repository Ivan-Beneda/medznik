"""Check a folder of independent Windows replay outputs, without copying profiles.

Uses only the Python standard library. The CRC pass validates each PNG container.
Use Review.py for full decoding of release media and Pacing.py for interval pairs.
"""
from pathlib import Path
import argparse
import collections
import struct
import zlib

MOVIES={'Rushes','Flurries'}
VISITS={'ContinueA','Winter','Afterword','Flurries'}
REQUIRED={'Menus','SaveAtA','ContinueA','Rescue','Alternative','Full','Winter','Afterword'}
ROUTES=REQUIRED|MOVIES|{'Arrive','Basic'}


def png(data,width,height):
    if data[:8]!=b'\x89PNG\r\n\x1a\n':
        raise ValueError('PNG signature')
    offset=8
    first=True
    pixels=False
    while offset+12<=len(data):
        size,kind=struct.unpack_from('>I4s',data,offset)
        end=offset+8+size
        if end+4>len(data):
            raise ValueError('Truncated PNG chunk')
        expected=struct.unpack_from('>I',data,end)[0]
        if zlib.crc32(memoryview(data)[offset+4:end])!=expected:
            raise ValueError('PNG chunk checksum')
        if first:
            if kind!=b'IHDR' or size!=13 or struct.unpack_from('>II',data,offset+8)!=(width,height):
                raise ValueError('Unexpected dimensions')
            first=False
        elif kind==b'IHDR':
            raise ValueError('Duplicate PNG header')
        if kind==b'IDAT' and size:
            pixels=True
        if kind==b'IEND':
            if size or end+4!=len(data) or not pixels:
                raise ValueError('PNG termination')
            return
        offset=end+4
    raise ValueError('Incomplete PNG image')


def inspect(saved):
    reports=list((saved/'SurveyProof').glob('*/Result.txt'))
    if len(reports)!=1:
        raise ValueError('Expected exactly one result per profile')
    file=reports[0]
    route=file.parent.name
    if route not in ROUTES:
        raise ValueError('Unrecognised trial')
    fields={}
    for line in file.read_text(encoding='utf-8-sig').splitlines():
        key,value=line.split(' ',1)
        if key=='take':
            continue
        if key in fields:
            raise ValueError('Duplicate trial field')
        fields[key]=value
    if fields['result']!='PASS' or fields['reason']!='end of itinerary':
        raise ValueError('Incomplete '+route)
    if fields['language'] not in {'sk','en'} or fields['quality'] not in {'0','1','2','3'}:
        raise ValueError('Unknown settings')
    if int(fields['restored'])!=int(route in VISITS):
        raise ValueError('Unexpected save state '+route)
    if int(fields['input_events'])<1 or int(fields['revision'])<1:
        raise ValueError('Check input or save sequence')
    if (saved/'Crashes').is_dir() and any((saved/'Crashes').iterdir()):
        raise ValueError('Crash artifacts in test profile')
    frames=sorted(file.parent.glob('*.png'))
    if len(frames)!=int(fields['exposures']):
        raise ValueError('Unexpected PNG count')
    if route in MOVIES:
        count=int(fields['movie_frames'])
        if int(fields['intervals']):
            if frames:
                raise ValueError('Image captured during timing')
        elif not int(fields['contacts']) and len(frames)!=count:
            raise ValueError('Missing movie frame')
        if (file.parent/'Field.s16le').stat().st_size<8192:
            raise ValueError('Check movie recording')
    width,height=int(fields['width']),int(fields['height'])
    for n,path in enumerate(frames):
        try:
            png(path.read_bytes(),width,height)
        except ValueError as problem:
            raise ValueError(f'{route} exposure {n}') from problem
    return route,fields


def verify(root,require_all=False):
    runs=[]
    for path in sorted(root.iterdir()):
        profile=path/'Profile'
        if profile.is_dir():
            runs.append(inspect(profile/'Saved'))
    if not runs:
        raise ValueError('No matching profiles one level below the supplied folder')
    completed={int(r['verdict']) for k,r in runs if k in {'ContinueA','Rescue','Alternative','Full'}}
    visits={int(r['verdict']) for k,r in runs if k=='Afterword'}
    if require_all:
        if not REQUIRED<={k for k,_ in runs} or completed!={1,2,3,4} or visits!=completed:
            raise ValueError('Run all cases and visits in the release protocol')
        for route in ('Full','Winter','Menus'):
            pair=[r for k,r in runs if k==route]
            if {r['language'] for r in pair}!={'sk','en'}:
                raise ValueError('Both languages required for '+route)
            for field in ('input_events','motion_steps','metres','observations','finds','verdict'):
                if len({r[field] for r in pair})!=1:
                    raise ValueError(f'{route} has different {field} across runs')
    print(len(runs),'successful replays')
    for route,count in sorted(collections.Counter(k for k,_ in runs).items()):
        print(f'{route:12} {count:2}')
    print('Completed outcomes',sorted(completed),'revisited',sorted(visits))
    print(sum(int(r['exposures']) for _,r in runs),'PNG files, dimensions and CRC verified')
    print(sum(int(r['input_events']) for _,r in runs),'controller events, counting repeated routes')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('folder',type=Path)
    args.add_argument('--require-all',action='store_true',
                      help='Require the bilingual case, menus, winter and all four endings with return visits')
    ns=args.parse_args()
    verify(ns.folder,ns.require_all)

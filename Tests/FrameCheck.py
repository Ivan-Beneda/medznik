"""Check a Medznik Rushes/Flurries replay with the Python standard library.

Accept a test output folder or its SurveyProof/Rushes or Flurries folder.
Checks measured game-thread frame intervals when Timing was requested.
The numbers include the imposed frame limit and exclude launches and seeks.
"""
from pathlib import Path
import argparse
import array
import csv
import hashlib
import math
import statistics
import sys

RATE=32000
FRAMERATE=30


def sample(frame):
    return (frame*RATE+FRAMERATE//2)//FRAMERATE


def locate(path):
    if (path/'Result.txt').is_file():
        return path
    candidates=list((path/'Profile/Saved/SurveyProof').glob('*/Result.txt'))
    if len(candidates)!=1:
        raise ValueError('Specify a single complete proof folder')
    return candidates[0].parent


def read(path):
    directory=locate(path)
    lines=(directory/'Result.txt').read_text(encoding='utf-8-sig').splitlines()
    fields={}
    takes={}
    frames=prior=0
    for line in lines:
        key,value=line.split(' ',1)
        if key=='take':
            name,start,count,sound=value.split()
            first,duration,offset=map(int,(start,count,sound))
            if name in takes or first!=frames or duration<12 or offset+1<prior:
                raise ValueError(f'Bad take boundary {name}')
            takes[name]=(first,duration,offset)
            frames+=duration
            prior=offset+sample(duration)
        elif key in fields:
            raise ValueError('Duplicate field '+key)
        else:
            fields[key]=value
    if fields['result']!='PASS' or not takes or frames!=int(fields['movie_frames']):
        raise ValueError('No complete reel')
    audio=directory/'Field.s16le'
    size=audio.stat().st_size
    if size%2048 or size//4<prior-1:
        raise ValueError('Audio ends early or has an invalid block size')
    if fields['language'] not in ('sk','en'):
        raise ValueError('Unknown language')
    return directory,fields,takes


def timing(directory,fields,takes):
    durations=[]
    records=[]
    with (directory/'Intervals.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=csv.reader(f)
        if next(rows)!=['take','frame','milliseconds']:
            raise ValueError('Unexpected timing header')
        for name,frame,ms in rows:
            value=float(ms)
            if value<=0 or not math.isfinite(value):
                raise ValueError('Invalid interval')
            records.append((name,int(frame)))
            durations.append(value)
    expected=[(k,i) for k,(_,count,_) in takes.items() for i in range(4,count)]
    if not durations or records!=expected or len(records)!=int(fields['intervals']):
        raise ValueError('Incomplete or reordered interval capture')
    durations.sort()
    def nearest_rank(p):
        return durations[math.ceil(len(durations)*p/100)-1]
    mean=statistics.fmean(durations)
    print(f'{len(durations)} game-thread intervals at a 30 fps cap, {1000/mean:.2f} frames/s')
    print(f'  ms   mean {mean:.2f}   median {statistics.median(durations):.2f}'
          f'   p95 {nearest_rank(95):.2f}   p99 {nearest_rank(99):.2f}   max {durations[-1]:.2f}')
    print('  over',', '.join(f'{x:.2f} ms = {sum(v>x for v in durations)}'
                             for x in (34,1000/24,50,1000/15)))


def proof(path):
    directory,fields,takes=read(path)
    print(directory.name,fields['language'],fields['width']+'x'+fields['height'],
          'Q'+fields['quality'],len(takes),'takes',fields['movie_frames'],'frames')
    measured=int(fields['intervals'])>0
    contacts=int(fields['contacts'])>0
    if measured and contacts:
        raise ValueError('Timing may not include screenshots')
    step=15 if contacts else 1
    expected=[] if measured else [
        f'Frame{frame:05d}.png' for start,count,_ in takes.values()
        for frame in range(start,start+count,step)
    ]
    if expected!=sorted(p.name for p in directory.glob('*.png')) or len(expected)!=int(fields['exposures']):
        raise ValueError('Incomplete or unexpected frames')
    if measured:
        timing(directory,fields,takes)
    digest=hashlib.sha256()
    peak=0
    with (directory/'Field.s16le').open('rb') as f:
        while block:=f.read(262144):
            digest.update(block)
            words=array.array('h',block)
            if sys.byteorder!='little':
                words.byteswap()
            peak=max(peak,abs(min(words)),abs(max(words)))
        f.seek(-1024,2)
        if any(f.read()) or peak<=0 or peak>=32767:
            raise ValueError('Check rendered sound and final fade')
    print(f'  stereo 32 kHz, peak {20*math.log10(peak/32768):.2f} dBFS, SHA256 {digest.hexdigest()}')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('trials',type=Path,nargs='+')
    for item in args.parse_args().trials:
        proof(item)

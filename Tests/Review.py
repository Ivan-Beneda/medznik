"""Inspect both languages of the finished media. Requires Pillow and FFmpeg.

The read-only review checks real decoding, metadata, size, timing and sidecars.
"""
from pathlib import Path
import argparse
import array
import math
import re
import runpy
import struct
import subprocess
import sys
from PIL import Image

HERE=Path(__file__).parent
PLATES=runpy.run_path(str(HERE/'Plates.py'))
FILM=runpy.run_path(str(HERE/'Film.py'))


def pictures(folder,early=False):
    names=[k for k,(trial,_) in PLATES['SHOTS'].items() if not early or trial!='Rushes']
    for group,shape in (('Gallery',(1440,810)),('Thumbs',(368,207))):
        images=folder/group
        expected={f'{name}.{language}.webp' for name in names for language in ('sk','en')}
        files={file.name for file in images.glob('*.webp')}
        if expected!=files:
            raise ValueError(f'Check {group} coverage {sorted(expected^files)}')
        sizes=[]
        for file in sorted(files):
            path=images/file
            data=path.read_bytes()
            if PLATES['dimensions'](data)!=shape:
                raise ValueError(file)
            if group=='Thumbs' and len(data)>55000:
                raise ValueError('Large '+file)
            with Image.open(path) as im:
                im.load()
                if im.format!='WEBP' or im.n_frames!=1 or im.size!=shape or im.mode!='RGB':
                    raise ValueError('Unexpected mode '+file)
                if {'xmp','exif','icc_profile'}.intersection(im.info):
                    raise ValueError('Review metadata '+file)
                if any(high-low<20 for low,high in im.getextrema()):
                    raise ValueError('Check picture range '+file)
            sizes.append(len(data))
        print(group,len(sizes),'frames, largest',max(sizes),'bytes')


def cue_times(file):
    blocks=file.read_text(encoding='utf-8-sig').strip().split('\n\n')
    if blocks[0]!='WEBVTT':
        raise ValueError(file.name)
    result=[]
    cursor=0
    for block in blocks[1:]:
        stamp,*lines=block.splitlines()
        match=re.fullmatch(r'00:00:(\d{2}\.\d{3}) --> 00:00:(\d{2}\.\d{3})',stamp)
        if not match or not 1<=len(lines)<=2 or any(len(line)>42 for line in lines):
            raise ValueError('Check cue layout '+file.name)
        start,end=map(float,match.groups())
        if start<cursor or end-start<1 or sum(map(len,lines))>18*(end-start):
            raise ValueError('Check cue pacing '+file.name)
        result.append((start,end))
        cursor=end
    return result


def mp4(data):
    atoms=[]
    offset=0
    while offset<len(data):
        size,kind=struct.unpack_from('>I4s',data,offset)
        if size<8 or offset+size>len(data):
            raise ValueError('Malformed MP4 atom')
        atoms.append(kind)
        offset+=size
    if not (atoms[0]==b'ftyp' and atoms.index(b'moov')<atoms.index(b'mdat')):
        raise ValueError('Expected fast start')


def movie(ffmpeg,path,edition):
    width,height,_,audio,limit=FILM['EDITION'][edition]
    data=path.read_bytes()
    if not 0<len(data)<=limit:
        raise ValueError('Size '+path.name)
    mp4(data)
    sequence=FILM['PREVIEW'] if not audio else FILM['CUTS']
    count=sum(end-start for _,start,end in sequence)
    command=[ffmpeg,'-hide_banner','-xerror','-threads','2','-i',str(path)]
    result=subprocess.run(command+['-map','0:v:0','-f','framemd5','-'],
                          capture_output=True,check=True)
    records=[x for x in result.stdout.splitlines() if x and not x.startswith(b'#')]
    if len(records)!=count or len({x.split(b',')[-1] for x in records})<count//3:
        raise ValueError('Incomplete motion '+path.name)
    info=result.stderr.decode('utf-8',errors='replace')
    raw=info.split('Stream mapping:')[0]
    if not all(token in raw for token in ('Video: h264','yuv420p',f'{width}x{height}','30 fps')):
        raise ValueError('Check video format '+path.name)
    if bool(audio)!=('Audio:' in raw):
        raise ValueError('Check stream count '+path.name)
    if audio:
        if not all(token in raw for token in ('Audio: aac','48000 Hz','stereo')):
            raise ValueError('Check soundtrack '+path.name)
        sound=subprocess.run(command+['-map','0:a:0','-ar','48000','-ac','2','-f','s16le','-'],
                             capture_output=True,check=True).stdout
        if abs(len(sound)//4-48000*count//30)>1024:
            raise ValueError('Check sound duration '+path.name)
        samples=array.array('h',sound)
        if sys.byteorder!='little':
            samples.byteswap()
        peak=max(abs(min(samples)),abs(max(samples)))
        if not 256<peak<32767:
            raise ValueError('Check sound level '+path.name)
        print(path.name,count,'frames',len(data),'bytes, peak',round(20*math.log10(peak/32768),2),'dBFS')
    else:
        print(path.name,count,'frames',len(data),'bytes, silent preview')


def review(args):
    pictures(args.media,args.early)
    if args.early or args.pictures:
        return
    folder=args.media/'Film'
    times=[]
    for language in ('sk','en'):
        for edition in FILM['EDITION']:
            movie(args.ffmpeg,folder/f'medznik-{edition}.{language}.mp4',edition)
        times.append(cue_times(folder/f'medznik.{language}.vtt'))
    duration=sum(end-start for _,start,end in FILM['CUTS'])/FILM['FPS']
    if not times[0] or times[0]!=times[1] or abs(times[0][-1][1]-duration)>.001:
        raise ValueError('Check bilingual caption coverage')
    print(len(times[0]),'paired optional captions')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('media',type=Path)
    args.add_argument('--ffmpeg',default='ffmpeg')
    args.add_argument('--pictures',action='store_true',help='Only check completed stills')
    args.add_argument('--early',action='store_true',help='Only check the Full and Winter pictures')
    review(args.parse_args())

"""Re-cut real captured PNGs and matching game sound from two clean movie trials.

Requires Python 3.12+ and an FFmpeg executable with libx264 and AAC.
No screen recording, host audio device or network access.
"""
from pathlib import Path
import argparse
import array
import hashlib
import math
import os
import runpy
import subprocess
import sys

CHECK=runpy.run_path(str(Path(__file__).with_name('FrameCheck.py')))
SAMPLE=CHECK['sample']
FPS=CHECK['FRAMERATE']
RATE=CHECK['RATE']
# Half-open source intervals at 30 frames per second.
CUTS=(
    ('Autumn',9,79),
    ('Threshold',4,71),
    ('Case',1,32),
    ('Impression',2,31),
    ('Exchange',11,96),
    ('Chamois',3,78),
    ('Filter',8,72),
    ('Transit',22,182),
    ('Fix',9,68),
    ('Fix',84,204),
    ('Governor',5,79),
    ('Lift',5,66),
    ('Passage',20,97),
    ('Spring',5,66),
    ('FieldNotes',8,90),
    ('Seal',4,51),
    ('Autumn',16,47),
    ('FirstSnow',47,94),
    ('WhiteLake',20,98),
    ('Catalogue',11,94),
)
PREVIEW=(('Transit',22,96),('Chamois',6,70))
# Pixel size, video + audio target kbit/s, limit in bytes.
EDITION={
    'film':(1440,810,3860,144,24_900_000),
    'small':(960,540,1160,112,8_000_000),
    'preview':(630,354,552,0,360_000),
}


def gather(autumn,winter,cuts):
    shots={}
    language=None
    for folder in (autumn,winter):
        root,report,takes=CHECK['read'](folder)
        if int(report['contacts']) or int(report['intervals']):
            raise ValueError('Capture both complete picture sequences with -Capture Frames')
        if language is not None and language!=report['language']:
            raise ValueError('Both source languages must match')
        if (report['width'],report['height'])!=('1440','810'):
            raise ValueError('Capture the intended picture size')
        language=report['language']
        for name,(first,count,sound) in takes.items():
            if name in shots:
                raise ValueError('Repeated reel')
            shots[name]=(root,first,count,sound)
    paths=[]
    tape=array.array('h')
    for index,(name,start,end) in enumerate(cuts):
        root,first,count,sound=shots[name]
        if not 0<=start<end<=count:
            raise ValueError('Out of bounds '+name)
        size=SAMPLE(len(paths)+end-start)-SAMPLE(len(paths))
        paths.extend(root/f'Frame{frame:05d}.png' for frame in range(first+start,first+end))
        with (root/'Field.s16le').open('rb') as f:
            f.seek(4*(sound+SAMPLE(start)))
            clip=array.array('h')
            clip.fromfile(f,size*2)
        if sys.byteorder!='little':
            clip.byteswap()
        # Smooth short changes of ambience, preserving sync to the nearest sample.
        for reverse,length in (
                (False,0.20 if not index else 0.035),
                (True,0.45 if index==len(cuts)-1 else 0.035)):
            frames=min(round(RATE*length),size//2)
            for i in range(frames):
                gain=math.sin(0.5*math.pi*i/(frames-1))
                offset=2*(size-1-i if reverse else i)
                for channel in (offset,offset+1):
                    clip[channel]=round(clip[channel]*gain)
        tape.extend(clip)
    if not paths or len(tape)!=SAMPLE(len(paths))*2 or any(not p.is_file() for p in paths):
        raise ValueError('Incomplete reel')
    peak=max(abs(min(tape)),abs(max(tape)))
    if not 0<peak<32767:
        raise ValueError('Check audio signal')
    gain=min(3.,32768.*10.**(-2.2/20.)/peak)
    output=array.array('h',(round(v*gain) for v in tape))
    if sys.byteorder!='little':
        output.byteswap()
    return language,paths,output.tobytes()


def execute(cmd,frames):
    with subprocess.Popen(cmd,stdin=subprocess.PIPE) as engine:
        try:
            for image in frames:
                data=image.read_bytes()
                if not data.startswith(b'\x89PNG\r\n\x1a\n'):
                    raise ValueError(image.name)
                engine.stdin.write(data)
        finally:
            engine.stdin.close()
        if engine.wait():
            raise RuntimeError('Encoding failed')


def encode(args):
    preview=args.edition=='preview'
    language,frames,pcm=gather(args.autumn,args.winter,PREVIEW if preview else CUTS)
    target=args.output.resolve()
    if target.suffix!='.mp4' or target.exists():
        raise ValueError('Specify a new .mp4 output file')
    work=args.work.resolve()
    work.mkdir(parents=True,exist_ok=False)
    target.parent.mkdir(parents=True,exist_ok=True)
    source=work/'mix.s16le'
    with source.open('xb') as f:
        f.write(pcm)
    if source.read_bytes()!=pcm:
        raise IOError('Sound cache')
    width,height,bitrate,audio,limit=EDITION[args.edition]
    common=[args.ffmpeg,'-hide_banner','-v','error','-n']
    images=['-threads','2','-f','image2pipe','-framerate',str(FPS),'-vcodec','png','-i','pipe:0']
    sound=['-f','s16le','-ar',str(RATE),'-ac','2','-i',str(source)]
    video=[
        '-map','0:v:0','-map_metadata','-1','-filter_threads','2',
        '-vf',f'scale={width}:{height}:flags=lanczos:out_color_matrix=bt709,setsar=1',
        '-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
        '-c:v','libx264','-preset',args.preset,'-threads',str(args.threads),
        '-g','60','-b:v',f'{bitrate}k','-passlogfile',str(work/'pass'),
    ]
    soundtrack=['-map','1:a:0','-c:a','aac','-b:a',f'{audio}k','-ar','48000','-ac','2']
    execute(common+images+video+['-pass','1','-an','-f','null',os.devnull],frames)
    execute(common+images+([] if preview else sound)+video+['-pass','2']+
            (['-an'] if preview else soundtrack)+['-movflags','+faststart',str(target)],frames)
    result=subprocess.run(common+['-xerror','-threads','2','-i',str(target),'-map','0:v:0',
                          '-f','framemd5','-'],capture_output=True,check=True)
    count=sum(1 for line in result.stdout.splitlines() if line and not line.startswith(b'#'))
    if count!=len(frames):
        raise ValueError('Video decode failed')
    if not preview:
        result=subprocess.run(common+['-xerror','-i',str(target),'-map','0:a:0','-ar','48000',
                              '-ac','2','-f','s16le','-'],capture_output=True,check=True)
        if abs(len(result.stdout)//4-48000*count//FPS)>1024:
            raise ValueError('Audio duration mismatch')
    movie=target.read_bytes()
    if not (0<movie.find(b'moov')<movie.find(b'mdat')) or not 0<len(movie)<=limit:
        raise ValueError('Check fast start and download budget')
    print(language,target.name,count,'frames',f'{count/FPS:.3f}s',len(movie),'bytes',
          hashlib.sha256(movie).hexdigest())


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('autumn',type=Path,help='Rushes trial output')
    args.add_argument('winter',type=Path,help='Flurries trial output')
    args.add_argument('work',type=Path,help='New folder for temporary files')
    args.add_argument('output',type=Path)
    args.add_argument('--ffmpeg',default='ffmpeg')
    args.add_argument('--threads',type=int,choices=range(1,17),default=4)
    args.add_argument('--preset',choices=('medium','slow'),default='slow')
    args.add_argument('--edition',choices=tuple(EDITION),default='film')
    encode(args.parse_args())

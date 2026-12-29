"""Produce a pair of full and thumbnail WebP images per selected in-game exposure."""
from pathlib import Path
import argparse
import hashlib
import runpy
import struct
import subprocess

SHOTS={
    'survey':('Full','Mounted'),
    'lodge':('Full','Trailhead'),
    'case':('Full','Ledger'),
    'telephone':('Full','Exchange'),
    'optics':('Full','NorthVane'),
    'map':('Full','FixMap'),
    'cable':('Full','Carrier'),
    'kit':('Full','Amber'),
    'assay':('Full','Silt'),
    'journal':('Full','Readings'),
    'winter':('Winter','Trailhead'),
    'weather':('Winter','Crest'),
    'evidence':('Rushes',('FieldNotes',60)),
    'chamois':('Rushes',('Chamois',3)),
    'valve':('Rushes',('Governor',33)),
    'mark':('Rushes',('Seal',35)),
}


def dimensions(data):
    if data[:4]!=b'RIFF' or data[8:16]!=b'WEBPVP8 ' or data[23:26]!=b'\x9d\x01\x2a':
        raise ValueError('Check WebP header')
    declared=struct.unpack_from('<I',data,4)[0]
    chunk=struct.unpack_from('<I',data,16)[0]
    if declared+8!=len(data) or 20+chunk+(chunk&1)!=len(data):
        raise ValueError('WebP container or VP8 chunk length mismatch')
    return struct.unpack('<HH',data[26:30])


def export(ffmpeg,image,file,thumb):
    shape=(368,207) if thumb else (1440,810)
    if file.exists():
        raise FileExistsError(file)
    for quality in ((90,86,82,76) if thumb else (92,)):
        # image2pipe emits the encoder's complete still. A muxer that seeks
        # on a non-seekable pipe can append its RIFF length as stray bytes.
        cmd=[ffmpeg,'-hide_banner','-v','error','-threads','2','-i',str(image),
             '-map_metadata','-1','-frames:v','1','-filter_threads','2',
             '-vf',f'scale={shape[0]}:{shape[1]}:flags=lanczos',
             '-pix_fmt','yuv420p','-c:v','libwebp','-quality',str(quality),
             '-compression_level','5','-f','image2pipe','pipe:1']
        data=subprocess.run(cmd,capture_output=True,check=True).stdout
        if dimensions(data)!=shape or len(data)<1024:
            raise ValueError('Check picture dimensions')
        if not thumb or len(data)<=55000:
            break
    else:
        raise ValueError('Large thumbnail')
    file.parent.mkdir(parents=True,exist_ok=True)
    with file.open('xb') as f:
        f.write(data)
    if file.read_bytes()!=data:
        raise IOError(file.name)
    subprocess.run([ffmpeg,'-hide_banner','-v','error','-xerror','-threads','2',
                    '-i',str(file),'-f','null','-'],check=True)
    print(file.name,len(data),hashlib.sha256(data).hexdigest())


def plates(args):
    trial=args.source/'Profile/Saved/SurveyProof'
    reports=list(trial.glob('*/Result.txt'))
    if len(reports)!=1:
        raise ValueError('Use one replay at a time')
    base=reports[0].parent
    if base.name=='Rushes':
        helper=runpy.run_path(str(Path(__file__).with_name('FrameCheck.py')))
        _,fields,takes=helper['read'](base)
        if int(fields['contacts']) or int(fields['intervals']):
            raise ValueError('Use the complete reel')
    elif base.name in ('Full','Winter'):
        lines=reports[0].read_text(encoding='utf-8-sig').splitlines()
        fields=dict(line.split(' ',1) for line in lines)
    else:
        raise ValueError('Expected Full, Winter or Rushes')
    language=fields['language']
    if (fields['result']!='PASS' or language not in ('sk','en') or
            (fields['width'],fields['height'])!=('1440','810')):
        raise ValueError('Expected a 1440x810 completed replay')
    for key,(route,name) in SHOTS.items():
        if base.name!=route:
            continue
        if isinstance(name,tuple):
            label,index=name
            start,count,_=takes[label]
            if not 0<=index<count:
                raise ValueError('Missing frame')
            name=f'Frame{start+index:05d}'
        for thumb in (False,True):
            out=args.output/('Thumbs' if thumb else 'Gallery')/f'{key}.{language}.webp'
            export(args.ffmpeg,base/(name+'.png'),out,thumb)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('source',type=Path)
    args.add_argument('output',type=Path)
    args.add_argument('--ffmpeg',default='ffmpeg')
    plates(args.parse_args())

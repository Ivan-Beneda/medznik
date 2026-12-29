"""Check source media, game data and Unreal package headers without an editor."""
import argparse
import csv
import hashlib
from pathlib import Path
import struct
import wave

BASE=Path(__file__).resolve().parents[1]
MEDIA={
    'Art/Relief.raw':'940bc4852db937297010c89d6b433bcd2171eacc71415745910f2deca227d09c',
    'Content/Survey/Land/Height.raw':'b8b32e14beffc9129db7596e6ec4023329cb8b03ad7df1428ed26450c1df9621',
    'Content/Survey/Land/Surface.raw':'970f88f6983a55e8aa40913d896a4668cba3dbac781c928fff46abc5ce3084c9',
    'Content/Survey/Land/Shoulder.raw':'e8a3fd33d79b04a056e17b7a794ac094db6b5463ac24f6bc1121908a3f4a5d4a',
    'Content/Survey/Ambience/Larch.wav':'ef782f79ab23410dc69c2ac44831f9ea7eb3a4f10f869a9a6c40fab3a92dd233',
    'Content/Survey/Ambience/Shore.wav':'0d806fc71a4375368bfb3bbd9d7d47f590c61e4c04b268922c7653af936661b3',
    'Content/Survey/Ambience/Squall.wav':'d0dec11bba98c4d224dd3b17e5ba0ec9dfa716a074806c601d4e679423b900e6',
    'Content/Survey/Ambience/Stove.wav':'35e324215d0c685fd1678258e4c89a089265bbccd69254f45be1d487fbbbeb70',
}
SECONDS={'Larch':41.5,'Shore':37.5,'Squall':47,'Stove':37}


def digest(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def inventory(table,folder,key,n):
    with table.open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f))
    if len(rows)!=n or len({r[key] for r in rows})!=n:raise ValueError(table.name)
    if folder:
        for record in rows:
            name=record[key]
            if Path(name).name!=name or ':' in name:raise ValueError(name)
            item=folder/name
            if int(record['Bytes'])!=item.stat().st_size or digest(item)!=record['SHA256']:
                raise ValueError(f'Check original {name}')
        print(table.name,n,'source checksums verified')
    else:
        print(table.name,n,'records only. Pass --maps to check the original source images.')


def verify(project,maps):
    inventory(project/'Art/Type/Sources.csv',project/'Art/Type','File',10)
    inventory(project/'Art/SurfaceSources.csv',maps,'Input',60)
    for name,pin in MEDIA.items():
        path=project/name
        if digest(path)!=pin:raise ValueError(name)
        if path.suffix=='.wav':
            with wave.open(str(path),'rb') as audio:
                signature=(audio.getframerate(),audio.getnchannels(),audio.getsampwidth(),audio.getnframes())
                if signature!=(32000,2,2,SECONDS[path.stem]*32000):
                    raise ValueError('Unexpected ambience format')
    print('Four terrain sources and four PCM loops verified')

    field=project/'Content/Fieldwork'
    groups={'Materials':17,'Meshes':125,'Textures':129}
    for section,count in groups.items():
        assets=list((field/section).glob('*.uasset'))
        if len(assets)!=count:raise ValueError((section,len(assets),count))
        for asset in assets:
            if not 1024<asset.stat().st_size<98*1024*1024:raise ValueError(asset.name)
            with asset.open('rb') as f:
                if f.read(4)!=bytes.fromhex('C1832A9E'):raise ValueError(asset.name)
                f.seek(-512,2)
                if not any(f.read()):raise ValueError(asset.name)
    for item in ('Meshes/SK_Chamois','Meshes/SKEL_Chamois','Textures/C_Front','Textures/C_October'):
        if not (field/(item+'.uasset')).is_file():raise ValueError(item)
    print(sum(groups.values()),'Unreal package headers verified')

    ico=(project/'Build/Windows/Application.ico').read_bytes()
    if struct.unpack_from('<HHH',ico)!=(0,1,8):raise ValueError('Missing shell icon')
    for i,edge in enumerate((16,24,32,48,64,96,128,256)):
        w,h,_,_,planes,bits,length,offset=struct.unpack_from('<BBBBHHII',ico,6+i*16)
        if (w or 256,h or 256,planes,bits)!=(edge,edge,1,32) or length+offset>len(ico):
            raise ValueError('Incorrect icon entry')
    bmp=(project/'Content/Splash/Splash.bmp').read_bytes()
    if bmp[:2]!=b'BM' or struct.unpack_from('<iiHH',bmp,18)!=(960,500,1,24):
        raise ValueError('Unexpected splash image')
    print('Eight icon sizes and loading image verified')


def installed(project,content,index):
    # UnrealPak exposes cooked objects as header plus exports. Raw sound and
    # terrain still have to match the four-byte-perfect loops and survey grids.
    stage=content/'Medznik/Content/Survey'
    installed_inputs={p.relative_to(stage) for p in stage.rglob('*') if p.is_file()}
    source=project/'Content/Survey'
    expected={p.relative_to(source) for p in source.rglob('*') if p.is_file()}
    if expected!=installed_inputs:raise ValueError('Survey file list differs')
    for p in expected:
        if digest(stage/p)!=digest(source/p):raise ValueError(p)
    workshop=project/'Content/Fieldwork'
    cooked=index/'Medznik/Content/Fieldwork'
    names={f.relative_to(workshop).with_suffix('') for f in workshop.rglob('*.uasset')}
    for ext in ('.uheader','.uexp'):
        found={p.relative_to(cooked).with_suffix('') for p in cooked.rglob('*'+ext)
               if p.is_file() and p.stat().st_size>0}
        if names!=found:raise ValueError(f'Check cooked package differences {names^found}')
    print(len(names),'paired cooked objects and',len(expected),'matching survey files')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--project',type=Path,default=BASE)
    args.add_argument('--maps',type=Path)
    args.add_argument('--expanded-pak',type=Path)
    args.add_argument('--expanded-store',type=Path)
    ns=args.parse_args()
    verify(ns.project,ns.maps)
    if bool(ns.expanded_pak)!=bool(ns.expanded_store):args.error('Provide both expanded container directories.')
    if ns.expanded_pak:installed(ns.project,ns.expanded_pak,ns.expanded_store)

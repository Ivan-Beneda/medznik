"""Recreate the art press inputs in a separate, new directory.

No editor or project asset changes. Supply a local texture archive matching
Art/SurfaceSources.csv. The optional generator Art/Pigments.py obtains that
inventory separately. Blender runs headlessly in a temporary personal profile.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import os
import shutil
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
PARTS=('Outcrops','Waymarks','Theodolite','Lodge','Furniture','Copse','Cableway',
       'Terminations','Waterworks','Traces','Outposts','Chamois','Afterword')
PRINTS=('BranchCards','Engraving','Stationery','Binding','Signshop','Watermarks',
        'Diopter','Wear','Corner','Study','Fibres','Afterword')


def sha(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def compare(origin,rebuilt):
    if sha(origin)!=sha(rebuilt):
        raise ValueError(f'Check {origin.name} against the original build')


def sheets(art,cache,dest):
    with (art/'SurfaceSources.csv').open(encoding='utf-8-sig',newline='') as f:
        items=list(csv.DictReader(f))
    if len(items)!=60:
        raise ValueError('Check the input inventory')
    for item in items:
        name=item['Input']
        if Path(name).name!=name:
            raise ValueError('Expected a material filename')
        path=cache/name
        if not path.is_file() or path.is_symlink() or sha(path)!=item['SHA256']:
            raise ValueError('Check cached '+name)
        with path.open('rb') as src,(dest/name).open('xb') as dst:
            shutil.copyfileobj(src,dst,1024*1024)
        compare(path,dest/name)


def check(project,work):
    reference=project/'Content/Fieldwork'
    meshes={f.stem for f in (work/'Meshes').glob('*.mesh')}
    textures={f.stem for f in (work/'Textures').iterdir() if f.suffix in ('.png','.jpg','.hdr')}
    models={f.stem[3:] for f in (reference/'Meshes').glob('*.uasset')
            if f.stem.startswith(('SK_','SM_'))}
    maps={f.stem[2:] for f in (reference/'Textures').glob('T_*.uasset')}
    if not meshes or meshes!=models:
        raise ValueError(f'Check mesh list {sorted(meshes^models)}')
    if not textures or textures!=maps:
        raise ValueError(f'Check texture list {sorted(textures^maps)}')
    if (work/'Meshes/Chamois.skin').stat().st_size<16384:
        raise ValueError('Missing rig')
    for name in ('Height.raw','Surface.raw','Shoulder.raw'):
        compare(project/'Content/Survey/Land'/name,work/'Land'/name)
    for name in ('Build/Windows/Application.ico','Content/Splash/Splash.bmp'):
        compare(project/name,work/name)
    faces=project/'Source/Medznik/Print/Faces.inc'
    if faces.read_text(encoding='utf-8')!=(work/'Faces.inc').read_text(encoding='utf-8'):
        raise ValueError('Glyph map differs')
    print(len(meshes),'mesh sources, one skin,',len(textures),'texture sources')
    print('Verified survey grids, type metrics, loading image and icon')


def workshop(args):
    project=args.project.resolve(strict=True)
    art=project/'Art'
    work=args.work.resolve()
    if work.is_relative_to(project):
        raise ValueError('Keep new files outside the project')
    work.mkdir(parents=True,exist_ok=False)
    meshes=work/'Meshes'
    textures=work/'Textures'
    env=os.environ.copy()
    for path in (meshes,textures,work/'Land'):
        path.mkdir()
    for k in ('BLENDER_USER_CONFIG','BLENDER_USER_SCRIPTS','BLENDER_USER_DATAFILES','TEMP'):
        path=work/'Session'/k
        path.mkdir(parents=True,exist_ok=False)
        env[k]=str(path)
    env.update(TMP=env['TEMP'],OPENBLAS_NUM_THREADS='1',OMP_NUM_THREADS='1',PYTHONDONTWRITEBYTECODE='1')
    options=dict(cwd=work,env=env,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    def run(*cmd,data=None):
        subprocess.run(cmd,input=data,**options)
    sheets(art,args.maps.resolve(strict=True),textures)
    for part in PARTS:
        print('Blender',part,flush=True)
        run(args.blender,'--background','--factory-startup','--disable-autoexec',
            '--threads','3','--python-exit-code','9','--python',art/(part+'.py'),'--',meshes)
    run(sys.executable,'-B',art/'Landscape.py',meshes,'--fields',work/'Land')
    for script in ('Weather.py','FirstSnow.py'):
        run(sys.executable,'-B',art/script,work)
    for item in PRINTS:
        run(args.node,art/(item+'.cjs'),textures)
    run(args.node,art/'Letterpress.cjs',textures,work/'Faces.inc')
    path_data=subprocess.run([sys.executable,'-B',art/'TrailInk.py'],stdout=subprocess.PIPE,**options)
    run(args.node,art/'Topograph.cjs',textures,work/'Land',data=path_data.stdout)
    run(args.node,art/'InstrumentCase.cjs',work)
    check(project,work)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('work',type=Path)
    args.add_argument('maps',type=Path)
    args.add_argument('--blender',default='blender')
    args.add_argument('--node',default='node')
    args.add_argument('--project',type=Path,default=ROOT)
    workshop(args.parse_args())

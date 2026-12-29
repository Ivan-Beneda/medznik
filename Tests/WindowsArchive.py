"""Check the staged files, produce a Windows ZIP and verify a fresh extraction."""
from pathlib import Path
import argparse
import hashlib
import runpy
import shutil
import zipfile

ROOT=Path(__file__).resolve().parents[1]
AUDIT=runpy.run_path(str(ROOT/'Tests/ReleaseCheck.py'))['audit']
ZIP='Medznik-1.0.1-Windows-x64.zip'
APP='Medznik-Win64-Shipping.exe'


def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def persist(path,text):
    data=text.encode('utf-8')
    with path.open('xb') as f:
        f.write(data)
    if path.read_bytes()!=data:raise IOError(path.name)


def tree(folder):
    result={}
    for file in sorted(folder.rglob('*')):
        if file.is_symlink() or file.is_junction():raise ValueError('Link in '+folder.name)
        if file.is_file():
            result[file.relative_to(folder).as_posix()]=sha(file)
    return result


def gather(windows,portable,notices):
    expected=set((ROOT/'Tests/WindowsFiles.txt').read_text(encoding='utf-8').splitlines())
    volatile={'Manifest_UFSFiles_Win64.txt','Manifest_NonUFSFiles_Win64.txt'}
    active=set(tree(windows))-volatile
    if not active or active!=expected:
        raise ValueError(f'Check stage file differences {active^expected}')
    source={name:(windows/name) for name in sorted(active)}
    exe='Medznik/Binaries/Win64/'+APP
    if exe not in source:raise ValueError('Main binary missing')
    source[exe]=portable/APP
    source['PLAY.txt']=ROOT/'Docs/Play.txt'
    source['ENGINE.txt']=ROOT/'Docs/Engine.txt'
    source['Notices/Players.txt']=ROOT/'Notices/Players.txt'
    source['Notices/SurfaceSources.csv']=ROOT/'Art/SurfaceSources.csv'
    fonts=ROOT/'Art/Type'
    ofl=sorted(fonts.glob('*-OFL.txt'))
    if len(ofl)!=4:raise ValueError('Check font attribution')
    for file in [fonts/'Sources.csv',*ofl]:
        source['Notices/Type/'+file.name]=file
    records=tree(notices)
    if len(records)!=46 or 'Sources.txt' not in records:raise ValueError('Incomplete runtime credits')
    for name in records:
        if '/' in name or Path(name).suffix.lower() not in ('.txt','.license'):
            raise ValueError('Unreviewed runtime notice')
        source['Notices/Runtime/'+name]=notices/name
    return source


def assemble(inputs,folder):
    folder.mkdir(parents=True,exist_ok=False)
    report={}
    for name,path in sorted(inputs.items()):
        r=Path(name)
        if r.is_absolute() or '..' in r.parts or ':' in name or path.is_symlink():
            raise ValueError(name)
        destination=folder/r
        destination.parent.mkdir(exist_ok=True,parents=True)
        with path.open('rb') as f, destination.open('xb') as copy:
            shutil.copyfileobj(f,copy,1024*1024)
        report[name]=sha(path)
        if sha(destination)!=report[name]:raise IOError(name)
    manifest=''.join(digest+'  '+name+'\n' for name,digest in sorted(report.items()))
    persist(folder/'Files.sha256',manifest)
    report['Files.sha256']=sha(folder/'Files.sha256')
    if not AUDIT(folder):raise ValueError('Review the listed findings')
    return report


def release(windows,portable,notices,work,delivery):
    expanded=work/'Expanded'
    assembled=work/'Files'
    archive=delivery/ZIP
    checksum=delivery/(ZIP+'.sha256')
    for path in (expanded,assembled,archive,checksum):
        if path.exists():raise FileExistsError(path)
    items=gather(windows,portable,notices)
    report=assemble(items,assembled)
    delivery.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED,compresslevel=7) as package:
        for name in sorted(report):
            package.write(assembled/name,name)
    expanded.mkdir(exist_ok=False)
    with zipfile.ZipFile(archive) as check:
        if sorted(check.namelist())!=sorted(report):
            raise ValueError('Missing or unexpected archive member')
        if check.testzip() is not None:raise ValueError('CRC failure')
        check.extractall(expanded)
    if tree(expanded)!=report:raise ValueError('Expanded files differ')
    digest=sha(archive)
    persist(checksum,digest+'  '+ZIP+'\n')
    print('Verified',len(report),'files',archive.stat().st_size,'bytes',digest,ZIP)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    for name in ('windows','portable','notices','work','delivery'):
        args.add_argument(name,type=Path)
    ns=args.parse_args()
    release(ns.windows.resolve(strict=True),ns.portable.resolve(strict=True),
            ns.notices.resolve(strict=True),ns.work.resolve(),ns.delivery.resolve())

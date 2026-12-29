"""Check a source tree, unpacked game or expanded pak and IoStore files.

No scanned text or environment values are printed. A clean pattern check
does not replace reviewing attribution, captures and stage manifests by eye.
"""
from pathlib import Path
import argparse
import os
import re
import sys

EXCLUDED_DIRS={
    'saved','intermediate','deriveddatacache','crashes','crashreportclient',
    'diagnostics','__pycache__','logs','.vs','.vscode','node_modules'
}
EXCLUDED_TYPES={
    '.obj','.log','.pdb','.mdmp','.dmp','.cache','.sav','.db','.sqlite',
    '.sqlite3','.key','.pfx','.pem','.cer','.p12','.backup','.bak','.pyc',
    '.rsp','.lib','.exp','.tmp','.zip','.s16le','.utrace','.etl'
}
READABLE={
    '.cs','.cpp','.h','.inc','.ini','.csv','.txt','.license','.md','.vtt',
    '.ps1','.py','.cjs','.uproject','.json','.xml','.yaml','.yml','.toml'
}
SECRET=re.compile(rb'gh[pousr]_[a-z0-9]{34,}|github_pat_[a-z_0-9]{38,}|'
                  rb'sk-(?:proj-|svcacct-)?[a-z0-9_-]{35,}|(?:akia|asia)[a-z0-9]{16}\b|'
                  rb'-----begin (?:ec |rsa |openssh )?private key-----|'
                  rb'xox[bpars]-[a-z0-9-]{25,}')
CONTACT=re.compile(rb'[a-z0-9.+_-]{1,128}@(?:gmail\.com|icloud\.com|outlook\.com|[^@\s]{1,64}\.sk)\b')


def local_markers():
    result={}
    def add(category,word):
        for codec in ('utf-8','utf-16le'):
            result[word.lower().encode(codec)]=category
    for name in ('COMPUTERNAME','USERNAME'):
        value=os.environ.get(name,'')
        if len(value)>=5:add('local account or computer',value)
    for path in (Path.home(),Path(__file__).resolve().parents[1],Path.cwd().resolve()):
        if path.drive and path.parts[1:]:
            add('workspace directory',path.as_posix())
            add('workspace directory',str(path))
    for label in ('Users','Documents and Settings','UEVFS','EpicGames/UE_','Codex-','Builds/Local'):
        for sep in ('/','\\'):
            add('absolute build path',':'+sep+label.replace('/',sep))
    for text in ('gmail.com','outlook.com','icloud.com'):
        add('private mail provider','@'+text)
    return result


def detail(path,markers):
    problems=set()
    ext=path.suffix.lower()
    if ext in EXCLUDED_TYPES or path.name.lower().startswith('.env'):
        problems.add('private or generated file')
    with path.open('rb') as f:
        carry=b''
        while part:=f.read(4*1024*1024):
            buffer=carry+part.lower()
            carry=buffer[-2048:]
            for text,category in markers.items():
                if text in buffer:problems.add(category)
            if ext in READABLE:
                for view in (buffer,buffer.replace(b'\0',b'')):
                    if SECRET.search(view):problems.add('credential-like sequence')
                    if CONTACT.search(view):problems.add('contact address')
            elif any(s in buffer for s in (b'github_pat_',b'ghp_',b'-----begin ',b'sk-proj-',b'xoxb-')):
                if SECRET.search(buffer):problems.add('binary token')
    return sorted(problems)


def audit(directory):
    base=directory.resolve(strict=True)
    markers=local_markers()
    count=bad=total=0
    for file in sorted(base.rglob('*')):
        r=file.relative_to(base)
        if '.git' in r.parts:continue
        if file.is_symlink() or file.is_junction():
            issues=['link']
        elif file.is_dir():
            issues=['excluded directory'] if file.name.lower() in EXCLUDED_DIRS else []
        else:
            count+=1
            total+=file.stat().st_size
            issues=detail(file,markers)
        if issues:
            print(r,', '.join(issues))
            bad+=1
    print(base.name,'files',count,'bytes',total,'findings',bad)
    return count>0 and bad==0


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('trees',nargs='+',type=Path)
    reports=[audit(root) for root in args.parse_args().trees]
    sys.exit(0 if all(reports) else 1)

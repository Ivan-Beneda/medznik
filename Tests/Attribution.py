"""Check and collect notices for the UE 5.9.0 Windows runtime.

Pass --fetch once to populate the local cache of public licence texts.
The program never uploads project files. Each imported file is pinned.
Check the dependency list against the actual build after engine upgrades.
"""
import argparse
import csv
import hashlib
from pathlib import Path
from urllib.request import urlopen, Request

TABLE=Path(__file__).with_name('NoticeSources.csv')
GIT='https://raw.githubusercontent.com/'
UE='Engine/Source/ThirdParty/Licenses/'


def put(file,data):
    if not file.exists():
        with file.open('xb') as f:
            f.write(data)
    if file.read_bytes()!=data:
        raise IOError(file.name)


def checked(name,data,checksum):
    if hashlib.sha256(data).hexdigest()!=checksum:
        raise ValueError(f'Check changed notice {name}')
    return data


def source_bytes(item,engine,cache,fetch):
    src=item['Source']
    name=item['File']
    if Path(name).name!=name or not name or ':' in name or name in {'.','..'}:
        raise ValueError(name)
    if src.startswith(UE) and src[len(UE):]==Path(src).name:
        return (engine/'Source/ThirdParty/Licenses'/Path(src).name).read_bytes()
    if not src.startswith(GIT):
        raise ValueError(src)
    copy=cache/name
    if not copy.exists() and fetch:
        req=Request(src,headers={'User-Agent':'Medznik-runtime-notice-check/1.0'})
        with urlopen(req,timeout=30) as f:
            if not f.geturl().startswith(GIT):raise ValueError('Unexpected notice location')
            data=f.read(256*1024)
        put(copy,checked(name,data,item['SHA256']))
    return copy.read_bytes()


def collect(engine,cache,output,fetch):
    cache.mkdir(parents=True,exist_ok=True)
    third=engine/'Source/ThirdParty'
    result={}
    sources=[]
    with TABLE.open(encoding='utf-8-sig',newline='') as f:
        for item in csv.DictReader(f):
            name=item['File']
            if name in result:raise ValueError(name)
            content=source_bytes(item,engine,cache,fetch)
            checked(name,content,item['SHA256'])
            if name=='Intel-Extensions-Framework.txt':
                # The public header specifies the SPDX MIT identifier and
                # holder. Combine it with that licence's canonical text.
                header=(third/'Intel/ExtensionsFramework/igdext.h').read_bytes()[:400]
                if (b'Copyright (C) 2025 Intel Corporation' not in header
                        or b'SPDX-License-Identifier: MIT' not in header):
                    raise ValueError('Review the Intel graphics notice.')
                marker=b'<year> <copyright holders>'
                if content.count(marker)!=1:raise ValueError('Review the MIT text.')
                content=content.replace(marker,b'2025 Intel Corporation')
                sources.append('Intel-Extensions-Framework.txt  Engine/Source/ThirdParty/Intel/ExtensionsFramework/igdext.h')
            result[name]=content
            sources.append(name+'  '+item['Source'])
    candidates=sorted((third/'libpas').rglob('bmalloc_heap_ue.h'))
    if len(candidates)!=1:raise ValueError('Review the libpas version')
    notice=candidates[0].read_text(encoding='utf-8-sig').strip().partition('*/')[0]
    if not notice.startswith('/*') or 'Redistribution' not in notice or '#include' in notice:
        raise ValueError('Check the libpas attribution block')
    result['libpas.txt']=(notice.rstrip()+'\n */\n').encode()
    sources.append('libpas.txt  Engine/'+candidates[0].relative_to(engine).as_posix()+' notice')
    if len(result)!=45:raise ValueError('Review inventory')
    output.mkdir(parents=True,exist_ok=False)
    for name,data in sorted(result.items()):
        put(output/name,data)
    put(output/'Sources.txt',('\n'.join(sorted(sources))+'\n').encode())
    print('Checked and collected',len(result),'third-party notices')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('engine',type=Path)
    args.add_argument('cache',type=Path)
    args.add_argument('output',type=Path)
    args.add_argument('--fetch',action='store_true')
    ns=args.parse_args()
    collect(ns.engine.resolve(strict=True),ns.cache.resolve(),ns.output.resolve(),ns.fetch)

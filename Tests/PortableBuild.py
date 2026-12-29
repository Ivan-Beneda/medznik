"""Re-link a locally built Medznik 1.0 Shipping game with relocatable paths.

Use a trusted UBT build, the same UE 5.9 installation and its x64 MSVC
developer shell. All new objects and symbols go into an empty work folder.
Only the Shipping executable is for the packaged game.
"""
from pathlib import Path
import argparse
import hashlib
import re
import shutil
import subprocess

STEM='Medznik-Win64-Shipping'
PLUGIN_UNIT='Runtime/Projects/Private/PluginManager.cpp'


def fresh(path,body):
    data=body.encode('utf-8')
    with path.open('xb') as f:
        f.write(data)
    if path.read_bytes()!=data:raise IOError(path)
    return path


def load(path):
    return path.read_text(encoding='utf-8-sig')


def once(text,old,new):
    a=old.as_posix() if isinstance(old,Path) else old
    b=new.as_posix() if isinstance(new,Path) else new
    if text.count(a)!=1:raise ValueError('Check generated arguments for '+a)
    return text.replace(a,b)


def execute(tool,source,body,dest):
    rules=fresh(dest.with_suffix(dest.suffix+'.rsp'),body)
    subprocess.run([tool,'@'+str(rules)],cwd=source,check=True)
    if not dest.is_file() or dest.stat().st_size<256:raise IOError(dest.name)


def private_symbols(module,output):
    # The compiled game does not need the development machine's virtual
    # source locations. Resolve Engine from the running executable.
    key,value={'BuildSettings':('UE_VFS_PATHS',''),
               'Medznik':('UE_ENGINE_DIRECTORY','../../../Engine/')}[module]
    override=fresh(output/(module+'.local.h'),f'#undef {key}\n#define {key} "{value}"\n')
    return f'\n/FI"{override.as_posix()}"\n'


def compile_module(module,folder,unit,compiler,source,output):
    # /FC bakes absolute file paths into diagnostics. Keep the project's
    # original PCH, build configuration, libraries and version metadata.
    shared=folder/(module+'.Shared.rsp')
    lines=load(shared).splitlines()
    relative=[s for s in lines if s.strip()!='/FC']
    fresh(output/shared.name,'\n'.join(relative)+'\n')
    original=load(folder/(unit+'.obj.rsp'))
    flags=once(original,shared,output/shared.name)

    def build(target,options):
        for suffix in ('.sarif','.obj','.dep.json'):
            options=once(options,folder/(unit+suffix),output/(target+suffix))
        path=output/(target+'.obj')
        execute(compiler,source,options,path)
        return path

    products=[]
    if module=='Projects':
        # Compile the plugin manager with a source-relative filename.
        # Its diagnostic __FILE__ string would contain a host directory.
        # Reuse the order of the other includes from this exact UBT run.
        listing=re.findall(r'^#include "([^"]+)"',load(folder/unit),re.MULTILINE)
        if listing.count(PLUGIN_UNIT)!=1 or len(listing)<2:
            raise ValueError('Unexpected UE Projects translation unit')
        if any(Path(x).is_absolute() or '..' in Path(x).parts for x in listing):
            raise ValueError('Unexpected include path')
        rest='\n'.join(f'#include "{name}"' for name in listing if name!=PLUGIN_UNIT)
        fresh(output/unit,rest+'\n')
        path_arg='"'+(folder/unit).as_posix()+'"'
        single=once(flags,path_arg,'"'+PLUGIN_UNIT+'"')
        products.append(build('PluginManager.cpp',single))
        flags=once(flags,path_arg,'"'+(output/unit).as_posix()+'"')
    else:
        flags+=private_symbols(module,output)
    products.insert(0,build(unit,flags))
    return '\n'.join('"'+file.as_posix()+'"' for file in products)


def portable(engine,project,output):
    compiler=shutil.which('cl.exe')
    linker=shutil.which('link.exe')
    if not compiler or not linker:raise EnvironmentError('Open the x64 MSVC developer shell')
    source=engine/'Source'
    x64=project/'Intermediate/Build/Win64/x64'
    app=x64/'Medznik/Shipping'
    link=load(app/(STEM+'.exe.rsp'))
    if '/PDBALTPATH:%_PDB%' not in link:raise ValueError('Verify symbol paths')
    modules=[
        ('BuildSettings',app/'BuildSettings','Module.BuildSettings.cpp'),
        ('Projects',app/'Projects','Module.Projects.cpp'),
        ('Medznik',x64/'UnrealGame/Shipping/Medznik','Medznik.cpp')
    ]
    output.mkdir(parents=True,exist_ok=False)
    for module,folder,unit in modules:
        objects=compile_module(module,folder,unit,compiler,source,output)
        key='"'+(folder/(unit+'.obj')).as_posix()+'"'
        link=once(link,key,objects)
    for suffix in ('.exe','.pdb'):
        file=STEM+suffix
        link=once(link,project/'Binaries/Win64'/file,output/file)
    if '/CGTHREADS:' not in link.upper():link+='\n/CGTHREADS:2\n'
    if '/IMPLIB:' not in link.upper():link+='/IMPLIB:"'+(output/(STEM+'.lib')).as_posix()+'"\n'
    game=output/(STEM+'.exe')
    execute(linker,source,link,game)
    with game.open('rb') as binary:
        print(game.name,game.stat().st_size,hashlib.file_digest(binary,'sha256').hexdigest())


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('engine',type=Path)
    args.add_argument('build',type=Path,help='Project folder built by UAT')
    args.add_argument('output',type=Path)
    ns=args.parse_args()
    portable(ns.engine.resolve(strict=True),ns.build.resolve(strict=True),ns.output.resolve())

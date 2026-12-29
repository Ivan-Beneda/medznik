"""Instrument three local Shipping translation units for a private timing replay.

Use your own trusted UE 5.9 UBT and Tests/PortableBuild.py output. The original
project, compiled objects, Shipping game and save profiles remain read-only.
No editor or cooking is needed. The new executable is for the test only.
"""
from pathlib import Path
import argparse
import hashlib
import runpy
import shutil
import subprocess

HERE=Path(__file__).resolve().parent
MARKS='CheckpointMarks.h'
APP='Medznik-Win64-Shipping'
ORIGINAL={
    'Trial.cpp':'7eda76edf79bcc1f999a5035055b1f061242d1b5c4c59b3a56b3d45739d4077b',
    'Controls.cpp':'0f9f5650a028549cb0c1bf0d5bd79fd400101b97bf4fc4731e28702134c418e6',
    'FieldSave.cpp':'703776dcdef1788bf99c1f4eda5d175861989b3161cdf867e816439bf0bb0e28',
}
EDIT={
    'Trial.cpp':(
        ('#include "UnrealClient.h"', '''#include "UnrealClient.h"
#define MEDZNIK_PROBE_DRIVER
#include "CheckpointMarks.h"'''),
        ('    Controller.InputKey(Event);', '''    if (MedznikProbe::Current && Key==EKeys::E)
    {
        if (Type==IE_Pressed) ++MedznikProbe::Current->Down;
        if (Type==IE_Released) ++MedznikProbe::Current->Up;
    }
    Controller.InputKey(Event);'''),
        ('        const auto Times=TrialFolder/TEXT("Intervals.csv");',
         '''        const auto Times=TrialFolder/TEXT("Intervals.csv");
        const auto Diagnostic=TrialFolder/TEXT("PhaseEvents.csv");
        FString Rows,Confirmation;
        bSuccess &= MedznikProbe::Print(Rows) &&
            !FPaths::FileExists(Diagnostic) &&
            FFileHelper::SaveStringToFile(Rows,*Diagnostic,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) &&
            FFileHelper::LoadFileToString(Confirmation,*Diagnostic) && Confirmation==Rows;'''),
        ('        const double Now=FPlatformTime::Seconds();',
         '''        const double Now=FPlatformTime::Seconds();
        MedznikProbe::Finish(Frame-StartFrame,FrameStart,Now);'''),
        ('        if (Step.type==I::Press)',
         '''        if (bTiming && !Take.IsEmpty()) MedznikProbe::Start(TakeCount+1,MovieFrame-StartFrame);
        if (Step.type==I::Press)'''),
        ('        Update(float(Dt));',
         '''        MedznikProbe::Stamp(&MedznikProbe::FObservation::Input);
        Update(float(Dt));
        MedznikProbe::Stamp(&MedznikProbe::FObservation::Update);'''),
        ('        if (bRecording) PrintSound(!Rolling && Step.type==I::Press?.082:Dt);',
         '''        if (bRecording) PrintSound(!Rolling && Step.type==I::Press?.082:Dt);
        MedznikProbe::Stamp(&MedznikProbe::FObservation::Audio);'''),
    ),
    'Controls.cpp':(
        ('#include "Scalability.h"', '''#include "Scalability.h"
#include "CheckpointMarks.h"'''),
        ('    Game.press(Action);',
         '''    if (MedznikProbe::Current && Action==basin::Act::Use) ++MedznikProbe::Current->Use;
    Game.press(Action);'''),
        ('    SaveBook();',
         '''    if (MedznikProbe::Current) ++MedznikProbe::Current->Checks;
    MedznikProbe::Stamp(&MedznikProbe::FObservation::Check);
    SaveBook();
    MedznikProbe::Stamp(&MedznikProbe::FObservation::Returned);'''),
    ),
    'FieldSave.cpp':(
        ('#include "Misc/Paths.h"', '''#include "Misc/Paths.h"
#include "CheckpointMarks.h"'''),
        ('        TUniquePtr<IFileHandle> Out(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*File));',
         '''        MedznikProbe::Stamp(&MedznikProbe::FObservation::Opening);
        TUniquePtr<IFileHandle> Out(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*File));
        MedznikProbe::Stamp(&MedznikProbe::FObservation::Opened);'''),
        ('        if (!Out || !Out->Write(Block.data(),int64(Block.size())) || !Out->Flush(true)) return Failed();',
         '''        if (!Out || !Out->Write(Block.data(),int64(Block.size()))) return Failed();
        MedznikProbe::Stamp(&MedznikProbe::FObservation::Written);
        if (!Out->Flush(true)) return Failed();
        MedznikProbe::Stamp(&MedznikProbe::FObservation::Flushed);'''),
        ('    TArray<uint8> Verification;',
         '''    MedznikProbe::Stamp(&MedznikProbe::FObservation::Closed);
    TArray<uint8> Verification;'''),
        ('    Stored=Revision;\n    Saved=Checkpoint;',
         '''    MedznikProbe::Stamp(&MedznikProbe::FObservation::Verified);
    if (MedznikProbe::Current) ++MedznikProbe::Current->Files;
    Stored=Revision;
    Saved=Checkpoint;'''),
    ),
}


def sha(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def read(file):
    return file.read_text(encoding='utf-8-sig')


def patch(name,text,once):
    if hashlib.sha256(text.encode('utf-8')).hexdigest()!=ORIGINAL[name]:
        raise ValueError('This test requires the unmodified 1.0.0 source for '+name)
    body=text
    for old,new in EDIT[name]:
        body=once(body,old,new)
    # Verify an exact inverse before any separate compilation.
    restored=body
    for old,new in reversed(EDIT[name]):
        restored=once(restored,new,old)
    if restored!=text:
        raise ValueError('Unexpected source change')
    if name=='FieldSave.cpp':
        for required in ('Out->Write(', 'Out->Flush(true)', 'ReadPage(File,Verification)',
                         'FMemory::Memcmp(Block.data(),Verification.GetData(),Block.size())'):
            if body.count(required)!=1:
                raise ValueError('Missing durability step')
    return body


def under(candidate,parent):
    return candidate==parent or candidate.is_relative_to(parent)


def compile_probe(engine,build,portable,output,plan):
    source=engine/'Source'
    for existing in (engine,build,portable,HERE):
        if under(output,existing):
            raise ValueError('Choose a separate work location')
    module=build/'Source/Medznik'
    obj=build/'Intermediate/Build/Win64/x64/UnrealGame/Shipping/Medznik'
    tools=runpy.run_path(str(build/'Tests/PortableBuild.py'))
    fresh,once=tools['fresh'],tools['once']
    compiler=shutil.which('cl.exe')
    linker=shutil.which('link.exe')
    if not plan and (not compiler or not linker):
        raise EnvironmentError('Use the x64 MSVC developer shell matching the Shipping build')
    if not (portable/(APP+'.exe')).is_file():
        raise ValueError('Finish the portable relink first')
    rules=read(portable/(APP+'.exe.rsp'))
    if '/INCREMENTAL:NO' not in rules or '/PDBALTPATH:%_PDB%' not in rules:
        raise ValueError('Unexpected linker options')
    if any(f in rules.upper() for f in ('/IMPLIB:','/MAP:','/ILK:','/PDBSTRIPPED:')):
        raise ValueError('Review extra linker destinations')
    for ext in ('.exe','.pdb'):
        rules=once(rules,portable/(APP+ext),output/(APP+ext))
    rules+='\n/CGTHREADS:2\n/IMPLIB:"'+(output/(APP+'.lib')).as_posix()+'"\n'
    shared='Medznik.Shared.rsp'
    if '/FC' in read(portable/shared).splitlines():
        raise ValueError('Expected the relocatable module response')
    output.mkdir(parents=True,exist_ok=False)
    fresh(output/MARKS,read(HERE/MARKS))
    before={name:sha(module/name) for name in ORIGINAL}
    commands=[]
    for unit in ORIGINAL:
        body=patch(unit,read(module/unit),once)
        fresh(output/unit,body)
        cmd=read(obj/(unit+'.obj.rsp'))
        if '/Yu"' not in cmd or '/Yc"' in cmd:
            raise ValueError('The test only reuses existing precompiled headers')
        cmd=once(cmd,'"'+(module/unit).as_posix()+'"','"'+(output/unit).as_posix()+'"')
        cmd=once(cmd,obj/shared,portable/shared)
        for suffix in ('.obj','.sarif','.dep.json'):
            cmd=once(cmd,obj/(unit+suffix),output/(unit+suffix))
        path=output/(unit+'.obj')
        commands.append((compiler,fresh(output/(unit+'.obj.rsp'),cmd),path))
        rules=once(rules,obj/(unit+'.obj'),path)
    binary=output/(APP+'.exe')
    commands.append((linker,fresh(output/(APP+'.exe.rsp'),rules),binary))
    if plan:
        print('Three files passed the original-source and reversible-patch checks')
        return
    for tool,rsp,target in commands:
        subprocess.run([tool,'@'+str(rsp)],cwd=source,check=True)
        if not target.is_file() or target.stat().st_size<256:
            raise IOError(target.name)
    if before!={name:sha(module/name) for name in ORIGINAL}:
        raise ValueError('Original source drifted during this test')
    if sha(binary)==sha(portable/binary.name):
        raise ValueError('Diagnostic binary unexpectedly matches the base game')
    print('Private build',binary.stat().st_size,'bytes',sha(binary))


def snapshot(root):
    result={}
    for path in sorted(root.rglob('*')):
        if path.is_symlink() or path.is_junction():
            raise ValueError('Refusing a linked stage')
        if path.is_file():
            result[path.relative_to(root).as_posix()]=sha(path)
    return result


def stage(base,portable,probe,output):
    for folder in (base,portable,probe,HERE):
        if under(output,folder):
            raise ValueError('Use a new folder separate from the inputs')
    manifest='Files.sha256'
    original=snapshot(base)
    recorded=read(base/manifest).splitlines()
    expected={line.split('  ',1)[1]:line.split('  ',1)[0] for line in recorded}
    if (len(expected)!=len(recorded) or len(expected)!=78 or
            original!={**expected,manifest:sha(base/manifest)}):
        raise ValueError('Use an unmodified extraction of your 1.0.0 Windows ZIP')
    exe='Medznik/Binaries/Win64/'+APP+'.exe'
    if sha(portable/(APP+'.exe'))!=expected.get(exe):
        raise ValueError('The baseline must use the matching portable executable')
    test_exe=probe/(APP+'.exe')
    alternate=sha(test_exe)
    if alternate==expected[exe]:
        raise ValueError('No diagnostic instrumentation')
    output.mkdir(parents=True,exist_ok=False)
    for label in ('A1','B1','B2','A2'):
        binary=label.startswith('B')
        dest=output/label
        desired=dict(expected)
        if binary:
            desired[exe]=alternate
        for name,digest in sorted(desired.items()):
            path=dest/name
            path.parent.mkdir(parents=True,exist_ok=True)
            source=test_exe if binary and name==exe else base/name
            with source.open('rb') as f,path.open('xb') as copy:
                shutil.copyfileobj(f,copy,1024*1024)
            if sha(path)!=digest:
                raise IOError('The isolated content differs from its source')
        body=''.join(v+'  '+k+'\n' for k,v in sorted(desired.items())).encode('utf-8')
        with (dest/manifest).open('xb') as f:
            f.write(body)
        desired[manifest]=hashlib.sha256(body).hexdigest()
        if snapshot(dest)!=desired or (not binary and desired!=original):
            raise IOError('Invalid stage '+label)
        print(label,len(desired),'verified artifacts, changed',
              sorted(name for name,v in desired.items() if v!=original[name]))
    if snapshot(base)!=original:
        raise IOError('Original extraction changed during copy')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    command=args.add_subparsers(dest='operation',required=True)
    for name in ('build','stage'):
        p=command.add_parser(name)
        if name=='build':
            p.add_argument('engine',type=Path,help='Engine folder with Source')
            p.add_argument('build',type=Path,help='Project folder after BuildCookRun')
            p.add_argument('--plan',action='store_true',help='Only prepare the response files')
        else:
            p.add_argument('base',type=Path,help='Clean extraction of the matching local Windows ZIP')
            p.add_argument('probe',type=Path,help='Private diagnostic build directory')
        p.add_argument('portable',type=Path,help='Original, complete PortableBuild.py directory')
        p.add_argument('output',type=Path,help='New separate location, outside all inputs')
    ns=args.parse_args()
    outputs=(ns.portable.resolve(strict=True),ns.output.resolve())
    if ns.operation=='build':
        compile_probe(ns.engine.resolve(strict=True),ns.build.resolve(strict=True),*outputs,ns.plan)
    else:
        stage(ns.base.resolve(strict=True),outputs[0],ns.probe.resolve(strict=True),outputs[1])

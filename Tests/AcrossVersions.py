"""Compare four matched Windows runs or independently review published numbers.

A1 and A2 are release 1.0.0, B1 and B2 are release 1.0.1. Every capture
must be the 1024 x 576 DX12, quality 1, SK Rushes timing run. The data are
elapsed game-thread intervals, including waits. No profile is exported.
"""
import argparse
import csv
import hashlib
import io
import math
from pathlib import Path
import re
import runpy
import statistics

RUNS=('A1','B1','B2','A2')
MANIFEST={
    'A':'162fcb474f5b2e8cadd3047405c216b60808b70d3e3b267484a24edc94c14b48',
    'B':'dc59dfb11c95c56d718438e0260bcbc6e724ce5e3a6a3b769054ae90b4c990dd',
}
PACING=runpy.run_path(str(Path(__file__).with_name('Pacing.py')))
CHECK=PACING['CHECK']
# Exact action positions come from the controller script. Six alter the
# saved revision. Two other E actions provide non-changing comparisons.
LABELS=((3,10),(4,33),(5,32),(6,35),(7,82),(9,158),(11,44),(14,10))
CHANGES=((3,10),(4,33),(5,32),(7,82),(9,158),(11,44))
FRAME=1000/30
LIMIT=1000/24

def need(ok,message):
    if not ok: raise ValueError(message)

def sha(path):
    with path.open('rb') as f: return hashlib.file_digest(f,'sha256').hexdigest()

def validate_game(root,role):
    marker=root/'Files.sha256'
    need(sha(marker)==MANIFEST[role],'Use an intact extracted release')
    names=set()
    for line in marker.read_text(encoding='ascii').splitlines():
        stamp,name=line.split('  ',1)
        file=root/name
        need(name not in names and file.is_file() and not file.is_symlink() and sha(file)==stamp,
             'Game files changed')
        names.add(name)
    need(len(names)==78,'Check the release inventory')


def inputs(folder):
    base,fields,takes=CHECK['read'](folder)
    need(not any((folder/'Profile/Saved/Crashes').glob('*')),'Unexpected crash artifact')
    need(fields['language']=='sk' and fields['scale']=='100.0' and fields['revision']=='34'
         and fields['input_events']=='25344' and fields['motion_steps']=='6049','Controller itinerary changed')
    need(not (base/'Phases.csv').exists(),'Use the ordinary timing mode')
    _,_,pcm,body=PACING['capture'](folder,1024,576,1)
    book=folder/'Profile/Saved/Fieldbook'
    pages=tuple(sha(book/(side+'.sav')) for side in ('North','South'))
    return (fields,tuple(takes.items()),pcm,pages),body


def numbers(body):
    lines=body.decode('ascii').splitlines()
    need(lines[0]=='take_id,frame,ms' and len(lines)==1680,'Unexpected interval table')
    values={}
    for line in lines[1:]:
        need(re.fullmatch(r'[1-9][0-9]?,[0-9]+,[0-9]+\.[0-9]{5}',line),'Invalid duration')
        take,frame,ms=line.split(',')
        key=(int(take),int(frame))
        need(1<=key[0]<=16 and key[1]>=4 and key not in values and float(ms)>0,'Bad take index')
        values[key]=float(ms)
    expected=[]
    for take in range(1,17):
        labels=[frame for t,frame in values if t==take]
        need(len(labels)>=8,'Missing take')
        expected.extend((take,n) for n in range(4,len(labels)+4))
    need(list(values)==expected,'Missing or unsorted interval')
    return values


def ranked(samples,percentile):
    return sorted(samples)[math.ceil(len(samples)*percentile/100)-1]

def stats(values):
    return [len(values),statistics.fmean(values),statistics.median(values),ranked(values,95),
            ranked(values,99),max(values),sum(v>LIMIT for v in values),sum(v>50 for v in values)]

def pack(rows):
    stream=io.StringIO(newline='')
    writer=csv.writer(stream,lineterminator='\n')
    for row in rows:
        writer.writerow([f'{v:.5f}' if isinstance(v,float) else str(v) for v in row])
    return stream.getvalue().encode('ascii')

def window(all_ms,key):
    t,k=key
    return tuple(all_ms[t,k+i] for i in range(-2,7))

def summary(data):
    aggregate=[['run','scope','frames','mean_ms','p50_ms','p95_ms','p99_ms','max_ms','over_24hz','over_50ms']]
    events=[['run','take_id','frame','change',*[f'ms_{n}' for n in ('p2','p1','at','n1','n2','n3','n4','n5','n6')],
             'sum_9_ms','sum_abs_error_9_ms','max_9_ms']]
    differences=[['pair','take_id','frame','change','a_ms','b_ms','a_minus_b_ms',
                  'a_minus_b_peak_ms','a_minus_b_sum_ms','a_minus_b_abs_error_ms']]
    for name in RUNS:
        values=data[name]
        groups={'all':list(values.values()),
                'changes':[values[k] for k in CHANGES],
                'other_use':[values[k] for k in LABELS if k not in CHANGES],
                'rest':[v for k,v in values.items() if k not in LABELS],
                'adjacent':[v for k in CHANGES for i,v in enumerate(window(values,k)) if i!=2],
                'outside':[v for (t,n),v in values.items() if all(t!=u or not f-2<=n<=f+6 for u,f in LABELS)]}
        for scope,samples in groups.items(): aggregate.append([name,scope,*stats(samples)])
        for k in LABELS:
            around=window(values,k)
            events.append([name,*k,int(k in CHANGES),*around,sum(around),sum(abs(s-FRAME) for s in around),max(around)])
    for number in (1,2):
        a,b=data[f'A{number}'],data[f'B{number}']
        for k in LABELS:
            va,vb=window(a,k),window(b,k)
            differences.append([number,*k,int(k in CHANGES),a[k],b[k],a[k]-b[k],max(va)-max(vb),
                                sum(va)-sum(vb),sum(abs(v-FRAME) for v in va)-sum(abs(v-FRAME) for v in vb)])
    return {'intervals.csv':pack(aggregate),'events.csv':pack(events),'pairs.csv':pack(differences)}

def report(data):
    for run in RUNS:
        values=data[run]
        changes=[values[k] for k in CHANGES]
        print(run,'shots 16, intervals',stats(list(values.values())))
        print(run,'six changes',changes,'median',statistics.median(changes))
    for role in ('A','B'):
        changed=[data[role+i][k] for i in ('1','2') for k in CHANGES]
        near=[window(data[role+i],k) for i in ('1','2') for k in CHANGES]
        rest=[v for i in ('1','2') for k,v in data[role+i].items() if k not in LABELS]
        print(role,'change stats',stats(changed))
        print(role,'window peak, total and sum absolute error medians',
              statistics.median(map(max,near)),statistics.median(map(sum,near)),
              statistics.median(sum(abs(v-FRAME) for v in w) for w in near))
        print(role,'without Use',stats(rest))
    pairs=[(window(data['A'+i],k),window(data['B'+i],k)) for i in ('1','2') for k in CHANGES]
    for label,metric in [('event',lambda w:w[2]),('window peak',max),('window sum',sum),
                         ('window absolute deviations',lambda w:sum(abs(v-FRAME) for v in w))]:
        changes=[metric(a)-metric(b) for a,b in pairs]
        print(label,'A minus B median',statistics.median(changes),
              'positive',sum(x>0 for x in changes),'over +2 ms',sum(x>2 for x in changes),
              'under -2 ms',sum(x< -2 for x in changes))

def main(args):
    tables={}
    if args.replays:
        need(args.old and args.new,'Both release folders are required')
        validate_game(args.old,'A')
        validate_game(args.new,'B')
        signatures=[]
        for run in RUNS:
            identity,tables[run+'.csv']=inputs(args.replays/run)
            signatures.append(identity)
        need(all(item==signatures[0] for item in signatures),'Inputs, PCM, offsets or page bytes changed')
        print('Matched result fields, take offsets, PCM and both pages')
    else:
        need(not any((args.old,args.new,args.export)),'Use --tables alone to recheck the published numbers')
        tables={run+'.csv':(args.tables/(run+'.csv')).read_bytes() for run in RUNS}

    data={name:numbers(tables[name+'.csv']) for name in RUNS}
    need(all(tuple(row)==tuple(data['A1']) for row in data.values()),'Interval locations differ')
    report(data)
    tables.update(summary(data))
    if args.tables:
        for name,body in tables.items():
            need((args.tables/name).read_bytes()==body,'Published table differs from recomputation')
        print('Reproduced all summary rows from the four numeric files')
    elif args.export:
        args.export.mkdir(parents=True,exist_ok=False)
        for name,body in tables.items():
            output=args.export/name
            with output.open('xb') as f:f.write(body)
            need(output.read_bytes()==body,'Export readback failed')
            print(name,len(body),sha(output))


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    source=args.add_mutually_exclusive_group(required=True)
    source.add_argument('--replays',type=Path,help='Folder with A1, B1, B2, A2 replay subfolders')
    source.add_argument('--tables',type=Path,help='Folder with four normalised captures and three summaries')
    for option in ('old','new','export'):
        args.add_argument('--'+option,type=Path)
    main(args.parse_args())

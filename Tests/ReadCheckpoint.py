"""Check and summarise the Medznik ABBA sequence and a separate BA repeat.

Only the three small numeric tables are written. No paths, timestamps, profile
identifiers, controller logs, saves, sound, or source frames are exported.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import math
import re
import runpy
import statistics

RUNS=('A1','B1','B2','A2','B3','A3')
OBSERVED=('B1','B2','B3')
# Position codes established from the original C++ Rehearsal. Neither table
# infers the location of an action by finding slow frames.
USE=((3,10),(4,33),(5,32),(6,35),(7,82),(9,158),(11,44),(14,10))
CHANGED=((3,10),(4,33),(5,32),(7,82),(9,158),(11,44))
PARAMS={'width':'1024','height':'576','quality':'1','scale':'100.0','language':'sk',
        'movie_frames':'1743','intervals':'1679','input_events':'25344','motion_steps':'6049',
        'contacts':'0','exposures':'0','restored':'0','observations':'2','finds':'13',
        'result':'PASS','step':'284','metres':'1110.754','revision':'34'}
FLAGS=('e_down','e_up','use','checks','saved')
TIMES=('interval_ms','gap_ms','input_ms','update_ms','save_ms','preflight_ms',
       'open_ms','write_ms','flush_ms','close_ms','verify_ms','return_ms','audio_ms','tail_ms')
WHOLE=('gap_ms','input_ms','update_ms','audio_ms','tail_ms')
INNER=('preflight_ms','open_ms','write_ms','flush_ms','close_ms','verify_ms','return_ms')
SELECTED=('save_ms','flush_ms','open_ms','close_ms','verify_ms','audio_ms')
SUMMARY=['run','samples','mean_ms','p50_ms','p95_ms','p99_ms','max_ms','above_1000_div_24','above_50',
         'changed_action_p50_ms','unchanged_action_p50_ms','other_frame_p50_ms',
         *(name.replace('_ms','_p50_ms') for name in SELECTED)]
EVENT=['run','take_id','frame','prior_ms','interval_ms','next_ms',*FLAGS,*TIMES[1:]]
TAIL=['run','take_id','frame','scripted_use','interval_ms',*WHOLE,'save_ms']


def expect(condition,problem):
    if not condition:
        raise ValueError(problem)


def number(raw):
    expect(re.fullmatch(r'0|[0-9]{1,6}\.[0-9]{5}',raw),'Invalid decimal')
    return float(raw)


def exact_positions(rows,field):
    return tuple(key for key,r in rows.items() if r[field])


def within(part,whole,tolerance=.00005):
    return abs(part-whole)<=tolerance+1.e-10


def reading(raw,expected):
    expect(all(raw[k] in ('0','1') for k in FLAGS),'Bad event counter')
    r={**{k:int(raw[k]) for k in FLAGS},**{k:number(raw[k]) for k in TIMES}}
    expect(r['e_down']==r['e_up']==r['use'] and r['checks']==1,'Dispatch mismatch')
    expect(r['interval_ms']==expected,'Probe timestamp differs from the original clock')
    expect(within(sum(r[k] for k in WHOLE),expected),'Clock decomposition')
    expect(r['save_ms']<=r['update_ms']+.00001,'Save outside update')
    if r['saved']:
        expect(within(sum(r[k] for k in INNER),r['save_ms']),'Incomplete save path')
    else:
        expect(all(r[k]==0 for k in INNER),'Unexpected output timing')
    return r


def phases(source,intervals):
    rows={}
    with source.open(encoding='utf-8-sig',newline='') as f:
        reader=csv.DictReader(f)
        expect(reader.fieldnames==['take_id','frame',*FLAGS,*TIMES],'Unexpected probe fields')
        for raw in reader:
            key=(int(raw['take_id']),int(raw['frame']))
            expect(key in intervals and key not in rows and None not in raw,'Unpaired probe frame')
            rows[key]=reading(raw,intervals[key])
    expect(tuple(rows)==tuple(intervals),'Probe order or coverage changed')
    expect(exact_positions(rows,'e_down')==USE,'Compare the C++ Use sequence')
    expect(exact_positions(rows,'saved')==CHANGED,'Check the C++ revision sequence')
    return rows


def inspect(group,folder,helpers):
    base,fields,takes=helpers['read'](folder)
    expect(all(fields.get(key)==value for key,value in PARAMS.items()),'Unexpected launch mode or route')
    expect(base.name=='Rushes' and not any(base.glob('*.png')),'Use Timing without readback')
    offsets={(name,i):(uid,i) for uid,(name,(_,n,_)) in enumerate(takes.items(),1) for i in range(4,n)}
    intervals={}
    with (base/'Intervals.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=csv.reader(f)
        expect(next(rows)==['take','frame','milliseconds'],'Check interval columns')
        for name,frame,tick in rows:
            key=offsets[(name,int(frame))]
            expect(key not in intervals and number(tick)>0,'Bad interval')
            intervals[key]=number(tick)
    expect(len(intervals)==1679 and tuple(intervals)==tuple(offsets.values()),'Interval order or coverage')
    diagnostic=base/'PhaseEvents.csv'
    expect(diagnostic.exists()==(group in OBSERVED),'Wrong probe or baseline')
    detail=phases(diagnostic,intervals) if group in OBSERVED else {}
    def signature(file):
        with file.open('rb') as f:
            return hashlib.file_digest(f,'sha256').digest()
    stamps=[signature(base/'Field.s16le')]
    for slot in ('North.sav','South.sav'):
        path=base.parent.parent/'Fieldbook'/slot
        expect(path.stat().st_size==162,'Unexpected page size')
        stamps.append(signature(path))
    return intervals,detail,(fields,takes,stamps)


def percentile(values,percent):
    ordered=sorted(values)
    return ordered[math.ceil(len(values)*percent/100)-1]


def fmt(value):
    return f'{value:.5f}'


def serialise(rows):
    stream=io.StringIO(newline='')
    csv.writer(stream,lineterminator='\n').writerows(rows)
    return stream.getvalue().encode('ascii')


def tables(data):
    aggregate=[SUMMARY]
    detail=[EVENT]
    tail=[TAIL]
    for group in RUNS:
        intervals,events,_=data[group]
        all_ms=list(intervals.values())
        six=[intervals[key] for key in CHANGED]
        others=[intervals[key] for key in USE if key not in CHANGED]
        rest=[ms for key,ms in intervals.items() if key not in USE]
        row=[group,len(all_ms),fmt(statistics.fmean(all_ms)),
             *(fmt(percentile(all_ms,p)) for p in (50,95,99,100)),
             sum(ms>1000/24 for ms in all_ms),sum(ms>50 for ms in all_ms),
             *(fmt(statistics.median(x)) for x in (six,others,rest))]
        for name in SELECTED:
            row.append(fmt(statistics.median(events[key][name] for key in CHANGED)) if events else '')
        aggregate.append(row)
        for t,f in USE:
            entry=[group,t,f,*(fmt(intervals[t,k]) for k in (f-1,f,f+1))]
            if events:
                r=events[t,f]
                entry.extend(r[key] for key in FLAGS)
                entry.extend(fmt(r[key]) for key in TIMES[1:])
            else:
                entry.extend(['']*(len(detail[0])-len(entry)))
            detail.append(entry)
        for key,duration in intervals.items():
            if duration<=1000/24:
                continue
            entry=[group,*key,int(key in USE),fmt(duration)]
            entry.extend(fmt(events[key][k]) if events else '' for k in TAIL[5:])
            tail.append(entry)
    for table in (aggregate,detail,tail):
        expect(all(len(row)==len(table[0]) for row in table),'Unexpected row width')
    return {'checkpoint-summary.csv':serialise(aggregate),'checkpoint-events.csv':serialise(detail),
            'checkpoint-threshold.csv':serialise(tail)}


def rows_of(body,fields):
    reader=csv.DictReader(io.StringIO(body.decode('ascii'),newline=''))
    expect(reader.fieldnames==fields,'Unexpected columns')
    rows=list(reader)
    expect(all(None not in row and None not in row.values() for row in rows),'Unexpected column count')
    return rows


def review(files):
    """Check observable properties of the compact tables without a UE build."""
    general=rows_of(files['checkpoint-summary.csv'],SUMMARY)
    detail=rows_of(files['checkpoint-events.csv'],EVENT)
    tail=rows_of(files['checkpoint-threshold.csv'],TAIL)
    order=[(RUNS.index(r['run']),int(r['take_id']),int(r['frame'])) for r in tail]
    expect(order==sorted(set(order)),'Check threshold row order')
    expect(tuple(row['run'] for row in general)==RUNS,'Check summary order')
    keys=[(r['run'],int(r['take_id']),int(r['frame'])) for r in detail]
    expect(keys==[(label,*k) for label in RUNS for k in USE],'Check event positions')
    for s in general:
        group=s['run']
        limit=number(s['max_ms'])
        ranks=[number(s[name]) for name in ('p50_ms','p95_ms','p99_ms','max_ms')]
        expect(s['samples']=='1679' and 0<ranks[0] and ranks==sorted(ranks),'Check ranks')
        expect(0<number(s['mean_ms'])<=limit and 0<number(s['other_frame_p50_ms'])<=limit,'Check sample bounds')
        above,slow=int(s['above_1000_div_24']),int(s['above_50'])
        expect(0<=slow<=above<=1679,'Check threshold counts')
        events=[r for r in detail if r['run']==group]
        known=[number(r[key]) for r in events for key in ('prior_ms','interval_ms','next_ms')]
        expect(0<min(known) and max(known)<=limit,'Event outside reported bounds')
        expect(sum(x>1000/24 for x in known)<=above and sum(x>50 for x in known)<=slow,
               'Summary drops events above a threshold')
        above_rows=[r for r in tail if r['run']==group]
        numbers=[number(r['interval_ms']) for r in above_rows]
        expect(len(numbers)==above and sum(v>50 for v in numbers)==slow,'Check threshold coverage')
        expect(all(v>1000/24 for v in numbers) and (max(numbers)==limit if numbers else limit<=1000/24),
               'Check threshold extremes')
        by_key={(int(r['take_id']),int(r['frame'])):r for r in above_rows}
        for key,row in by_key.items():
            expect(1<=key[0]<=16 and 4<=key[1]<209,'Check observation index')
            expect(row['scripted_use']==str(int(key in USE)),'Check threshold input')
            if group in OBSERVED:
                expect(within(sum(number(row[k]) for k in WHOLE),number(row['interval_ms'])),
                       'Check threshold timing sum')
                expect(number(row['save_ms'])<=number(row['update_ms'])+.00001,'Check save timing')
            else:
                expect(all(row[k]=='' for k in TAIL[5:]),'Uninstrumented threshold timing')
        totals=[[],[]]
        sample=[]
        for key,row in zip(USE,events):
            duration=number(row['interval_ms'])
            changed=int(key in CHANGED)
            totals[changed].append(duration)
            expect((key in by_key)==(duration>1000/24),'Check threshold membership')
            if key in by_key:
                expect(all(by_key[key][name]==row[name] for name in TAIL[4:]),'Check shared observation')
            if group in OBSERVED:
                r=reading(row,duration)
                expect(r['e_down']==1 and r['saved']==changed,'Wrong observation at E')
                if changed:
                    sample.append(r)
            else:
                expect(all(row[k]=='' for k in EVENT[6:]),'Uninstrumented call time')
        for field,values in zip(('unchanged_action_p50_ms','changed_action_p50_ms'),totals):
            expect(within(number(s[field]),statistics.median(values),.00001),'Check action medians')
        for key,summary in zip(SELECTED,SUMMARY[-len(SELECTED):]):
            if sample:
                median=statistics.median(r[key] for r in sample)
                expect(within(number(s[summary]),median,.00001),'Check component medians')
            else:
                expect(s[summary]=='','Uninstrumented median')
    print('Verified six summary rows and 48 ordered event rows with their observable medians')
    print(len(tail),'intervals above the threshold,',sum(r['scripted_use']=='0' for r in tail),'outside Use')


def main(base,project,output):
    helpers=runpy.run_path(str(project/'Tests/FrameCheck.py'))
    data={name:inspect(name,base/name,helpers) for name in RUNS}
    expect(all(data[name][2]==data['A1'][2] for name in RUNS),'Reports, audio or saved pages differ')
    print('Six equal routes, all take and sound offsets, stereo PCM and both pages matched')
    for name in OBSERVED:
        intervals,rows,_=data[name]
        count=sum(1 for r in rows.values() if r['checks'])
        print(name,len(intervals),'intervals,',count,'checks,',len(USE),'E pairs and Use actions,',
              len(CHANGED),'successful writes')
        for key in USE:
            r=rows[key]
            print('  ',key,'total',fmt(intervals[key]),'save',fmt(r['save_ms']),
                  'flush',fmt(r['flush_ms']),'audio',fmt(r['audio_ms']))
    files=tables(data)
    review(files)
    if output:
        output.mkdir(parents=True,exist_ok=False)
        for name,body in files.items():
            dest=output/name
            with dest.open('xb') as f:
                f.write(body)
            expect(dest.read_bytes()==body,'Failed to verify export')
            print(name,len(body),hashlib.sha256(body).hexdigest())
    print(files['checkpoint-summary.csv'].decode('ascii'),end='')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('reports',type=Path,help='Folder with A1, B1, B2, A2, B3, A3 replay outputs')
    args.add_argument('--project',type=Path,default=Path(__file__).resolve().parents[1])
    args.add_argument('--output',type=Path,help='New folder for the three anonymous tables')
    args.add_argument('--review',action='store_true',help='Use the three published CSVs instead of private trial folders')
    ns=args.parse_args()
    if ns.review:
        if ns.output is not None:
            args.error('Review is read-only')
        review({name:(ns.reports/name).read_bytes() for name in
                ('checkpoint-summary.csv','checkpoint-events.csv','checkpoint-threshold.csv')})
    else:
        main(ns.reports,ns.project,ns.output)

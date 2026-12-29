"""Check the supplementary menu handovers without touching a game.

Run with --tables Docs/Pipeline. These four experiments use an additional
instrumentation pass, separate from the primary observations. See Pipeline.md.
"""
import argparse
from decimal import Decimal
from pathlib import Path
import runpy

READER = runpy.run_path(str(Path(__file__).with_name('PipelineRead.py')))
check, read, uint = (READER[k] for k in ('check', 'read', 'uint'))
RUNS = ('A3', 'B3', 'B4', 'A4')
FRAMES = (140, 153, 155)
WINDOWS = ('run,frame,before_ms,after_ms,page_id,extra_inputs,extra_pso,'
           'extra_slow_graphics,extra_slow_compute')
CALLS = ('run,tick,before_rev,confirmed_rev,force,barrier,prior_pending,pending,'
         'enter_ms,leave_ms')
WRITES = ('run,generation,game_thread,ok,start_ms,target_ms,write_ms,flush_ms,'
          'closed_ms,verify_ms,end_ms')
BREAKDOWN = ('run,frame,ms,submit_ms,main_commits,main_commit_ms,'
             'flush_close_ms,other_ms')


def groups(folder, name, header, counters):
    result = {k: [] for k in RUNS}
    for run, *cells in read(folder / name, header):
        check(run in result, 'unknown run')
        integers = list(map(uint, cells[:counters]))
        times = list(map(Decimal, cells[counters:]))
        check(all(t.is_finite() and 0 < t < 300000 and f'{t:.5f}' == text
                  for t, text in zip(times, cells[counters:])), 'clock format')
        check(times == sorted(times), 'clocks out of order')
        result[run].append((*integers, *times))
    return result


def windows(folder):
    observed = {}
    for run, frame, start, end, page, steps, created, graphics, compute in read(
            folder / 'handoffs.csv', WINDOWS):
        key = (run, uint(frame))
        check(key not in observed, 'duplicate transition')
        check((uint(page), uint(steps)) == (0, 2), 'menu action')
        for field in (created, graphics, compute):
            uint(field)
        a, b = Decimal(start), Decimal(end)
        check(0 < a < b < 300000 and [start, end] == [f'{a:.5f}', f'{b:.5f}'],
              'invalid transition time')
        observed[key] = (a, b)
    check(list(observed) == [(r, f) for r in RUNS for f in FRAMES], 'missing transition')
    return observed


def totals(folder):
    events = windows(folder)
    calls = groups(folder, 'calls.csv', CALLS, 7)
    writes = groups(folder, 'writes.csv', WRITES, 3)
    results = []
    for run in RUNS:
        work = writes[run]
        check([r[0] for r in work] == list(range(1, 8)), 'seven ordered writes required')
        check(all(r[1] in (0, 1) and r[2] == 1 for r in work), 'failed or invalid write')
        check(all(a[-1] <= b[3] for a, b in zip(work, work[1:])), 'concurrent writes')
        owner = calls[run]
        check(all(r[0]+1 in FRAMES and 0 <= r[1] <= r[2] <= 7
                  and all(n in (0, 1) for n in r[3:7]) for r in owner), 'owner state')
        check(all(a[-1] <= b[-2] for a, b in zip(owner, owner[1:])), 'overlapping calls')
        for frame in FRAMES:
            start, end = events[run, frame]
            selected = [r for r in owner if r[0] == frame-1]
            check(selected and all(start <= c[-2] <= c[-1] <= end for c in selected),
                  'owner outside tick')
            commits = [r for r in work if r[1] and start <= r[3] <= end]
            check(all(any(c[-2] <= w[3] <= w[-1] <= c[-1] for c in selected)
                      for w in commits), 'main-thread write outside submission')
            ms = end - start
            target = sum(c[-1] - c[-2] for c in selected)
            writing = sum(w[-1] - w[3] for w in commits)
            # Marks are just before Flush and just after close().
            segment = sum(w[7] - w[6] for w in commits)
            check(0 <= segment <= writing <= target <= ms, 'nested durations')
            results.append([run, str(frame), f'{ms:.5f}', f'{target:.5f}',
                            str(len(commits)), f'{writing:.5f}', f'{segment:.5f}',
                            f'{ms-target:.5f}'])
    return results


def extra_checks(folder):
    first = read(folder / 'extra-start.csv', READER['START'])
    stamps = read(folder / 'extra-exit.csv', READER['EXIT'])
    check([s[1] for s in first] == list(RUNS), 'supplementary run order')
    check([r[0] for r in stamps] == list(RUNS), 'supplementary exit labels')
    derived = []
    for initial, markers in zip(first, stamps):
        seq, run, mode, threshold, *origin = initial
        check(seq == 'menu' and int(run.startswith('A')) == uint(mode)
              and uint(threshold) == 20, 'supplementary mode')
        times = list(map(uint, markers[1:]))
        check(times[:7] == sorted(times[:7]) and
              times[-2:] == [times[6]-times[3], times[6]-times[5]], 'exit interval')
        data = read(folder / f'menu-{run}.csv', READER['ROW'])
        points = list(map(READER['tick'], [origin, *data]))
        check([r.frame for r in points] == list(range(1, len(points)+1)),
              'supplementary tick sequence')
        READER['menu_points'](points)
        for frame in FRAMES:
            before = sum(r.ms for r in points[:frame-1])
            after = before + points[frame-1].ms
            row = READER['transition'](run, points[frame-2], points[frame-1])
            derived.append([run, str(frame), f'{before:.5f}', f'{after:.5f}', *row[3:]])
        print(f'{run}  menu  active {points[0].active_requests} to '
              f'{points[-1].active_requests}  after_close {times[-1]} ms')
    check(read(folder / 'handoffs.csv', WINDOWS) == derived, 'clock match')


def verify(folder):
    extra_checks(folder)
    observed = totals(folder)
    check(read(folder / 'waits.csv', BREAKDOWN) == observed, 'wait measurements differ')
    print('Checked 12 menu intervals, owner calls and 28 completed writes')
    for run, frame, elapsed, submit, count, commit, close, other in observed:
        print(f'{run} {frame}  total {elapsed} ms  submit {submit} ms  '
              f'flush through close {close} ms  outside submit {other} ms')


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('--tables', type=Path, required=True)
    verify(args.parse_args().tables)

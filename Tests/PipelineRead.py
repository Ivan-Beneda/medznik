"""Check the menu and route measurements published with Medznik 1.0.1.

Use --tables to recalculate the summaries. This tool reads only CSV and never
starts a game. The two measured programs are described in Docs/Pipeline.md.
"""

import argparse
import csv
import math
import re
from collections import namedtuple
from decimal import Decimal
from pathlib import Path
from statistics import median


RUNS = ('A1', 'B1', 'B2', 'A2')
OBSERVATIONS = (2, 7, 126, 128, 140, 141, 153, 155)
# Controller injections are applied after an observation at Tick entry.
# frame : (key, page before key, page at next observation)
MENU = {
    125: ('E', 0, 1), 126: ('Enter', 1, 2), 137: ('Escape', 2, 4),
    138: ('Up', 4, 4), 139: ('Enter', 4, 0), 140: ('Enter', 0, 2),
    150: ('Escape', 2, 4), 151: ('Up', 4, 4), 152: ('Enter', 4, 0),
    153: ('Escape', 0, 0), 154: ('Enter', 0, 0),
}
ROW = ('frame,ms,page_id,input_count,takes_completed,movie_frame,active_requests,'
       'compile_jobs,runtime_pso,slow_graphics,slow_compute')
START = 'sequence,run,global_shaders,threshold_ms,' + ROW
EXIT = ('run,menu_start_ms,restored_ms,quit_ms,request_ms,close_begin_ms,'
        'close_end_ms,process_end_ms,after_request_ms,after_close_ms')
SUMMARY = ('sequence,run,scope,intervals,total_ms,median_ms,p99_ms,peak_ms,'
           'peak_frame,over_24hz,over_50ms')
EVENTS = ('run,frame,ms,page_id,extra_inputs,extra_pso,extra_slow_graphics,'
          'extra_slow_compute')
CUTS = ('run,take_id,frame,first_movie_frame,first_ms,peak_ms,peak_frame,'
        'extra_slow_graphics,extra_slow_compute')
VIEWS = ('run,page_id,frame,first_ms,peak_9_ms,peak_frame,extra_pso,'
         'extra_slow_graphics,extra_slow_compute')
Tick = namedtuple('Tick', ROW.split(','))


def check(ok, why):
    if not ok:
        raise ValueError(why)


def read(path, header):
    with path.open('r', encoding='ascii', newline='') as f:
        reader = csv.reader(f, strict=True)
        keys = header.split(',')
        check(next(reader, []) == keys, f'{path.name} header')
        rows = list(reader)
        check(rows and all(len(r) == len(keys) for r in rows), f'{path.name} shape')
        return rows


def uint(value):
    check(re.fullmatch(r'0|[1-9][0-9]{0,9}', value), 'expected unsigned count')
    return int(value)


def tick(columns):
    number, elapsed, *stats = columns
    check(re.fullmatch(r'[0-9]{1,6}\.[0-9]{5}', elapsed), 'expected milliseconds')
    point = Tick(uint(number), Decimal(elapsed), *map(uint, stats))
    check(point.ms > 0 and point.page_id < 23, 'invalid tick or page')
    return point


def exit_rows(folder):
    rows = read(folder / 'exit.csv', EXIT)
    check(tuple(r[0] for r in rows) == RUNS, 'menu order')
    result = {}
    for run, *cells in rows:
        t = list(map(uint, cells))
        check(t[0] > 0 and t[:7] == sorted(t[:7]), 'stage order')
        check(t[-2:] == [t[6]-t[3], t[6]-t[5]], 'exit interval')
        result[run] = t[-1]
    return result


def segment(sequence, run, scope, ticks):
    times = [r.ms for r in ticks]
    index = math.ceil(99 * len(times) / 100) - 1
    longest = max(ticks, key=lambda row: row.ms)
    return [sequence, run, scope, str(len(times)), f'{sum(times):.5f}',
            f'{median(times):.6f}', f'{sorted(times)[index]:.5f}',
            f'{longest.ms:.5f}', str(longest.frame),
            str(sum(d * 24 > 1000 for d in times)),
            str(sum(d > 50 for d in times))]


def transition(run, previous, current):
    delta = [current[k] - previous[k] for k in (3, 8, 9, 10)]
    return [run, str(current.frame), f'{current.ms:.5f}', str(current.page_id),
            *map(str, delta)]


def menu_points(rows):
    check(155 <= len(rows) < 220, 'menu length')
    check(rows[-1].input_count == 22, 'menu command count')
    for previous, current in zip(rows, rows[1:]):
        command = MENU.get(previous.frame)
        diff = current.input_count - previous.input_count
        check(not current.takes_completed and not current.movie_frame, 'wrong mode')
        if command:
            check(diff == 2 and (previous.page_id, current.page_id) == command[1:],
                  f'input divergence at tick {previous.frame}')
        else:
            check(not diff and current.page_id == previous.page_id, 'unexpected input')


def route_points(rows):
    check(rows[-1][3:6] == (25344, 16, 1743), 'incomplete replay')
    found = {}
    for previous, current in zip(rows, rows[1:]):
        if current.movie_frame == previous.movie_frame + 1:
            found.setdefault(current.takes_completed, current.frame)
        else:
            check(current.movie_frame == previous.movie_frame, 'lost exposure')
    check(list(found) == list(range(16)), 'missing take')
    selected = []
    for take, frame in found.items():
        window = rows[frame-1:frame+11]
        check(len(window) == 12, 'first twelve')
        check(all(m.takes_completed == take and m.movie_frame == window[0].movie_frame + n
                  for n, m in enumerate(window)), 'exposure gap')
        selected.extend(window)
    return selected


def cut_rows(run, selected, ticks):
    for i in range(0, len(selected), 12):
        window = selected[i:i+12]
        first, last = window[0], window[-1]
        previous = ticks[first.frame-2]
        peak = max(window, key=lambda row: row.ms)
        yield [run, str(first.takes_completed+1), str(first.frame),
               str(first.movie_frame-1), f'{first.ms:.5f}', f'{peak.ms:.5f}',
               str(peak.frame), str(last.slow_graphics-previous.slow_graphics),
               str(last.slow_compute-previous.slow_compute)]


def first_views(run, ticks):
    seen = {0}
    for i, current in enumerate(ticks[1:], 1):
        if current.page_id in seen:
            continue
        seen.add(current.page_id)
        window = ticks[i:i+9]
        check(len(window) == 9, 'short first view')
        previous, last = ticks[i-1], window[-1]
        peak = max(window, key=lambda row: row.ms)
        yield [run, str(current.page_id), str(current.frame), f'{current.ms:.5f}',
               f'{peak.ms:.5f}', str(peak.frame),
               str(last.runtime_pso-previous.runtime_pso),
               str(last.slow_graphics-previous.slow_graphics),
               str(last.slow_compute-previous.slow_compute)]
    check(seen == {0, 2, 3, 8, 9, 10, 11, 12, 13, 15, 16, 21, 22}, 'route pages')


def recalculate(folder):
    after = exit_rows(folder)
    source = read(folder / 'start.csv', START)
    keys = [(s, r) for s in ('menu', 'route') for r in RUNS]
    check([tuple(row[:2]) for row in source] == keys, 'unknown capture')
    summaries, events, cuts, pages = [], [], [], []
    path = None
    for sequence, run, mode, threshold, *opening in source:
        check((uint(mode), uint(threshold)) == (int(run.startswith('A')), 20),
              'PSO configuration')
        file = folder / f'{sequence}-{run}.csv'
        points = [tick(opening), *map(tick, read(file, ROW))]
        check(points[0][2:6] == (0, 0, 0, 0), 'initial state')
        for n, row in enumerate(points):
            check(row.frame == n+1, 'tick numbering')
            if n:
                check(all(row[k] >= points[n-1][k] for k in (3, 4, 5, 8, 9, 10)),
                      'cumulative count decreased')
        groups = {'all': points[1:], 'opening60': points[1:61],
                  'after60': points[61:]}
        if sequence == 'menu':
            menu_points(points)
            events.extend(transition(run, points[k-2], points[k-1])
                          for k in OBSERVATIONS)
            print(f'{run}  menu  active {points[0].active_requests} to '
                  f'{points[-1].active_requests}  after_close {after[run]} ms')
        else:
            timeline = [r[2:6] for r in points if r.takes_completed < 16]
            if path is not None:
                check(timeline == path, 'route timing or inputs diverged')
            path = timeline
            groups['cut12'] = route_points(points)
            cuts.extend(cut_rows(run, groups['cut12'], points))
            pages.extend(first_views(run, points))
            print(f'{run} route  {len(points)-1} intervals  '
                  f'cut12 peak {max(r.ms for r in groups["cut12"]):.5f} ms')
        for name, selection in groups.items():
            summaries.append(segment(sequence, run, name, selection))
    return summaries, events, cuts, pages


def verify(folder):
    calculated, observed, cuts, pages = recalculate(folder)
    check(read(folder / 'summary.csv', SUMMARY) == calculated, 'summary differs')
    check(read(folder / 'transitions.csv', EVENTS) == observed, 'transitions differ')
    check(read(folder / 'cuts.csv', CUTS) == cuts, 'first twelve differ')
    check(read(folder / 'pages.csv', VIEWS) == pages, 'first view differs')
    print(f'{len(calculated)} summaries, {len(observed)} transitions, '
          f'{len(cuts)} cuts, {len(pages)} first views checked')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tables', type=Path, required=True)
    verify(parser.parse_args().tables)

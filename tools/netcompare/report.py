#!/usr/bin/env python3
"""Figures of lab runs (tools/netcompare/lab.py), the same for both designs (docs/measurements/NETWORK_COMPARISON.md, "Method").

    report.py summarize <run folder>...   one summary.json per run, from its logs
    report.py table <run folder>...       the summaries as a Markdown table

Per order (orders given from 20 s after the first beat to 10 s before the last, so loading and the game's end stay out):
    lockstep  given -> the beat it was put in is shown on this player's screen (the sync reaches the session)
    server    given -> the first view holding the beat it ran in arrives ("arrived"), and -> the game client's display
              (its view buffer at the defaults, remote/client/DisplayModel) starts showing that beat ("shown")
    beats     the same, counted in beats from the beat on screen when it was given
    over lag  lockstep only: the time above net_Lag (500 ms): what the network and the machine added
Per beat, on each player's screen (lockstep: the session's beats; server: the display model's):
    stall     how long the picture stood still past a beat's 100 ms (gaps over 125 ms), per minute, from 20 s on
    left      server only: the stall left once the client's made-up beats cover the start of each gap (at the
              defaults net_ClientExtrapolateBeats 2, so 200 ms); the display model logs real beats only, so this
              is the most the made-up beats can hide; lockstep makes none up, its figure is the stall
    pauses    stalls of 150 ms or more, per 10 minutes
    rate      beats a second over the run (10 is real time)
"""

import json
import math
import os
import re
import statistics
import sys

LAG_MS = 500.0
FRAME = 1.5 / 60.0  # one and a half 60-fps frames: past the display's rounding
SKIP_START = 20.0
SYNTH_COVER = 0.2  # server: net_ClientExtrapolateBeats (2) beats of 100 ms made up past the last real view
SKIP_END = 10.0


def pct(values, q):
    if not values:
        return None
    s = sorted(values)
    k = (len(s) - 1) * q
    f = math.floor(k)
    c = min(f + 1, len(s) - 1)
    return s[f] + (s[c] - s[f]) * (k - f)


def dist(values):
    return {
        'n': len(values),
        'p50': pct(values, 0.5),
        'p90': pct(values, 0.9),
        'p99': pct(values, 0.99),
        'max': max(values) if values else None,
        'mean': statistics.fmean(values) if values else None,
    }


def read_csv(path):
    rows = []
    if not os.path.exists(path):
        return rows
    with open(path) as f:
        header = f.readline().strip().split(',')
        for line in f:
            if not line.endswith('\n'):
                # A last line the player didn't finish writing before it was stopped ("1586,25"): it parses, but as a
                # wrong time, and one such time made a player's 270 s of play look like 5 s.
                break
            parts = line.strip().split(',')
            if len(parts) != len(header):
                continue
            row = {}
            for k, v in zip(header, parts):
                try:
                    row[k] = float(v)
                except ValueError:
                    row[k] = v
            rows.append(row)
    return rows


def beat_figures(times, cover=0.0):
    """times: the moment each beat was shown, in beat order (seconds)."""
    times = [t for t in times if t >= SKIP_START]
    if len(times) < 10:
        return None
    stalls = []
    for a, b in zip(times, times[1:]):
        # Past the beat's 100 ms by more than a frame and a half: the server's display takes beats on 60-fps frames,
        # so a gap of 117 ms there is rounding, not the picture standing still.
        stall = (b - a) - 0.1
        if stall > FRAME:
            stalls.append(stall)
    span = times[-1] - times[0]
    minutes = span / 60.0
    stall_total = sum(stalls)
    left_total = sum(max(0.0, x - cover) for x in stalls)
    pauses = [s for s in stalls if s >= 0.15]
    return {
        'beats': len(times),
        'seconds': span,
        'rate': (len(times) - 1) / span if span > 0 else None,
        'stall_ms_per_min': stall_total * 1000.0 / minutes if minutes > 0 else None,
        'stall_left_ms_per_min': left_total * 1000.0 / minutes if minutes > 0 else None,
        'pauses_per_10min': len(pauses) * 10.0 / minutes if minutes > 0 else None,
        'longest_stall_ms': max(stalls) * 1000.0 if stalls else 0.0,
    }


def player_summary(run, design, uid):
    d = run
    out = {'uid': uid}
    orders = read_csv(os.path.join(d, 'order-%d.csv' % uid))
    beats = read_csv(os.path.join(d, 'beat-%d.csv' % uid))
    if design == 'server':
        shown_times = [b['shown_s'] for b in beats]
        arrived_times = [b['arrived_s'] for b in beats]
        last = max(arrived_times) if arrived_times else 0.0
    else:
        shown_times = [b['shown_s'] for b in beats]
        arrived_times = []
        last = max(shown_times) if shown_times else 0.0
    window = [o for o in orders if SKIP_START <= o['given_s'] <= last - SKIP_END]
    out['orders_given'] = len(window)
    if design == 'server':
        done = [o for o in window if o['arrived_s'] >= 0]
        out['orders_unseen'] = len(window) - len(done)
        out['arrived_ms'] = dist([(o['arrived_s'] - o['given_s']) * 1000.0 for o in done])
        shown = [o for o in done if o['shown_s'] >= 0]
        out['shown_ms'] = dist([(o['shown_s'] - o['given_s']) * 1000.0 for o in shown])
        out['shown_beats'] = dist([o['shown_beat'] - o['given_beat'] for o in shown])
        out['ran_beats'] = dist([o['ran_beat'] - o['given_beat'] for o in done])
        burst = [o for o in shown if o['burst'] >= 20]
        out['burst_shown_ms'] = dist([(o['shown_s'] - o['given_s']) * 1000.0 for o in burst])
        out['display'] = beat_figures(shown_times, SYNTH_COVER)
        out['arrivals'] = beat_figures(arrived_times)
        rates = []
        for line in open(os.path.join(d, 'probe-%d.out' % uid), errors='replace'):
            m = re.search(r'rate (\d+)-\d+ s: .*wire in ([\d.]+) out ([\d.]+) KB/s', line)
            if m:
                rates.append((float(m.group(1)), float(m.group(2)), float(m.group(3))))
        if rates:
            inn = [r[1] for r in rates]
            out['wire_in_kbs'] = {'mean': statistics.fmean(inn), 'max10s': max(
                statistics.fmean(inn[i:i + 10]) for i in range(max(1, len(inn) - 9)))}
            out['wire_out_kbs'] = {'mean': statistics.fmean(r[2] for r in rates)}
    else:
        done = [o for o in window if o['shown_s'] >= 0]
        out['orders_unseen'] = len(window) - len(done)
        lat = [(o['shown_s'] - o['given_s']) * 1000.0 for o in done]
        out['shown_ms'] = dist(lat)
        out['over_lag_ms'] = dist([max(0.0, v - LAG_MS) for v in lat])
        out['shown_beats'] = dist([o['shown_beat'] - o['given_beat'] for o in done])
        burst = [o for o in done if o['burst'] >= 20]
        out['burst_shown_ms'] = dist([(o['shown_s'] - o['given_s']) * 1000.0 for o in burst])
        out['display'] = beat_figures(shown_times)
        links = read_csv(os.path.join(d, 'link-%d.csv' % uid))
        if links and 'wire_bytes' in links[0]:
            first = links[0]
            lastrow = links[-1]
            secs = max(1.0, lastrow['t_s'] - first['t_s'])
            out['wire_out_kbs'] = {'mean': (lastrow['wire_bytes'] - first['wire_bytes']) / 1024.0 / secs}
        if links:
            paths = sorted({'%s-%s' % (r['local'], r['remote']) for r in links if r['state'] == 'connected'})
            out['paths'] = paths
            out['rtt_ms'] = dist([r['rtt_ms'] for r in links if r['rtt_ms'] > 0])
        text = open(os.path.join(d, 'player-%d.out' % uid), errors='replace').read()
        m = re.findall(r'LIVE: link to (\d+) up after ([\d.]+) s \(([^)]*)\)', text)
        out['links'] = [{'peer': int(p), 'seconds': float(s), 'how': h} for p, s, h in m]
        out['desyncs'] = sum(int(x) for x in re.findall(r'desync-reports=(\d+)', text))
    return out


def summarize(d):
    run = json.load(open(os.path.join(d, 'run.json')))
    design = run['design']
    players = [player_summary(d, design, uid) for uid in run['uids']]
    s = {'run': {k: run.get(k) for k in ('design', 'match', 'profile', 'scope', 'layout', 'nat', 'orders', 'seed',
                                         'seconds', 'events', 'uids', 'codes')},
         'players': players}

    # Pooled over every player (and, for --scope one, the impaired player and the others apart).
    def pooled(which=None):
        lat, arrived, beats = [], [], []
        for p in players:
            if which == 'bad' and p['uid'] != run['uids'][0]:
                continue
            if which == 'others' and p['uid'] == run['uids'][0]:
                continue
            orders = read_csv(os.path.join(d, 'order-%d.csv' % p['uid']))
            beats_rows = read_csv(os.path.join(d, 'beat-%d.csv' % p['uid']))
            key = 'arrived_s' if design == 'server' else 'shown_s'
            end = max((b[key] for b in beats_rows), default=0.0)
            for o in orders:
                if not (SKIP_START <= o['given_s'] <= end - SKIP_END):
                    continue
                if o['shown_s'] >= 0:
                    lat.append((o['shown_s'] - o['given_s']) * 1000.0)
                    beats.append(o['shown_beat'] - o['given_beat'])
                if design == 'server' and o['arrived_s'] >= 0:
                    arrived.append((o['arrived_s'] - o['given_s']) * 1000.0)
        res = {'shown_ms': dist(lat), 'shown_beats': dist(beats)}
        if design == 'server':
            res['arrived_ms'] = dist(arrived)
        else:
            res['over_lag_ms'] = dist([max(0.0, v - LAG_MS) for v in lat])
        stalls = [p['display']['stall_ms_per_min'] for p in players
                  if p.get('display') and (which is None or (which == 'bad') == (p['uid'] == run['uids'][0]))]
        pauses = [p['display']['pauses_per_10min'] for p in players
                  if p.get('display') and (which is None or (which == 'bad') == (p['uid'] == run['uids'][0]))]
        rates = [p['display']['rate'] for p in players
                 if p.get('display') and (which is None or (which == 'bad') == (p['uid'] == run['uids'][0]))]
        res['stall_ms_per_min'] = {'mean': statistics.fmean(stalls) if stalls else None,
                                   'max': max(stalls) if stalls else None}
        left = [p['display']['stall_left_ms_per_min'] for p in players
                if p.get('display') and (which is None or (which == 'bad') == (p['uid'] == run['uids'][0]))]
        res['stall_left_ms_per_min'] = {'mean': statistics.fmean(left) if left else None,
                                        'max': max(left) if left else None}
        res['pauses_per_10min'] = {'mean': statistics.fmean(pauses) if pauses else None,
                                   'max': max(pauses) if pauses else None}
        res['rate'] = {'mean': statistics.fmean(rates) if rates else None, 'min': min(rates) if rates else None}
        return res

    s['all'] = pooled()
    if run.get('scope') == 'one' and len(run['uids']) > 1:
        s['bad'] = pooled('bad')
        s['others'] = pooled('others')
    with open(os.path.join(d, 'summary.json'), 'w') as f:
        json.dump(s, f, indent=1)
    return s


def fmt(v, digits=0):
    if v is None:
        return '-'
    return ('%.' + str(digits) + 'f') % v


def table(dirs):
    lines = ['| run | design | profile | layout | orders shown, ms p50/p90/p99/max | beats p50/p99 | stall ms/min | '
             'pauses /10 min | beats/s |', '|---|---|---|---|---|---|---|---|---|']
    for d in dirs:
        s = json.load(open(os.path.join(d, 'summary.json')))
        r = s['run']
        a = s['all']
        lat = a['shown_ms']
        lines.append('| %s | %s | %s (%s) | %s | %s / %s / %s / %s | %s / %s | %s | %s | %s |' % (
            os.path.basename(d.rstrip('/')), r['design'], r['profile'], r['scope'], r['layout'],
            fmt(lat['p50']), fmt(lat['p90']), fmt(lat['p99']), fmt(lat['max']),
            fmt(a['shown_beats']['p50']), fmt(a['shown_beats']['p99']),
            fmt(a['stall_ms_per_min']['mean']), fmt(a['pauses_per_10min']['mean'], 1), fmt(a['rate']['mean'], 2)))
    return '\n'.join(lines)


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ('summarize', 'table'):
        print(__doc__)
        return 2
    dirs = sys.argv[2:]
    if sys.argv[1] == 'summarize':
        for d in dirs:
            try:
                s = summarize(d)
                a = s['all']
                print('%s: shown p50 %s p99 %s ms, stall %s ms/min' % (
                    d, fmt(a['shown_ms']['p50']), fmt(a['shown_ms']['p99']), fmt(a['stall_ms_per_min']['mean'])))
            except Exception as e:  # noqa: BLE001 - report every folder, keep going
                print('%s: %s' % (d, e))
    else:
        print(table(dirs))
    return 0


if __name__ == '__main__':
    sys.exit(main())

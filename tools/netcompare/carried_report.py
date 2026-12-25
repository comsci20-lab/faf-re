#!/usr/bin/env python3
"""carried_report.py <run folder>: game speed, pauses, order delay and bytes per player of one carried.sh run (issue #724)."""
import bisect
import csv
import glob
import os
import re
import statistics
import sys

O = sys.argv[1]
FROM_BEAT = 300  # speed, pauses and bytes are counted from here on: the first views are whole ones
FROM_S = FROM_BEAT / 10.0


def rows(path):
    with open(path, newline='') as f:
        return list(csv.DictReader(f))


def pct(values, share):
    values = sorted(values)
    return values[min(len(values) - 1, int(len(values) * share))] if values else float('nan')


def beats(path, column):
    out = []
    for r in rows(path):
        try:
            out.append((int(r['beat']), float(r[column])))
        except (ValueError, KeyError, TypeError):
            pass
    return [b for b in out if b[0] >= FROM_BEAT]


def speed(bt):
    if len(bt) < 2 or bt[-1][1] <= bt[0][1]:
        return float('nan'), 0, 0.0
    rate = (bt[-1][0] - bt[0][0]) / (bt[-1][1] - bt[0][1])
    gaps = [b[1] - a[1] for a, b in zip(bt, bt[1:])]
    long = [g for g in gaps if g > 0.3]
    return rate, len(long), max(gaps) if gaps else 0.0


def delays(path, a, b):
    out = []
    for r in rows(path):
        try:
            if r[a] and r[b] and float(r[b]) > 0:
                out.append((float(r[b]) - float(r[a])) * 1000.0)
        except (ValueError, KeyError, TypeError):
            pass
    return out


print('player,role,beats_per_s,pauses_over_300ms,longest_gap_ms,last_beat,order_delay_median_ms,order_delay_p90_ms,orders,up_kb_s,down_kb_s,order_to_view_arrival_median_ms')
summary = {'sim': [], 'carried': []}
for path in sorted(glob.glob(os.path.join(O, 'beat-*.csv'))):
    uid = int(re.search(r'beat-(\d+)\.csv', path).group(1))
    probe = os.path.exists(os.path.join(O, 'probe-%d.out' % uid))
    bt = beats(path, 'arrived_s' if probe else 'shown_s')
    rate, pauses, longest = speed(bt)
    order = os.path.join(O, 'order-%d.csv' % uid)
    d = delays(order, 'given_s', 'shown_s') if os.path.exists(order) and not probe else []
    da = []
    if probe and os.path.exists(order):
        # The host's answer names the beat before the one the order runs in (a lab run with --order-at: answered beat
        # 112, first view holding the order 113), so the delay is taken to the view of the answered beat + 1: to when
        # the display showed it, and to when it arrived.
        seen = {}
        for r in rows(path):
            try:
                seen[int(r['beat'])] = (float(r['arrived_s']), float(r['shown_s']))
            except (ValueError, KeyError, TypeError):
                pass
        known = sorted(seen)
        for r in rows(order):
            try:
                ran, given = int(r['ran_beat']), float(r['given_s'])
            except (ValueError, KeyError, TypeError):
                continue
            if ran < 0:
                continue
            i = bisect.bisect_left(known, ran + 1)
            if i >= len(known):
                continue
            arrived_s, shown_s = seen[known[i]]
            da.append((arrived_s - given) * 1000.0)
            if shown_s > 0:
                d.append((shown_s - given) * 1000.0)
        if not d:
            d = da  # the display stood still (a slow game)
    up = down = float('nan')
    if probe:
        ins, outs = [], []
        for line in open(os.path.join(O, 'probe-%d.out' % uid), errors='replace'):
            m = re.search(r'rate ([0-9]+)-[0-9]+ s:.*wire in ([0-9.]+) out ([0-9.]+) KB/s', line)
            if m and float(m.group(1)) >= FROM_S and float(m.group(2)) > 0:
                ins.append(float(m.group(2)))
                outs.append(float(m.group(3)))
        if ins:
            down, up = statistics.mean(ins), statistics.mean(outs)
    else:
        link = os.path.join(O, 'link-%d.csv' % uid)
        if os.path.exists(link):
            lr = rows(link)
            try:
                first = float(lr[0]['t_s'])
                lr = [r for r in lr if float(r['t_s']) >= first + FROM_S] or lr
                t0, t1 = float(lr[0]['t_s']), float(lr[-1]['t_s'])
                b0, b1 = float(lr[0]['wire_bytes']), float(lr[-1]['wire_bytes'])
                if t1 > t0:
                    up = (b1 - b0) / (t1 - t0) / 1000.0
            except (ValueError, KeyError, IndexError):
                pass
    last = bt[-1][0] if bt else -1
    print('%d,%s,%.2f,%d,%.0f,%d,%.0f,%.0f,%d,%.1f,%.1f,%.0f' % (
        uid, 'carried' if probe else 'simulating', rate, pauses, longest * 1000.0, last,
        statistics.median(d) if d else float('nan'), pct(d, 0.9), len(d), up, down,
        statistics.median(da) if da else float('nan')))
    summary['carried' if probe else 'sim'].append((rate, pauses, longest, statistics.median(d) if d else float('nan')))
for role, items in summary.items():
    if items:
        print('SUMMARY %s: players %d, beats/s min %.2f median %.2f, pauses over 300 ms total %d, longest gap %.0f ms, order delay median of medians %.0f ms' % (
            role, len(items), min(i[0] for i in items), statistics.median(i[0] for i in items), sum(i[1] for i in items),
            max(i[2] for i in items) * 1000.0, statistics.median(i[3] for i in items)))

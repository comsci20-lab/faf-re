#!/usr/bin/env python3
"""Charts of the network comparison (docs/measurements/NETWORK_COMPARISON.md) from lab runs with summaries (report.py summarize).

    charts.py <runs folder> <images folder>

The runs are named as tools/netcompare/README.md's queue names them (A-r100-sv, B-bad-one-ls, ...). Each design keeps
its colour in every chart, the same as in docs/measurements/NETWORK_MEASUREMENTS.md: client-server blue, native ICE orange, FAF
retail (the shipped game through FAF's ICE adapter) green, our engine + FAF's ICE adapter purple. A chart whose runs
are missing is left out.
"""

import csv
import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'netbench'))
import svgchart  # noqa: E402

BLUE, ORANGE, GREEN, PURPLE = svgchart.SERIES[0], svgchart.SERIES[1], svgchart.SERIES[2], svgchart.SERIES[6]
DESIGNS = [('sv', 'Client-server', BLUE), ('ls', 'Native ICE', ORANGE), ('ja', 'FAF retail', GREEN),
           ('jo', "Our engine + FAF's ICE adapter", PURPLE)]
SKIP_START, SKIP_END = 20.0, 10.0
LIGHT_BLUE = '#9cc3ee'
# Stall charts: the server twice, as its real views came and with the client's made-up beats covering the start of
# each gap (report.py 'left'), since the display model logs real beats only.
STALL = [('sv', 'Client-server: real views', BLUE, 'stall_ms_per_min'),
         ('sv', 'Client-server: made-up beats too', LIGHT_BLUE, 'stall_left_ms_per_min'),
         ('ls', 'Native ICE', ORANGE, 'stall_ms_per_min'),
         ('ja', 'FAF retail', GREEN, 'stall_ms_per_min'),
         ('jo', "Our engine + FAF's ICE adapter", PURPLE, 'stall_ms_per_min')]


def played(runs, tag):
    """The run's folder name, or its repeat's ('<tag>2') when the run itself never reached play (no beat logs: the
    adapter's start can lose a race with the game's, and such a run was played again)."""
    if not os.path.exists(os.path.join(runs, tag, 'beat-1001.csv')) and os.path.exists(os.path.join(runs, tag + '2')):
        return tag + '2'
    return tag


def summary(runs, tag):
    p = os.path.join(runs, played(runs, tag), 'summary.json')
    return json.load(open(p)) if os.path.exists(p) else None


def get(s, *path):
    for k in path:
        if s is None:
            return None
        s = s.get(k) if isinstance(s, dict) else None
    return s


def latencies(runs, tag, column):
    """Every measured order's latency (ms) in a run, pooled over its players."""
    d = os.path.join(runs, played(runs, tag))
    run = json.load(open(os.path.join(d, 'run.json')))
    server = run['design'] == 'server'
    out = []
    for uid in run['uids']:
        beats = list(csv.DictReader(open(os.path.join(d, 'beat-%d.csv' % uid))))
        end = max(float(b['arrived_s' if server else 'shown_s']) for b in beats)
        for o in csv.DictReader(open(os.path.join(d, 'order-%d.csv' % uid))):
            given = float(o['given_s'])
            at = float(o[column])
            if SKIP_START <= given <= end - SKIP_END and at >= 0:
                out.append((at - given) * 1000.0)
    return sorted(out)


def cdf(values, xmax):
    n = len(values)
    pts = [(0.0, 0.0)]
    for i, v in enumerate(values):
        if v > xmax:
            break
        pts.append((v, 100.0 * i / n))
        pts.append((v, 100.0 * (i + 1) / n))
    pts.append((xmax, pts[-1][1]))
    return pts


def main():
    runs, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    made = []

    # Test A: the distribution of every order's time to the screen, at round trip 100 ms with jitter.
    if all(os.path.exists(os.path.join(runs, 'A-r100-%s' % k, 'summary.json')) for k, _, _ in DESIGNS):
        series = [('Client-server: on screen', cdf(latencies(runs, 'A-r100-sv', 'shown_s'), 1000)),
                  ('Client-server: view arrived', cdf(latencies(runs, 'A-r100-sv', 'arrived_s'), 1000)),
                  ('Native ICE', cdf(latencies(runs, 'A-r100-ls', 'shown_s'), 1000)),
                  ('FAF retail', cdf(latencies(runs, 'A-r100-ja', 'shown_s'), 1000)),
                  ("Our engine + FAF's ICE adapter", cdf(latencies(runs, 'A-r100-jo', 'shown_s'), 1000))]
        svgchart.line_chart(os.path.join(out, 'latency_cdf_r100.svg'),
                            'Order given to shown on screen, round trip 100 ms with jitter',
                            series, xlabel='ms after the order was given', ylabel='orders shown by then (%)',
                            subtitle='4 measured players, 10 minutes each design, the same orders', ymax=100, xmax=1000,
                            dashed=(1,), colors=[BLUE, BLUE, ORANGE, GREEN, PURPLE])
        made.append('latency_cdf_r100.svg')

    rows = [('r0', '0'), ('r50', '50'), ('r100', '100'), ('r150', '150')]
    for stat, label in (('p50', 'median'), ('p99', '99th percentile')):
        cats, series = [], [[n, []] for _, n, _ in DESIGNS]
        for row, rtt in rows:
            if not summary(runs, 'A-%s-sv' % row):
                continue
            cats.append('RTT %s ms' % rtt)
            for i, (k, _, _) in enumerate(DESIGNS):
                series[i][1].append(get(summary(runs, 'A-%s-%s' % (row, k)), 'all', 'shown_ms', stat))
        if cats:
            name = 'latency_%s_by_rtt.svg' % stat
            svgchart.bar_chart(os.path.join(out, name), 'Order to screen by round trip, %s' % label, cats,
                               [tuple(s) for s in series], ylabel='ms', colors=[c for _, _, c in DESIGNS],
                               subtitle='jitter 5 ms on every home connection (none at RTT 0)')
            made.append(name)

    cats, series = [], [[n, []] for _, n, _ in DESIGNS]
    for row, loss in (('r100', '0 %'), ('l1', '1 %'), ('l3', '3 %'), ('l5', '5 %')):
        if not summary(runs, 'A-%s-sv' % row):
            continue
        cats.append(loss)
        for i, (k, _, _) in enumerate(DESIGNS):
            series[i][1].append(get(summary(runs, 'A-%s-%s' % (row, k)), 'all', 'shown_ms', 'p99'))
    if cats:
        svgchart.bar_chart(os.path.join(out, 'latency_p99_by_loss.svg'),
                           'Order to screen by loss on every home connection, 99th percentile', cats,
                           [tuple(s) for s in series], xlabel='loss each way on each home connection', ylabel='ms',
                           colors=[c for _, _, c in DESIGNS], subtitle='round trip 100 ms, jitter 5 ms')
        made.append('latency_p99_by_loss.svg')

    # Test A: how long the picture stood still, per condition.
    cats, series = [], [[n, []] for _, n, _, _ in STALL]
    for row, label in (('r0', 'RTT 0'), ('r50', 'RTT 50'), ('r100', 'RTT 100'), ('r150', 'RTT 150'), ('l1', '1 % loss'),
                       ('l3', '3 % loss'), ('l5', '5 % loss')):
        if not summary(runs, 'A-%s-sv' % row):
            continue
        cats.append(label)
        for i, (k, _, _, metric) in enumerate(STALL):
            series[i][1].append(get(summary(runs, 'A-%s-%s' % (row, k)), 'all', metric, 'mean'))
    if cats:
        svgchart.bar_chart(os.path.join(out, 'stall_test_a.svg'), 'Time the picture stood still, by condition', cats,
                           [tuple(s) for s in series], ylabel='ms per minute', colors=[c for _, _, c, _ in STALL],
                           subtitle='mean of the 4 players; loss rows at round trip 100 ms; 600 ms a minute is 1 % of play')
        made.append('stall_test_a.svg')

    # Test B: stalls under the bench's conditions, on one home connection and on all of them.
    profiles = ['lan', 'good', 'typical', 'wifi', 'bad', 'worst']
    for scope, part, title in (('all', 'all', 'every home connection'),
                               ('one', 'bad', 'one home connection: that player'),
                               ('one', 'others', 'one home connection: the other players')):
        cats, series = [], [[n, []] for _, n, _, _ in STALL]
        for prof in profiles:
            if not summary(runs, 'B-%s-%s-sv' % (prof, scope)):
                continue
            cats.append(prof)
            for i, (k, _, _, metric) in enumerate(STALL):
                series[i][1].append(get(summary(runs, 'B-%s-%s-%s' % (prof, scope, k)), part, metric, 'mean'))
        if cats:
            name = 'stall_%s_%s.svg' % (scope, part)
            svgchart.bar_chart(os.path.join(out, name), 'Time the picture stood still, conditions on %s' % title, cats,
                               [tuple(s) for s in series], ylabel='ms per minute', colors=[c for _, _, c, _ in STALL],
                               subtitle='mean of the players, 5 minutes each; 60 ms a minute is 0.1 % of play')
            made.append(name)

    # Sweeps: stalls and the slowest orders as jitter or loss grows on every home connection.
    for kind, values, xlabel, fmt in (('j', (10, 20, 40, 60, 80, 120), 'jitter on each home connection (ms)', '%d'),
                                      ('l', (2, 5, 8, 12, 16, 20), 'loss each way on each home connection (%)', '%d'),
                                      ('b', (2, 5, 8, 12), 'loss in runs of 4, each way (%)', '%d')):
        for metric, path, ylabel, label in (('stall', ('all', 'stall_ms_per_min', 'mean'), 'ms per minute',
                                             'Time the picture stood still'),
                                            ('p99', ('all', 'shown_ms', 'p99'), 'ms', 'Order to screen, 99th percentile')):
            series = []
            colors = []
            lines = [(k, n, c, path) for k, n, c in DESIGNS[:2]]
            if metric == 'stall':
                lines = [(k, n, c, ('all', m, 'mean')) for k, n, c, m in STALL[:3]]
            for k, n, c, path in lines:
                pts = []
                for v in values:
                    s = summary(runs, 'B-sweep-%s%d-%s' % (kind, v, k))
                    val = get(s, *path)
                    if val is not None:
                        pts.append((float(v), val))
                if pts:
                    series.append((n, pts))
                    colors.append(c)
            if len(series) == len(lines):
                name = 'sweep_%s_%s.svg' % (kind, metric)
                svgchart.line_chart(os.path.join(out, name), '%s as conditions worsen' % label, series, xlabel=xlabel,
                                    ylabel=ylabel, colors=colors, dashed=(1,) if metric == 'stall' else (),
                                    subtitle='round trip 100 ms, every home connection, 3 minutes each' + ('' if kind == 'j' else ', jitter 5 ms'),
                                    refs=(('0.1 % of play', 60.0),) if metric == 'stall' else ())
                made.append(name)

    # Bandwidth: what each player sends and receives, by player count (round trip 100 ms with jitter, 5 minutes).
    # The 2- and 4-player matches fill the other spots with AIs; the 8-player match has none, so its game is quiet.
    cats, series = [], [['Client-server: received', []], ['Client-server: sent', []], ['Native ICE: sent (and received)', []]]
    for n, sv, ls in ((2, 'B-p2-sv', 'B-p2-ls'), (4, 'B-spread-sv', 'B-spread-ls'), (8, 'B-p8-sv', 'B-p8-ls')):
        s_sv, s_ls = summary(runs, sv), summary(runs, ls)
        if not s_sv or not s_ls:
            continue

        def mean(s, key):
            ps = s['players']
            return sum(get(p, key, 'mean') or 0 for p in ps) / len(ps)

        cats.append('%d players%s' % (n, ' (no AIs)' if n == 8 else ''))
        series[0][1].append(mean(s_sv, 'wire_in_kbs'))
        series[1][1].append(mean(s_sv, 'wire_out_kbs'))
        # Every lockstep player sends to every other, so a player receives about what it sends.
        series[2][1].append(mean(s_ls, 'wire_out_kbs'))
    if cats:
        svgchart.bar_chart(os.path.join(out, 'bandwidth.svg'), 'What a player sends and receives', cats,
                           [tuple(x) for x in series], ylabel='KB/s, mean over the game', colors=[BLUE, svgchart.SERIES[3], ORANGE],
                           subtitle='game bytes on the wire without UDP and IP headers')
        made.append('bandwidth.svg')

    print('\n'.join(made))


if __name__ == '__main__':
    main()

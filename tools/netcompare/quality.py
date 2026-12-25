#!/usr/bin/env python3
"""What a player would notice in a lab run (tools/netcompare/lab.py), minute by minute, and one score built from it.

    quality.py <run folder>...    one Markdown row per run

Per player, per minute of wall-clock time from 20 s on (as report.py, docs/measurements/NETWORK_COMPARISON.md "Method"):
    stalls     how often the picture stood still 150 ms or more past a beat's 100 ms, and for how long in all
    delay      the median time from an order to the screen in that minute
For the server, a second set of stalls counts only what is left after the client's two made-up beats (200 ms) cover
the start of each gap, as report.py's "left" does: the most the made-up beats can hide.

The score follows the ideas of research on perceived quality (docs/measurements/NETWORK_COMPARISON.md, "What a player would
notice"), with weights that were NOT fitted to any player's rating; it ranks runs, it is not an opinion score:
    minute     Q_m = 1 + 4 * exp(-(A * n_m + B * t_m))   n_m stalls, t_m seconds stood still in the minute
               (each stall costs a fixed part, A, and a part for its length, B; quality falls exponentially with them)
    game       Q = (mean of Q_m + worst Q_m) / 2         the worst minute weighs as much as all minutes together
    steadiness the largest change of a minute's median delay against the mean of the three minutes before it
"""

import math
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import report  # noqa: E402

A = 0.1   # per stall: ten stalls in a minute alone take a minute's score from 5 to 2.5
B = 0.2   # per second stood still: five seconds in a minute alone do the same
PAUSE = 0.15
COVER = 0.2


def minute_figures(shown_times, cover):
    """Per wall-clock minute: (stall count, seconds stood still)."""
    times = [t for t in shown_times if t >= report.SKIP_START]
    if len(times) < 10:
        return []
    start = times[0]
    n = int((times[-1] - start) // 60.0)
    mins = [[0, 0.0] for _ in range(max(1, n))]
    for a, b in zip(times, times[1:]):
        stall = max(0.0, (b - a) - 0.1 - cover)
        i = int((a - start) // 60.0)
        if i >= len(mins):
            break
        if stall > report.FRAME:
            mins[i][1] += stall
        if stall >= PAUSE:
            mins[i][0] += 1
    return mins


def score(mins):
    q = [1.0 + 4.0 * math.exp(-(A * c + B * t)) for c, t in mins]
    return (statistics.fmean(q) + min(q)) / 2.0 if q else None


def delays(orders, given_key='given_s'):
    """Per minute: median order-to-screen delay (ms); and the largest jump against the three minutes before."""
    last = max((o['shown_s'] for o in orders), default=0.0)
    shown = [o for o in orders
             if o['shown_s'] >= 0 and report.SKIP_START <= o[given_key] <= last - report.SKIP_END]
    if not shown:
        return None, None
    start = report.SKIP_START
    per = {}
    for o in shown:
        per.setdefault(int((o[given_key] - start) // 60.0), []).append((o['shown_s'] - o[given_key]) * 1000.0)
    med = [statistics.median(per[k]) for k in sorted(per) if len(per[k]) >= 20]
    jump = 0.0
    for i in range(1, len(med)):
        base = statistics.fmean(med[max(0, i - 3):i])
        jump = max(jump, abs(med[i] - base))
    return med, jump


def player(run, design, uid):
    beats = report.read_csv(os.path.join(run, 'beat-%d.csv' % uid))
    orders = report.read_csv(os.path.join(run, 'order-%d.csv' % uid))
    shown = [b['shown_s'] for b in beats]
    real = minute_figures(shown, 0.0)
    out = {'real': real, 'q_real': score(real)}
    if design == 'server':
        made = minute_figures(shown, COVER)
        out['made'], out['q_made'] = made, score(made)
    med, jump = delays(orders)
    out['delay_minutes'], out['jump'] = med, jump
    return out


def row(run):
    import json
    meta = json.load(open(os.path.join(run, 'run.json')))
    design = meta['design']
    ps = [player(run, design, u) for u in meta['uids']]
    ps = [p for p in ps if p['q_real'] is not None]
    if not ps:
        return None

    def per_min(key, i):
        return statistics.fmean(sum(m[i] for m in p[key]) / len(p[key]) for p in ps)

    q = [p['q_real'] for p in ps]
    mins = [x for p in ps for x in (p['delay_minutes'] or [])]
    cells = {
        'run': os.path.basename(run.rstrip('/')),
        'design': design,
        'q_mean': statistics.fmean(q), 'q_low': min(q),
        'stalls_min': per_min('real', 0),
        'worst_min_s': max(max(m[1] for m in p['real']) for p in ps),
        'delay_med': statistics.median(mins) if mins else None,
        'delay_range': (min(mins), max(mins)) if mins else None,
        'jump': max((p['jump'] or 0.0) for p in ps),
    }
    if design == 'server':
        qm = [p['q_made'] for p in ps]
        cells.update({'qm_mean': statistics.fmean(qm), 'qm_low': min(qm), 'stalls_min_made': per_min('made', 0),
                      'worst_min_s_made': max(max(m[1] for m in p['made']) for p in ps)})
    return cells


def main():
    print('| run | design | score, mean / lowest player | stalls a minute | worst minute stood still (s) | '
          'delay, median of minutes (ms) | minutes from / to (ms) | largest change (ms) |')
    print('|---|---|---|---|---|---|---|---|')
    for d in sys.argv[1:]:
        c = row(d)
        if c is None:
            continue
        s = '%.2f / %.2f' % (c['q_mean'], c['q_low'])
        st = '%.1f' % c['stalls_min']
        w = '%.1f' % c['worst_min_s']
        if 'qm_mean' in c:
            s += ' (%.2f / %.2f)' % (c['qm_mean'], c['qm_low'])
            st += ' (%.1f)' % c['stalls_min_made']
            w += ' (%.1f)' % c['worst_min_s_made']
        dm = '%.0f' % c['delay_med'] if c['delay_med'] is not None else '-'
        dr = '%.0f-%.0f' % c['delay_range'] if c['delay_range'] else '-'
        print('| %s | %s | %s | %s | %s | %s | %s | %.0f |' % (c['run'], c['design'], s, st, w, dm, dr, c['jump']))


if __name__ == '__main__':
    main()

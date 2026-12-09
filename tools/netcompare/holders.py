#!/usr/bin/env python3
"""Issue #529: which datagram held each late view of a lab server game, from lab.py --sniff's captures.

    holders.py <run dir> [--gap-ms 200]

Player 1's view times (beat-<uid>.csv, ready_s: when its link had the view whole) are on the test player's own clock;
the captures (sniff-srv.csv at the server, sniff-p1.csv at player 1) on the machine's. The offset between them is the
one that puts the most view times within 3 ms after a datagram's arrival. For each gap between views over the limit,
the view's holder is the last datagram to arrive before it was ready; from the server's capture, by sequence number:
when it was sent, its one-way delay, how long the server's sends to this player had paused before it (a resend or a
send held back shows as a pause), and how many datagrams sent in the gap never arrived.

Then, over every view: how late the server sent it by its place in a cycle of --period beats (70: the sim's full Lua
collection every 70th tick, SimTick.cpp). When the beat log has server_s (the server's clock in the view's frame, taken
after the sim's beat), that lateness splits into the sim's part (stamped after the beat) and the rest (stamp to send:
encoding, queueing, the send itself)."""
import argparse
import bisect
import csv
import json
import os
import statistics


def load(path):
    return list(csv.DictReader(open(path)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('run')
    ap.add_argument('--gap-ms', type=float, default=200.0)
    ap.add_argument('--uid', default='1001')
    ap.add_argument('--peer-ip', default='198.51.100.101', help="player 1's public address in the lab")
    ap.add_argument('--period', type=int, default=70, help='beats in the cycle the per-phase table groups by')
    ap.add_argument('--all-rows', action='store_true', help='list every gap (default: the first 40)')
    a = ap.parse_args()
    run = json.load(open(os.path.join(a.run, 'run.json')))
    p1 = [r for r in load(os.path.join(a.run, 'sniff-p1.csv')) if r['dir'] == 'in' and int(r['tag']) == 0xFC]
    srv_all = load(os.path.join(a.run, 'sniff-srv.csv'))
    # The player's public address: where the server sent the most datagrams whose sequences player 1 received.
    got = {int(r['seq']) for r in p1}
    by_peer = {}
    for r in srv_all:
        if r['dir'] == 'out' and int(r['tag']) == 0xFC:
            by_peer.setdefault(r['peer'], []).append(r)
    # Player 1's home router (lab.py: 198.51.100.(100 + i)); every channel counts its sequences from 1, so sequence
    # numbers alone can't tell the players apart.
    peers = [k for k in by_peer if k.startswith(a.peer_ip + ':')]
    peer = max(peers, key=lambda k: len(by_peer[k])) if peers else max(by_peer, key=lambda k: len(by_peer[k]))
    sent = sorted((float(r['t']), int(r['seq']), int(r['len'])) for r in by_peer[peer])
    sent_by_seq = {}
    for t, s, n in sent:
        sent_by_seq.setdefault(s, (t, n))
    arr = sorted((float(r['t']), int(r['seq'])) for r in p1)
    arr_t = [x[0] for x in arr]
    first_arrival = {}
    for t, s in arr:
        first_arrival.setdefault(s, t)
    beats = load(os.path.join(a.run, 'beat-%s.csv' % a.uid))
    ready = [(int(b['beat']), float(b['ready_s'])) for b in beats if float(b['ready_s']) >= 0]
    # Offset search: view ready (player clock) + offset = machine clock, a view is ready just after an arrival.
    def score(off):
        n = 0
        for _, r in ready[::5]:
            t = r + off
            i = bisect.bisect_right(arr_t, t) - 1
            if i >= 0 and t - arr_t[i] <= 0.003:
                n += 1
        return n
    base = arr_t[0] - ready[0][1]
    best = max((score(base + d / 2000.0), base + d / 2000.0) for d in range(-4000, 4001))
    off = best[1]
    print('peer %s, %d datagrams sent, %d arrived (%d lost), %d views; clock offset matches %d of %d sampled views' % (
        peer, len(sent), len(first_arrival), len(set(s for _, s, _ in sent)) - len(first_arrival), len(ready),
        best[0], len(ready[::5])))
    sent_t = [x[0] for x in sent]

    def holder(r):
        t = r + off
        i = bisect.bisect_right(arr_t, t + 0.001) - 1
        if i < 0:
            return None
        at, seq = arr[i]
        st, _ = sent_by_seq.get(seq, (float('nan'), 0))
        return at, seq, st

    # The server's beat clock: beat b's view leaves at t0 + 0.1 b; t0 from the views' holders, the early tenth (most
    # views go out on time, and a holder is never sent before its beat).
    # The game clock drifts from real time (it runs behind while a beat takes long, then catches up), so the beat
    # clock is fitted locally: for each beat, the early tenth of the holders within 150 beats either side.
    marks = []
    for b, r in ready:
        h = holder(r)
        if h and h[2] == h[2]:
            marks.append((b, h[2] - 0.1 * b))
    mark_b = [m[0] for m in marks]

    def t0_at(b):
        lo = bisect.bisect_left(mark_b, b - 150)
        hi = bisect.bisect_right(mark_b, b + 150)
        near = sorted(m[1] for m in marks[lo:hi])
        return near[len(near) // 10] if near else marks[0][1]
    rows = []
    for (b0, r0), (b1, r1) in zip(ready, ready[1:]):
        gap = (r1 - r0) * 1000.0
        if gap <= a.gap_ms:
            continue
        h = holder(r1)
        if not h:
            continue
        at, seq, st = h
        late = (st - (t0_at(b1) + 0.1 * b1)) * 1000.0
        j = bisect.bisect_left(sent_t, st)
        pause = (st - sent_t[j - 1]) * 1000.0 if j > 0 else float('nan')
        lo, hi = r0 + off - 0.1, r1 + off
        window = [sq for tt, sq, _ in sent if lo <= tt <= hi]
        lost = sum(1 for sq in window if sq not in first_arrival)
        rows.append((b1, gap, seq, (at - st) * 1000.0, late, pause, lost, len(window)))

    def kind(owd, late, lost):
        if lost and late > 50:
            return 'a loss, then the resend'
        if late > 50:
            return 'the server sent it late'
        if owd > 60:
            return 'long one-way delay'
        return 'other'
    kinds = {}
    for b1, gap, seq, owd, late, pause, lost, n in rows:
        k = kind(owd, late, lost)
        kinds[k] = kinds.get(k, 0) + 1
    late_all = sorted(m - t0_at(b) for b, m in marks)
    print('server beat clock: holders sent after their beat, median %.1f ms, 90%% %.1f, 99%% %.1f' % (
        1000 * late_all[len(late_all) // 2], 1000 * late_all[int(len(late_all) * .9)], 1000 * late_all[int(len(late_all) * .99)]))
    print('%d gaps over %.0f ms; their holders: %s' % (len(rows), a.gap_ms, kinds))
    print('beat   gap_ms  holder_seq  one_way_ms  sent_after_beat_ms  send_pause_ms  lost/sent_in_gap')
    for b1, gap, seq, owd, late, pause, lost, n in (rows if a.all_rows else rows[:40]):
        print('%5d %8.1f %10d %10.1f %18.1f %13.1f %8d/%d' % (b1, gap, seq, owd, late, pause, lost, n))

    # Every view: sent after its beat (ms), and with server_s the sim's part and the rest.
    stamp = {int(b['beat']): float(b['server_s']) for b in beats if 'server_s' in b and float(b['server_s']) > 0}
    stamp_marks = sorted((b, s - 0.1 * b) for b, s in stamp.items())
    stamp_b = [m[0] for m in stamp_marks]

    def s0_at(b):  # the server clock's beat schedule, fitted locally as t0_at
        lo = bisect.bisect_left(stamp_b, b - 150)
        hi = bisect.bisect_right(stamp_b, b + 150)
        near = sorted(m[1] for m in stamp_marks[lo:hi])
        return near[len(near) // 10] if near else stamp_marks[0][1]
    views = []
    for b, r in ready:
        h = holder(r)
        if not h or h[2] != h[2]:
            continue
        late = (h[2] - (t0_at(b) + 0.1 * b)) * 1000.0
        sim = (stamp[b] - (s0_at(b) + 0.1 * b)) * 1000.0 if b in stamp else None
        views.append((b, late, sim))
    by_phase = {}
    for b, late, sim in views:
        by_phase.setdefault(b % a.period, []).append((late, sim))

    def med(xs):
        xs = [x for x in xs if x is not None]
        return statistics.median(xs) if xs else float('nan')

    def p90(xs):
        xs = sorted(x for x in xs if x is not None)
        return xs[int(len(xs) * 0.9)] if xs else float('nan')
    table = sorted(((med([v[0] for v in vs]), k, vs) for k, vs in by_phase.items()), reverse=True)
    print('\nsent after the beat by beat %% %d (%d views): phase, views, median ms, 90%% ms%s' % (
        a.period, len(views), ', sim part median / 90 %, rest median' if stamp else ''))

    def line(k, vs):
        lates = [v[0] for v in vs]
        out = '  %3s %5d %7.1f %7.1f' % (k, len(vs), med(lates), p90(lates))
        if stamp:
            sims = [v[1] for v in vs]
            rest = [v[0] - v[1] for v in vs if v[1] is not None]
            out += '   %7.1f / %7.1f   %7.1f' % (med(sims), p90(sims), med(rest))
        return out
    for _, k, vs in table[:5]:
        print(line(k, vs))
    others = [v for _, k, vs in table[5:] for v in vs]
    print(line('rest', others))


if __name__ == '__main__':
    main()

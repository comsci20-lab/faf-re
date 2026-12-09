#!/usr/bin/env python3
"""Order schedules for the network comparison (issue #529).

One file per player, read by both designs: the lockstep player (`headless --live-match ... --orders <file>`) and the
server's test player (`scfa_server_probe --orders <file>`). Each line is "<seconds after the first beat> <orders>": that
many orders given at once, as the game's UI sends one message per unit (or per queued item) for an action on a
selection.

The profiles follow the per-player figures from 270 FAF games (2-14 players, 15-91 minutes) quoted in issue #529:

    orders a minute, whole game          10 %: 22   median: 52   90 %: 94    99 %: 145
    orders a minute, busiest 10 s        10 %: 174  median: 324  90 %: 930   99 %: 2,964
    messages in the busiest second       (bytes / ~65 bytes a message) median ~50, 90 % ~280, 99 % ~520

A schedule is built from three parts:

* actions: a Poisson stream; each action orders 1 unit (60 %) or a selection of 2-40 units (a Pareto tail);
* bursts: every few minutes a 10-second stretch at the profile's busiest-10-s rate (a fight, a raid, a regroup);
* floods: one second with hundreds of messages (a factory queue or a pause on a large selection), a few times a game.

`--profile typical` is the median player, `busy` the 90th percentile and `heavy` the 99th, whose floods include one
of 4,065 messages, the largest single action in the sample (271 factories queueing 15 bombers each).
"""

import argparse
import math
import random
import sys

PROFILES = {
    # rate: orders a minute over the game; peak: the busiest 10 s, orders a minute; flood: the busiest second's
    # messages. Each game gets one peak (with the flood inside it) and a few smaller bursts and floods.
    'typical': dict(rate=52.0, peak=324.0, flood=50),
    'busy': dict(rate=94.0, peak=930.0, flood=100),
    'heavy': dict(rate=145.0, peak=2964.0, flood=330),
}
MEGA = 4065  # `--mega`: the largest single action in the sample (271 factories queueing 15 bombers each)


def action_size(rng):
    """Messages in one action: one unit most of the time, else a selection with a heavy tail."""
    if rng.random() < 0.6:
        return 1
    return min(40, 1 + int(rng.paretovariate(1.6)))


def make(profile, seconds, seed, mega=False):
    p = PROFILES[profile]
    rng = random.Random(seed)
    moments = {}

    def add(at, count):
        at = round(at, 3)
        moments[at] = moments.get(at, 0) + count
        return count

    mean_size = sum(action_size(random.Random(i)) for i in range(20000)) / 20000.0
    minutes = seconds / 60.0
    added = 0

    def burst(start, length, per_minute):
        nonlocal added
        rate = per_minute / 60.0 / mean_size
        t = start + rng.expovariate(rate)
        while t < start + length:
            added += add(t, action_size(rng))
            t += rng.expovariate(rate)

    # The game's peak: 10 seconds at the busiest-10-s rate (less the flood), the flood in its middle.
    peak_at = 120.0 + (seconds - 180.0) * rng.random()
    burst(peak_at, 10.0, max(p['peak'] - p['flood'] * 6.0, p['peak'] * 0.25))
    added += add(peak_at + 5.0, p['flood'])
    # Smaller bursts (a third of the peak rate) and floods (a fifth of the peak flood), one each per five minutes.
    for i in range(max(1, int(minutes / 5.0))):
        at = 60.0 + (seconds - 80.0) * rng.random()
        burst(at, 10.0, p['peak'] / 3.0)
        at = 60.0 + (seconds - 80.0) * rng.random()
        added += add(at, max(5, p['flood'] // 5))
    if mega and seconds >= 300:
        added += add(seconds * 0.5 + rng.random() * 30.0, MEGA)

    # Actions: what is left of the game's rate, at least a third of it, as a Poisson stream.
    left = max(p['rate'] * minutes - added, p['rate'] * minutes / 3.0)
    action_rate = left / seconds / mean_size
    t = rng.expovariate(action_rate)
    while t < seconds:
        add(t, action_size(rng))
        t += rng.expovariate(action_rate)
    return sorted(moments.items())


def describe(schedule, seconds):
    total = sum(c for _, c in schedule)
    per_second = {}
    for at, count in schedule:
        per_second[int(at)] = per_second.get(int(at), 0) + count
    busiest_10s = 0
    for start in range(0, int(seconds)):
        busiest_10s = max(busiest_10s, sum(per_second.get(s, 0) for s in range(start, start + 10)))
    return {
        'orders': total,
        'per_minute': total / (seconds / 60.0),
        'busiest_10s_per_minute': busiest_10s * 6.0,
        'busiest_second': max(per_second.values()) if per_second else 0,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--profile', choices=sorted(PROFILES), default='typical')
    parser.add_argument('--seconds', type=float, default=600.0, help='length of play the schedule covers')
    parser.add_argument('--seed', type=int, default=1)
    parser.add_argument('--out', help='file to write (default: stdout)')
    parser.add_argument('--mega', action='store_true', help='add one action of %d messages' % MEGA)
    parser.add_argument('--describe', action='store_true', help='print the schedule\'s figures to stderr')
    args = parser.parse_args()

    schedule = make(args.profile, args.seconds, args.seed, args.mega)
    lines = ['# tools/netcompare/schedule.py --profile %s --seconds %g --seed %d%s' % (
        args.profile, args.seconds, args.seed, ' --mega' if args.mega else '')]
    lines += ['%.3f %d' % (at, count) for at, count in schedule]
    text = '\n'.join(lines) + '\n'
    if args.out:
        with open(args.out, 'w', newline='\n') as f:
            f.write(text)
    else:
        sys.stdout.write(text)
    if args.describe:
        d = describe(schedule, args.seconds)
        sys.stderr.write('%s seed %d: %d orders, %.0f a minute, busiest 10 s %.0f a minute, busiest second %d\n' % (
            args.profile, args.seed, d['orders'], d['per_minute'], d['busiest_10s_per_minute'], d['busiest_second']))


if __name__ == '__main__':
    main()

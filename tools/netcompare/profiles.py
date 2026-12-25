"""Layouts, conditions and events of the network lab (tools/netcompare/lab.py).

A layout says how far each place is from the internet's core, as a one-way delay in ms: a player's home connection, or
the server's data centre. Two players are the sum of their two delays apart; a player and the server the sum of theirs.

A condition is what a player's home connection adds on top, the same both ways unless `up` / `down` say otherwise:
    delay, jitter (ms; netem's paretonormal: mostly small, now and then large), loss (a share, independent, or in runs
    of `burst` datagrams on average), kbit (a bandwidth) with queue_ms (the router's buffer, in time), competing (a
    download that fills the line, from another device behind the same router).
"""

import re

LAYOUTS = {
    # Every place the same distance from the core: both designs see the same round trip (4 x the delay).
    'equal0': {'players': [0.0], 'server': 0.0},
    'equal12': {'players': [12.5], 'server': 12.5},  # round trip 50 ms
    'equal25': {'players': [25.0], 'server': 25.0},  # 100 ms
    'equal37': {'players': [37.5], 'server': 37.5},  # 150 ms
    # Players near each other, the server far from them: 40 ms between players, 120 to the server.
    'nearfar': {'players': [10.0], 'server': 50.0},
    # Players spread out, the server in the middle: player to player 40 to 180 ms, to the server 30 to 100 ms.
    'spread': {'players': [10.0, 25.0, 45.0, 80.0], 'server': 5.0},
}

PROFILES = {
    'clean': {},
    # Test A: jitter on every home connection, then loss.
    'jitter': {'jitter': 5.0},
    'loss1': {'jitter': 5.0, 'loss': 0.01},
    'loss3': {'jitter': 5.0, 'loss': 0.03},
    'loss5': {'jitter': 5.0, 'loss': 0.05},
    # The bench's profiles (docs/measurements/NETWORK_MEASUREMENTS.md), as a home connection: half the bench's one-way delay, so two
    # such players are the bench's delay apart.
    'lan': {'delay': 0.5, 'jitter': 0.5},
    'good': {'delay': 10.0, 'jitter': 3.0, 'loss': 0.001},
    'typical': {'delay': 20.0, 'jitter': 10.0, 'loss': 0.005},
    'wifi': {'delay': 15.0, 'jitter': 25.0, 'loss': 0.02, 'burst': 3},
    'bad': {'delay': 40.0, 'jitter': 30.0, 'loss': 0.03, 'burst': 2},
    'worst': {'delay': 75.0, 'jitter': 50.0, 'loss': 0.05},
    # Bandwidth: low-end lines, each with a router buffer of the size such lines ship with.
    'dsl': {'delay': 15.0, 'jitter': 3.0, 'up': {'kbit': 768, 'queue_ms': 400}, 'down': {'kbit': 6000, 'queue_ms': 300}},
    'slow2m': {'delay': 15.0, 'jitter': 3.0, 'up': {'kbit': 512, 'queue_ms': 300}, 'down': {'kbit': 2000, 'queue_ms': 300}},
    # Issue #529: the bench's slow uplink (256 kbit/s), with a router queue long enough to hold a flood of orders.
    'slow256': {'delay': 20.0, 'jitter': 10.0, 'loss': 0.005, 'up': {'kbit': 256, 'queue_ms': 2000},
                'down': {'kbit': 4000, 'queue_ms': 300}},
    'mobile': {'delay': 35.0, 'jitter': 15.0, 'loss': 0.005, 'up': {'kbit': 2000, 'queue_ms': 500},
               'down': {'kbit': 8000, 'queue_ms': 500}},
    # Issue #529: a slow downlink (128 kbit/s, a 200 ms router queue) on a line that loses 1 %: the server's views of an
    # early game fit, its repeats of them don't (the view repeats' loss limit, --view-repeat-max-loss-rise).
    'down128': {'delay': 15.0, 'jitter': 3.0, 'loss': 0.01, 'down': {'kbit': 128, 'queue_ms': 200}},
    # Issue #529: twice that: it carries the views of a game's first minutes, not three copies of them.
    'down256': {'delay': 15.0, 'jitter': 3.0, 'loss': 0.01, 'down': {'kbit': 256, 'queue_ms': 200}},
    # Someone else on the same line downloads as fast as it goes: the router's queue fills (bufferbloat).
    'busyline': {'delay': 15.0, 'jitter': 3.0, 'competing': True, 'up': {'kbit': 2000, 'queue_ms': 300},
                 'down': {'kbit': 20000, 'queue_ms': 300}},
    # The same line with the router sharing its queue fairly between flows (SQM: fq_codel).
    'busyline-sqm': {'delay': 15.0, 'jitter': 3.0, 'competing': True, 'fq': True,
                     'up': {'kbit': 2000, 'queue_ms': 300}, 'down': {'kbit': 20000, 'queue_ms': 300}},
}

# Sweeps (Test B): jitter and loss on every home connection, to find where each design starts to stall.
for j in (10, 20, 40, 60, 80, 120):
    PROFILES['sweep-j%d' % j] = {'jitter': float(j)}
for pct in (2, 5, 8, 12, 16, 20):
    PROFILES['sweep-l%d' % pct] = {'jitter': 5.0, 'loss': pct / 100.0}
for pct in (2, 5, 8, 12):
    PROFILES['sweep-b%d' % pct] = {'jitter': 5.0, 'loss': pct / 100.0, 'burst': 4}


def direction(cond, which):
    """The condition for one direction ('up' or 'down') of a home connection."""
    out = {k: v for k, v in cond.items() if k not in ('up', 'down')}
    out.update(cond.get(which, {}))
    return out


def token(match, uid):
    text = open(match).read()
    m = re.search(r"\['%d'\]\s*=\s*'([^']+)'" % uid, text)
    return m.group(1) if m else 'seat-%d' % uid


# Timed events, on player 1's home connection (the first human seat): "<name>-on" / "<name>-off".
EPISODE = {'delay': 100.0, 'jitter': 40.0}  # an RTT episode lasting minutes, as the server doc saw on one flow


def apply_event(name, players, run, shape, cond_for, layout):
    """run(namespace, command) runs a command; shape(namespace, dev, condition) sets one direction."""
    base = dict(cond_for(1))
    base_delay = layout['players'][0]
    if name in ('outage-on', 'outage-off', 'episode-on', 'episode-off'):
        cond = dict(base)
        cond['delay'] = cond.get('delay', 0.0) + base_delay
        if name == 'outage-on':
            cond['cut'] = True
        elif name == 'episode-on':
            cond['delay'] += EPISODE['delay']
            cond['jitter'] = max(cond.get('jitter', 0.0), EPISODE['jitter'])
        shape('nc-r1', 'wan', direction(cond, 'up'))
        shape('nc-core', 'c-r1', direction(cond, 'down'))
    elif name == 'addr':
        # The home's address changes, as after a router restart or a mobile handover: new public address, the NAT's
        # mappings gone.
        run('nc-r1', 'ip addr flush dev wan')
        run('nc-r1', 'ip addr add 198.51.100.201/24 dev wan')
        run('nc-r1', 'conntrack -F')
    else:
        raise ValueError('unknown event ' + name)

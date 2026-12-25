#!/usr/bin/env python3
"""The network lab for the server / lockstep comparison (issue #529, docs/measurements/NETWORK_COMPARISON.md).

Runs one game in Linux network namespaces on one machine (as root, in a container started with --privileged) and
collects every log. The same topology serves both designs:

    player i:  nc-p<i>  --lan--  nc-r<i> (home router, NAT)  --wan, impaired-- \
                                                                            nc-core (bridge: the internet)
    server:    nc-srv  ------------------- data-centre link, delay only ---- /
    STUN/TURN: nc-turn ------------------- no delay ------------------------ /

Every player sits behind its own home router, which translates addresses (`--nat cone`: Linux's usual mapping, which
keeps the port; `--nat symmetric`: a new port for every destination, so direct peer links fail and need the relay).
The conditions of a profile (delay, jitter, loss, bandwidth, router queue) are set on the router's internet side, both
ways, for one player (`--scope one`) or every player (`--scope all`). The server's link has only the layout's delay.

Designs:
    server             `server --match`, and one `scfa_server_probe` per human player in its namespace
    lockstep           one `headless --live-match` per human player, linked over the native links (game channel)
    lockstep-shipped   the same, with the shipped transport inside the links (what a game through FAF's Java ICE
                       adapter carries today)
Each process is pinned to its own CPUs; the run writes <out>/run.json with everything that was set.
"""

import argparse
import json
import os
import shlex
import signal
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import profiles  # noqa: E402

CORE = 'nc-core'
SRV = 'nc-srv'
TURN = 'nc-turn'
SERVER_IP = '198.51.100.10'  # documentation addresses (RFC 5737) stand for the internet
TURN_IP = '198.51.100.2'
SERVER_PORT = 27250


def sh(cmd, check=True, quiet=False):
    if not quiet:
        print('+ ' + cmd, flush=True)
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
    if check and r.returncode != 0:
        raise RuntimeError('%s failed (%d): %s %s' % (cmd, r.returncode, r.stdout, r.stderr))
    return r.stdout


def ns(name, cmd, check=True, quiet=True):
    return sh('ip netns exec %s %s' % (name, cmd), check, quiet)


def teardown():
    for name in sh('ip netns list', check=False, quiet=True).split('\n'):
        name = name.split(' ')[0]
        if name.startswith('nc-'):
            sh('ip netns pids %s | xargs -r kill -9' % name, check=False, quiet=True)
            sh('ip netns del %s' % name, check=False, quiet=True)


def link_pair(a_ns, a_if, b_ns, b_if):
    sh('ip link add %s netns %s type veth peer name %s netns %s' % (a_if, a_ns, b_if, b_ns), quiet=True)
    ns(a_ns, 'ip link set %s up' % a_if)
    ns(b_ns, 'ip link set %s up' % b_if)


def shape(nsname, dev, cond, part='all'):
    """One direction of a link: netem for delay, jitter and loss, and below it tbf for a bandwidth with a queue.

    part 'netem' sets only the delay stage, part 'rate' only the bandwidth (tbf at the root, fq_codel below it when the
    condition asks for SQM). A fair queue must not sit below netem: on Linux 6.1 netem miscounts its backlog when a child
    drops a datagram (fq_codel does), the count wraps below zero and the line stops for good. SQM lines therefore get
    the two stages on two devices (see build)."""
    ns(nsname, 'tc qdisc del dev %s root' % dev, check=False)
    if part == 'rate':
        if cond.get('kbit'):
            kbit = cond['kbit']
            ns(nsname, 'tc qdisc add dev %s root handle 2: tbf rate %dkbit burst %d latency %dms' % (
                dev, kbit, max(1600, kbit * 1000 // 8 // 100), cond.get('queue_ms', 200)))
            if cond.get('fq'):
                ns(nsname, 'tc qdisc add dev %s parent 2:1 handle 3: fq_codel' % dev)
        return
    netem = []
    if cond.get('delay', 0) > 0 or cond.get('jitter', 0) > 0:
        netem.append('delay %.1fms' % cond.get('delay', 0))
        if cond.get('jitter', 0) > 0:
            netem.append('%.1fms distribution paretonormal' % cond['jitter'])
    loss = cond.get('loss', 0.0)
    if loss > 0:
        burst = cond.get('burst', 1)
        if burst > 1:
            # Gilbert-Elliott: runs of `burst` datagrams on average, `loss` of them all lost.
            r = 1.0 / burst
            p = loss * r / (1.0 - loss)
            netem.append('loss gemodel %.4f%% %.4f%% 100%% 0%%' % (p * 100.0, r * 100.0))
        else:
            netem.append('loss random %.4f%%' % (loss * 100.0))
    if cond.get('cut'):
        netem = ['loss random 100%']
    netem.append('limit 100000')
    ns(nsname, 'tc qdisc add dev %s root handle 1: netem %s' % (dev, ' '.join(netem)))
    if cond.get('kbit') and part == 'all':
        kbit = cond['kbit']
        queue_ms = cond.get('queue_ms', 200)
        # tbf's latency is the most a datagram may wait in its queue: the router's buffer in time.
        ns(nsname, 'tc qdisc add dev %s parent 1: handle 2: tbf rate %dkbit burst %d latency %dms' % (
            dev, kbit, max(1600, kbit * 1000 // 8 // 100), queue_ms))


def build(players, layout, nat, cond_for, arp=False):
    teardown()
    for name in [CORE, SRV, TURN]:
        sh('ip netns add %s' % name, quiet=True)
        ns(name, 'ip link set lo up')
    ns(CORE, 'ip link add br0 type bridge')
    ns(CORE, 'ip link set br0 up')
    ns(CORE, 'sysctl -qw net.ipv4.ip_forward=1')

    def attach(name, ifname, ip, delay):
        link_pair(name, ifname, CORE, 'c-' + ifname)
        ns(CORE, 'ip link set c-%s master br0' % ifname)
        ns(name, 'ip addr add %s/24 dev %s' % (ip, ifname))
        shape(name, ifname, {'delay': delay})
        shape(CORE, 'c-' + ifname, {'delay': delay})

    attach(SRV, 'srv', SERVER_IP, layout['server'])
    attach(TURN, 'turn', TURN_IP, 0)
    for i in range(1, players + 1):
        r = 'nc-r%d' % i
        p = 'nc-p%d' % i
        sh('ip netns add %s' % r, quiet=True)
        sh('ip netns add %s' % p, quiet=True)
        ns(r, 'ip link set lo up')
        ns(p, 'ip link set lo up')
        ns(r, 'sysctl -qw net.ipv4.ip_forward=1')
        delay = layout['players'][(i - 1) % len(layout['players'])]
        cond = dict(cond_for(i))
        cond['delay'] = cond.get('delay', 0) + delay
        up, down = profiles.direction(cond, 'up'), profiles.direction(cond, 'down')
        sqm = up.get('fq') or down.get('fq')
        if sqm:
            # SQM: the router shapes its own line, with the queue shared fairly between flows and CoDel keeping it
            # short (fq_codel). The line's delay, jitter and loss sit one hop further, in a modem (a plain bridge), so
            # that fq_codel never sits below netem.
            m = 'nc-m%d' % i
            sh('ip netns add %s' % m, quiet=True)
            ns(m, 'ip link set lo up')
            ns(m, 'ip link add modem type bridge')
            ns(m, 'ip link set modem up')
            link_pair(r, 'wan', m, 'lan')
            link_pair(m, 'wan', CORE, 'c-r%d' % i)
            ns(m, 'ip link set lan master modem')
            ns(m, 'ip link set wan master modem')
        else:
            link_pair(r, 'wan', CORE, 'c-r%d' % i)
        ns(CORE, 'ip link set c-r%d master br0' % i)
        ns(r, 'ip addr add 198.51.100.%d/24 dev wan' % (100 + i))
        # The home's LAN: a bridge on the router, the player's machine, and another device on the same line.
        ns(r, 'ip link add lan type bridge')
        ns(r, 'ip link set lan up')
        ns(r, 'ip addr add 192.168.%d.1/24 dev lan' % i)
        link_pair(r, 'lan-p', p, 'eth0')
        ns(r, 'ip link set lan-p master lan')
        ns(p, 'ip addr add 192.168.%d.2/24 dev eth0' % i)
        ns(p, 'ip route add default via 192.168.%d.1' % i)
        d = 'nc-d%d' % i
        sh('ip netns add %s' % d, quiet=True)
        ns(d, 'ip link set lo up')
        link_pair(r, 'lan-d', d, 'eth0')
        ns(r, 'ip link set lan-d master lan')
        ns(d, 'ip addr add 192.168.%d.3/24 dev eth0' % i)
        ns(d, 'ip route add default via 192.168.%d.1' % i)
        masq = 'MASQUERADE --random-fully' if nat == 'symmetric' else 'MASQUERADE'
        ns(r, 'iptables -t nat -A POSTROUTING -o wan -j %s' % masq)
        # A home router's firewall: nothing unasked for reaches the router itself. Dropped here, before conntrack
        # confirms it, an early peer datagram leaves no entry behind that would take the port the player's own mapping
        # needs (without it, simultaneous hole punching between two of these routers fails).
        ns(r, 'iptables -A INPUT -i wan -m conntrack --ctstate NEW -j DROP')
        if sqm:
            shape(r, 'wan', up, 'rate')  # upload: the router's shaper
            shape(m, 'wan', up, 'netem')  # upload: the line
            shape(CORE, 'c-r%d' % i, down, 'netem')  # download: the line
            shape(m, 'lan', down, 'rate')  # download: the shaper, as the router's ingress shaping would
        else:
            shape(r, 'wan', up)  # upload
            shape(CORE, 'c-r%d' % i, down)  # download
    if not arp:
        # The routers, the server and the relay share one segment whose lines lose datagrams, ARP's included. A
        # neighbour entry that goes stale is checked again by ARP, which crosses two lossy lines each way; at 16 %
        # loss all its tries can fail, and Linux then holds that one destination's datagrams for seconds and drops
        # most of them (lab captures: one flow silent 2-4 s, then a burst of the 100 or so it kept). On the internet
        # a home router's only neighbour is its provider's gateway, over no such line. So every host here knows every
        # other's address for good.
        hosts = [(SRV, 'srv', SERVER_IP), (TURN, 'turn', TURN_IP)] + [
            ('nc-r%d' % i, 'wan', '198.51.100.%d' % (100 + i)) for i in range(1, players + 1)]
        macs = {name: ns(name, 'cat /sys/class/net/%s/address' % dev).strip() for name, dev, _ in hosts}
        for name, dev, _ in hosts:
            for other, _, ip in hosts:
                if other != name:
                    ns(name, 'ip neigh replace %s lladdr %s dev %s nud permanent' % (ip, macs[other], dev))


class Procs:
    def __init__(self):
        self.list = []

    def start(self, name, nsname, cpus, cmd, out, env=None):
        full = 'ip netns exec %s taskset -c %s %s' % (nsname, cpus, cmd)
        f = open(out, 'w')
        e = dict(os.environ)
        e.update(env or {})
        print('+ [%s] %s' % (name, full), flush=True)
        p = subprocess.Popen(full, shell=True, stdout=f, stderr=subprocess.STDOUT, env=e, start_new_session=True)
        self.list.append((name, p, f))
        return p

    def stop_all(self):
        for name, p, f in self.list:
            if p.poll() is None:
                os.killpg(p.pid, signal.SIGTERM)
        deadline = time.time() + 15
        for name, p, f in self.list:
            try:
                p.wait(max(0.1, deadline - time.time()))
            except subprocess.TimeoutExpired:
                os.killpg(p.pid, signal.SIGKILL)
            f.close()


def human_uids(match):
    uids = []
    import re
    for line in open(match):
        m = re.search(r"Human = true, OwnerID = '(\d+)'", line)
        if m:
            uids.append(int(m.group(1)))
    return uids


def cpu_list(cpus, start, count):
    sel = cpus[start:start + count]
    if not sel:
        sel = cpus[-1:]
    return ','.join(str(c) for c in sel)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--design', required=True,
                    choices=['server', 'lockstep', 'lockstep-shipped'])
    ap.add_argument('--match', required=True)
    ap.add_argument('--bin', required=True, help='folder with server, headless and scfa_server_probe')
    ap.add_argument('--data', required=True, help='FAF game data (with faf/bin/init_replay.lua)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--profile', default='clean', help='a name from profiles.py')
    ap.add_argument('--scope', choices=['one', 'all'], default='all')
    ap.add_argument('--layout', default='equal25', help='a name from profiles.LAYOUTS')
    ap.add_argument('--nat', choices=['cone', 'symmetric'], default='cone')
    ap.add_argument('--arp', action='store_true',
                    help='hosts on the lossy segment learn each other by ARP (the lab before 2026-12-07); default: fixed '
                         'neighbour entries, as a home router has no lossy line to its neighbours')
    ap.add_argument('--orders', default='typical', help='schedule profile (tools/netcompare/schedule.py)')
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--seconds', type=float, default=600.0, help='length of play')
    ap.add_argument('--cpus', default='8-23', help='CPUs this run may use: a range, or ranges and CPUs with commas')
    ap.add_argument('--events', default='', help='timed changes: "<s>:<event>,...", events in profiles.EVENTS')
    ap.add_argument('--relay', action='store_true', help='lockstep: relayed candidates only')
    ap.add_argument('--probe-cpu-each', action='store_true',
                    help='server: one processor for each test player instead of one for two')
    ap.add_argument('--server-cpus', type=int, default=2,
                    help='server design: processors for the server (the test players take the ones after them)')
    ap.add_argument('--server-workers', type=int, default=1,
                    help="server design: the server's sim worker threads (/simworkers; the first one given counts, so "
                         "not through --server-extra)")
    ap.add_argument('--sniff', action='store_true',
                    help='server design: every datagram on the interfaces of the server and of player 1 (sniff.py), to see which one held which view; lockstep design: every UDP datagram on the interface of each player')
    ap.add_argument('--server-extra', default='',
                    help='more arguments for the server (server design), commas for spaces: --server-extra=--link-stats,15')
    ap.add_argument('--probe-extra', default='',
                    help='more arguments for every scfa_server_probe (server design), commas for spaces: --probe-extra=--reconnect,0')
    ap.add_argument('--con-extra', default='',
                    help='lockstep designs: console variables added to the players /con, e.g. net_DebugLevel=2')
    ap.add_argument('--juice-log', default='', help='lockstep: the log level of libjuice in the player output (info, debug)')
    args = ap.parse_args()
    if args.juice_log:
        os.environ['SCFA_JUICE_LOG'] = args.juice_log

    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    cpus = []
    for part in args.cpus.split(','):
        lo, _, hi = part.partition('-')
        cpus += list(range(int(lo), int(hi or lo) + 1))
    uids = human_uids(args.match)
    layout = profiles.LAYOUTS[args.layout]
    prof = profiles.PROFILES[args.profile]

    def cond_for(i):
        return prof if (args.scope == 'all' or i == 1) else {}

    stop_beat = int(args.seconds * 10)
    run = dict(vars(args), uids=uids, layout_values=layout, profile_values=prof, started=time.time())
    with open(os.path.join(out, 'run.json'), 'w') as f:
        json.dump(run, f, indent=1)

    build(len(uids), layout, args.nat, cond_for, args.arp)
    procs = Procs()
    schedule = os.path.join(HERE, 'schedule.py')
    try:
        for i, uid in enumerate(uids, 1):
            sh('python3 %s --profile %s --seconds %d --seed %d --out %s/orders-%d.txt' % (
                schedule, args.orders, int(args.seconds) + 60, args.seed * 100 + i, out, uid), quiet=True)
        common = '/nobugreport /nosound /simworkers 1'
        init = '/init %s/faf/bin/init_replay.lua' % args.data
        turn = TURN_IP
        ns(TURN, 'true')
        procs.start('turn', TURN, cpu_list(cpus, 0, 1),
                    'turnserver -n --no-cli --no-tls --no-dtls --listening-ip=%s --relay-ip=%s --realm=lab '
                    '--lt-cred-mech --user=lab:lab --fingerprint --no-multicast-peers --log-file=stdout '
                    '--min-port=49152 --max-port=65000' % (turn, turn),
                    os.path.join(out, 'turn.out'))
        if any(cond_for(i).get('competing') for i in range(1, len(uids) + 1)):
            procs.start('iperf-server', TURN, cpu_list(cpus, 0, 1), 'iperf3 -s -p 5201', os.path.join(out, 'iperf-s.out'))
            procs.start('iperf-server2', TURN, cpu_list(cpus, 0, 1), 'iperf3 -s -p 5202', os.path.join(out, 'iperf-s2.out'))
            time.sleep(1)
            for i in range(1, len(uids) + 1):
                if cond_for(i).get('competing'):
                    # A download and an upload as fast as the line goes, for the whole game.
                    secs = int(args.seconds) + 300
                    procs.start('iperf-down%d' % i, 'nc-d%d' % i, cpu_list(cpus, 0, 1),
                                'iperf3 -c %s -p 5201 -R -t %d -i 10' % (TURN_IP, secs),
                                os.path.join(out, 'iperf-down-%d.out' % i))
                    procs.start('iperf-up%d' % i, 'nc-d%d' % i, cpu_list(cpus, 0, 1),
                                'iperf3 -c %s -p 5202 -t %d -i 10' % (TURN_IP, secs),
                                os.path.join(out, 'iperf-up-%d.out' % i))
        ice = os.path.join(out, 'ice.json')
        with open(ice, 'w') as f:
            json.dump([{'urls': ['stun:%s:3478' % turn, 'turn:%s:3478?transport=udp' % turn],
                        'username': 'lab', 'credential': 'lab'}], f)
        if args.design == 'server':
            procs.start('server', SRV, cpu_list(cpus, 1, args.server_cpus),
                        '%s/server --match %s --out %s/game --data %s --listen %s:%d --join-seconds 120 '
                        '--timeout %d --stop-beat %d --status-minutes 0.25 %s %s' % (
                            args.bin, args.match, out, args.data, SERVER_IP, SERVER_PORT,
                            int(args.seconds / 60) + 10, stop_beat,
                            common.replace('/simworkers 1', '/simworkers %d' % args.server_workers),
                            args.server_extra.replace(',', ' ')),
                        os.path.join(out, 'server.out'))
            if args.sniff:
                here = os.path.dirname(os.path.abspath(__file__))
                procs.start('sniff-srv', SRV, cpu_list(cpus, len(cpus) - 1, 1),
                            'python3 %s/sniff.py srv %d %s/sniff-srv.csv' % (here, SERVER_PORT, out),
                            os.path.join(out, 'sniff-srv.out'))
                procs.start('sniff-p1', 'nc-p1', cpu_list(cpus, len(cpus) - 2, 1),
                            'python3 %s/sniff.py eth0 %d %s/sniff-p1.csv' % (here, SERVER_PORT, out),
                            os.path.join(out, 'sniff-p1.out'))
            time.sleep(2)
            for i, uid in enumerate(uids, 1):
                token = profiles.token(args.match, uid)
                procs.start('probe%d' % uid, 'nc-p%d' % i, cpu_list(cpus, 1 + args.server_cpus + ((i - 1) if args.probe_cpu_each else (i - 1) // 2), 1),
                            '%s/scfa_server_probe --server %s:%d --uid %d --token %s --seconds %d --beat-ms 100 '
                            '--rate-every 1 --orders %s/orders-%d.txt --order-log %s/order-%d.csv '
                            '--beat-log %s/beat-%d.csv %s' % (
                                args.bin, SERVER_IP, SERVER_PORT, uid, token, int(args.seconds) + 150,
                                out, uid, out, uid, out, uid, args.probe_extra.replace(',', ' ')),
                            os.path.join(out, 'probe-%d.out' % uid))
        else:
            sig = os.path.join(out, 'signal')
            os.makedirs(sig, exist_ok=True)
            con = ''
            if args.design == 'lockstep-shipped':
                # The shipped transport inside the links, with the shipped send values: what FAF's Java adapter
                # carries between players today (it forwards the game's datagrams unchanged).
                con = ' /con ' + shlex.quote('net_GameChannel=0;net_NativeNetRedundancy=0;net_FlushBeats=0;'
                                             'net_FastRetransmit=0;net_MaxSendRate=2048;net_MaxBacklog=2048;net_DuplicateGapMs=0' +
                                             (';' + args.con_extra if args.con_extra else ''))
            elif args.con_extra:
                con = ' /con ' + shlex.quote(args.con_extra)
            per = max(1, (len(cpus) - 1) // len(uids))
            if args.sniff:
                # Every UDP datagram on each player's own interface (inside its home router), to tell a path that
                # loses everything for seconds from a receiver that drops what arrives.
                here = os.path.dirname(os.path.abspath(__file__))
                for i, uid in enumerate(uids, 1):
                    procs.start('sniff-p%d' % i, 'nc-p%d' % i, cpu_list(cpus, 0, 1),
                                'python3 %s/sniff.py eth0 0 %s/sniff-p%d.csv' % (here, out, uid),
                                os.path.join(out, 'sniff-p%d.out' % uid))
                    # And the router's internet side, after its NAT: the outside ports a flow leaves and arrives on.
                    procs.start('sniff-r%d' % i, 'nc-r%d' % i, cpu_list(cpus, 0, 1),
                                'python3 %s/sniff.py wan 0 %s/sniff-r%d.csv' % (here, out, uid),
                                os.path.join(out, 'sniff-r%d.out' % uid))
            for i, uid in enumerate(uids, 1):
                relay = ' --live-relay' if args.relay else ''
                procs.start('player%d' % uid, 'nc-p%d' % i, cpu_list(cpus, 1 + (i - 1) * per, per),
                            '%s/headless --label p%d --live-match %s --live-uid %d --live-signal-dir %s '
                            '--live-ice-servers %s%s --live-connect-seconds 120 --orders %s/orders-%d.txt '
                            '--order-log %s/order-%d.csv --beat-log %s/beat-%d.csv --link-log %s/link-%d.csv '
                            '--stop-beat %d --pace 100 --timeout %d %s %s /log %s/player-%d.log%s' % (
                                args.bin, uid, args.match, uid, sig, ice, relay, out, uid, out, uid, out, uid,
                                out, uid, stop_beat, int(args.seconds / 60) + 10, init, common, out, uid, con),
                            os.path.join(out, 'player-%d.out' % uid))
        # Timed events (an outage, an address change), then wait for the game's end.
        events = []
        for item in filter(None, args.events.split(',')):
            at, name = item.split(':', 1)
            events.append((float(at), name))
        events.sort()
        start = time.time()
        players = [p for name, p, f in procs.list if name.startswith(('probe', 'player'))]
        deadline = start + args.seconds + 600
        while time.time() < deadline and any(p.poll() is None for p in players):
            now = time.time() - start
            while events and events[0][0] <= now:
                at, name = events.pop(0)
                profiles.apply_event(name, len(uids), lambda n, c: ns(n, c, check=False), shape, cond_for, layout)
                with open(os.path.join(out, 'events.txt'), 'a') as f:
                    f.write('%.1f %s\n' % (now, name))
            time.sleep(0.5)
        run['ended'] = time.time()
        run['codes'] = {name: p.poll() for name, p, f in procs.list}
    finally:
        procs.stop_all()
        teardown()
        with open(os.path.join(out, 'run.json'), 'w') as f:
            json.dump(run, f, indent=1)
    print('done: %s' % out)


if __name__ == '__main__':
    main()

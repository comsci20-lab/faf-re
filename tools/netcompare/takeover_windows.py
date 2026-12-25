"""The takeover lab game of takeover.sh (its `quit` case) for a Windows machine: no bash and no test players.

    python tools/netcompare/takeover_windows.py --exe <headless_live_x64.exe> --init <init file> --out <new folder>
        [--stop 1500] [--quit 400] [--address 127.0.0.1]

Players 1001 and 1002 simulate, 1003 and 1004 are carried and nobody plays them. 1002 quits at beat --quit. Once
1001 has ejected it, a third process takes the seat kept for 1003 and simulates to beat --stop. Then the recordings of
1001 and 1003 are compared and played back. Prints one line per check and exits 1 when one fails.
"""

import argparse
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))


def wait_line(path, pattern, seconds, alive):
    """True once the file has a line matching pattern; False when `alive` ends or the time is up."""
    end = time.time() + seconds
    while time.time() < end:
        try:
            with open(path, 'rb') as f:
                if re.search(pattern, f.read().decode('utf-8', 'replace')):
                    return True
        except OSError:
            pass
        if alive.poll() is not None:
            return False
        time.sleep(0.25)
    return False


def last_match(path, pattern):
    try:
        with open(path, 'rb') as f:
            found = re.findall(pattern, f.read().decode('utf-8', 'replace'))
    except OSError:
        return ''
    return found[-1] if found else ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--exe', required=True)
    ap.add_argument('--init', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--stop', type=int, default=1500)
    ap.add_argument('--quit', type=int, default=400)
    ap.add_argument('--address', default='127.0.0.1')
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    if os.path.exists(out):
        print('run folder %s exists: pick another' % out)
        return 2
    os.makedirs(os.path.join(out, 'signal'))
    subprocess.check_call([sys.executable, os.path.join(HERE, 'matches.py'), out])
    match = os.path.join(out, 'match-4p.lua')
    key_file = os.path.join(out, 'seat-1003.key')
    made = subprocess.run(
        [a.exe, '--make-seat-key', '/rejoinkeyfile', key_file], capture_output=True, text=True, check=False
    )
    key = re.search(r'seat key:\s*(\S+)', made.stdout + made.stderr)
    if not key:
        print('no seat key was made')
        return 1
    with open(match, 'a') as f:
        f.write('MatchCarried = { [1003] = 1001, [1004] = 1002 }\n')
        f.write('MatchSeatKeys = { [1003] = "%s" }\n' % key.group(1))
    for uid in (1001, 1002, 1003):
        subprocess.check_call(
            [
                sys.executable,
                os.path.join(HERE, 'schedule.py'),
                '--profile',
                'typical',
                '--seconds',
                str(a.stop // 10 + 60),
                '--seed',
                str(101 + (uid - 1001) % 3),
                '--out',
                os.path.join(out, 'orders-%d.txt' % uid),
            ]
        )
    tail = [
        '/init',
        a.init,
        '/nobugreport',
        '/nosound',
        '/simworkers',
        '1',
        '/con',
        'net_PeerFeatures=1;net_RejoinAccept=1',
    ]

    def player(uid, extra, key_path, suffix=''):
        args = [
            a.exe,
            '--label',
            'p%d' % uid,
            '--live-match',
            match,
            '--live-uid',
            str(uid),
            '--live-signal-dir',
            os.path.join(out, 'signal'),
            '--orders',
            os.path.join(out, 'orders-%d.txt' % uid),
            '--beat-log',
            os.path.join(out, 'beat-%d%s.csv' % (uid, suffix)),
            '--stop-beat',
            str(a.stop),
            '--pace',
            '100',
            '--timeout',
            '30',
            '--record',
            os.path.join(out, 'replay-%d.scfareplay' % uid),
            '--live-carried-gone-seconds',
            '900',
            *extra,
            *tail,
            '/log',
            os.path.join(out, 'player-%d.log' % uid),
            '/rejoinkeyfile',
            key_path,
        ]
        return subprocess.Popen(
            args, stdout=open(os.path.join(out, 'player-%d.out' % uid), 'wb'), stderr=subprocess.STDOUT
        )

    hosts = {}
    for uid, port, take in ((1001, 27301, 27401), (1002, 27302, 27402)):
        extra = [
            '--live-bind',
            a.address,
            '--live-connect-seconds',
            '120',
            '--live-host-listen',
            '%s:%d' % (a.address, port),
            '--live-eject-seconds',
            '3',
            '--live-takeover-port',
            str(take),
        ]
        if uid == 1002:
            extra += ['--live-quit-beat', str(a.quit)]
        hosts[uid] = player(uid, extra, os.path.join(out, 'key-%d.key' % uid))
    out_1001 = os.path.join(out, 'player-1001.out')
    if not wait_line(out_1001, r'LIVE: ejecting player 1002', 3600, hosts[1001]):
        print('FAIL: 1001 never ejected 1002')
        for p in hosts.values():
            p.kill()
        return 1
    time.sleep(3)
    taker = player(1003, ['--live-bind', a.address, '--live-takeover-from', '1001@%s:27401' % a.address], key_file, 'j')
    for p in (hosts[1001], hosts[1002], taker):
        p.wait()

    ok = True

    def check(name, good, detail):
        nonlocal ok
        ok = ok and good
        print('%s: %s (%s)' % ('ok' if good else 'FAIL', name, detail))

    for uid in (1001, 1003):
        verdict = last_match(os.path.join(out, 'player-%d.out' % uid), r'VERDICT[^\r\n]*')
        check('simulating player %d' % uid, 'mismatches=0' in verdict and 'crash=False' in verdict, verdict)
        check(
            'player %d reached the last beat' % uid,
            last_match(os.path.join(out, 'player-%d.out' % uid), r'last-beat=(\d+)') == str(a.stop),
            last_match(os.path.join(out, 'player-%d.out' % uid), r'beats=[^\r\n]*'),
        )
    taken = last_match(os.path.join(out, 'player-1003.out'), r'LIVE: player 1003[^\r\n]*takes seat[^\r\n]*')
    check('1003 took its seat', bool(taken), taken)
    with (
        open(os.path.join(out, 'replay-1001.scfareplay'), 'rb') as f1,
        open(os.path.join(out, 'replay-1003.scfareplay'), 'rb') as f2,
    ):
        same = f1.read() == f2.read()
    check('the recordings of 1001 and 1003 are the same file', same, 'byte for byte' if same else 'they differ')
    for uid in (1001, 1003):
        replay_out = os.path.join(out, 'replay-%d.out' % uid)
        with open(replay_out, 'wb') as f:
            rc = subprocess.call(
                [
                    a.exe,
                    '--label',
                    'replay',
                    '--replay',
                    os.path.join(out, 'replay-%d.scfareplay' % uid),
                    '--timeout',
                    '25',
                    '/init',
                    a.init,
                    '/nobugreport',
                    '/nosound',
                    '/simworkers',
                    '1',
                    '/log',
                    os.path.join(out, 'replay-%d.log' % uid),
                ],
                stdout=f,
                stderr=subprocess.STDOUT,
            )
        verdict = last_match(replay_out, r'VERDICT[^\r\n]*')
        check('recording of %d played back' % uid, rc == 0 and 'mismatches=0' in verdict, 'rc=%d %s' % (rc, verdict))
    waits = []
    try:
        with open(os.path.join(out, 'beat-1001.csv')) as f:
            rows = [line.split(',') for line in f if line[:1].isdigit()]
        for before, after in zip(rows, rows[1:]):
            if int(after[0]) >= 50:
                waits.append((float(after[1]) - float(before[1]), int(after[0])))
    except (OSError, ValueError, IndexError):
        pass
    if waits:
        longest = max(waits)
        print('longest wait between two beats shown by 1001: %.2f s before beat %d' % longest)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())

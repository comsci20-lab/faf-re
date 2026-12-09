#!/usr/bin/env python3
"""Every UDP datagram to or from a port on one interface, as CSV: time (CLOCK_REALTIME, the same in every network
namespace of the machine, so two captures line up), direction, the other end, size, and for the game channel's
datagrams (first byte 0xFC) the sequence number in their plain header (remote/net/Datagram.h: bytes 2-5, little
endian). Issue #529: to see which datagram held up which view in a lab game.

    sniff.py <interface> <port, 0 for every UDP port> <out.csv>

Runs until killed. Standard library only (an AF_PACKET socket; needs CAP_NET_RAW, as in the lab's namespaces)."""
import signal
import socket
import struct
import sys
import time


SO_TIMESTAMPNS = 35  # Linux; also SCM_TIMESTAMPNS


def main():
    ifname, port, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    # The lab stops it with SIGTERM: leave through the with block, so what is buffered is written.
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    s = socket.socket(socket.AF_PACKET, socket.SOCK_RAW, socket.ntohs(0x0003))
    s.bind((ifname, 0))
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 8 << 20)
    s.setsockopt(socket.SOL_SOCKET, SO_TIMESTAMPNS, 1)  # the kernel's time for each frame, not this program's
    with open(out, 'w', buffering=1 << 16) as f:
        f.write('t,dir,peer,len,tag,seq,local\n')
        while True:
            frame, anc, _, addr = s.recvmsg(65535, 64)
            t = time.time()
            for level, kind, data in anc:
                if level == socket.SOL_SOCKET and kind == SO_TIMESTAMPNS and len(data) >= 16:
                    sec, nsec = struct.unpack('qq', data[:16])
                    t = sec + nsec / 1e9
            # addr[2]: the packet type, 4 (PACKET_OUTGOING) for what this interface sends.
            outgoing = addr[2] == 4
            if len(frame) < 14 + 20 + 8 or frame[12:14] != b'\x08\x00':
                continue  # IPv4 only, as the lab's addresses
            ihl = (frame[14] & 0x0F) * 4
            if frame[23] != 17:
                continue  # UDP
            ip = 14
            udp = ip + ihl
            src = socket.inet_ntoa(frame[ip + 12:ip + 16])
            dst = socket.inet_ntoa(frame[ip + 16:ip + 20])
            sport, dport, ulen = struct.unpack('!HHH', frame[udp:udp + 6])
            if port and port not in (sport, dport):
                continue
            payload = frame[udp + 8:udp + ulen]
            tag = payload[0] if payload else -1
            seq = struct.unpack('<I', payload[2:6])[0] if tag == 0xFC and len(payload) >= 6 else -1
            peer = '%s:%d' % ((dst, dport) if outgoing else (src, sport))
            local = '%s:%d' % ((src, sport) if outgoing else (dst, dport))  # on a router's wan: its NAT's port
            f.write('%.6f,%s,%s,%d,%d,%d,%s\n' % (t, 'out' if outgoing else 'in', peer, ulen - 8, tag, seq, local))


if __name__ == '__main__':
    main()

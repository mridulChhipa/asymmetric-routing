#!/usr/bin/env python3
"""Analyses one runtime-tests results directory: python3 analyze.py DIR

B1, B2  Each packet log against the tcpdump capture of the same connection.
B3-B5   Goodput per flow, from the cumulative ACKs the client sent, over the
        time every flow of the test was running.
Logs    Per connection, data segments resent and data segments that arrived
        out of order: how hard the loss and reordering hit each transfer.
"""
import bisect
import collections
import pathlib
import struct
import sys

CLIENT = '10.10.1.10'
SERVER = '10.10.3.10'

Packet = collections.namedtuple('Packet', 'ts src sport dst dport ttl ipid seq ack flags win length mss')


def read_pcap(path):
    data = path.read_bytes()
    formats = {b'\xd4\xc3\xb2\xa1': ('<', 1e6), b'\xa1\xb2\xc3\xd4': ('>', 1e6),
               b'\x4d\x3c\xb2\xa1': ('<', 1e9), b'\xa1\xb2\x3c\x4d': ('>', 1e9)}
    if len(data) < 24 or data[:4] not in formats:
        raise ValueError(f'{path.name}: not a pcap file')
    endian, units = formats[data[:4]]
    linktype = struct.unpack(endian + 'I', data[20:24])[0] & 0xffff
    packets = []
    pos = 24
    while pos + 16 <= len(data):
        seconds, fraction, captured, _ = struct.unpack(endian + 'IIII', data[pos:pos + 16])
        frame = data[pos + 16:pos + 16 + captured]
        pos += 16 + captured
        ip = ip_payload(linktype, frame)
        packet = parse_tcp(seconds + fraction / units, ip) if ip else None
        if packet:
            packets.append(packet)
    return packets


def ip_payload(linktype, frame):
    if linktype == 1:  # Ethernet
        ethertype, start = frame[12:14], 14
    elif linktype == 113:  # Linux cooked capture v1
        ethertype, start = frame[14:16], 16
    elif linktype == 276:  # Linux cooked capture v2
        ethertype, start = frame[0:2], 20
    elif linktype in (12, 101):  # raw IP
        return frame
    else:
        raise ValueError(f'unsupported link type {linktype}')
    return frame[start:] if ethertype == b'\x08\x00' else None


def parse_tcp(ts, ip):
    if len(ip) < 20 or ip[0] >> 4 != 4 or ip[9] != 6:
        return None
    ip_len = (ip[0] & 0x0f) * 4
    total, ipid = struct.unpack('!HH', ip[2:6])
    tcp = ip[ip_len:]
    if len(tcp) < 20:
        return None
    sport, dport, seq, ack, offset, flags, win = struct.unpack('!HHIIBBH', tcp[:16])
    tcp_len = (offset >> 4) * 4
    return Packet(ts, dotted(ip[12:16]), sport, dotted(ip[16:20]), dport, ip[8], ipid, seq, ack,
                  flags, win, total - ip_len - tcp_len, find_mss(tcp[20:tcp_len]))


def dotted(raw):
    return '.'.join(str(b) for b in raw)


def find_mss(options):
    i = 0
    while i < len(options):
        kind = options[i]
        if kind == 0:
            break
        if kind == 1:
            i += 1
            continue
        if i + 1 >= len(options) or options[i + 1] < 2:
            break
        if kind == 2 and options[i + 1] == 4 and i + 4 <= len(options):
            return struct.unpack('!H', options[i + 2:i + 4])[0]
        i += options[i + 1]
    return None


def as_log_line(direction, p):
    mss = '-' if p.mss is None else p.mss
    return (f'{direction} {p.src}:{p.sport} > {p.dst}:{p.dport} ttl={p.ttl} id={p.ipid} seq={p.seq} '
            f'ack={p.ack} flags=0x{p.flags:02x} win={p.win} len={p.length} mss={mss}')


def read_log(path):
    return [line for line in path.read_text(errors='replace').splitlines()
            if line.startswith(('SEND ', 'RECV '))]


def compare(title, logged, wire):
    """Prints how the logged lines of one connection compare with the captured packets."""
    print(title)
    for direction in ('SEND', 'RECV'):
        log = [line for line in logged if line.startswith(direction)]
        cap = [line for line in wire if line.startswith(direction)]
        same = 0
        while same < min(len(log), len(cap)) and log[same] == cap[same]:
            same += 1
        head = f'  {direction}: {len(log)} logged, {len(cap)} captured:'
        if same == len(log) == len(cap):
            print(head, 'MATCH')
        elif same == len(log):
            print(head, f'every logged line matches; the capture has {len(cap) - same} more after the log ends')
            for line in cap[same:same + 3]:
                print('    wire only:', line)
        else:
            only_log = collections.Counter(log) - collections.Counter(cap)
            only_wire = collections.Counter(cap) - collections.Counter(log)
            if not only_log and not only_wire:
                print(head, 'same lines, in a different order')
                continue
            print(head, f'DIFFER from line {same + 1}: {sum(only_log.values())} lines only in the log, '
                        f'{sum(only_wire.values())} only on the wire')
            print('    log: ', log[same] if same < len(log) else '(end)')
            print('    wire:', cap[same] if same < len(cap) else '(end)')


def check_b1(results):
    pcap = results / 'b1-client.pcap'
    if not pcap.exists():
        print('B1: b1-client.pcap missing')
        return
    packets = read_pcap(pcap)
    for log_path in sorted(results.glob('b1*.log')):
        logged = read_log(log_path)
        sends = [line for line in logged if line.startswith('SEND ')]
        if not sends:
            print(f'B1 {log_path.stem}: no SEND lines')
            continue
        fields = sends[0].split()
        ip, port = fields[1].rsplit(':', 1)
        port = int(port)
        wire = []
        for p in packets:
            if (p.src, p.sport) == (ip, port):
                wire.append(as_log_line('SEND', p))
            elif (p.dst, p.dport) == (ip, port):
                wire.append(as_log_line('RECV', p))
        compare(f'B1 client log {log_path.name}: {fields[1]} <-> {fields[3]}', logged, wire)


def check_b2(results):
    log_path = results / 'server' / 'srv-8082.log'
    pcap = results / 'server' / 'srv-8082.pcap'
    if not (log_path.exists() and pcap.exists()):
        print('B2: server/srv-8082.log or server/srv-8082.pcap missing')
        return
    logged = collections.OrderedDict()
    for line in read_log(log_path):
        fields = line.split()
        logged.setdefault(fields[3] if fields[0] == 'SEND' else fields[1], []).append(line)
    wire = collections.defaultdict(list)
    for p in read_pcap(pcap):
        if (p.src, p.sport) == (SERVER, 8082):
            wire[f'{p.dst}:{p.dport}'].append(as_log_line('SEND', p))
        elif (p.dst, p.dport) == (SERVER, 8082):
            wire[f'{p.src}:{p.sport}'].append(as_log_line('RECV', p))
    for peer, lines in logged.items():
        compare(f'B2 server log srv-8082.log: connection with {peer}', lines, wire.get(peer, []))
    unlogged = [peer for peer in wire if peer not in logged]
    if unlogged:
        print('B2: captured but never logged:', ', '.join(unlogged))


def acked_bytes(packets):
    """Per client flow: [(time, bytes acknowledged so far)], one entry per increase.

    Only flows whose SYN is in the capture count: a connection from an earlier
    test can still be resending its FIN.
    """
    flows = collections.OrderedDict()
    for p in packets:
        if p.src != CLIENT or p.dst != SERVER:
            continue
        key = (p.sport, p.dport)
        if key not in flows:
            if not p.flags & 0x02:
                continue
            flows[key] = {'base': None, 'steps': []}
        flow = flows[key]
        if not p.flags & 0x10:
            continue
        if flow['base'] is None:
            flow['base'] = p.ack
        done = (p.ack - flow['base']) & 0xffffffff
        if done < 1 << 31 and (not flow['steps'] or done > flow['steps'][-1][1]):
            flow['steps'].append((p.ts, done))
    return {key: flow['steps'] for key, flow in flows.items() if flow['steps']}


def bytes_by(steps, times, t):
    i = bisect.bisect_right(times, t)
    return steps[i - 1][1] if i else 0


def report_goodput(results):
    targets = {
        'b3': 'full marks at >= 6.3 Mbit/s, half at >= 4.5',
        'b4': "full marks with this client's share in 31.5-68.5%, half in 21.5-78.5%",
        'b5': 'full marks at Jain index >= 0.765, half at >= 0.675',
    }
    for name, target in targets.items():
        pcap = results / f'{name}.pcap'
        if not pcap.exists():
            print(f'{name.upper()}: {pcap.name} missing')
            continue
        flows = acked_bytes(read_pcap(pcap))
        if not flows:
            print(f'{name.upper()}: no ACKs captured')
            continue
        times = {key: [s[0] for s in steps] for key, steps in flows.items()}
        t0 = min(steps[0][0] for steps in flows.values())
        last = max(steps[-1][0] for steps in flows.values())
        start = max(steps[0][0] for steps in flows.values())
        end = min(steps[-1][0] for steps in flows.values())
        print(f'{name.upper()}: {len(flows)} flow(s), all running from {start - t0:.1f}s to {end - t0:.1f}s ({target})')
        width = max(1.0, (last - t0) / 15)
        edges = [t0 + i * width for i in range(int((last - t0) / width) + 2)]
        rates = []
        for key, steps in flows.items():
            sport, dport = key
            who = 'curl' if dport == 8000 else 'ours'
            moved = bytes_by(steps, times[key], end) - bytes_by(steps, times[key], start)
            rate = moved * 8 / (end - start) / 1e6 if end > start else 0.0
            rates.append((who, rate))
            print(f'  {who} :{sport} -> :{dport}  {rate:5.2f} Mbit/s while all ran; whole flow '
                  f'{steps[-1][1] / 1e6:.1f} MB in {steps[-1][0] - steps[0][0]:.1f}s')
            series = [(bytes_by(steps, times[key], b) - bytes_by(steps, times[key], a)) * 8 / width / 1e6
                      for a, b in zip(edges, edges[1:])]
            print(f'    Mbit/s per {width:.1f}s:', ' '.join(f'{x:.1f}' for x in series))
        total = sum(rate for _, rate in rates)
        if len(rates) > 1 and total > 0:
            ours = sum(rate for who, rate in rates if who == 'ours')
            jain = total ** 2 / (len(rates) * sum(rate ** 2 for _, rate in rates))
            print(f"  this client's share {100 * ours / total:.1f}%, Jain index {jain:.3f}")


def overlaps(segments):
    """Data segments that start below the highest sequence number already seen."""
    if not segments:
        return 0, 0
    base, top, ahead, behind = segments[0][0], 0, 0, 0
    for seq, length in segments:
        rel = (seq - base) & 0xffffffff
        if rel > top:
            ahead += 1
        elif rel < top:
            behind += 1
        top = max(top, rel + length)
    return ahead, behind


def log_stats(results):
    print('Data segments per connection. Sent: how many were resent. Received: how many arrived')
    print('after a gap (data before them missing) and how many filled a gap or repeated data.')
    for path in sorted(results.glob('*.log')) + sorted((results / 'server').glob('srv-*.log')):
        conns = collections.OrderedDict()
        for line in read_log(path):
            fields = line.split()
            values = dict(item.split('=', 1) for item in fields[4:])
            peer = fields[3] if fields[0] == 'SEND' else fields[1]
            segments = conns.setdefault(peer, {'SEND': [], 'RECV': []})[fields[0]]
            if int(values['len']) > 0:
                segments.append((int(values['seq']), int(values['len'])))
        for peer, segs in conns.items():
            if not segs['SEND'] and not segs['RECV']:
                continue
            _, resent = overlaps(segs['SEND'])
            ahead, behind = overlaps(segs['RECV'])
            print(f'  {path.name:24} {peer:21} sent {len(segs["SEND"]):6} ({resent} resent)  '
                  f'received {len(segs["RECV"]):6} ({ahead} after a gap, {behind} filling/repeated)')


def main():
    if len(sys.argv) != 2:
        sys.exit('usage: analyze.py RESULTS_DIR')
    results = pathlib.Path(sys.argv[1])
    for section in (check_b1, check_b2, report_goodput, log_stats):
        try:
            section(results)
        except Exception as error:  # one unreadable file must not hide the other sections
            print(f'{section.__name__} failed: {error!r}')
        print()


if __name__ == '__main__':
    main()

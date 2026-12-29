#!/usr/bin/env python3
"""Delivery of messages between host copies of the real radio layer (src/MeshRadio.cpp, lib/MeshCore).

Each node is a process (tools/mesh_sim/build.sh) with a model of the transceiver in virtual time; this script is
the air between them: who hears whom, lost packets, collisions (two packets at once spoil each other), noise.
It checks the logic - listening before sending, retries, routes, ACKs, repeats, one copy of a message - not the
radio hardware: sensitivity, interrupts and real timing are checked on boards.

  tools/mesh_sim/check.py PROGRAM [--seeds N] [--only NAME] [-v]
"""
import argparse
import json
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

STEP = 5  # ms between exchanges
QUEUED, SENT, DELIVERED, FAILED = 1, 2, 3, 4


class Node:
    def __init__(self, program, name, seed, relay):
        self.name = name
        self.p = subprocess.Popen([program, name, str(seed)] + (['relay'] if relay else []), stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True, bufsize=1 << 16)
        ready = self.p.stdout.readline().split()
        if len(ready) != 3 or ready[2] != '1':
            raise SystemExit(f'{name}: the program did not start (its messages are above): {ready}')
        self.id = ready[1]
        self.messages = {}  # id -> the last state
        self.sent = []  # (start, end, bytes)

    def write(self, line):
        self.p.stdin.write(line + '\n')

    def read(self):
        self.p.stdin.flush()
        out = []
        while (line := self.p.stdout.readline().rstrip('\n')) != '.':
            if not line and self.p.poll() is not None:
                raise SystemExit(f'{self.name}: the program ended')
            out.append(line)
        return out

    def ask(self, line):
        self.write(line)
        return self.read()

    def status(self):
        return json.loads(self.ask('status')[0])


class Air:
    """links: pairs that hear each other; loss(src, dst, data) -> True drops the packet for dst."""

    def __init__(self, program, names, links, seed, relays=()):
        self.nodes = {n: Node(program, n, seed * 100 + i, n in relays) for i, n in enumerate(names)}
        self.links = {frozenset(x) for x in links}
        self.loss = lambda src, dst, data: False
        self.now = 1000
        self.nocrc = False

    def close(self):
        for n in self.nodes.values():
            n.p.stdin.close()
            n.p.wait()

    def run(self, ms, until=None):
        end = self.now + ms
        while self.now < end:
            for n in self.nodes.values():
                n.write(f'step {STEP}')
            self.now += STEP
            started = []
            for n in self.nodes.values():
                for line in n.read():
                    kind, rest = line.split(' ', 1)
                    if kind == 'tx':
                        data, a, b = rest.split()
                        n.sent.append((int(a), int(b), data))
                        started.append((n, data, a, b))
                    elif kind == 'msg':
                        at, m = rest.split(' ', 1)
                        m = json.loads(m)
                        m['at'] = int(at)
                        n.messages[m['id']] = m
            for src, data, a, b in started:
                for dst in self.nodes.values():
                    if frozenset((src.name, dst.name)) in self.links and dst is not src and not self.loss(src, dst, data):
                        dst.ask(f'air {data} {a} {b} 6' + (' nocrc' if self.nocrc else ''))
            if until and until():
                return True
        return until is None

    def meet(self):
        """Adverts one after another: everybody in range knows everybody."""
        for n in self.nodes.values():
            n.ask('hello')
            self.run(6000)

    def text(self, src, dst, text):
        """Queues a message; returns a function giving its state on the sender's side."""
        a = self.nodes[src]
        before = set(a.messages)
        answer = a.ask(f"text {self.nodes[dst].id if dst else 'public'} {text}")
        expect(any(x.startswith('ok 1') for x in answer), f'{src} refused {text!r}: {answer}')
        self.run(STEP)
        new = [i for i in a.messages if i not in before and a.messages[i]['text'] == text]
        expect(len(new) == 1, f'{src}: no new message {text!r}')
        return lambda: a.messages[new[0]]

    def copies(self, name, text):
        return [m for m in self.nodes[name].messages.values() if not m['out'] and m['text'] == text]


class Failure(Exception):
    pass


def expect(ok, text):
    if not ok:
        raise Failure(text)


def overlap(x, y):
    return x[0] < y[1] and y[0] < x[1]


def direct(program, seed):
    """A direct message: delivered with one ACK, one copy on the other side, no needless retry."""
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    asked = air.now
    m = air.text('A', 'B', 'hello')
    expect(air.run(15000, lambda: m()['status'] == DELIVERED), f"not delivered: {m()}")
    expect(m()['tries'] == 1, f"{m()['tries']} tries without a loss")
    air.run(20000)
    expect(len(air.copies('B', 'hello')) == 1, 'copies: %d' % len(air.copies('B', 'hello')))
    return air, f"delivered in {m()['at'] - asked} ms"


def factors(program, seed):
    """The lowest spreading factors: the exchange and the busy channel work with their shorter symbols too."""
    for sf in (5, 6):
        air = Air(program, 'AB', ['AB'], seed)
        for n in air.nodes.values():
            expect(n.ask(f'sf {sf}') == ['ok 1'], f'SF{sf} refused')
        air.meet()
        m = air.text('A', 'B', f'SF{sf}')
        expect(air.run(15000, lambda: m()['status'] == DELIVERED), f'SF{sf}: not delivered: {m()}')
        expect(m()['tries'] == 1, f"SF{sf}: {m()['tries']} tries without a loss")
        if sf == 5:
            air.close()
    return air, 'SF5 and SF6 delivered'


def listen(program, seed):
    """B is asked to send while A's packet arrives: B waits, receives it and only then sends."""
    rng = random.Random(seed)
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    worst = 0
    for i in range(6):
        a = air.text('A', None, f'from A {i} ' + 'x' * rng.randrange(60))
        air.run(20000, lambda: len(air.nodes['A'].sent) > 0 and air.nodes['A'].sent[-1][1] > air.now)
        first = air.nodes['A'].sent[-1]
        air.run(max(STEP, int((first[1] - first[0]) * rng.uniform(0.15, 0.9))))
        n = len(air.nodes['B'].sent)
        b = air.text('B', None, f'from B {i}')
        expect(air.run(8000, lambda: len(air.nodes['B'].sent) > n), f'{i}: B never sent')
        mine = air.nodes['B'].sent[n]
        expect(not overlap(first, mine), f'{i}: B sent at {mine[0]} over a packet that lasted until {first[1]}')
        worst = max(worst, mine[0] - first[1])
        air.run(12000)
        expect(len(air.copies('B', a()['text'])) == 1, f'{i}: B lost the packet it was receiving')
        expect(len(air.copies('A', b()['text'])) == 1, f'{i}: A did not get the answer')
    expect(worst < 1000, f'B waited {worst} ms after the packet ended')
    return air, f'sent at most {worst} ms after the packet ended'


def noise(program, seed):
    """False preambles do not hold a message back for long and do not make the receiver deaf."""
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    worst = 0
    for i in range(5):
        air.nodes['A'].ask('noise')
        air.run(random.Random(seed + i).randrange(5, 400))
        n = len(air.nodes['A'].sent)
        asked = air.now
        air.text('A', None, f'noise {i}')
        expect(air.run(6000, lambda: len(air.nodes['A'].sent) > n), 'never sent')
        worst = max(worst, air.nodes['A'].sent[n][0] - asked)
        air.run(9000)
    expect(worst < 1200, f'a false preamble held a message back for {worst} ms')
    expect(air.nodes['A'].status()['stale'] >= 1, 'no false preamble was dropped')
    return air, f'at most {worst} ms'


def retry(program, seed):
    """A third of the packets lost: what the sender calls delivered did arrive, once; most messages arrive."""
    rng = random.Random(seed)
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    air.loss = lambda src, dst, data: rng.random() < 0.33
    done = 0
    tries = 0
    for i in range(8):
        m = air.text('A', 'B', f'lossy {i}')
        expect(air.run(240000, lambda: m()['status'] in (DELIVERED, FAILED)), f'{i}: no final state')
        air.run(3000)
        got = len(air.copies('B', f'lossy {i}'))
        expect(got <= 1, f'{i}: {got} copies')
        if m()['status'] == DELIVERED:
            expect(got == 1, f'{i}: called delivered, but B never got it')
            done += 1
        tries += m()['tries']
    expect(done >= 4, f'only {done} of 8 delivered')
    return air, f'{done}/8 delivered, {tries / 8:.1f} tries'


def silence(program, seed):
    """Nobody answers: three attempts, then "not confirmed"."""
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    air.loss = lambda src, dst, data: True
    n = len(air.nodes['A'].sent)
    m = air.text('A', 'B', 'anybody?')
    expect(air.run(200000, lambda: m()['status'] == FAILED), f"state {m()['status']}")
    expect(len(air.nodes['A'].sent) - n == 3, f"{len(air.nodes['A'].sent) - n} packets sent")
    return air, 'failed after 3 attempts'


def relayed(program, seed):
    """A and C only through R: the first message floods and learns the route, the next one follows it."""
    air = Air(program, 'ARC', ['AR', 'RC'], seed, relays='R')
    air.meet()
    first = air.text('A', 'C', 'first')
    expect(air.run(120000, lambda: first()['status'] == DELIVERED), f'first: {first()}')
    air.run(15000)
    back = air.text('C', 'A', 'back')
    expect(air.run(120000, lambda: back()['status'] == DELIVERED), f'back: {back()}')
    air.run(15000)
    second = air.text('A', 'C', 'second')
    expect(air.run(120000, lambda: second()['status'] == DELIVERED), f'second: {second()}')
    expect(second()['route'] == 1 and second()['hops'] == 1, f'the second message did not take the route: {second()}')
    air.run(20000)
    for name, text in (('C', 'first'), ('A', 'back'), ('C', 'second')):
        expect(len(air.copies(name, text)) == 1, f'{text}: {len(air.copies(name, text))} copies')
    return air, 'route of 1 hop learnt'


def beside(program, seed):
    """A relay hears both: its repeat of the message must not cover the recipient's ACK (their first, flooded message)."""
    good = 0
    for i in range(6):
        air = Air(program, 'ABR', ['AB', 'AR', 'BR'], seed * 10 + i, relays='R')
        air.meet()
        air.meet()  # an advert may meet the relay's repeat of the one before it
        m = air.text('A', 'B', f'beside {i}')
        expect(air.run(120000, lambda: m()['status'] == DELIVERED), f'{i}: {m()}')
        expect(m()['route'] == 2, f'{i}: not a flood')
        good += m()['tries'] == 1
        if i < 5:
            air.close()
    expect(good >= 4, f'only {good} of 6 at the first attempt')
    return air, f'{good}/6 at the first attempt'


def channel(program, seed):
    """A channel message through a repeater: one copy each, the sender hears the repeat."""
    air = Air(program, 'ARC', ['AR', 'RC'], seed, relays='R')
    air.meet()
    m = air.text('A', None, 'to all')
    air.run(60000)
    expect(len(air.copies('C', 'to all')) == 1 and len(air.copies('R', 'to all')) == 1, 'copies differ from one')
    expect(m()['status'] == SENT and m()['heard'] >= 1, f'no repeat heard: {m()}')
    return air, f"heard {m()['heard']}"


def nocrc(program, seed):
    """Packets whose header promises no CRC are not taken."""
    air = Air(program, 'AB', ['AB'], seed)
    air.nocrc = True
    air.nodes['A'].ask('hello')
    air.run(6000)
    s = air.nodes['B'].status()
    expect(s['peers'] == 0 and s['rejected'] >= 1, f'taken: {s}')
    return air, 'dropped'


def group(data):
    """A channel message on the air (header: payload type 5), not an advert or an ACK."""
    return int(data[:2], 16) >> 2 & 15 == 5


def unheard(program, seed):
    """The repeater missed a channel message: it goes out once more. The sender missed the repeat: the same, and
    the others still show one copy. Without a repeater near nothing is repeated."""
    air = Air(program, 'ARC', ['AR', 'RC'], seed, relays='R')
    air.meet()
    a = air.nodes['A']
    ours = lambda n: [x for x in a.sent[n:] if group(x[2])]
    lost = []
    air.loss = lambda src, dst, data: src is a and group(data) and not lost and not lost.append(1)
    n = len(a.sent)
    m = air.text('A', None, 'missed')
    air.run(60000)
    expect(len(ours(n)) == 2 and ours(n)[0][2] == ours(n)[1][2], f'{len(ours(n))} sendings of the same packet')
    expect(m()['heard'] >= 1 and m()['status'] == SENT and len(air.copies('C', 'missed')) == 1, f'after the repeat: {m()}')
    air.loss = lambda src, dst, data: dst is a and group(data)
    n = len(a.sent)
    m = air.text('A', None, 'deaf')
    air.run(90000)
    expect(len(ours(n)) == 2 and m()['status'] == SENT, f'{len(ours(n))} sendings, {m()}')
    expect(len(air.copies('C', 'deaf')) == 1 and len(air.copies('R', 'deaf')) == 1, 'a second copy shown')
    pair = Air(program, 'AB', ['AB'], seed)
    pair.meet()
    n = len(pair.nodes['A'].sent)
    pair.text('A', None, 'alone')
    pair.run(60000)
    sent = len(pair.nodes['A'].sent) - n
    pair.close()
    expect(sent == 1, f'{sent} sendings without a repeater near')
    return air, 'sent twice, shown once'


def resend(program, seed):
    """"Send again": a failed direct message goes out anew and is delivered; a channel message is the same packet."""
    air = Air(program, 'AB', ['AB'], seed)
    air.meet()
    a = air.nodes['A']
    air.loss = lambda src, dst, data: True
    m = air.text('A', 'B', 'again')
    expect(air.run(200000, lambda: m()['status'] == FAILED), 'not failed')
    air.loss = lambda src, dst, data: False
    expect(a.ask(f"resend {m()['id']}") == ['ok 1'], 'refused')
    expect(a.ask(f"resend {m()['id']}") == ['ok 0'], 'accepted twice')
    expect(air.run(60000, lambda: m()['status'] == DELIVERED), f'not delivered: {m()}')
    air.run(5000)
    expect(len(air.copies('B', 'again')) == 1, 'copies differ from one')
    n = len(a.sent)
    m = air.text('A', None, 'all again')
    air.run(20000)
    expect(a.ask(f"resend {m()['id']}") == ['ok 0'], 'channel: accepted too early')
    air.run(15000)
    expect(a.ask(f"resend {m()['id']}") == ['ok 1'], 'channel: refused')
    air.run(20000)
    sent = [x[2] for x in a.sent[n:] if group(x[2])]
    expect(len(sent) == 2 and sent[0] == sent[1] and m()['status'] == SENT, f'channel: {len(sent)} sendings, {m()}')
    expect(len(air.copies('B', 'all again')) == 1, 'channel: copies differ from one')
    return air, 'delivered after "send again"'


def datagram(program, seed):
    """A compressed message of MeshCore Open Advanced: its app sends channel data of type 0x0120 through A, C keeps it as
    the "mcmp3:" text and gives its own app the data as it came. Damaged data leaves no message and no crash."""
    air = Air(program, 'ARC', ['AR', 'RC'], seed, relays='R')
    air.meet()
    a, c = air.nodes['A'], air.nodes['C']
    app = lambda node, data: [x[6:] for x in node.ask('frame ' + data.hex()) if x.startswith('frame ')]
    for n in (a, c):
        expect(any(f.startswith('05') for f in app(n, bytes([1]) + bytes(7) + b'test')), 'no answer to the app')
    send = lambda data: [f for f in app(a, bytes([62, 0, 255]) + (0x0120).to_bytes(2, 'little') + data) if not f.startswith('88')]
    body = bytes([0, 4, 3, 2, 1]) + bytes.fromhex('007d6a9f41a17e7be0')
    good = bytes([3]) + b'Ann' + b' ' + body
    expect(send(good) == ['00'], 'refused')
    text = 'mcmp3:XLZt$A1[?<Nuc]$VVB'
    expect(air.run(60000, lambda: air.copies('C', text)), 'not received')
    air.run(20000)
    m = air.copies('C', text)
    expect(len(m) == 1 and m[0]['name'] == 'Ann', f'{m}')
    got = [f for f in app(c, b'') if f.startswith('1b')]
    if not got:
        got = [f for f in app(c, bytes([10])) if f.startswith('1b')]
    expect(len(got) == 1 and got[0].endswith(good.hex()), f'the app got {got}')
    dice = random.Random(seed)
    for data in [b'', b'\0', b'\x7f' + bytes(9), good[:8], b'\0 ' + body[:5]] + [dice.randbytes(dice.randrange(1, 160)) for _ in range(6)]:
        send(data)
        air.run(9000)
    full = b'\0 \0' + bytes(4) + bytes(range(100, 100 + 156))
    answer = send(full)
    expect(answer == ['00'], f'the longest refused: {answer}')
    air.run(20000)
    expect(any(len(m['text']) > 190 for m in c.messages.values()), 'the longest not kept')
    return air, 'kept as text, passed to the app'


CHECKS = [direct, factors, listen, noise, retry, silence, relayed, beside, channel, unheard, resend, datagram, nocrc]


def one(job):
    check, program, seed = job
    try:
        air, text = check(program, seed)
        air.close()
        return True, text
    except Failure as e:
        return False, str(e)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('program')
    ap.add_argument('--seeds', type=int, default=4)
    ap.add_argument('--only')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    checks = [c for c in CHECKS if not a.only or c.__name__ in a.only.split(',')]
    jobs = [(c, a.program, s) for c in checks for s in range(1, a.seeds + 1)]
    bad = 0
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(one, jobs))
    for c in checks:
        mine = [(j[2], r) for j, r in zip(jobs, results) if j[0] is c]
        failed = [(s, r[1]) for s, r in mine if not r[0]]
        bad += len(failed)
        print('FAIL' if failed else 'ok  ', c.__name__, '-', '; '.join(f'seed {s}: {t}' for s, t in failed) if failed
              else ' | '.join(r[1] for _, r in mine) if a.v else mine[0][1][1])
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()

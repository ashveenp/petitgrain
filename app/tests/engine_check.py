# SPDX-License-Identifier: GPL-3.0-only
"""Checks the engine of app/piece.c (milestone 3) against the sketch (reference/piece.py).
   python3 app/tests/engine_check.py           (from the repository root; builds the C tool itself)
 - grow: for FIRST, edge tunes and many tunes rolled by the sketch, the palette, the held-back steps, the nine phrases and the
   counter-motif (with no dice) must be the same as the sketch's (times to 0.015 s: the two round differently at ties).
 - keys: tunes read from played notes, steps, times and home note, the same.
 - dice: tunes rolled by the C dice must satisfy every rule the sketch's tune() checks, and look like the sketch's (mean length,
   spread, gaps).
Prints FAIL lines for anything that differs, and a summary. Exit code 1 if anything failed. Not part of the firmware."""
import subprocess, sys, os, random, statistics
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'reference'))
import piece as S   # the sketch (importing it runs nothing)

BIN = os.environ.get('ENGINE_CHECK') or '/tmp/engine_check_bin'
subprocess.run(['cc', '-O2', '-ffp-contract=off', '-I', ROOT + '/base/include', '-I', ROOT + '/app', ROOT + '/app/piece.c',
                ROOT + '/app/synth.c', ROOT + '/app/tests/engine_check.c', '-o', BIN, '-lm'], check=True)
fails = 0
def fail(*a):
    global fails
    fails += 1
    print('FAIL', *a)

class Z:                                  # no dice: every draw is 0, as piece_grow(..., 0, ...) does
    def random(self): return 0.0

def run(text):
    return subprocess.run([BIN], input=text, capture_output=True, text=True, check=True).stdout.splitlines()

def parse_phrase(line):
    name, rest = line.split(' ', 1)
    d, t = rest.split('|')
    return name, [int(x) for x in d.split()], [float(x) for x in t.split()]

def close(a, b, tol=0.0151):
    return len(a) == len(b) and all(abs(x - y) <= tol for x, y in zip(a, b))

def counter_score(A, rh, pal, on, p):     # the sketch's own scoring of one line (piece.py counter(), walk())
    cls = lambda d: d % 7
    snd = lambda t: [a for a, x in zip(A, rh) if x <= t][-1]
    sc = 0
    for d, t in zip(p, on): sc += 2 if (snd(t) - d) % 7 in (2, 3, 4, 5) else -1 if (snd(t) - d) % 7 in (1, 6) else 0
    for i, (a, b) in enumerate(zip(p, p[1:])):
        v = snd(on[i + 1]) - snd(on[i]); sc += 2 if v * (b - a) < 0 else -1 if v * (b - a) > 0 else 0; sc -= 2 * (abs(b - a) > 5)
    return sc + 1.5 * len(set(p)) + 1.1 * min(6, max(p) - min(p))

# ------------------------------------------------------------------ grow
cases = [([5, 7, 6, 4, 5], [0, 1.7, 2.5, 3.3, 5.3])]
cases += [([2, 3, 2], [0, 1.0, 2.5]), ([5, 5, 5], [0, 1, 2]), ([3, 6, 4, 2], [0, 0.8, 2.0, 3.5]), ([9, 10, 8, 9, 6, 5, 4, 3], [0, .8, 1.6, 2.8, 4.3, 5.1, 6.0, 8.0]),
          ([-2, -3, -1, 2, 3], [0, 1, 2, 3, 4.5]), ([4, 2, 6, 5, 3, 4], [0, 1.2, 2.0, 3.9, 4.7, 7.0])]
X = random.Random(2026)
for _ in range(160): cases.append(S.tune(X))
n_grow = 0
tied = 0
for mode in range(4):
    for A, rh in cases:
        root = X.randrange(12); n_grow += 1
        text = 'G %d %d %d %s %s\n' % (mode, root, len(A), ' '.join(map(str, A)), ' '.join(map(str, rh)))
        out = run(text)
        S.MD = mode
        pal, held = S.palette(A)
        T, U = S.grow2(A, rh, pal)
        ct = S.counter(A, rh, pal, Z())
        palm = sum(1 << ((root + S.MODES[mode][c - 1 if c else 6]) % 12) for c in pal)
        tag = (mode, root, A, rh)
        want_head = 'pal %s held %s tune %d' % (' '.join(map(str, sorted(pal))), ' '.join(map(str, held)), palm)
        if out[0].strip() != want_head.strip(): fail('palette', tag, out[0], '|', want_head)
        got = {}
        for line in out[1:]:
            nm, d, t = parse_phrase(line); got[nm] = (d, t)
        for k in ('A', 'A2', 'B', 'C', 'D', 'E', 'F', 'H', 'N'):
            d, t = got[k]
            if d != list(U[k][0]) or not close(t, U[k][1]):
                fail('phrase', k, tag, 'firmware', d, t, 'sketch', U[k][0], U[k][1])
        d, t = got['CT']
        gp = [(round(b - a, 4), i) for i, (a, b) in enumerate(zip(rh, rh[1:]))]
        gs = sorted([g for g, _ in gp], reverse=True)
        if len(gs) > 3 and abs(gs[2] - gs[3]) < 1e-3:
            # the third and fourth longest gaps are equal: which one the counter-motif answers is decided by rounding noise (in the sketch
            # too). Accept the firmware's times if they are right for any way of choosing between the equal gaps
            import itertools
            sure = [i for g, i in gp if g > gs[2] + 1e-3]; tie = [i for g, i in gp if abs(g - gs[2]) <= 1e-3]
            alts = []
            for pick in itertools.combinations(tie, 3 - len(sure)):
                on = sorted([rh[i] + .52 * (rh[i + 1] - rh[i]) for i in sure + list(pick)] + [rh[-1] + 1.5, rh[-1] + 3.1])
                alts.append([round(x, 2) for x in on])
            tied += 1
            if not any(close(t, a) for a in alts): fail('counter times (tied gaps)', tag, t, alts)
            continue
        if not close(t, ct[1]): fail('counter times', tag, t, ct[1])
        elif d != list(ct[0]):
            a = counter_score(A, rh, pal, ct[1], d); b = counter_score(A, rh, pal, ct[1], ct[0])
            if abs(a - b) > 1e-9: fail('counter line', tag, 'firmware', d, a, 'sketch', ct[0], b)
print('grow: %d cases (palette, held back, nine phrases, counter-motif; %d counter-motifs with tied gaps checked against every way of choosing between them)' % (n_grow, tied))

# ------------------------------------------------------------------ keys
n_keys = 0
for _ in range(300):
    mode = X.randrange(4); n = X.randint(3, 8); t = 0; played = []
    base = X.randint(52, 70)
    for i in range(n):
        t += X.choice([.3, .5, .7, 1.1, 1.8]) * X.uniform(.8, 1.3)
        played.append((round(t, 2), base + X.choice([-5, -3, -2, 0, 2, 3, 5, 7, 9, 12, -12, 1, 4, 6])))
    ds, rh, root, info = S.listen(played, mode)
    out = run('K %d %d %s\n' % (mode, n, ' '.join('%s %d' % p for p in played)))
    n_keys += 1
    if out[0] != 'root %d' % root: fail('keys root', mode, played, out[0], root); continue
    nm, d, t2 = parse_phrase(out[1])
    if d != ds or not close(t2, rh, 0.021): fail('keys tune', mode, played, 'firmware', d, t2, 'sketch', ds, rh)
print('keys: %d cases (home note, steps, times)' % n_keys)

# ------------------------------------------------------------------ dice
def rules_ok(d, g_rh):
    n = len(d); st = [b - a for a, b in zip(d, d[1:])]; leaps = [i for i, x in enumerate(st) if abs(x) >= 2]
    ok = min(d) >= 2 and max(d) <= 10 and 2 <= max(d) - min(d) <= 6 and d.count(max(d)) == 1 and 1 <= len(leaps) <= 2 and d[-1] in (2, 3, 4, 5, 6) and d[-1] != max(d) and len(set(d)) >= min(4, n - 1) and 3 <= len({x % 7 for x in d}) <= 4
    ok = ok and all(i + 1 >= len(st) or st[i] * st[i + 1] < 0 or abs(st[i + 1]) == 1 for i in leaps) and len({x > 0 for x in st}) == 2 and 4 <= n <= 7
    g = [b - a for a, b in zip(g_rh, g_rh[1:])]
    return ok and max(g) / min(g) >= 1.8 - 1e-3 and g[-1] >= 1.2 - 1e-3 and not any(x % 7 == 1 for x in d)
N = 3000
rows = [l for l in run('D %d 12345\n' % N)]
bad = 0; lens = []; spans = []; lastg = []; ratio = []
for l in rows:
    ok, rest = l.split(' ', 1); d, t = rest.split('|'); d = [int(x) for x in d.split()]; t = [float(x) for x in t.split()]
    if ok != '1' or not rules_ok(d, t): bad += 1; fail('dice rule', l); continue
    g = [b - a for a, b in zip(t, t[1:])]
    lens.append(len(d)); spans.append(max(d) - min(d)); lastg.append(g[-1]); ratio.append(max(g) / min(g))
if len({l for l in rows}) < N * 0.5: fail('dice: too few different tunes', len({l for l in rows}))
Y = random.Random(7); sk = [S.tune(Y) for _ in range(N)]
sl = [len(a) for a, _ in sk]; ss = [max(a) - min(a) for a, _ in sk]; sg = [(b[-1] - b[-2]) for _, b in sk]
def cmp(name, a, b, tol):
    ma, mb = statistics.mean(a), statistics.mean(b)
    print('  %-22s firmware %.2f   sketch %.2f' % (name, ma, mb))
    if abs(ma - mb) > tol: fail('dice distribution', name, ma, mb)
print('dice: %d tunes, %d broke a rule' % (N, bad))
cmp('notes in a tune', lens, sl, 0.15); cmp('range (steps)', spans, ss, 0.15); cmp('last gap (s)', lastg, sg, 0.08)

# ------------------------------------------------------------------ the new dice (six shapes): its own rules and spread
def new_rules_ok(d, g_rh, shape):
    n = len(d); st = [b - a for a, b in zip(d, d[1:])]; big = [i for i, x in enumerate(st) if abs(x) >= 3]
    nl = sum(1 for x in st if abs(x) >= 2); ch = sum(1 for a, b in zip(st, st[1:]) if (a > 0) != (b > 0))
    ok = 4 <= n <= 7 and min(d) >= 2 and max(d) <= 10 and not any(x % 7 == 1 for x in d) and d.count(max(d)) == 1
    ok = ok and 3 <= max(d) - min(d) <= 7 and d[-1] in (2, 3, 4, 5, 6) and d[-1] != max(d) and len(set(d)) >= min(4, n - 1)
    ok = ok and 3 <= len({x % 7 for x in d}) <= 4 and all(1 <= abs(x) <= 5 for x in st) and nl <= (3 if shape == 4 else 2)
    ok = ok and all(i + 1 >= len(st) or st[i] * st[i + 1] < 0 or abs(st[i + 1]) == 1 for i in big)
    if shape == 4: ok = ok and 3 <= ch <= 4
    if shape == 1: ok = ok and d[-1] <= 4
    g = [b - a for a, b in zip(g_rh, g_rh[1:])]
    return ok and max(g) / min(g) >= 1.8 - 1e-3 and g[-1] >= 1.2 - 1e-3 and all(any(abs(x - v) < 0.015 for v in (.6, .8, 1.0, 1.2, 1.5, 1.9, 2.4)) for x in g)
M = 5000
rowsN = list(run('N %d 4242\n' % M)); badN = 0; shapes = [0] * 6; first = {}; wide = 0; pats = {}
for l in rowsN:
    sh, ok, rest = l.split(' ', 2); d, t = rest.split('|'); d = [int(x) for x in d.split()]; t = [float(x) for x in t.split()]; sh = int(sh)
    if ok != '1' or sh < 0 or not new_rules_ok(d, t, sh): badN += 1; fail('new dice rule', l); continue
    shapes[sh] += 1; first[d[0]] = first.get(d[0], 0) + 1; wide += max(d) - min(d) >= 5
    gp = tuple(round(b - a, 2) for a, b in zip(t, t[1:])); pats[gp] = pats.get(gp, 0) + 1
print('new dice: %d tunes, %d broke a rule; shapes %s' % (M, badN, [round(100 * x / M) for x in shapes]))
if max(first.values()) > 0.25 * M: fail('new dice: one first note above 25%', first)
if wide < 0.40 * M: fail('new dice: fewer than 40% span 5 steps or more', wide / M)
if max(shapes) > 0.27 * M or min(shapes) < 0.08 * M: fail('new dice: shape spread', shapes)
if max(pats.values()) > 0.01 * M: fail('new dice: a gap pattern above 1%', max(pats.values()) / M)
print('  first note at most %.0f%%, span 5+ steps %.0f%%, commonest gap pattern %.1f%%' % (100 * max(first.values()) / M, 100 * wide / M, 100 * max(pats.values()) / M))
print('FAILED' if fails else 'ALL GOOD', fails, 'differences')
sys.exit(1 if fails else 0)

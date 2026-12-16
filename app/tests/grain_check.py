#!/usr/bin/env python3
"""Does each grain gesture sound as loud as in the sketch? Not part of the firmware. Run from the repository root (needs numpy and a C compiler):
    source ~/.petitgrain_env; python3 app/tests/grain_check.py [seeds]
For each gesture (gather, shatter, bounce, flutter, smear, rustle) and the comet tail, at the pitch E4, it makes `seeds` gestures with the sketch's own
Python (reference/piece.py) and plays them through the sketch's own synth (reference/synth.c, one recording for every pitch), and makes as many with
app/piece.c and plays them through app/synth.c (seven recordings, other pitches by speed). It prints the loudness (rms over the gesture and what follows)
and the peak of both. Expected: grain counts equal (the comet tail's count is random: within 10 %), loudness within about 1 dB, peak within about 1.5 dB."""
import math, os, random, subprocess, sys, tempfile
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
T = tempfile.mkdtemp()
seeds = int(sys.argv[1]) if len(sys.argv) > 1 else 12
subprocess.run(['cc', '-O2', '-w', '-ffast-math', ROOT + '/reference/synth.c', '-o', T + '/sketch', '-lm'], check=True)
subprocess.run(['cc', '-O2', '-ffp-contract=off', '-I', ROOT + '/base/include', '-I', ROOT + '/app', ROOT + '/app/piece.c', ROOT + '/app/synth.c',
                ROOT + '/app/tests/grain_gest.c', '-o', T + '/ours', '-lm'], check=True)
src = open(ROOT + '/reference/piece.py').read()
GEST_SRC = src[src.index('def gr(t,p,off'):src.index('GEST=[')] + "\nGEST=[gather,shatter,bounce,flutter,smear,rustle]\n"
NAMES = ['gather', 'shatter', 'bounce', 'flutter', 'smear', 'rustle', 'comet tail']

def sketch(kind, pitch, secs):
    out = []
    for s in range(1, seeds + 1):
        R = random.Random(s * 977); U = R.uniform; G = []
        env = dict(R=R, U=U, G=G, math=math, P=lambda d: pitch)
        exec(GEST_SRC, env)
        if kind < 6: env['GEST'][kind](3.0, pitch, 1.0, .5, .3)
        else: env['comet'](3.0, [pitch], 1.0, .5, secs)
        open(T + '/n.txt', 'w').write('0 40 0 0 0 0 .5 0\n')
        open(T + '/g.txt', 'w').write('\n'.join('%.4f %.4f %.4f %.5f %.4f %.3f %.3f %.3f %d' % g for g in sorted(env['G'])))
        subprocess.run([T + '/sketch', T + '/n.txt', T + '/o.f32', str(3 + secs), '2', '.03', '.03', '-1', T + '/g.txt', '0', '1', '1', '4', '4095'], check=True)
        x = np.fromfile(T + '/o.f32', dtype=np.float32).reshape(-1, 2)
        out.append((len(env['G']), 10 * math.log10(np.mean(0.5 * (x[:, 0] ** 2 + x[:, 1] ** 2)) + 1e-30), 20 * math.log10(abs(x).max() + 1e-30)))
    return np.array(out)

def ours(kind, pitch, secs):
    r = subprocess.run([T + '/ours', str(kind), str(pitch), str(seeds), str(secs)], capture_output=True, text=True, check=True)
    return np.array([[float(v) for v in l.split()[:3]] for l in r.stdout.splitlines()])

print('%-11s %-22s %-22s' % ('', 'sketch: grains rms peak', 'ours: grains rms peak'))
bad = 0
for kind in range(7):
    secs = 12 if kind == 6 else 6
    a, b = sketch(kind, 64, secs), ours(kind, 64, secs)
    d_rms, d_pk = b[:, 1].mean() - a[:, 1].mean(), b[:, 2].mean() - a[:, 2].mean()
    flag = '' if abs(d_rms) < 1.5 and abs(d_pk) < 2.5 and abs(a[:, 0].mean() - b[:, 0].mean()) < 0.1 * a[:, 0].mean() else '  <-- FAIL'
    bad += bool(flag)
    print('%-11s %5.1f %7.1f dB %6.1f dB   %5.1f %7.1f dB %6.1f dB%s' % (NAMES[kind], a[:, 0].mean(), a[:, 1].mean(), a[:, 2].mean(), b[:, 0].mean(), b[:, 1].mean(), b[:, 2].mean(), flag))
sys.exit(1 if bad else 0)

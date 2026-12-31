# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# How right are the answers? accuracy.py QUESTIONS CLIB FPAMODE FAST > accuracy.txt
#   QUESTIONS: acc's file from Linux (what was asked, and glibc's answers); the others: from RISC OS.
# Errors are in units of the last place (ulp) of the exact answer, worked out by mpmath to 200 bits or more.
import struct, sys, math, multiprocessing
import mpmath as mp
N = 3000; EDGES = 37
ONE = 'exp exp2 expm1 log log2 log10 log1p sin cos tan asin acos atan sinh cosh tanh asinh acosh atanh sqrt cbrt erf erfc tgamma lgamma ceil floor trunc round rint'.split()
TWO = 'pow atan2 hypot fmod remainder fdim'.split(); SUMS = ['+', '-', '*', '/']
SAME = 'ceil floor trunc round rint fmod remainder fdim sqrt'.split() + SUMS    # these have one right answer: it's glibc's
NAMES = ['zero', 'smallest subnormal', 'largest subnormal', 'smallest normal', 'just under 1', '1', 'just over 1', '0.5', '1.5', '2', '2.5', '3',
         '2^52+1', '2^53', '710', '1e300', 'the largest', 'infinity', 'NaN']

def f64(h, l): return struct.unpack('<d', struct.pack('<II', l, h))[0]
def layout():               # (as acc.c writes them)
    for f in ONE + TWO + SUMS:
        for bits in (64, 32):
            yield f, bits, 1 if f in ONE else 2, 2 * N, EDGES if f in ONE else EDGES * EDGES
def read(path, asked):
    d = open(path, 'rb').read(); p = 0; out = {}
    for f, bits, args, n, e in layout():
        k = (args if asked else 0) + 1; L = []
        for i in range(n + e):
            r = []
            for j in range(k):
                if bits == 64: r.append(f64(*struct.unpack_from('<II', d, p))); p += 8
                else: r.append(struct.unpack_from('<f', d, p)[0]); p += 4
            L.append(r)
        out[f, bits] = L
    assert p == len(d), (path, p, len(d))
    return out

def exact(f, a):
    x = mp.mpf(a[0]); y = mp.mpf(a[1]) if len(a) > 1 else None
    if f == 'log1p' and abs(x) < 2 ** -200: return x
    if f == 'expm1' and abs(x) < 2 ** -200: return x
    if f in ('sin', 'tan', 'asin', 'atan', 'sinh', 'tanh', 'asinh', 'atanh') and abs(x) < 2 ** -200: return x
    if f == 'acosh':
        with mp.extraprec(300): return +mp.acosh(x)
    if f in ('atanh', 'asinh', 'sinh', 'tanh', 'log', 'log2', 'log10', 'acos', 'asin'):
        with mp.extraprec(300): return +{'atanh': mp.atanh, 'asinh': mp.asinh, 'sinh': mp.sinh, 'tanh': mp.tanh, 'log': mp.log, 'log2': lambda v: mp.log(v, 2), 'log10': mp.log10, 'acos': mp.acos, 'asin': mp.asin}[f](x)
    if f in ('sin', 'cos', 'tan'):
        with mp.extraprec(1300): return +getattr(mp, f)(x)
    if f == 'hypot':
        with mp.extraprec(4400): return +mp.sqrt(x * x + y * y)
    if f == 'erf' and abs(x) > 40: return mp.sign(x) * (1 - mp.mpf(2) ** -190)
    if f == 'erfc' and abs(x) > 40: return mp.mpf(0) if x > 0 else mp.mpf(2)
    if f == 'lgamma':
        if x > 2 ** 60: return x * (mp.log(x) - 1) - mp.log(x) / 2 + mp.log(2 * mp.pi) / 2
        if x <= 0 and x == mp.floor(x): return mp.inf
        if x < 0:
            with mp.extraprec(1300): return +(mp.log(mp.pi / abs(mp.sin(mp.pi * x))) - mp.loggamma(1 - x).real)
        with mp.extraprec(300): return +mp.loggamma(x).real
    if f == 'tgamma':
        if x <= 0 and x == mp.floor(x): return mp.nan
        with mp.extraprec(300): return +mp.gamma(x)
    return {'exp': mp.exp, 'exp2': lambda v: mp.power(2, v), 'expm1': mp.expm1, 'log1p': mp.log1p, 'atan': mp.atan, 'cosh': mp.cosh, 'cbrt': lambda v: mp.sign(v) * mp.cbrt(abs(v)),
            'erf': mp.erf, 'erfc': mp.erfc, 'pow': lambda v: mp.power(v, y), 'atan2': lambda v: mp.atan2(v, y)}[f](x)

def step(t, bits):              # one unit in the last place at t
    p, lo = (53, -1074) if bits == 64 else (24, -149)
    if t == 0: return mp.ldexp(1, lo)
    return mp.ldexp(1, max(int(mp.floor(mp.log(abs(t), 2))) - p + 1, lo))
BIG = {64: mp.mpf(2) ** 1024 - mp.mpf(2) ** 970, 32: mp.mpf(2) ** 128 - mp.mpf(2) ** 103}    # from here on it rounds to infinity

def same(a, b): return a != a and b != b or a == b and math.copysign(1, a) == math.copysign(1, b)

def work(job):
    f, bits, asked, answers = job; mp.mp.prec = 200
    res = []
    truth = []
    for q in asked[:2 * N]:
        if f in SAME: truth.append(None); continue
        t = exact(f, q[:-1]); truth.append(t)
    for name, L in answers:
        worst = [0, 0]; at = [None, None]; range_ = 0; wrong = 0; rex = None
        for i in range(2 * N):
            q, r = asked[i], L[i][0]; band = i // N; t = truth[i]
            if t is None:
                if not same(r, q[-1]): wrong += 1; rex = rex or (q, r)
                continue
            if mp.isnan(t) or mp.isinf(t):          # a pole
                if not same(r, q[-1]): range_ += 1; rex = rex or (q, r)
                continue
            if abs(t) >= BIG[bits]:
                if not (math.isinf(r) and (r > 0) == (t > 0)): range_ += 1; rex = rex or (q, r)
                continue
            if r != r or math.isinf(r) or abs(r) > 1.7976931348623155e308 > abs(t): range_ += 1; rex = rex or (q, r); continue
            u = float(abs(mp.mpf(r) - t) / step(t, bits))
            if u > worst[band]: worst[band] = u; at[band] = q[:-1]
        ed = [(q[:-1], r[0], q[-1]) for q, r in zip(asked[2 * N:], L[2 * N:]) if not edge_ok(f, q, r[0], bits)]
        res.append((name, worst, at, range_, wrong, rex, len(asked) - 2 * N, ed))
    return f, bits, res

def edge_ok(f, q, r, bits):     # at the edges glibc has C99's answer; where that's an ordinary number, a few ulp are allowed
    g = q[-1]
    if same(r, g): return True
    if f in SAME or r != r or g != g or math.isinf(r) or math.isinf(g) or r == 0 or g == 0: return False
    return abs(mp.mpf(r) - mp.mpf(g)) <= 8 * step(mp.mpf(g), bits)

if __name__ == '__main__':
    Q = read(sys.argv[1], 1); R = [(n, read(p, 0)) for n, p in zip(('CLib', '-DMWC_FPA', 'Fast'), sys.argv[2:])]
    jobs = [(f, b, Q[f, b], [(n, r[f, b]) for n, r in R]) for f, b, *_ in layout()]
    with multiprocessing.Pool() as pool: out = pool.map(work, jobs, 1)
    print('Largest error in ulp, 3,000 ordinary questions and 3,000 over the whole range. "refused": no answer, or a wrong infinity or huge number')
    for f, b, res in out:
        for name, worst, at, rg, wrong, rex, ne, ed in res:
            print('%-10s %s %-9s ordinary %-9.3g whole %-9.3g refused %-4d not exact %-4d edges %d of %d%s' % (f, 'double' if b == 64 else 'float ', name, worst[0], worst[1], rg, wrong, ne - len(ed), ne, '  e.g. %s gave %r, not %r' % (tuple(ed[0][0]), ed[0][1], ed[0][2]) if ed else ''))
    L = dict(R); Z = [(f, b, i) for f, b, a, n, e in layout() for i in range(n + e)]; k = 0
    for f, b in sorted(set((f, b) for f, b, i in Z)):
        d = [q for q, x, y in zip(Q[f, b], L['CLib'][f, b], L['-DMWC_FPA'][f, b]) if not same(x[0], y[0])]; k += len(d)
        if d: print('-DMWC_FPA differs from CLib: %s %s, %d answers, first operand up to %g' % (f, 'double' if b == 64 else 'float', len(d), max(abs(q[0]) for q in d)))
    print('-DMWC_FPA and CLib: %d answers, %d the same' % (len(Z), len(Z) - k))
    for name, r in R:
        w = [x for f, b, res in out for x in res if x[0] == name]; print('%s: edges right %d of %d' % (name, sum(x[6] - len(x[7]) for x in w), sum(x[6] for x in w)))
    F = [(float(abs(mp.mpf(r[0]) - exact('lgamma', q[:-1])) / step(exact('lgamma', q[:-1]), 64)), q[0]) for q, r in zip(Q['lgamma', 64][:N], L['Fast']['lgamma', 64]) if q[0] > 0]
    print('lgamma, Fast, double, positive only: ordinary %.3g at %r' % max(F))

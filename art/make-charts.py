#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence.
"""The six benchmark charts: writes docs/images/chart-NAME.svg and -dark.svg.
The times are from results/bench-31dec-pi4 and bench-31dec-armx6, and examples 1 and 4 from the guide folder in each.
The complex ones are from cxcoresA, cxcoresP and cxcoresF there."""
import math
import os
from xml.sax.saxutils import escape
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'images')
B = ['CLib (FPA)', '-DMWC_FPA', 'Fast']
W = [('Square roots', 'example 1', None), ('Area of exp(-x²)', 'example 4', '4 cores'),
     ('Mandelbrot', '640 by 480', '3 workers'), ('GenANN', '12 networks', '3 workers'),
     ('smallpt', '4 samples a pixel', '4 cores')]
C = ['a * b', 'a + b', 'a / b', 'sqrt', 'exp', 'log', 'sin', 'atan2', 'pow', 'erf', 'strtod', 'sprintf %g']
# seconds: CLib, -DMWC_FPA, fast, then the last two on more cores
P = {'pi4': [(2.81, .11, .1), (23.98, 5.17, .29, 1.27, .07), (11.91, .88, .8, .3, .27), (9.42, .39, .39, .13, .12), (155.16, 9.0, 4.25, 2.34, 1.1)],
     'armx6': [(5.25, .39, .37), (40.59, 16.83, .86, 4.2, .21), (26.06, 2.65, 2.06, .86, .67), (18.0, 1.37, 1.04, .46, .34), (272.09, 29.74, 13.5, 7.8, 3.38)]}
# ns a call
N = {'pi4': [(286.1, 8.0, 7.7), (295.6, 7.7, 7.7), (371.9, 8.9, 8.9), (839.2, 16.7, 16.7), (5340.5, 1182.5, 26.2), (6103.5, 1754.7, 29.8), (6256.1, 1068.1, 47.7), (8544.9, 2059.9, 93.0), (13427.7, 2975.4, 73.9), (22583.0, 3967.3, 34.6), (3509.5, 1106.2, 381.5), (3814.7, 782.0, 2365.1)],
     'armx6': [(515.0, 32.1, 27.4), (534.0, 29.8, 27.4), (743.9, 54.8, 36.9), (1258.8, 42.9, 69.1), (8544.9, 3967.2, 119.2), (9765.6, 5798.3, 133.5), (9460.4, 3662.1, 209.8), (14038.1, 6561.2, 276.5), (21362.3, 9765.6, 314.7), (48828.1, 12512.2, 123.9), (4882.8, 3356.9, 1258.8), (5493.2, 2441.4, 7019.0)]}
# ns a complex sum or call: CLib, -DMWC_FPA, fast, then the last two on four cores
X = ['Multiply', 'Divide', 'csqrt', 'clog', 'cexp', 'casin']
Z = {'pi4': [(1630, 530, 41.5, 130, 10.5), (2060, 1285, 78, 325, 19), (2650, 1350, 237.5, 350, 62.5), (9200, 2000, 155, 500, 42.5), (18350, 2550, 205, 650, 50), (14700, 1575, 397.5, 400, 102.5)],
     'armx6': [(3250, 1765, 142.5, 440, 33), (4580, 4485, 326.5, 1125, 80), (5100, 4450, 745, 1100, 182.5), (14800, 6825, 560, 1700, 140), (27200, 8700, 697.5, 2175, 170), (22250, 5725, 1307.5, 1450, 335)]}
TITLE = {'complex-pi4': 'On a Pi 4, complex numbers with -DMWC_FPA on four cores are 6 to 37 times quicker than CLib',
         'complex-armx6': 'On an ARMX6, complex numbers with -DMWC_FPA on four cores are 4 to 15 times quicker than CLib',
         'programs-pi4': 'On a Pi 4 the fast build runs 15 to 83 times quicker than CLib on one core',
         'programs-armx6': 'On an ARMX6 the fast build runs 13 to 47 times quicker than CLib on one core',
         'calls-pi4': 'On a Pi 4 the fast build runs sin 131 times quicker than CLib',
         'calls-armx6': 'On an ARMX6 the fast build runs sin 45 times quicker than CLib'}
THEME = {'': dict(bg='#ffffff', ink='#0e1b2e', soft='#4b5a6b', clib='#8a95a1', way='#9cc0ea', fast='#2f6fbf'),
         '-dark': dict(bg='#0d1826', ink='#eef4fa', soft='#b4c2d0', clib='#7f8b98', way='#33598a', fast='#6aa9f4')}


def times(v):
    return '%.1f' % v if v < 10 else '%d' % (v + .5)


def chart(name, kind, rows):
    """rows: (label, note, CLib, -DMWC_FPA, fast). Time is along the bottom, each gridline ten times the last"""
    unit, first, last, show = KINDS[kind]
    unit %= CLOCK[name.split('-')[1]]
    x0, x1 = 215, 550

    def at(v):
        return x0 + (math.log10(v) - first) / (last - first) * (x1 - x0)
    bottom = 122 + 34 * len(rows)
    H = bottom + 22
    for th, t in THEME.items():
        o = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 %d" width="960" height="%d" role="img" font-size="13" font-family="Helvetica Neue, Segoe UI, Arial, sans-serif">' % (H, H),
             '<!-- Copyright (c) 2026 Andrew Youll. MIT licence. Made by art/make-charts.py -->',
             '<title>%s</title><rect width="960" height="%d" fill="%s"/>' % (TITLE[name], H, t['bg'])]

        def text(x, y, s, col, more=''):
            o.append('<text x="%.1f" y="%.1f" fill="%s" %s>%s</text>' % (x, y, t[col], more, escape(s)))

        def dot(x, y, col, r=6):
            o.append('<circle cx="%.1f" cy="%.1f" r="%s" fill="%s" stroke="%s"/>' % (x, y, r, t[col], t['bg']))
        text(20, 28, TITLE[name], 'ink', 'font-size="17" font-weight="600"')
        text(20, 50, unit, 'soft')
        for x, b, col in zip(COLS, B, ('clib', 'way', 'fast')):
            dot(x + 6, 84, col)
            text(x + 18, 88, b, 'ink', 'font-weight="600"')
        for e in range(first, last + 1):
            o.append('<line x1="%.1f" x2="%.1f" y1="100" y2="%d" stroke="%s" opacity=".3"/>' % (at(10 ** e), at(10 ** e), bottom - 14, t['soft']))
            text(at(10 ** e), bottom + 4, '{:,} {}'.format(10 ** e if e >= 0 else round(10 ** e, -e), 'ns' if kind == 'cx' else kind), 'soft', 'text-anchor="middle" font-size="12"')
        for n, (label, note, *v) in enumerate(rows):
            y = 122 + 34 * n
            text(20, y + 4, label, 'ink', 'font-weight="600"')
            if note:
                text(200, y + 4, note, 'soft', 'font-size="12" text-anchor="end"')
            x = [at(q) for q in v]
            o.append('<line x1="%.1f" x2="%.1f" y1="%d" y2="%d" stroke="%s" stroke-width="2" opacity=".5"/>' % (min(x), max(x), y, y, t['soft']))
            dot(x[0], y, 'clib', 9 if abs(x[0] - x[1]) < 5 else 6)
            dot(x[1], y, 'way', 9 if abs(x[1] - x[2]) < 5 else 6)       # so that one doesn't hide the other
            dot(x[2], y, 'fast')
            text(COLS[0], y + 4, show(v[0]), 'ink')
            for c in (1, 2):
                text(COLS[c], y + 4, '%s× (%s)' % (times(v[0] / v[c]), show(v[c])), 'ink')
        open(os.path.join(OUT, 'chart-%s%s.svg' % (name, th)), 'w', encoding='utf-8').write('\n'.join(o) + '\n</svg>\n')


COLS = [610, 710, 840]
MORE = 'Further left is quicker. Each gridline is ten times the last.'
CLOCK = {'pi4': 'Pi 4 at 1800 MHz', 'armx6': 'ARMX6 at 852 MHz'}       # what each ran at
KINDS = {'cx': ('Time for one, %s. On 4 cores, the whole time divided by how many. CLib can only use one core. Further left is quicker.', 1, 5, lambda v: '{:,} ns'.format(int(v + .5))),
         'ns': ('Time for one call, %s. ' + MORE, 0, 5, lambda v: '{:,} ns'.format(int(v + .5))),
         's': ('Time for a whole program, %s. CLib can only use one core. ' + MORE, -2, 3, lambda v: '%.2f s' % v)}


def program_rows(m):
    r = []
    for (label, note, more), v in zip(W, P[m]):
        r.append((label, 'one core', *v[:3]))
        if more:
            r.append(('', more, v[0], *v[3:]))
    return r


if __name__ == '__main__':
    for m in P:
        chart('programs-' + m, 's', program_rows(m))
        chart('complex-' + m, 'cx', [r for l, v in zip(X, Z[m]) for r in ((l, 'one core', *v[:3]), ('', '4 cores', v[0], *v[3:]))])
        chart('calls-' + m, 'ns', [(l, '', *v) for l, v in zip(C, N[m])])

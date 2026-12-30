#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence.
"""Give MWCCLib its next version number: run this once for each new build of the library.

0.07 -> 0.08 ... 0.99 -> 1.00 -> 1.01. It changes MWCCLib/ReadMe, README.md and docs/DEVELOPER-GUIDE.md.
python3 newversion.py          the next number, with today's date
python3 newversion.py show     print the number and change nothing"""
import datetime, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
# where the number is; the date too, where a file has one
PLACES = [('MWCCLib/ReadMe', r'\AMWCCLib (?P<v>\d+\.\d\d) \((?P<d>[^)]*)\)'),
          ('README.md', r'\*\*Version:\*\* (?P<v>\d+\.\d\d) \((?P<d>[^)]*)\)'),
          ('docs/DEVELOPER-GUIDE.md', r'This guide is for version (?P<v>\d+\.\d\d)\.')]


def following(v):
    n = int(v.replace('.', '')) + 1
    return '%d.%02d' % (n // 100, n % 100)


def current():
    """the version, and each place's (path, text, match); stops if they don't agree"""
    found = []
    for name, pattern in PLACES:
        p = ROOT / name
        t = p.read_bytes().decode('utf-8')
        m = re.search(pattern, t)
        if not m:
            sys.exit('No version found in ' + name)
        found.append((p, t, m))
    if len({m['v'] for _, _, m in found}) != 1:
        sys.exit('The versions differ: ' + ', '.join('%s %s' % (p.name, m['v']) for p, _, m in found))
    return found[0][2]['v'], found


def main():
    if sys.argv[1:] not in ([], ['show']):
        sys.exit(__doc__)
    v, found = current()
    if not sys.argv[1:]:
        v = following(v)
        d = datetime.date.today()
        for p, t, m in found:
            s = m[0].replace(m['v'], v)
            if 'd' in m.groupdict():
                s = s.replace(m['d'], '%d %s' % (d.day, d.strftime('%B %Y')))
            new = p.with_name(p.name + '.new')
            new.write_bytes((t[:m.start()] + s + t[m.end():]).encode('utf-8'))
            new.replace(p)
    print(v)


if __name__ == '__main__':
    main()

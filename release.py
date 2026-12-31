#!/usr/bin/env python3
# Copyright (c) 2026 Andrew Youll. MIT licence.
"""Makes the release zip, with RISC OS file types: python3 release.py OUTDIR
Writes MWCCLib-VERSION.zip and SHA256SUMS. The zip has no folder of its own: unpack it into a new one."""
import hashlib, os, struct, subprocess, sys, zipfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'make'))
from newversion import ROOT, current

STAMP = (2026, 12, 31, 12, 0, 0)            # the same for every file, so that the same files make the same zip
LEAVE = ('art/', '.git', 'release.py', 'AGENTS.md')
# RISC OS's file types, for the names that don't say
TYPES = {'.png': 'b60', '.svg': 'aad', '.md': 'fff', '.py': 'fff', '.c': 'fff', '.h': 'fff', '.s': 'fff'}


def riscos_time():
    import calendar
    return (calendar.timegm(STAMP + (0, 0, 0)) + 2208988800) * 100      # centiseconds from 1900


def main(out):
    v = current()[0]
    files = subprocess.run(['git', 'ls-files', '-z'], cwd=ROOT, capture_output=True, check=True).stdout.decode().split('\0')[:-1]
    if subprocess.run(['git', 'status', '--porcelain'], cwd=ROOT, capture_output=True, check=True).stdout:
        sys.exit('Commit first: the zip is made from what is committed')
    os.makedirs(out, exist_ok=True)
    name = os.path.join(out, 'MWCCLib-%s.zip' % v)
    cs = riscos_time()
    with zipfile.ZipFile(name, 'w') as z:
        for f in sorted(files):
            if f.startswith(LEAVE):
                continue
            path, comma, ty = f.rpartition(',')
            if not comma:
                path, ty = f, TYPES.get(os.path.splitext(f)[1], 'fff')
            i = zipfile.ZipInfo(path, STAMP)
            i.compress_type = zipfile.ZIP_DEFLATED
            i.external_attr = 0o644 << 16
            i.extra = struct.pack('<HH4sIII4x', 0x4341, 20, b'ARC0', 0xFFF00000 | int(ty, 16) << 8 | cs >> 32, cs & 0xFFFFFFFF, 3)
            z.writestr(i, (ROOT / f).read_bytes())
    h = hashlib.sha256(open(name, 'rb').read()).hexdigest()
    open(os.path.join(out, 'SHA256SUMS'), 'w').write('%s  %s\n' % (h, os.path.basename(name)))
    print(name, os.path.getsize(name), h)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])

#!/usr/bin/env python3
"""MWCCLib's diagrams: writes docs/images/NAME.svg and NAME-dark.svg, in the
style of MWC's and run26's. Change the text here and run it. Needs Pillow and the
DejaVu fonts. Copyright (c) 2026 Andrew Youll. MIT licence.

Colours: grey is the program, blue is MWCCLib, teal is VFP, orange is FPA, dark is
RISC OS and CLib."""
import os
from xml.sax.saxutils import escape
from PIL import ImageFont

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'images')
# Widths are measured in DejaVu, wider than the fonts readers will have.
F = "/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf"
_f = {}
def width(s, size, bold):
    k = (size, bold)
    if k not in _f:
        _f[k] = ImageFont.truetype(F % ("-Bold" if bold else ""), size)
    return _f[k].getlength(s) * 0.93
def wrap(s, size, bold, w):
    out, cur = [], ""
    for word in s.split():
        t = (cur + " " + word).strip()
        if cur and width(t, size, bold) > w:
            out.append(cur); cur = word
        else:
            cur = t
    return out + [cur] if cur else out

THEMES = {
    "": dict(bg="#ffffff", ink="#0e1b2e", soft="#4b5a6b", line="#51606f",
             teal="#d5f1ef", blue="#dfe6fb", orange="#ffecc9", off="#edf0f4",
             tealL="#0f8f8c", blueL="#1b3fb5", orangeL="#c77700", offL="#98a4b1",
             road="#39424f", roadink="#ffffff"),
    "-dark": dict(bg="#0d1826", ink="#eef4fa", soft="#b4c2d0", line="#9fb0c1",
             teal="#123b42", blue="#1b2c5c", orange="#4a3411", off="#1d2836",
             tealL="#39c6c0", blueL="#86a4ff", orangeL="#ffb547", offL="#5d6c7c",
             road="#2f3b4b", roadink="#ffffff"),
}

class D:
    def __init__(s, w, h, title, desc, t):
        s.w, s.h, s.t = w, h, t
        s.o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img" aria-labelledby="t d" font-family="Helvetica Neue, Segoe UI, Arial, sans-serif">',
               f'<title id="t">{escape(title)}</title><desc id="d">{escape(desc)}</desc>',
               f'<defs><marker id="a" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="4.6" markerHeight="4.6" orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="{t["line"]}"/></marker></defs>',
               '<!-- Copyright (c) 2026 Andrew Youll. MIT licence. Made by art/make-diagrams.py -->',
               f'<rect width="{w}" height="{h}" fill="{t["bg"]}"/>']
        s.text(28, 42, title, 26, True)
    def text(s, x, y, v, size=15, bold=False, fill="ink", anchor="start"):
        s.o.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{s.t[fill]}" text-anchor="{anchor}"' + (' font-weight="700"' if bold else '') + f'>{escape(v)}</text>')
    def para(s, x, y, w, v, size=15, bold=False, fill="ink", anchor="start"):
        for l in wrap(v, size, bold, w):
            s.text(x, y, l, size, bold, fill, anchor); y += round(size * 1.36)
        return y
    def box(s, x, y, w, h, col, head, lines=(), size=14, hs=17, dash=False):
        """lines: each a paragraph; one starting '- ' gets a bullet"""
        ink = "roadink" if col == "road" else "ink"
        st = s.t.get(col + "L", s.t["road"])
        s.o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{s.t[col]}" stroke="{st}" stroke-width="2"' + (' stroke-dasharray="7 5"' if dash else '') + '/>')
        yy = y + 14 + hs - 3
        if head: yy = s.para(x + 14, yy, w - 28, head, hs, True, ink)
        for l in lines:
            if l.startswith("- "):
                s.o.append(f'<circle cx="{x+18}" cy="{yy-5}" r="2.6" fill="{s.t[ink]}"/>')
                yy = s.para(x + 28, yy, w - 42, l[2:], size, False, ink) + 3
            else:
                yy = s.para(x + 14, yy, w - 28, l, size, False, ink) + 4
        if yy - size > y + h - 8: print("OVERFLOW", s.o[1][:60], head, yy - size - y - h)
    def arrow(s, pts, label=None, lx=0, ly=0, both=False, anchor="middle", dash=False, lw=150):
        p = "M" + "L".join(f"{a} {b}" for a, b in pts)
        s.o.append(f'<path d="{p}" fill="none" stroke="{s.t["line"]}" stroke-width="2.5" marker-end="url(#a)"' + (' marker-start="url(#a)"' if both else '') + (' stroke-dasharray="6 5"' if dash else '') + '/>')
        if label: s.para(lx, ly, lw, label, 13, False, "soft", anchor)
    def diamond(s, cx, cy, w, h, lines, col="orange", size=15):
        """A question, as in MWC's diagrams."""
        s.o.append(f'<path d="M{cx} {cy-h/2}L{cx+w/2} {cy}L{cx} {cy+h/2}L{cx-w/2} {cy}z" fill="{s.t[col]}" stroke="{s.t[col+"L"]}" stroke-width="2" stroke-linejoin="round"/>')
        y = cy - (len(lines) - 1) * 10 + 5
        for i, l in enumerate(lines):
            s.text(cx, y, l, size if i == 0 else 13, i == 0, "ink", "middle"); y += 20
    def tag(s, x, y, v, anchor="middle"):
        s.text(x, y, v, 14, True, "blueL", anchor)
    def cell(s, x, y, w, h, col, head, line=None, size=15):
        s.o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{s.t[col]}" stroke="{s.t[col+"L"]}" stroke-width="2"/>')
        s.text(x + w / 2, y + h / 2 + (5 if not line else -3), head, size, True, "ink", "middle")
        if line: s.text(x + w / 2, y + h / 2 + 16, line, 13, False, "ink", "middle")
    def pill(s, cx, y, v, w=92, col="teal"):
        s.o.append(f'<rect x="{cx-w/2:g}" y="{y}" width="{w}" height="26" rx="13" fill="{s.t[col]}" stroke="{s.t[col+"L"]}" stroke-width="2"/>')
        s.text(cx, y + 18, v, 14, True, "ink", "middle")
    def code(s, x, y, parts, size=14):
        """parts: (text, changed?) one after the other, in a fixed-width font"""
        s.o.append(f'<text x="{x}" y="{y}" font-size="{size}" font-family="Menlo, Consolas, DejaVu Sans Mono, monospace" xml:space="preserve" fill="{s.t["ink"]}">'
                   + ''.join(f'<tspan font-weight="700" fill="{s.t["blueL"]}">{escape(v)}</tspan>' if c else f'<tspan>{escape(v)}</tspan>' for v, c in parts) + '</text>')
    def bar(s, x, y, w, h, col):
        s.o.append(f'<rect x="{x}" y="{y}" width="{w:g}" height="{h}" rx="3" fill="{s.t[col]}"/>')
    def save(s, name):
        s.o.append("</svg>\n")
        open(os.path.join(HERE, name), "w").write("\n".join(s.o))


def sum_(t):
    d = D(1120, 640, "Where a sum goes", "An FPA program's sum against one built with MWCCLib: the steps, which cores can do it, and how long it takes.", t)
    d.text(28, 86, "With CLib: C:o.stubs, FPA", 18, True)
    d.box(28, 102, 210, 84, "off", "a = b * c", ["cc makes an FPA instruction: MUFD"])
    d.box(310, 102, 250, 84, "orange", "Undefined instruction", ["The processor has no FPA, so it stops and traps"])
    d.box(632, 102, 270, 84, "road", "FPEmulator", ["Works it out in whole numbers, then goes back to the program"])
    d.arrow([(238, 144), (310, 144)]); d.arrow([(560, 144), (632, 144)])
    d.pill(1012, 131, "Core 0 only", 130, "orange")
    d.para(632, 208, 460, "On a worker core there's no FPEmulator: the thread stops, and the job fails.", 14, False, "soft")
    d.text(28, 268, "With MWCCLib, Fast: MWCCLib:o.MWCCLib, VFP", 18, True)
    d.box(28, 284, 210, 84, "off", "a = b * c", ["The same source. cc makes a call: _dmul"])
    d.box(310, 284, 250, 84, "blue", "_dmul, in MWCCLib", ["In the program itself: no trap and no SWI"])
    d.box(632, 284, 270, 84, "teal", "VFP", ["One instruction. Every core has VFP"])
    d.arrow([(238, 326), (310, 326)]); d.arrow([(560, 326), (632, 326)])
    d.pill(1012, 313, "Any core", 130)
    d.text(28, 420, "How long one takes, with its load and store", 18, True)
    k = 700 / 515
    for y, who, col, ns in ((436, "Pi 4, CLib", "orangeL", 286), (464, "Pi 4, Fast", "tealL", 8), (504, "ARMX6, CLib", "orangeL", 515), (532, "ARMX6, Fast", "tealL", 27)):
        d.text(28, y + 16, who, 14); d.bar(180, y, ns * k, 20, col); d.text(180 + ns * k + 8, y + 16, "%d ns" % ns, 14, True)
    d.para(28, 584, 1060, "The answer is the same to the last bit: VFP and FPA both round a double sum as IEEE 754 says. An error such as 1/0 differs: CLib stops the program, and so does -DMWC_FPA, but Fast gives infinity.", 15, False, "soft")
    return d

def calls(t):
    d = D(1120, 690, "What answers each call", "The program's calls: which MWCCLib answers itself, which of those work on any core, and which go on to the Shared C Library.", t)
    d.para(28, 70, 1060, "MWCCLib takes the place of C:o.stubs. It has the floating point itself and passes the rest on to CLib, which isn't changed.", 15, False, "soft")
    d.text(28, 128, "Your program uses", 14, False, "soft")
    d.o.append(f'<rect x="312" y="104" width="524" height="564" rx="12" fill="none" stroke="{t["blueL"]}" stroke-width="2" stroke-dasharray="7 5"/>')
    d.text(328, 128, "o.MWCCLib, linked into the program", 14, False, "soft")
    rows = [(142, 78, ["+ - * / and compares"], "blue", "Sums: _dadd, _dmul, _ddiv ...", ["VFP. Whole numbers where there's no VFPv3"], ""),
            (234, 78, ["sin, pow, sqrt ..."], "blue", "Maths and <fenv.h>", ["musl's functions, or FPA's own methods with -DMWC_FPA"], ""),
            (326, 96, ["sprintf, sscanf, strtod,", "printf, scanf, fprintf ..."], "blue", "Text and numbers", ["CLib's source without FPA", "printf, scanf and fprintf: core 0 only"], "files"),
            (436, 96, ["setjmp, longjmp"], "blue", "setjmp, longjmp", ["On a worker core: MWCCLib's own, without FPA", "On core 0: CLib's"], "core 0"),
            (546, 106, ["malloc, fopen, strcpy,", "qsort and the rest"], "off", "CLib's stubs, from ROOL's source", ["- Every entry in its usual place", "- Those that MWCCLib has itself are renamed: sin is __clib_sin"], "all")]
    for y, h, use, col, head, lines, out in rows:
        m = y + h // 2
        d.box(28, y, 210, h, "off", None)
        for i, u in enumerate(use):
            d.text(42, m + 5 + (i * 20 - (len(use) - 1) * 10), u, 15)
        d.box(328, y, 492, h, col, head, lines)
        if col == "blue":
            d.pill(762, y + 8, "Any core")
        d.arrow([(238, m), (328, m)])
        if out:
            d.arrow([(820, m), (908, m)], out, 872, m - 8)
    d.box(908, 142, 184, 134, "teal", "Any core", ["Core 0 or MWC's workers: nothing to trap, nothing shared but errno"])
    d.box(908, 326, 184, 326, "road", "Shared C Library", ["In the ROM, unchanged", "- Heap and files: core 0 only", "- Its own setjmp and longjmp use FPA: core 0 only", "- memcpy, strlen and so on: any core"])
    return d

def start(t):
    d = D(1120, 560, "What happens when the program starts", "MWCCLib picks its routines before main, from the machine and the way the program was built. A table of the four results.", t)
    d.para(28, 70, 1060, "Before main, MWCCLib asks two questions: is there a VFPv3, and was the program built with -DMWC_FPA? It then puts a branch at the start of each routine that needs one, so nothing has to be decided later. One program runs on all these machines.", 15, False, "soft")
    d.box(270, 122, 400, 66, "blue", "Fast", ["Right to the last digit or two"])
    d.box(692, 122, 400, 66, "orange", "-DMWC_FPA", ["CLib's own answers, errors and mistakes"])
    d.box(28, 200, 220, 160, "teal", "VFPv3", ["Pi 2 and later, ARMX6, Titanium", "VFPSupport is asked for 32 registers"])
    d.box(28, 376, 220, 160, "off", "No VFPv3", ["Iyonix, StrongARM Risc PC, Pi 1 and Zero"])
    cells = {(270, 200): ("teal", ["- Sums: VFP", "- Maths: musl's functions, on VFP", "- 1/0: gives infinity"], "Any core"),
             (692, 200): ("teal", ["- Sums: VFP, with FPA's errors", "- Maths: FPA's own methods", "- 1/0: stops the program; on a worker core, the job fails"], "Any core"),
             (270, 376): ("off", ["- Sums: whole numbers, with no trap", "- Maths: CLib's, which uses FPA", "- 1/0: gives infinity"], "Core 0"),
             (692, 376): ("off", ["- Sums: whole numbers, with FPA's errors", "- Maths: mostly whole numbers; CLib's for the rest", "- 1/0: stops the program"], "Core 0")}
    for (x, y), (col, lines, core) in cells.items():
        d.box(x, y, 400, 160, col, None, lines, 15)
        d.pill(x + 68, y + 122, core, 104, "teal" if core == "Any core" else "orange")
    return d

def program(t):
    d = D(1120, 470, "What changes in your makefile", "The options for cc and link before, with CLib, and after, with MWCCLib, and what a sum turns into.", t)
    d.para(28, 70, 1060, "The C files usually stay as they are; some with complex numbers need a small change. The parts in blue are what's new.", 15, False, "soft")
    d.text(200, 116, "Before: CLib and FPA", 18, True); d.text(610, 116, "After: MWCCLib and VFP", 18, True)
    for y, h, name, note in ((130, 104, "Compile", "cc"), (246, 62, "Link", "link"), (320, 104, "A sum, a * b", "in the program")):
        d.text(28, y + 32, name, 17, True); d.text(28, y + 52, note, 14, False, "soft")
        d.box(200, y, 380, h, "off", None); d.box(610, y, 482, h, "blue" if h != 104 or y < 300 else "teal", None)
        d.arrow([(580, y + h // 2), (610, y + h // 2)])
    d.code(216, 160, [("-c -c99 -apcs 3/32bit -Otime", 0)]); d.code(216, 184, [("-IC:", 0)])
    d.code(626, 160, [("-c -c99 -apcs 3/32bit", 0), ("/softfp", 1), (" -Otime ", 0), ("-zpz0", 1)]); d.code(626, 184, [("-jMWCCLib:,C:", 1)])
    d.code(626, 212, [("-DMWC_FPA", 1)]); d.text(722, 212, "only if you want CLib's own answers", 14, False, "soft")
    d.code(216, 282, [("C:o.stubs", 0)]); d.code(626, 282, [("MWCCLib:o.MWCCLib", 1)])
    d.text(216, 350, "An FPA instruction, MUFD", 15); d.text(216, 372, "FPEmulator does it, on core 0 only", 15)
    d.text(626, 350, "A call, _dmul, to one VFP instruction", 15); d.text(626, 372, "On any core, with MWC", 15)
    d.pill(276, 388, "Core 0 only", 120, "orange"); d.pill(680, 388, "Any core", 108)
    d.text(28, 452, "-zpz0 must come after any -O. Compile every file that uses float or double the same way, your own libraries too.", 15, False, "soft")
    return d

def which(t):
    d = D(1120, 560, "Which build do I want?", "Leave a program alone if it does little floating point, and none on a worker core; use -DMWC_FPA if it needs CLib's own answers; otherwise use Fast.", t)
    d.diamond(270, 142, 460, 124, ["Does it need float or double?", "For a lot of sums or maths,", "or on a worker core"], "teal")
    d.diamond(270, 330, 460, 132, ["Must it act just as before?", "The same answers to the last digit,", "or 1/0 has to stop it"], "blue")
    d.box(640, 88, 452, 108, "off", "CLib (FPA): leave it as it is", ["Linked with C:o.stubs. With little floating point there's little to gain, and with none, nothing"])
    d.box(640, 276, 452, 108, "orange", "-DMWC_FPA", ["CLib's own answers and errors, and its mistakes, with a few rare exceptions. Usually quicker than CLib"])
    d.box(40, 446, 460, 92, "blue", "Fast", ["Usually the quickest, and right to the last digit or two. 1/0 gives infinity. Start here if you aren't sure"])
    d.box(640, 446, 452, 92, "teal", "On more cores", ["Both MWCCLib builds can use MWC's worker cores: see worked example 4"])
    d.arrow([(500, 142), (640, 142)]); d.tag(570, 132, "no"); d.arrow([(270, 204), (270, 264)]); d.tag(292, 240, "yes", "start")
    d.arrow([(500, 330), (640, 330)]); d.tag(570, 320, "yes"); d.arrow([(270, 396), (270, 446)]); d.tag(292, 426, "no", "start")
    d.arrow([(866, 384), (866, 446)]); d.arrow([(500, 492), (640, 492)])
    return d

def cores(t):
    d = D(1120, 500, "How work reaches the other cores", "The same 14 items on one core, then shared by four with MWCJobs. Time runs from left to right.", t)
    d.para(28, 70, 1060, "MWCJobs calls your function once for each item. An illustration, not a measurement: the same 14 items on one core, then on four.", 15, False, "soft")
    work = [1] * 14
    x0, k = 150, 66

    def item(n, start, y, col):
        w = work[n] * k
        d.o.append(f'<rect x="{x0+start*k:.1f}" y="{y}" width="{w-2:.1f}" height="34" rx="4" fill="{t[col]}" stroke="{t[col+"L"]}" stroke-width="1.5"/>')
        d.text(round(x0 + start * k + w / 2 - 1, 1), y + 22, str(n), 14, True, "ink", "middle")
    d.text(28, 116, "One core", 18, True); d.text(28, 146, "Core 0", 15, True)
    at = 0
    for n in range(14):
        item(n, at, 124, "off"); at += work[n]
    d.text(28, 206, "Four cores", 18, True)
    ys = (218, 260, 302, 344); free = [.5, .5, .5, .5]
    for c, y in enumerate(ys):
        d.text(28, y + 22, "Core %d" % c, 15, True); d.text(88, y + 22, "" if c == 0 else "worker", 13, False, "soft")
    d.bar(x0, ys[0], .5 * k - 2, 34, "line")
    order = []
    for n in range(14):
        c = min(range(4), key=lambda i: (free[i], i == 0, i)); item(n, free[c], ys[c], "off" if c == 0 else "blue"); free[c] += work[n]
    end = max(free); d.bar(round(x0 + end * k, 1), ys[0], .35 * k, 34, "line")
    xe = round(x0 + end * k, 1)
    gap = x0 + free[0] * k                      # core 0 has nothing left to take
    d.o.append(f'<rect x="{gap:.1f}" y="{ys[0]}" width="{(end-free[0])*k-3:.1f}" height="34" rx="4" fill="none" stroke="{t["offL"]}" stroke-width="1.5" stroke-dasharray="4 3"/>')
    d.text(round(gap + (end - free[0]) * k / 2 - 1, 1), ys[0] + 22, "waits", 13, False, "soft", "middle")
    d.o.append(f'<path d="M{xe} 212L{xe} 386" stroke="{t["line"]}" stroke-width="2" stroke-dasharray="5 4"/>')
    d.text(x0, 404, "mwcj_start", 13, False, "soft"); d.text(xe, 404, "all done: mwcj_wait returns", 13, False, "soft", "middle")
    d.box(560, 206, 532, 212, "off", "What happens", ["- mwcj_start gives the job to MWC, which runs a thread on each worker core", "- Core 0 joins in when the program calls mwcj_wait", "- Whichever core is free takes the next item. When none are left, core 0 waits for the last ones", "- Each item writes its own place, w->part[i], so no lock is needed", "- At the end core 0 frees the job with mwcj_end, and adds the parts up"], 15)
    d.para(28, 446, 1060, "With MWCCLib, sums and exp need nothing from core 0, so every core works on its own. With FPA the job would fail: the worker cores have no FPEmulator.", 15, False, "soft")
    return d

if __name__ == "__main__":
    for name, f in dict(sum=sum_, calls=calls, start=start, program=program, which=which, cores=cores).items():
        for th, t in THEMES.items(): f(t).save(f"{name}{th}.svg")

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
    def save(s, name):
        s.o.append("</svg>\n")
        open(os.path.join(HERE, name), "w").write("\n".join(s.o))


def sum_(t):
    d = D(1120, 590, "Where a sum goes", "An FPA program's sum against one built with MWCCLib, on core 0 and on a worker core.", t)
    d.para(28, 70, 1060, "The same line of C. No machine that runs MWC has an FPA chip, so each FPA instruction is a trap that FPEmulator answers.", 15, False, "soft")
    d.text(28, 122, "With CLib: C:o.stubs, FPA", 18, True)
    d.box(28, 138, 200, 96, "off", "a = b * c", ["cc makes an FPA instruction: MUFD"])
    d.box(300, 138, 236, 96, "orange", "Undefined instruction", ["The processor has no FPA, so it stops and traps"])
    d.box(608, 138, 236, 96, "road", "FPEmulator", ["Works it out in whole numbers. Core 0 only"])
    d.box(916, 138, 176, 96, "off", "Pi 4: 286 ns", ["ARMX6: 496 ns, with the load and store"])
    d.arrow([(228, 186), (300, 186)]); d.arrow([(536, 186), (608, 186)], "core 0", 572, 176); d.arrow([(844, 186), (916, 186)])
    d.box(608, 252, 484, 70, "orange", "On a worker core: no FPEmulator", ["The thread stops, and the job fails"], dash=True)
    d.arrow([(418, 234), (418, 285), (608, 285)], "worker", 512, 277, dash=True)
    d.text(28, 372, "With MWCCLib, fast: MWCCLib:o.MWCCLib, VFP", 18, True)
    d.box(28, 388, 200, 96, "off", "a = b * c", ["The same source. cc makes a call: _dmul"])
    d.box(300, 388, 236, 96, "blue", "_dmul, in MWCCLib", ["In the program itself, so there's no trap and no SWI"])
    d.box(608, 388, 236, 96, "teal", "VFP", ["One VFP instruction. Every core has VFP"])
    d.box(916, 388, 176, 96, "off", "Pi 4: 8 ns", ["ARMX6: 27 ns, with the load and store"])
    d.arrow([(228, 436), (300, 436)]); d.arrow([(536, 436), (608, 436)], "any core", 572, 426); d.arrow([(844, 436), (916, 436)])
    d.para(28, 530, 1060, "The answer is the same to the last bit: VFP and FPA both round a double sum as IEEE 754 says. What differs is an error such as 1/0: CLib stops the program, the fast build gives infinity, and -DMWC_FPA does as CLib does.", 15, False, "soft")
    return d

def calls(t):
    d = D(1120, 610, "What answers each call", "The program's calls: which go to MWCCLib and which still go to the Shared C Library.", t)
    d.para(28, 70, 1060, "MWCCLib takes the place of C:o.stubs. It has the floating point itself and passes the rest on to CLib, which isn't changed.", 15, False, "soft")
    d.box(28, 150, 210, 334, "off", "Your program", ["Source usually as it was", "- Sums: + - * / and compares", "- Maths: sin, pow, sqrt ...", "- Text: printf, sscanf, strtod, atof", "- The rest: malloc, fopen, strcpy, qsort ..."], size=16)
    d.o.append(f'<rect x="312" y="104" width="470" height="482" rx="12" fill="none" stroke="{t["blueL"]}" stroke-width="2" stroke-dasharray="7 5"/>')
    d.text(328, 128, "o.MWCCLib, linked into the program", 14, False, "soft")
    d.box(328, 142, 438, 78, "teal", "Sums: _dadd, _dmul, _ddiv ...", ["VFP. Whole numbers where there's no VFPv3"])
    d.box(328, 234, 438, 78, "blue", "Maths and <fenv.h>", ["musl's functions, or FPA's own methods with -DMWC_FPA"])
    d.box(328, 326, 438, 78, "blue", "printf, scanf, strtod", ["CLib's source without FPA. sprintf, sscanf, strtod: any core"])
    d.box(328, 418, 438, 154, "off", "CLib's stubs, from ROOL's source", ["- Every entry in its usual place", "- Floating-point ones renamed: sin is __clib_sin here, so that sin is MWCCLib's", "- The rest as they were"])
    d.box(876, 142, 216, 118, "teal", "Any core", ["Core 0 or MWC's workers: nothing to trap, nothing shared but errno"])
    d.box(876, 418, 216, 154, "road", "Shared C Library", ["In the ROM, unchanged", "- Heap and files: core 0 only", "- memcpy, strlen and so on: any core"])
    d.arrow([(238, 181), (328, 181)]); d.arrow([(238, 273), (328, 273)]); d.arrow([(238, 365), (328, 365)]); d.arrow([(238, 455), (328, 455)])
    d.arrow([(766, 181), (876, 181)]); d.arrow([(766, 273), (820, 273), (820, 230), (876, 230)]); d.o.append(f'<path d="M766 365L820 365L820 273" fill="none" stroke="{t["line"]}" stroke-width="2.5"/>'); d.arrow([(766, 495), (876, 495)], "malloc ...", 829, 485); d.arrow([(766, 390), (984, 390), (984, 418)], "printf's output", 890, 381)
    return d

def start(t):
    d = D(1120, 640, "What happens when the program starts", "How MWCCLib picks its routines before main, for the machine and for -DMWC_FPA.", t)
    d.box(400, 66, 320, 66, "road", "CLib starts the program", ["and calls MWCCLib before main"])
    d.diamond(560, 214, 380, 104, ["Is there a VFPv3?", "VFPSupport is asked", "for 32 registers"], "teal")
    d.arrow([(560, 132), (560, 162)])
    d.box(40, 174, 270, 124, "orange", "Whole numbers", ["Iyonix, StrongARM Risc PC, Pi 1. Sums need no trap; maths functions use CLib's FPA; with -DMWC_FPA, most don't"])
    d.box(836, 174, 256, 124, "teal", "VFP", ["Pi 2 and later, ARMX6, Titanium. Any core, with nothing to emulate"])
    d.arrow([(370, 214), (310, 214)]); d.tag(340, 204, "no"); d.arrow([(750, 214), (836, 214)]); d.tag(792, 204, "yes")
    d.diamond(560, 396, 400, 116, ["Built with -DMWC_FPA?", "One file is enough:", "it's for all the program"], "blue")
    d.arrow([(175, 298), (175, 326), (560, 326), (560, 338)]); d.arrow([(964, 298), (964, 326), (560, 326), (560, 338)])
    d.box(40, 344, 270, 112, "blue", "Fast", ["Right to the last digit or two. 1/0 is infinity; with VFP, nothing stops"])
    d.box(836, 344, 256, 112, "orange", "CLib's own answers", ["Its errors and mistakes too. The ReadMe lists the few answers that can differ"])
    d.arrow([(360, 396), (310, 396)]); d.tag(336, 386, "no"); d.arrow([(760, 396), (836, 396)]); d.tag(798, 386, "yes")
    d.box(300, 520, 520, 92, "off", "main", ["A branch has been put at the start of each routine that needs one, so nothing has to be decided later"])
    d.arrow([(175, 456), (175, 566), (300, 566)]); d.arrow([(964, 456), (964, 566), (820, 566)])
    return d

def build(t):
    d = D(1120, 500, "Building Fireworkz with MWCCLib", "Three makefile lines change, in two files. The 221 C files don't.", t)
    d.para(28, 70, 1060, "Three makefile lines change, in two files. The 221 C files are compiled as they are.", 15, False, "soft")
    d.box(28, 100, 300, 118, "off", "Fireworkz's source", ["221 C files, 0 changed", "From github.com/skswales/ colton-software-fireworkz"])
    d.box(28, 250, 300, 210, "blue", "The makefile", ["- common.mf_mid32: /softfp, -jMWCCLib:,C: and -Ospace -zpz0", "- common.mf_mid: MWCCLib:o.MWCCLib in place of C:o.stubs", "- -DMWC_FPA, if CLib's own answers are wanted"])
    d.box(410, 100, 300, 118, "off", "cc", ["Each sum becomes a call. MWCCLib's headers are found before C:'s"])
    d.box(410, 250, 300, 118, "off", "link", ["Ignore its \"calling standard\" warnings: cc's marks, not faults"])
    d.box(792, 100, 300, 118, "blue", "MWCCLib", ["Sums, maths, printf and the stubs, in one library"])
    d.box(792, 250, 300, 210, "teal", "!RunImage", ["- CLib (FPA): 1,281 KB", "- -DMWC_FPA: 1,663 KB", "- Fast: 1,570 KB", "One program for every machine from StrongARM on"])
    d.arrow([(328, 159), (410, 159)]); d.arrow([(328, 340), (370, 340), (370, 200), (410, 200)]); d.arrow([(328, 340), (410, 340)])
    d.arrow([(560, 218), (560, 250)], ); d.arrow([(792, 134), (710, 134)], "headers", 751, 126); d.arrow([(792, 175), (751, 175), (751, 290), (710, 290)]); d.arrow([(710, 330), (792, 330)])
    return d

def program(t):
    d = D(1120, 500, "Building a program with MWCCLib", "Your C files, the options for cc and link that change, and the program they make.", t)
    d.para(28, 70, 1060, "The C files stay as they are, but for some with complex numbers. Everything that uses float or double is compiled the same way.", 15, False, "soft")
    d.box(28, 100, 300, 118, "off", "Your C files", ["Usually not changed", "Your own libraries too, if they use float or double"])
    d.box(28, 250, 300, 210, "blue", "Your makefile", ["- cc: -apcs 3/32bit/softfp", "- cc: -jMWCCLib:,C:", "- cc: -zpz0, after any -O", "- link: MWCCLib:o.MWCCLib in place of C:o.stubs", "- cc: -DMWC_FPA, if you want CLib's own answers"])
    d.box(410, 100, 300, 118, "off", "cc", ["Each sum becomes a call, such as _dmul. MWCCLib's headers are found before C:'s"])
    d.box(410, 250, 300, 118, "off", "link", ["Its \"calling standard\" warnings are expected"])
    d.box(792, 100, 300, 118, "blue", "MWCCLib", ["Sums, maths, printf and CLib's stubs, in one library"])
    d.box(792, 250, 300, 210, "teal", "Your program", ["- No FPA used on a machine with VFPv3", "- float and double on any core, with VFPv3 and MWC", "- One program for every machine from StrongARM on", "- Still uses the Shared C Library in the ROM"])
    d.arrow([(328, 159), (410, 159)]); d.arrow([(328, 340), (370, 340), (370, 200), (410, 200)]); d.arrow([(328, 340), (410, 340)])
    d.arrow([(560, 218), (560, 250)]); d.arrow([(792, 134), (710, 134)], "headers", 751, 126); d.arrow([(792, 175), (751, 175), (751, 290), (710, 290)]); d.arrow([(710, 330), (792, 330)])
    return d

def which(t):
    d = D(1120, 560, "Which build do I want?", "Leave a program alone if it does little floating point, and none on a worker core; use -DMWC_FPA if it needs CLib's own answers; otherwise use Fast.", t)
    d.diamond(270, 142, 460, 124, ["Does it need float or double?", "For a lot of sums or maths,", "or on a worker core"], "teal")
    d.diamond(270, 330, 460, 132, ["Must it act just as before?", "The same answers to the last digit,", "or 1/0 has to stop it"], "blue")
    d.box(640, 88, 452, 108, "off", "CLib (FPA): leave it as it is", ["Linked with C:o.stubs. With little floating point there's little to gain, and with none, nothing"])
    d.box(640, 276, 452, 108, "orange", "-DMWC_FPA", ["CLib's own answers and errors, and its mistakes. Usually quicker than CLib; in complex numbers, last digits can differ"])
    d.box(40, 446, 460, 92, "blue", "Fast", ["Usually the quickest, and right to the last digit or two. 1/0 gives infinity. Start here if you aren't sure"])
    d.box(640, 446, 452, 92, "teal", "On more cores", ["Both MWCCLib builds can use MWC's worker cores: see worked example 4"])
    d.arrow([(500, 142), (640, 142)]); d.tag(570, 132, "no"); d.arrow([(270, 204), (270, 264)]); d.tag(292, 240, "yes", "start")
    d.arrow([(500, 330), (640, 330)]); d.tag(570, 320, "yes"); d.arrow([(270, 396), (270, 446)]); d.tag(292, 426, "no", "start")
    d.arrow([(866, 384), (866, 446)]); d.arrow([(500, 492), (640, 492)])
    return d

def cores(t):
    d = D(1120, 640, "How work reaches the other cores", "mwcj_start hands items to a thread on each worker core; core 0 helps in mwcj_wait; mwcj_end frees the job.", t)
    d.para(28, 70, 1060, "MWCJobs calls your function once for each item. MWCCLib's sums and maths need nothing from core 0, so each core works on its own.", 15, False, "soft")
    d.box(28, 110, 300, 104, "off", "Your program, on core 0", ["job = mwcj_start (strip, w, STRIPS, 0)"])
    d.box(410, 110, 300, 104, "road", "MWC", ["Runs a thread on each worker core. Each thread takes the next item"])
    d.arrow([(328, 162), (410, 162)])
    xs = (28, 304, 580, 856)
    for i, x in enumerate(xs):
        c = "off" if i == 0 else "blue"
        d.box(x, 290, 236, 84, c, "Core %d" % i, ["strip (w, i), in mwcj_wait" if i == 0 else "strip (w, i)"])
        d.box(x, 400, 236, 84, "teal", "MWCCLib and VFP", ["exp, + and * on this core"])
        d.arrow([(x + 118, 374), (x + 118, 400)])
    d.o.append(f'<path d="M560 214L560 250M422 250L974 250" fill="none" stroke="{t["line"]}" stroke-width="2.5"/>')
    for x in xs[1:]: d.arrow([(x + 118, 250), (x + 118, 290)])
    d.arrow([(146, 214), (146, 290)], "mwcj_wait (job)", 160, 256, anchor="start")
    d.box(28, 530, 1064, 78, "off", "w->part[i]", ["Each item writes its own place, so no lock is needed. When all are done, core 0 calls mwcj_end (job) and adds them up"])
    for x in xs: d.arrow([(x + 118, 484), (x + 118, 530)])
    return d

if __name__ == "__main__":
    for name, f in dict(sum=sum_, calls=calls, start=start, build=build, program=program, which=which, cores=cores).items():
        for th, t in THEMES.items(): f(t).save(f"{name}{th}.svg")

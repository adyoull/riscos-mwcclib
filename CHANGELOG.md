<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# What's changed

Every build of the library adds 0.01 to the version. 0.99 is followed by 1.00.

## 0.08 (not released yet)

- New: `CheckObjs`, in the `MWCCLib` folder. It names the object files and libraries that still use FPA, so that a mixture is found before you link. The library itself hasn't changed.
- New: `docs/ACCURACY.md`, with the largest error found in each maths function, and `PROVENANCE.md`, with the version of every source.
- The guide says what's shared between the cores.
- Credited: about 1 KB of GCC's libgcc, which is in 0.07 too. Its licence is now `LICENSE-libgcc`.
- Found: with `-DMWC_FPA`, `fmodf` and `remainderf` don't quite match CLib for numbers smaller than 1.2e-38.

## 0.07 (30 December 2026)

The first version in this repository. Earlier builds were tests.

- One library for `float` and `double` in DDE C programs without FPA: sums, `<math.h>`, `<complex.h>`, `<fenv.h>`, `printf`, `scanf` and `strtod`.
- It takes the place of `C:o.stubs`, so only the makefile changes.
- `-DMWC_FPA` gives CLib's own answers, errors and mistakes, CLib's wrong `catan` and `catanh` among them. Without it, the answers are right to the last digit or two and quicker.
- It works on MWC's worker cores. On machines without VFPv3 it works in whole numbers, with CLib's maths functions (with `-DMWC_FPA`, most of those are in whole numbers too).
- Tested on a Raspberry Pi 4 (C 5.92) and an ARMX6 (C 5.97). The way without VFPv3 was tested in emulators only.

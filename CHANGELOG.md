<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# What's changed

Every build of the library adds 0.01 to the version. 0.99 is followed by 1.00.

## 0.08 (31 December 2026)

- **`-DMWC_FPA` is closer to CLib.** In the tests, these now give CLib's own answers:
  - Complex numbers. In 0.07, about one answer in ten differed in its last digits, or had the other infinity or NaN. A complex sum now stops the program only where CLib's does.
  - `fmod`, `remainder` and their `float` forms with a subnormal as the first number, in the simple cases: the answer stored as it is or printed, with no minus sign, cast or function of your own in between. Others can still differ.
  - The bits inside a NaN, which FPA uses to say what went wrong, in all but a few cases.
- **`setjmp` and `longjmp` work on MWC's worker cores.** On core 0 they're still CLib's.
- The fast build's answers haven't changed.
- With `-DMWC_FPA`, `sqrtf` takes about half the time it did and `hypot` about 0.6 of it. Multiplying and dividing complex numbers takes 11 to 13 times as long as in 0.07, and `casin` about 1.5 times, but `clog` takes about 0.7 of the time. On one core of an ARMX6, `csqrt` and dividing now take about as long as CLib's. On four cores with MWC, all six complex sums and functions timed are 4 to 15 times quicker than CLib's there, and 6 to 37 times on a Pi 4: [the guide](docs/DEVELOPER-GUIDE.md#complex-numbers-on-one-core-and-four) has the charts.
- The library is about 22 KB bigger.
- New: `CheckObjs`, in the `MWCCLib` folder. It names the object files and libraries that still use FPA, so that a mixture is found before you link.
- New: `docs/ACCURACY.md`, with the largest error found in each maths function, and `PROVENANCE.md`, with the version of every source.
- Fireworkz's 311 functions, called 31,100 times with `-DMWC_FPA`, now give CLib's answers every time, to the last bit. With 0.07 it was 30,115.
- The guide says what's shared between the cores, and that with `-DMWC_FPA` an error in an item that core 0 does can end the program.
- New in the guide: how to pass data to a job, and how a desktop program sleeps until it's done, with an example (`examples/guide/4-cores/c/desk`).
- Credited: about 1 KB of GCC's libgcc, which is in 0.07 too. Its licence is now `LICENSE-libgcc`.

## 0.07 (30 December 2026)

The first version in this repository. Earlier builds were tests.

- One library for `float` and `double` in DDE C programs without FPA: sums, `<math.h>`, `<complex.h>`, `<fenv.h>`, `printf`, `scanf` and `strtod`.
- It takes the place of `C:o.stubs`, so only the makefile changes.
- `-DMWC_FPA` gives CLib's own answers, errors and mistakes, CLib's wrong `catan` and `catanh` among them. Without it, the answers are right to the last digit or two and quicker.
- It works on MWC's worker cores. On machines without VFPv3 it works in whole numbers, with CLib's maths functions (with `-DMWC_FPA`, most of those are in whole numbers too).
- Tested on a Raspberry Pi 4 (C 5.92) and an ARMX6 (C 5.97). The way without VFPv3 was tested in emulators only.

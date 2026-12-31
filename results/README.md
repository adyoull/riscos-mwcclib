<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# Results

What the programs printed on 30 December 2026, on a Raspberry Pi 4 (`bench-30dec-pi4`) and an ARMX6 (`bench-30dec-armx6`). The Pi 4 ran at 1800 MHz and the ARMX6 at 852 MHz, which MWC was set to hold it to while any program has MWC threads. The clock speeds were read that evening, not during the runs. Example 4's -DMWC_FPA build then took nearly the same time on the ARMX6 (16.35 s, against 16.63 s), so the clock was almost certainly the same. The last letter of a name is the build: **A** is CLib (FPA), **P** is -DMWC_FPA and **F** is Fast.

| File | Program |
| --- | --- |
| `sA`, `sP`, `sF` | `test/speed`: each line is a group (0 sums, 1 maths, 2 text), a function and its time in ns, less the loop's own time, which is on the first line. The documents add the loop back |
| `mA`, `mP`, `mF` | `test/mandel.c` |
| `tptA`, `tptP`, `tptF` | smallpt on one core, 4 samples a pixel |
| `tpmP`, `tpmF` | smallpt on four cores with MWC |
| `t200` | smallpt at 200 samples a pixel, Fast, four cores |
| `genann-g...` | GenANN from `test/genann-kit`, 100 loops. `L` is the fast build with 2,000 loops |
| `genann-test...` | GenANN's own tests |
| `genann-options` | GenANN with other compiler options and libraries |
| `first-smallpt` | An earlier run of smallpt on the same day |

**`bench-31dec-pi4` and `bench-31dec-armx6` are version 0.08,** run on 31 December 2026, and the documents' figures come from them. They're the same programs as 30 December's, with the ones below as well. The ARMX6 ran at 852 MHz. Over the 79 tests in `test/speed`, the average time (a geometric mean) is within 2.2% of 0.07's in every build. With `-DMWC_FPA`, `sqrtf` takes about half as long as it did and `hypot` about 0.6 of it; the most any test has slowed is 15% (`ceil`, on the ARMX6).

| File | Program |
| --- | --- |
| `csA`, `csP`, `csF` | `test/cxspeed.c`, complex sums. `csA` was run with fewer of each: on the ARMX6 100 times fewer, so it's only good to 1,000 ns, or 5,000 ns for the last four; on the Pi 4 ten times fewer, so 100 ns, or 500 ns |
| `cs07P`, `cs08P` | `test/cxspeed.c` with `-DMWC_FPA`, linked with 0.07 and with 0.08, one after the other |
| `cxcoresA`, `cxcoresP`, `cxcoresF` | `test/cxcores.c`: complex sums on core 0, then on four cores. `cxcoresA` was run as `cxcoresA 2 C`, and `cxcoresF` was compiled with `-DTIMES=10` |
| `cltestF`, `cltestP` | 64 functions on core 0 and on the three workers: the same answers |
| `sjtestF`, `sjtestP` | `test/setjmp` |
| `guide` | The developer guide's examples, built with 0.08. Example 3's CLib and `-DMWC_FPA` output isn't here, as the error it makes on purpose also ended the saving to a file |

`bench-31dec-pictures.txt` and `bench-30dec-pictures.txt` have the `cksum` of each picture drawn, and of GenANN's trained networks (`w...`). `guide-pi4` and `guide-armx6` have what the developer guide's examples printed with 0.07; `half` is example 2 with one object left from the CLib build. `clib-mistakes` is `test/clib-mistakes` in the three builds, with 0.07; it prints the same with 0.08. A few stray bytes that weren't the program's were taken off the front of `guide-pi4/firstA`.

`accuracy/accuracy.txt` is from `test/accuracy` with version 0.08, run on 31 December 2026: every figure behind [`docs/ACCURACY.md`](../docs/ACCURACY.md).

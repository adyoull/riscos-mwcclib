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

`bench-30dec-pictures.txt` has the `cksum` of each picture drawn, and of GenANN's trained networks (`w...`). `guide-pi4` and `guide-armx6` have what the developer guide's examples printed; `half` is example 2 with one object left from the CLib build. `clib-mistakes` is `test/clib-mistakes` in the three builds. A few stray bytes that weren't the program's were taken off the front of `guide-pi4/firstA`.

`accuracy/accuracy.txt` is from `test/accuracy`, run on the Pi 4 on 31 December 2026: every figure behind [`docs/ACCURACY.md`](../docs/ACCURACY.md).

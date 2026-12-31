<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# Is -DMWC_FPA the same as CLib?

Each program writes down the answers to the same questions. Build it once the ordinary way (CLib and FPA) and once with `-DMWC_FPA`, run both, and compare the two files.

| Program | What it asks | CLib and `-DMWC_FPA`, version 0.08 |
| --- | --- | --- |
| `cxacc.c` | 120,000 complex sums and functions | The same, counting any NaN as the same as any other |
| `cxflags.c` | The error flags and `errno` after each | The same |
| `cxstop.c` | Which of them stop the program, and the error | The same: 16,091 stop |
| `nan.c` | The bits of 3,940 NaNs | 3 differ: `erfcf` of a negative NaN has the other sign |
| `fmodtiny.c` | `fmod` and `remainder` of subnormals, used in many ways | The same if the answer is stored, printed, rounded or given to a function. Sums done straight on it can differ |

These were run in the QEMU emulator, built with C 5.97, with VFP. `cxacc` and `cxflags` were run on an ARMX6 too, with the same answers. `cxacc`, `cxflags` and `fmodtiny` gave the same with VFP turned off (`*Set MWCCLib$FPA 1`). For the real functions, see [`test/accuracy`](../accuracy/README.md).

Put the program in a `c` directory without its `.c`, then:

```
cc -c -c99 -apcs 3/32bit -IC: -o o.testA c.cxacc
cc -c -c99 -Otime -zpz0 -apcs 3/32bit/softfp -jMWCCLib:,C: -DMWC_FPA -o o.testP c.cxacc
link -aif -o testA o.testA C:o.stubs
link -aif -o testP o.testP MWCCLib:o.MWCCLib
```

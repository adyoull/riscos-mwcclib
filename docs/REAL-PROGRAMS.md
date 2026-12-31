<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# Real programs built with MWCCLib

These are real programs, large and small, that were built with MWCCLib. Each one was built the ordinary way too, and the results compared.

Here, **CLib (FPA)** means the ordinary build: linked with `C:o.stubs`, so its maths is done by CLib and FPA. `-DMWC_FPA` and Fast are the two builds with MWCCLib.

**Which version:** smallpt, GenANN and all the times under [How quick they are](#how-quick-they-are) are from version 0.08. Fireworkz’s 31,100 direct calls and its program sizes are too. Everything else here was tested with 0.07 or a build before it, and hasn’t been run again: Fireworkz’s sheets and speed, PipeDream 4, Lua, cJSON and zlib. The fast build’s answers haven’t changed since 0.07.

| Program | What it is | Where it ran | Outcome |
| --- | --- | --- | --- |
| [Fireworkz](#fireworkz) | A document processor and spreadsheet, 221 C files | Pi 4 and ARMX6 | With `-DMWC_FPA`, CLib’s answers: all 31,100 direct calls the same to the last bit. Three makefile lines changed |
| [PipeDream 4](#pipedream-4) | A spreadsheet | ARMX6 | With `-DMWC_FPA`, the same saved files as CLib’s, apart from the clock and random numbers |
| [smallpt](#smallpt-on-every-core) | A ray tracer | Pi 4 and ARMX6 | The same picture. On a Pi 4, 37 times quicker, or 141 times on four cores |
| [GenANN](#genann) | A neural network library | Pi 4 and ARMX6 | All 521,556 of its own tests pass. On a Pi 4, 24 times quicker |
| [Lua 5.4.7](#lua-cjson-and-zlib) | A programming language | Pi 4, ARMX6 and an emulator | 25 of its 30 test files pass, the same 25 as with CLib |
| [cJSON and zlib](#lua-cjson-and-zlib) | Libraries for JSON and compression | An emulator only | With `-DMWC_FPA`, the same bytes as with CLib |

To use MWCCLib in a program of your own, start with the [MWCCLib developer guide](DEVELOPER-GUIDE.md). It also explains how the library works, the compiler faults to avoid and CLib’s mistakes.

## Fireworkz

Fireworkz builds with MWCCLib by changing three makefile lines. None of its 221 C files change, and its sums and maths no longer use FPA on a machine with VFPv3.

| Check | Outcome |
| --- | --- |
| Maths test sheet, 157 formulas, Pi 4 and ARMX6 | CLib build 155 right; -DMWC_FPA the same 155; fast build 156 |
| Fireworkz’s 17 example sheets, both machines | With -DMWC_FPA, the same answers as the CLib build, apart from the clock and one last digit |
| 311 functions called directly, 100 sets of arguments each, in an emulator | With -DMWC_FPA, all 31,100 answers are the same to the last bit |

The one formula that every build gets wrong is LARGE, which is a fault in Fireworkz itself. The CLib build also gets C_ATAN wrong, because CLib’s `catan` is faulty. `-DMWC_FPA` copies that fault on purpose; the fast build is right.

### What you need

- ROOL’s DDE, with cc 5.97, link and objasm on the run path
- Fireworkz’s source: [colton-software-fireworkz](https://github.com/skswales/colton-software-fireworkz)
- The MWCCLib folder, which holds the headers in `h` and the library in `o`
- At least 24 MB of free memory for the build’s WimpSlot

Tell RISC OS where MWCCLib is before you build. Put this in the Obey file that sets up the build:

```
Set MWCCLib$Path <Obey$Dir>.MWCCLib.
```

### The makefile changes

Two files in `t5.common` change. The whole change is in [`fireworkz-makefile.diff`](fireworkz-makefile.diff), which quotes Fireworkz’s own makefiles (Mozilla Public License 2.0). In `mf_mid`, one line swaps CLib’s stubs for MWCCLib:

```
-CCstubs=C:o.stubs
+CCstubs=MWCCLib:o.MWCCLib
```

In `mf_mid32`, two lines change the compiler’s options:

```
-CCflags_BASE=-c _INC_RAM_ -I$(T5) _INC_2_ -D$(NAME) -fafh -throwback
+CCflags_BASE=-c -apcs 3/32bit/softfp -jMWCCLib:,C: _INC_RAM_ -I$(T5) _INC_2_ -D$(NAME) -fafh -throwback
-CCflags=$(CCflags_BASE) -Otime
+CCflags=$(CCflags_BASE) -Ospace -zpz0
```

| Option | What it does |
| --- | --- |
| `-apcs 3/32bit/softfp` | Sums become calls to MWCCLib, not FPA instructions |
| `-jMWCCLib:,C:` | MWCCLib’s headers are found before CLib’s |
| `-zpz0` | Turns off a part of cc’s optimiser that mixes up neighbouring constants with /softfp. It must come after `-O` |
| `-Ospace` | cc 5.97 stops with an internal error on `ev_arith.c` with `-Otime -zpz0` |
| `-DMWC_FPA` (optional) | CLib’s own answers, errors and mistakes, in place of the fastest ones |

For Fireworkz, add `-DMWC_FPA` to `CCflags_BASE`. Fireworkz expects FPA to stop at an error such as 1/0; without the option, some cells can show `inf` or `nan`.

### Building it

1. Make the three changes above.
2. Run the DDE’s `!SetPaths`, then set `MWCCLib$Path`.
3. Delete the old objects. FPA and /softfp objects must not be mixed.
4. Run Fireworkz’s `configure`, then build with `amu` as usual.
5. Check the log for `Fatal` as well as `Error`, because an internal compiler error leaves the old object in place.

One file’s command comes out like this:

```
cc -o o.ev_fnsta -c -apcs 3/32bit/softfp -jMWCCLib:,C: -DMWC_FPA -I<Fireworkz$Dir>.t5
   -DFIREWORKZ -fafh -Ospace -zpz0 cmodules.c.ev_fnsta
```

The `-DMWC_FPA` program was built twice: from the makefile’s own commands in an emulator, and by `amu` with the makefile on an ARMX6. The two were the same, byte for byte. That was before CLib’s mistakes were added to the library; the program has only been linked again since, in the emulator. The sizes below are with version 0.08.

link prints about 2,650 warnings like the one below. They are harmless: cc marks each definition with its calling standard, but not each reference.

```
ARM Linker: (Warning) Code/data or FP calling standard conflict for symbol ...
```

| Build | !RunImage |
| --- | --- |
| CLib (FPA) | 1,281 KB |
| -DMWC_FPA | 1,680 KB |
| Fast | 1,571 KB |

### Testing every maths function

Fireworkz was tested in three ways, each comparing the CLib build with the two MWCCLib builds.

#### Calling the functions directly

A test program replaces Fireworkz’s `main` and calls 311 of its functions with the same arguments in each build. It writes each real number as its exact 64 bits, so a difference in the last digit shows.

```
Run mathsA out.A 100
Run mathsP out.P 100
Run mathsF out.F 100
```

| Compared with CLib (FPA), 31,100 answers | -DMWC_FPA | Fast |
| --- | --- | --- |
| Same to the last bit | 31,100 | 27,948 |
| Within 4 units in the last place | 0 | 1,248 |
| Within 1e-9 | 0 | 975 |
| Further apart | 0 | 310 |
| A different kind of answer | 0 | 619 |

That was run in the emulator with version 0.08. With 0.07, run on the Pi 4 and the ARMX6 too, 985 answers from complex functions differed with `-DMWC_FPA`. In the fast build, most of the 619 are errors in the CLib build that come out as `inf` or `nan`.

#### A sheet with known answers

The sheet has 157 formulas, each beside the right answer from SciPy. It was opened, recalculated and saved on a Pi 4 and an ARMX6.

| Build | Pi 4 | ARMX6 | Wrong |
| --- | --- | --- | --- |
| CLib (FPA) | 155 | 155 | LARGE, C_ATAN |
| -DMWC_FPA | 155 | 155 | LARGE, C_ATAN |
| Fast | 156 | 156 | LARGE |

![The maths test sheet in Fireworkz on the ARMX6](images/fireworkz-maths-armx6.png)

*Fireworkz on the ARMX6, -DMWC_FPA build: 155 of 157 right, the same as the CLib build. The last column of each formula is 1 where Fireworkz and SciPy agree.*

LARGE returns the value before the one asked for. In `cmodules/ev_fnstb.c`, `iy = y_size - k_idx` is one too high.

#### Fireworkz’s own example sheets

With version 0.07, all 17 gave the same answers in the CLib and `-DMWC_FPA` builds on both machines, apart from the time of day and the last digit of one complex angle.

![Fireworkz’s own complex numbers sheet on the Pi 4](images/fireworkz-complex-pi4.png)

*Fireworkz’s own complex numbers sheet on the Pi 4, -DMWC_FPA build.*

The Pi 4 ran all 17 on 0.07. The ARMX6 ran the complex sheet on it, and the others on the build before, which differs only in complex functions.

#### Not covered

- 41 entries in Fireworkz’s function table were tested by nothing, including AVERAGEA, MAXA, STDEVA, RANDBETWEEN, AND, OR and XOR
- Drawing, charts, layout and file conversion were not compared

### How quick its own functions are

With version 0.07 and `-DMWC_FPA`, Fireworkz’s functions ran 4.2 times quicker on a Pi 4 and 2.3 times on an ARMX6, as a geometric mean over 311 functions. The fast build was 9.7 times quicker on a Pi 4 and 5.7 times on an ARMX6. About a quarter of those functions do no maths; date and text ones run at about 0.8 times the old speed, because the build uses `-Ospace -zpz0`.

One maths function, `CONFIDENCE.T`, is about 5 times slower in the fast build, on both machines. Most of its test calls end in an error. The CLib build stops 25 of the 100 at an overflow; the fast build doesn’t stop there, and ends those 25 with Fireworkz’s own error.

## PipeDream 4

PipeDream 4 is another full DDE C desktop application with its own maths. It was built three ways: CLib (FPA), `-DMWC_FPA` and Fast. On the ARMX6, each build opened 19 of PipeDream’s example sheets, recalculated them and saved the answers as CSV to nine decimal places.

| Sheets | Result |
| --- | --- |
| 16 sheets, including Trig, Maths, Matrix, Financial and String | The same file from all three builds |
| Date | Only the clock differs |
| Statistic | Only `RAND` and `GRAND` differ, and they change on every run |
| Complex | The same from CLib and -DMWC_FPA; the asin and atan rows differ in the fast build |

![PipeDream 4 with its Trig sheet](images/pipedream-trig-fast-armx6.png)

*PipeDream 4 on the ARMX6, fast build, with its Trig sheet.*

The Complex difference is CLib’s fault. For z = 1 + i, the sheet should show atan(z) = 1.017222 + 0.402359i, and the fast build does. The CLib build shows 0.666239 + 1.061275i, which is asin(z): the same `catan` fault that Fireworkz showed. The `-DMWC_FPA` build copies it on purpose, and saves the same file as the CLib build, byte for byte.

The asin row is a mistake in the example sheet, which calls `c_atan` for the imaginary part. CLib’s wrong atan happens to hide it, so in the fast build that row shows 0.402359 where asin’s own answer is 1.061275.

The CLib build, with the wrong atan(z) in row 19:

![PipeDream 4, CLib build, with the wrong atan](images/pipedream-complex-clib-armx6.png)

The right answers, as the fast build gives them. This picture is of an earlier `-DMWC_FPA` build, from before CLib’s mistake was copied into it:

![PipeDream 4 with the right atan](images/pipedream-complex-right-armx6.png)

The Misc sheet was left out because its `ALERT` and `INPUT` cells wait for a person. PipeDream was tested as an ordinary desktop program; its work hasn’t been moved to other cores.

## smallpt, on every core

smallpt, a small ray tracer, drew the same picture 141 times quicker on a Pi 4 and 81 times quicker on an ARMX6 with MWCCLib and MWC than with CLib. It is [c-smallpt](https://github.com/matt77hias/c-smallpt), drawn here at 256 by 192 with 4 samples a pixel.

| Build, 4 samples a pixel | Cores | Pi 4 | ARMX6 |
| --- | --- | --- | --- |
| CLib (FPA) | 1 | 155.16 s | 272.09 s |
| -DMWC_FPA | 1 | 9.00 s | 29.74 s |
| Fast | 1 | 4.25 s | 13.50 s |
| -DMWC_FPA, with MWC | 4 | 2.34 s | 7.80 s |
| Fast, with MWC | 4 | 1.10 s | 3.38 s |

All ten pictures are the same, byte for byte, CLib’s included. The table is from the last run on each machine. The ARMX6’s times vary: over four runs on 30 December, the fast build took from 12.65 s to 14.20 s on one core. The first and quickest was probably at a higher clock speed.

All the times above are for 4 samples a pixel, which makes a grainy picture. The one below was drawn with 200 samples a pixel, which is 50 times the work. The fast build with MWC, on four cores, took 54.50 s to draw it on the Pi 4 and 167.60 s on the ARMX6. Both machines drew exactly the same picture.

The CLib build wasn’t run at 200 samples, because it would take hours. Going by the table, it would need about 2 hours 10 minutes on the Pi 4 and 3 hours 47 minutes on the ARMX6.

![smallpt’s picture at 200 samples a pixel](../examples/smallpt/smallpt.png)

### Step 1: MWCCLib, in the makefile

The floating point has to go first, because a worker core has no FPEmulator. In `examples/smallpt`, after !SetPaths and with `MWCCLib$Path` set:

```
cc -c -apcs 3/32bit -Otime -IC: -o o.mwcjobs c.mwcjobs
cc -c -c99 -Dinline=static -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -o o.smallptm c.smallptm
link -aif -o smallptm o.smallptm o.mwcjobs MWCCLib:o.MWCCLib
```

### Step 2: make the loop’s body a function

The loop over rows becomes a function that draws one row. What it needs goes in a struct:

```c
typedef struct { unsigned int nb_samples, w, h; Vector3 eye, gaze, cx, cy; Vector3* Ls; } Scene;

static void render_row(void* arg, int y) {
    const Scene* const s_ = arg;
    ...the old loop's body, unchanged...
}
```

### Step 3: hand the rows to MWC

```c
Scene scene = { nb_samples, w, h, eye, gaze, cx, cy, Ls };
mwcj_job* job = mwcj_start(render_row, &scene, h, 0);
const int failed = !job || mwcj_wait(job) != 0;
if (job) mwcj_end(job);
```

The same program still runs without MWC; core 0 then does all the rows.

### Rules for code on a worker core

- Compile all of it with `/softfp`. One FPA instruction stops the job
- Sums, maths functions and `<fenv.h>` are fine there; `malloc`, `printf` to a file and other file work are not
- No two rows may write to the same memory
- Stay within the thread’s stack, 16 KB by default, of which 15 KB is yours

MWCCLib’s own test on the worker cores, `test/cltest`, passes on the Pi 4 and the ARMX6 in both builds: 64 of 64 groups of answers are the same as on core 0.

cc has no nameless structs, so `Vector3` lost its `raw[3]` view in every build, CLib’s included.

## GenANN

[GenANN](https://github.com/ZFPSystems/genann) trains small neural networks. This is its RISC OS port, by Paolo Fabio Zaino. The library’s own source is unchanged; only its test program needed an include path and two file names changed. Twelve networks were trained on the well-known iris data, first on core 0 and then on MWC’s three workers, each taking one network at a time. The CLib build trains on core 0 only.

GenANN passes all 521,556 of its own tests in all three builds. With `-DMWC_FPA` its trained networks are the same as CLib’s, bit for bit. The times are under [How quick they are](#how-quick-they-are).

## Lua, cJSON and zlib

These three were built with only the compiler’s options and the library changed. Each was compared with its own CLib build.

| Program | What it exercises | Outcome with -DMWC_FPA |
| --- | --- | --- |
| Lua 5.4.7 | setjmp, printf, strtod, the heap, coroutines | 25 of its 30 test files pass, the same 25 as with CLib in the emulator; the same 25 on the ARMX6 |
| cJSON 1.7.19 | Numbers to text and back, strings, the heap | Same bytes; emulator |
| zlib | Whole numbers and memory only | Same bytes at every level and strategy; emulator |

Lua’s other five test files stop at the same line in the CLib build. Lua also has one added line in all three builds, `feholdexcept`, so that 1/0 isn’t an error.

Lua gives the same output on the Pi 4 as on the ARMX6, in all three builds. After Lua’s runs on the machines, two small faults were put right in the library, in cproj and in printf’s %a. The two fixes themselves were tested in the emulator only.

ROOL’s DDE examples are still to be tested.

## How quick they are

The Pi 4 ran at 1800 MHz and the ARMX6 at 852 MHz.

### Whole programs

| Program | Machine | CLib (FPA) | -DMWC_FPA | Fast | -DMWC_FPA, with MWC | Fast, with MWC |
| --- | --- | --- | --- | --- | --- | --- |
| Mandelbrot, 640 by 480, 3 workers | Pi 4 | 11.91 s | 0.88 s | 0.80 s | 0.30 s | 0.27 s |
| Mandelbrot, 640 by 480, 3 workers | ARMX6 | 26.06 s | 2.65 s | 2.06 s | 0.86 s | 0.67 s |
| GenANN, 12 networks, 100 loops, 3 workers | Pi 4 | 9.42 s | 0.39 s | 0.39 s | 0.13 s | 0.12 s |
| GenANN, 12 networks, 100 loops, 3 workers | ARMX6 | 18.00 s | 1.37 s | 1.04 s | 0.46 s | 0.34 s |
| smallpt, 4 cores | Pi 4 | 155.16 s | 9.00 s | 4.25 s | 2.34 s | 1.10 s |
| smallpt, 4 cores | ARMX6 | 272.09 s | 29.74 s | 13.50 s | 7.80 s | 3.38 s |

The first three times in each row are on core 0 alone. The number of workers or cores is for the two “with MWC” columns.

Mandelbrot is a short test program of our own, in `test/mandel.c`. All the MWCCLib programs here were built with version 0.08, and everything was timed on 31 December. “4 cores” is core 0 and MWC’s three workers; “3 workers” leaves core 0 out. With CLib, Mandelbrot can’t run on the workers: the job fails.

### Single functions

The fast build’s maths functions are about 75 times quicker than CLib’s on a Pi 4 and 31 times on an ARMX6, as a geometric mean over 63 functions. Both machines ran the same test programs on 31 December, with version 0.08.

| Times quicker than CLib (FPA) | Pi 4, -DMWC_FPA | Pi 4, Fast | ARMX6, -DMWC_FPA | ARMX6, Fast |
| --- | --- | --- | --- | --- |
| Sums and conversions (11) | 35× | 39× | 14× | 16× |
| Maths functions (63) | 9.3× | 75× | 4.5× | 31× |
| printf, scanf, strtod (5) | 3.0× | 3.0× | 1.6× | 1.6× |

Each time below is for a whole line such as `vd = x + y`, with its load and store. The load and store are included because with FPA they trap as well.

| Function | Pi 4, CLib (FPA) | Pi 4, -DMWC_FPA | Pi 4, Fast | ARMX6, CLib (FPA) | ARMX6, -DMWC_FPA | ARMX6, Fast |
| --- | --- | --- | --- | --- | --- | --- |
| add | 296 ns | 8 ns | 8 ns | 534 ns | 30 ns | 27 ns |
| multiply | 286 ns | 8 ns | 8 ns | 515 ns | 32 ns | 27 ns |
| divide | 372 ns | 9 ns | 9 ns | 744 ns | 55 ns | 37 ns |
| sqrt | 839 ns | 17 ns | 17 ns | 1,259 ns | 43 ns | 69 ns |
| sin | 6,256 ns | 1,068 ns | 48 ns | 9,460 ns | 3,662 ns | 210 ns |
| exp | 5,341 ns | 1,183 ns | 26 ns | 8,545 ns | 3,967 ns | 119 ns |
| log | 6,104 ns | 1,755 ns | 30 ns | 9,766 ns | 5,798 ns | 134 ns |
| pow | 13,428 ns | 2,975 ns | 74 ns | 21,362 ns | 9,766 ns | 315 ns |
| atan2 | 8,545 ns | 2,060 ns | 93 ns | 14,038 ns | 6,561 ns | 277 ns |
| tgamma | 31,738 ns | 5,493 ns | 219 ns | 53,711 ns | 18,311 ns | 954 ns |
| hypot | 1,755 ns | 916 ns | 52 ns | 2,976 ns | 2,747 ns | 200 ns |
| sqrtf | 362 ns | 515 ns | 22 ns | 725 ns | 1,526 ns | 62 ns |
| strtod | 3,510 ns | 1,106 ns | 382 ns | 4,883 ns | 3,357 ns | 1,259 ns |
| sprintf %g | 3,815 ns | 782 ns | 2,365 ns | 5,493 ns | 2,441 ns | 7,019 ns |
| sprintf %d | 219 ns or less | 172 ns | 172 ns | 820 ns | 820 ns | 820 ns |

MWCCLib is slower than CLib in two of these:

- `sprintf` with `%g` in the fast build on the ARMX6, because it works out every digit exactly
- `sqrtf` with `-DMWC_FPA`, on both machines

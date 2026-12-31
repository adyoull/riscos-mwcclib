<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# MWCCLib: quick floating point for DDE C programs

MWCCLib makes `float` and `double` much quicker in C programs built with ROOL's DDE for RISC OS. It uses the processor's own floating-point unit, VFP, in place of FPA, which RISC OS has to emulate. **You change the makefile, not the source.** The exception is some code with complex numbers, because of faults in the compiler.

**There's an FPA compatibility mode.** If your program relies on the exact answers or errors that FPA gives, add `-DMWC_FPA` when you compile. It still runs on VFP, so it's still much quicker.

With [MWC](https://github.com/adyoull/riscos-mwc), your program can also share floating-point work among the processor's other cores: [worked example 4](docs/DEVELOPER-GUIDE.md#worked-example-4-using-the-worker-cores) shows how. MWCCLib doesn't need MWC.

- **Version:** 0.08 (31 December 2026). [What's changed](CHANGELOG.md).
- **Download:** the zip from [the releases page](https://github.com/adyoull/riscos-mwcclib/releases). It keeps the RISC OS file types.
- **Start here:** [the developer guide](docs/DEVELOPER-GUIDE.md), with a quick start and six worked examples.
- **Does it work?** [Real programs built with MWCCLib](docs/REAL-PROGRAMS.md): Fireworkz, PipeDream 4, smallpt, GenANN, Lua, cJSON and zlib, with every test.

## How quick is it?

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/chart-programs-pi4-dark.svg">
  <img src="docs/images/chart-programs-pi4.svg" alt="On a Pi 4 the fast build runs 15 to 83 times quicker than CLib on one core">
</picture>

Each dot is a time, and further left is quicker. CLib (FPA) is the ordinary build, linked with `C:o.stubs`. The other two are built with MWCCLib: `-DMWC_FPA` is FPA compatibility mode, which gives CLib's own answers, and Fast is usually the quickest. [The guide](docs/DEVELOPER-GUIDE.md#performance) has the ARMX6's chart, and single functions. The Pi 4 ran at 1800 MHz, and the ARMX6 at 852 MHz.

What the programs do:

- **Square roots:** two million of them.
- **Area of exp(-x²):** the area under a curve, with four million `exp` calls.
- **Mandelbrot:** a picture of 640 by 480.
- **GenANN:** trains 12 small neural networks, going over its data 100 times.
- **smallpt:** a ray-traced picture of 256 by 192, with 4 samples a pixel.

"4 cores" is core 0 and MWC's three workers, and "3 workers" leaves core 0 out. CLib's time is always for one core.

## It works in real programs

Two large desktop programs were built with MWCCLib, and their answers compared with the ordinary build's: [every test and result](docs/REAL-PROGRAMS.md). Fireworkz needed only three lines of its makefiles changed.

Fireworkz (221 C files) on an ARMX6, with a sheet that checks 157 formulas against SciPy. This is the `-DMWC_FPA` build, with version 0.07: 155 are right, the same as the ordinary build. The fast build gets 156.

![Fireworkz on an ARMX6, with the maths test sheet](docs/images/fireworkz-maths-armx6.png)

PipeDream 4 on an ARMX6, fast build with version 0.07, with its own Trig sheet:

![PipeDream 4 on an ARMX6, with its Trig sheet](docs/images/pipedream-trig-fast-armx6.png)

## Using it

```
Set MWCCLib$Path ADFS::HardDisc4.$.Dev.MWCCLib.MWCCLib.
cc -c -c99 -Otime -zpz0 -apcs 3/32bit/softfp -jMWCCLib:,C: -o o.prog c.prog
link -aif -o prog o.prog MWCCLib:o.MWCCLib
```

Delete all your old object files first: a mixture links without an error and gives wrong answers. `MWCCLib:CheckObjs o` looks through your `o` directory and names any that still use FPA.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/which-dark.svg">
  <img src="docs/images/which.svg" alt="Leave a program alone if it does little floating point, and none on a worker core; use -DMWC_FPA if it needs CLib's own answers; otherwise use Fast">
</picture>

If your program must give exactly the answers it gave before, or relies on 1/0 stopping it, use FPA compatibility mode: add `-DMWC_FPA`. It copies CLib's mistakes too, on purpose.

## How it works

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/sum-dark.svg">
  <img src="docs/images/sum.svg" alt="A multiplication with CLib traps to FPEmulator, on core 0 only; with MWCCLib it's one VFP instruction, on any core, and far quicker">
</picture>

The Shared C Library in the ROM isn't changed. MWCCLib is linked into your program, and answers only the floating-point calls:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/calls-dark.svg">
  <img src="docs/images/calls.svg" alt="Which calls MWCCLib answers itself, and which go on to the Shared C Library">
</picture>

## Machines

| Machine | What happens |
| --- | --- |
| Pi 2 and later, ARMX6, Titanium | Everything is VFP, on any core. Tested on a Pi 4 and an ARMX6 |
| Iyonix, StrongARM Risc PC, Pi 1 and Zero | Sums are done in whole numbers, and maths functions are CLib's (with `-DMWC_FPA`, most are in whole numbers too). Tested in emulators only |
| ARM610, ARM710, A7000 | Won't run |

Programs must be recompiled. It can't speed up one that you only have as a binary.

## What's here

| Folder | What it is |
| --- | --- |
| `MWCCLib` | The library, ready built, with its headers, source, `ReadMe` and `BuildLib`, and `CheckObjs`, which finds objects that still use FPA |
| `docs` | The developer guide, how accurate it is, and the real programs built with MWCCLib |
| `examples` | The guide's six examples, and smallpt, a ray tracer on every core |
| `test`, `results` | The tests, and what they gave |
| `make` | The scripts that make some of the library's source |

A clone has RISC OS file types on the ends of names, such as `MWCCLib,ffd`. The zip has them as real file types, so use that on RISC OS.

## Licence

Copyright © 2026 Andrew Youll. MIT licence ([`LICENSE`](LICENSE)). Parts of the library come from other projects and keep their own licences. Your program should carry these files too:

| From | Licence |
| --- | --- |
| ROOL's RISC_OSLib | [Apache 2.0](MWCCLib/LICENSE-RISC_OSLib) |
| musl | [MIT](MWCCLib/LICENSE-musl) |
| LLVM | [Apache 2.0 with exceptions](MWCCLib/LICENSE-LLVM) |
| FPEmulator | [BSD](MWCCLib/LICENSE-FPEmulator) |
| GCC's libgcc (about 1 KB) | [GPL 3](https://www.gnu.org/licenses/gpl-3.0.html) with the [GCC Runtime Library Exception](MWCCLib/LICENSE-libgcc) |

[`PROVENANCE.md`](PROVENANCE.md) says which version of each, and which files it's in.

smallpt ([MIT](examples/smallpt/LICENSE)) and GenANN ([zlib](test/genann-kit/LICENSE-GenANN)) are here only as an example and a test. The iris data in GenANN's folder is by R. A. Fisher, from the [UCI Machine Learning Repository](https://doi.org/10.24432/C56C76) (CC BY 4.0).

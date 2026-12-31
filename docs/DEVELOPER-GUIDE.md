<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# MWCCLib developer guide

## What MWCCLib does

MWCCLib makes floating point much quicker in C programs built with ROOL’s DDE. It uses the processor’s own floating-point unit, VFP, in place of FPA, which RISC OS has to emulate. You change the makefile, not the source. The one exception is some code with complex numbers, because of faults in the compiler: see worked example 5.

- **Speed:** in the fast build, maths functions such as sin run about 75 times quicker than CLib’s on a Pi 4 and 31 times on an ARMX6, on average.
- **FPA compatibility mode:** add `-DMWC_FPA` when you compile, and your program gets CLib’s own answers and errors. It still runs on VFP, so it’s still much quicker.
- **More than one core:** your program can do floating point on every core, with MWC. FPA only works on core 0.
- **Nothing to replace on the machine:** the Shared C Library stays as it is. MWCCLib takes the place of `C:o.stubs` when you link.

Use it when your program does real floating-point work, or needs `float` or `double` on a worker core. A program that only uses whole numbers gains nothing from it.

Version 0.08 was built with Norcroft C 5.97, and the same files were run on a Pi 4 and an ARMX6, both with MWC 1.34. Version 0.07 was also tested with C 5.92 on the Pi 4. This guide is for version 0.08. The number goes up by 0.01 with every build, and it’s on the first line of the library’s ReadMe.

### Where to start

- **To try it:** [Quick start](#quick-start) builds and runs a small example.
- **To convert a program you have:** [Moving an existing makefile over](#moving-an-existing-makefile-over), then [Checking your port](#checking-your-port-against-the-clib-build).
- **To choose between speed and exactly the old answers:** [Fast, or CLib’s own answers](#fast-or-clibs-own-answers).
- **To use the other cores:** [Worked example 4](#worked-example-4-using-the-worker-cores).
- **If something goes wrong:** [Troubleshooting](#troubleshooting).

### Words used in this guide

| Word | What it means |
| --- | --- |
| FPA | The kind of floating point that the DDE’s compiler normally uses. Today’s machines have no FPA chip, so the FPEmulator module works out each instruction |
| VFP | The floating-point unit built into newer ARM processors |
| CLib (FPA) | The ordinary build: linked with `C:o.stubs`, so its maths is done by CLib and FPA |
| Fast | The quickest build with MWCCLib |
| `-DMWC_FPA` | FPA compatibility mode: the build with MWCCLib that gives CLib’s own answers |
| MWC, worker core | MWC is the module that runs work on the processor’s other cores, the worker cores. RISC OS itself runs on core 0. MWCCLib doesn’t need MWC |
| Stubs | The small library that joins your program to the C library in the ROM |
| Sum | Any +, -, \* or /, or a compare, on a float or double |
| Trap | The processor stops at an instruction it doesn’t have, and a module does the work instead |
| VFPv3 | The version of VFP that MWCCLib needs to be quick. The Pi 2 and later, ARMX6 and Titanium have it |
| APCS | The rules for how functions pass values to each other. The -apcs option chooses a version of them |

## Quick start

You need ROOL’s DDE and the MWCCLib zip, from [its releases page](https://github.com/adyoull/riscos-mwcclib/releases). Make a folder called MWCCLib and unpack the download into it. Inside you’ll find another folder called `MWCCLib`, with `c`, `h`, `o` and `ReadMe` in it. That inner one is the library. Nothing is installed in `!Boot`, and the programs you give out need no extra files.

1. Double-click `!SetPaths` in the DDE, so that `C:` works.
2. Press Ctrl-F12 to open a task window.
3. Type these commands, with your own path in the first two. The dot on the end of the first one matters.

```
Set MWCCLib$Path ADFS::HardDisc4.$.Dev.MWCCLib.MWCCLib.
Dir ADFS::HardDisc4.$.Dev.MWCCLib.examples.guide.1-first
WimpSlot -min 8000K -max 8000K
cc -c -c99 -Otime -zpz0 -apcs 3/32bit/softfp -jMWCCLib:,C: -o o.first c.first
link -aif -o first o.first MWCCLib:o.MWCCLib
Run first
```

The program prints pi and the time it took. The linker’s “calling standard” warnings are expected. For a program of your own, put its name in place of `first`.

These are the options that matter. Of the others, `-c` compiles without linking, `-c99` allows C99, and `-aif` makes an ordinary RISC OS program.

| Option | What it does |
| --- | --- |
| `-apcs 3/32bit/softfp` | Makes cc call functions for sums, in place of FPA instructions |
| `-jMWCCLib:,C:` | Finds MWCCLib’s headers before the DDE’s. It must be `-j`: with `-I`, cc would use its own copies of the standard headers |
| `-zpz0` | Turns off an optimisation that goes wrong with `/softfp`. It must come after any `-O` option, which turns it back on |
| `MWCCLib:o.MWCCLib` | Takes the place of `C:o.stubs` in the link |

`-Otime` is optional, and doesn’t help every program. In a separate test of the fast build on one core, GenANN, a neural network library, ran about 3% slower with it on a Pi 4 and 5% slower on an ARMX6. Time your program both ways, and keep `-zpz0` in both.

To rebuild the library itself, run `BuildLib` in its folder.

## Moving an existing makefile over

Two lines change in most makefiles: the options for cc, and the libraries for link. Take out the lines marked -, and put in the ones marked +, without the signs. Keep any other folders that your `-I` had, such as `@`.

```diff
-CFLAGS = -c -c99 -apcs 3/32bit -Otime -IC:
+CFLAGS = -c -c99 -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0
-LIBS   = o.mylib C:o.stubs
+LIBS   = o.mylib MWCCLib:o.MWCCLib
```

- **Delete the old object files first.** `amu` doesn’t know that the options changed, and a mixture links without an error and gives wrong answers. The linker’s usual warnings don’t tell you about it: worked example 2 shows what happens. The object files are in your `o` directory; keep any library there that you can’t rebuild.
- **Check before you link.** `MWCCLib:CheckObjs o` names every object file in your `o` directory that still uses FPA. Give it your libraries too: [Finding objects that still use FPA](#finding-objects-that-still-use-fpa) shows how.
- **Compile your own libraries this way too,** if any function in them takes, returns or works with `float` or `double`. They go before `MWCCLib:o.MWCCLib` in the link.
- **Libraries that use only whole numbers are fine as they are.** That covers WimpLib, Toolbox libraries and most others, but check anything you only have as an object file.
- **If cc stops with an internal error,** such as “corrupted register”, use `-Ospace` in place of `-Otime`, with `-zpz0` still last. One of Fireworkz’s files needed that, so its makefile uses it for all of them.
- **`C:o.stubs` isn’t needed.** If your makefile insists on it, put it after MWCCLib. Before it, the linker says “multiply defined”.

Two large programs, the Fireworkz document processor (221 C files) and the PipeDream 4 spreadsheet, were built this way. [Real programs built with MWCCLib](REAL-PROGRAMS.md) has the test results for these and others, and the exact changes for Fireworkz.

## Fast, or CLib’s own answers

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/which-dark.svg">
  <img src="images/which.svg" alt="Leave a program alone if it does little floating point, and none on a worker core; use -DMWC_FPA if it needs CLib's own answers; otherwise use Fast">
</picture>

Start with the fast build. The other one is FPA compatibility mode: add `-DMWC_FPA` only if your program has to give exactly the answers it gave before, or relies on errors such as 1/0 stopping it.

|  | -DMWC_FPA | Fast |
| --- | --- | --- |
| Answers | The same as CLib, with a few rare exceptions | Right to the last digit or two |
| CLib’s mistakes | **Copied on purpose** | Right |
| 1/0 | Stops the program with SIGFPE | Gives infinity |
| `log(-1)` | -DBL_MAX, as CLib | NaN |
| `HUGE_VAL` | DBL_MAX, as CLib | Infinity |
| `errno` | Set | Set |
| Size | Adds about 110 KB more than Fast | Adds about 45 KB to 105 KB in this guide’s worked examples |

SIGFPE is C’s signal for a floating-point error. DBL_MAX is the largest `double`, about 1.8E308.

It’s one library and one link line. You choose when you compile:

```
cc -c -c99 -DMWC_FPA -Otime -zpz0 -apcs 3/32bit/softfp -jMWCCLib:,C: -o o.prog c.prog
```

The choice is for the whole program. If any one file has `-DMWC_FPA` and includes one of MWCCLib’s headers, all of the program gets CLib’s answers.

## How it works

### Building

With `/softfp`, cc turns every `float` or `double` sum into a call to a small function. MWCCLib supplies those functions, along with the maths, `printf` and `scanf`, and CLib’s stubs.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/program-dark.svg">
  <img src="images/program.svg" alt="The options for cc and link before, with CLib, and after, with MWCCLib">
</picture>

### One sum

An FPA instruction stops the processor and is worked out by FPEmulator, which only runs on core 0. MWCCLib’s version is a call and one VFP instruction, on whichever core is running.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/sum-dark.svg">
  <img src="images/sum.svg" alt="A multiplication with CLib traps to FPEmulator, on core 0 only; with MWCCLib it’s one VFP instruction, on any core, and far quicker">
</picture>

### Starting up

Before `main`, MWCCLib looks at the machine and at how the program was built, and picks the routines to use, once. Your program calls nothing to set this up.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/start-dark.svg">
  <img src="images/start.svg" alt="A table: what does the sums and maths, with and without VFPv3, in the Fast and -DMWC_FPA builds">
</picture>

### Which library answers each call

Floating-point calls stay inside your program. Everything else, such as `malloc` and files, still goes to the Shared C Library in the ROM.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/calls-dark.svg">
  <img src="images/calls.svg" alt="Which calls MWCCLib answers itself, and which go on to the Shared C Library">
</picture>

### MWCCLib compared with CLib

MWCCLib exports the same names as CLib, so your source still calls `sin`, `printf` and `strtod`. It has its own copy of CLib’s stubs, made from ROOL’s source, in which the floating-point entries have new names such as `__clib_sin`. That leaves the plain names free for MWCCLib’s own functions.

**`setjmp` and `longjmp`** go to CLib on core 0. CLib’s save FPA registers, so they can’t run on a worker core: there, MWCCLib does the job itself. Your `float` and `double` variables are in ordinary registers or on the stack, so nothing is lost. `_kernel_init` and `_kernel_system` use FPA too, but only ever run on core 0.

Its headers are CLib’s own with a small block added for `/softfp`. A program built the ordinary way with them is unaffected.

|  | CLib (FPA) | -DMWC_FPA | Fast |
| --- | --- | --- | --- |
| A double sum | FPA instruction, trapped by FPEmulator | A call to a VFP instruction, with FPA’s errors | A call to a VFP instruction |
| sin, exp, pow | FPA instructions, trapped | FPA’s own methods on VFP | musl’s methods on VFP |
| Answers | CLib’s | The same bits as CLib, with a few rare exceptions | Right to the last digit or two |
| 1/0 | Stops the program | Stops the program | Infinity |
| printf and strtod digits | 17, and the last ones can be wrong | As CLib | Right to 18 digits (printf); strtod exact |
| On MWC’s worker cores | Stops: no FPEmulator there | Works | Works |
| Without VFPv3 | FPA | Whole numbers for sums and most maths functions | Whole-number sums; maths functions are CLib’s |
| Files, heap, strings | CLib in the ROM | CLib in the ROM | CLib in the ROM |

## Performance

The six charts read the same way. Each dot is a time, and further left is quicker. CLib (FPA) is the ordinary build; `-DMWC_FPA` and Fast are the two builds with MWCCLib. The columns give the same times, with how many times quicker than CLib each one was. Where `-DMWC_FPA` and Fast took nearly the same time, `-DMWC_FPA` is the ring round the Fast dot. Where CLib and `-DMWC_FPA` did, CLib is the ring.

**The two machines ran at different clock speeds:** the Pi 4 at 1800 MHz and the ARMX6 at 852 MHz, the ARMX6’s read before and after the runs, and the Pi 4’s on the evening before. That’s one reason why the ARMX6’s times are longer. The other is its older processor, a Cortex-A9 against the Pi 4’s Cortex-A72. Compare the builds on one machine, not one machine with the other.

### Whole programs

This is what each program does in the charts:

- **Square roots:** worked example 1, with two million square roots.
- **Area of exp(-x²):** worked example 4, with four million sums and `exp` calls.
- **Mandelbrot:** draws the well-known fractal at 640 by 480.
- **GenANN:** trains 12 small neural networks, going over its data 100 times.
- **smallpt:** a ray tracer, which draws a scene by following rays of light. The picture is 256 by 192, with 4 samples a pixel.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-programs-pi4-dark.svg">
  <img src="images/chart-programs-pi4.svg" alt="On a Pi 4 the fast build runs 15 to 83 times quicker than CLib on one core">
</picture>

*Timed on a Pi 4, 31 December 2026.*

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-programs-armx6-dark.svg">
  <img src="images/chart-programs-armx6.svg" alt="On an ARMX6 the fast build runs 13 to 47 times quicker than CLib on one core">
</picture>

*Timed on an ARMX6, 31 December 2026.*

- “One core” is core 0. “4 cores” is core 0 and MWC’s three workers; “3 workers” leaves core 0 out.
- CLib’s time is always for one core, in the rows for more cores too, because FPA can’t run on the others.
- All the MWCCLib builds were made with this version of the library.
- The clock counts in 0.01 s, so the shortest times are rough.

MWC lowers the ARMX6’s clock while any program has MWC threads: to 852 MHz from MWC 1.35, and to 948 MHz with 1.27. This one was set to 852 MHz. Without them it can run at 1020 MHz, so its times can vary between runs. Compare times taken together.

How much you gain depends on what the program does. Programs full of `exp`, `sin` and `pow` gain most from the fast build, because `-DMWC_FPA` has to follow FPA’s own methods step by step. Programs that mostly add, multiply and take square roots gain about as much from either on the Pi 4, and up to about a quarter less from `-DMWC_FPA` on the ARMX6.

### Single calls

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-calls-pi4-dark.svg">
  <img src="images/chart-calls-pi4.svg" alt="On a Pi 4 the fast build runs sin 131 times quicker than CLib">
</picture>

*Timed on one core of a Pi 4, 31 December 2026. Each time includes fetching the numbers from memory and storing the answer.*

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-calls-armx6-dark.svg">
  <img src="images/chart-calls-armx6.svg" alt="On an ARMX6 the fast build runs sin 45 times quicker than CLib">
</picture>

*Timed on one core of an ARMX6, 31 December 2026. Each time includes fetching the numbers from memory and storing the answer.*

A few calls aren’t quicker than CLib’s:

- **`sprintf` with `%g` or `%.15g`** is slower in the fast build on the ARMX6, because it works out every digit exactly.
- **`sqrtf`** is slower with `-DMWC_FPA`, on both machines.
- **`csqrt` and dividing complex numbers** take about as long as CLib’s with `-DMWC_FPA` on one core of the ARMX6. On four cores they’re over 4 times quicker: see the next section.
- **`sprintf` with `%d`** takes the same time on the ARMX6, and is no slower on the Pi 4.

Only `sprintf` with `%g` is in the charts. The times for `sqrtf` and `sprintf` are in [Real programs built with MWCCLib](REAL-PROGRAMS.md#single-functions). To time them yourself, use `speed` in the `test` folder.

### Complex numbers, on one core and four

With `-DMWC_FPA`, complex numbers follow CLib’s own steps, some in FPA’s extended precision, which takes time. That’s why they gain less than ordinary sums. But they work on MWC’s worker cores, and CLib’s can’t.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-complex-pi4-dark.svg">
  <img src="images/chart-complex-pi4.svg" alt="On a Pi 4, complex numbers with -DMWC_FPA on four cores are 6 to 37 times quicker than CLib">
</picture>

*Timed on a Pi 4, 31 December 2026.*

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/chart-complex-armx6-dark.svg">
  <img src="images/chart-complex-armx6.svg" alt="On an ARMX6, complex numbers with -DMWC_FPA on four cores are 4 to 15 times quicker than CLib">
</picture>

*Timed on an ARMX6, 31 December 2026.*

The times for `csqrt`, `clog`, `cexp` and `casin` include one small sum, such as adding 2.

- **Four cores do about four times as much,** in both builds, and the answers were the same to the last bit as on one core.
- **One sum on its own is no quicker.** The gain comes from having many to do, and sharing them out as in [worked example 4](#worked-example-4-using-the-worker-cores).
- **If you don’t need CLib’s exact answers, use the fast build.** On one core it’s as quick as `-DMWC_FPA` on four, or quicker.
- **In version 0.07,** multiplying and dividing with `-DMWC_FPA` took about a tenth of the time they do now, but some answers weren’t CLib’s.

To time them yourself, use `cxcores.c` in the `test` folder. It needs `mwcjobs`, from worked example 4.

## The worked examples

The full source of all six is in the download, in `examples/guide`. Run `BuildAll` there to build them, after !SetPaths and the Set MWCCLib$Path line from Quick start. It builds example 2 with MakeMWC only. The listings below show only the parts that matter.

## Worked example 1: a small maths program

This finds pi from the area of a quarter circle, with two million square roots. The source is the same for all three builds.

```c
#include <stdio.h>
#include <math.h>
#include <time.h>

int main (void)
{
  const int n = 2000000;
  double sum = 0, x;
  clock_t start = clock ();
  int i;
  for (i = 0; i < n; i++)               /* the area of a quarter circle, times 4 */
  {
    x = (i + 0.5) / n;
    sum += sqrt (1 - x * x);
  }
  printf ("pi is about %.12f (off by %.1e)\n", 4 * sum / n, 4 * sum / n - acos (-1.0));
  printf ("exp (1) = %.17g, sin (1) = %.17g\n", exp (1), sin (1));
  printf ("%.2f seconds\n", (double) (clock () - start) / CLOCKS_PER_SEC);
  return 0;
}
```

The three builds:

```
| CLib (FPA)
cc -c -c99 -apcs 3/32bit -Otime -IC: -o o.firstA c.first
link -aif -o firstA o.firstA C:o.stubs

| -DMWC_FPA
cc -c -c99 -DMWC_FPA -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -o o.firstP c.first
link -aif -o firstP o.firstP MWCCLib:o.MWCCLib

| Fast
cc -c -c99 -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -o o.firstF c.first
link -aif -o firstF o.firstF MWCCLib:o.MWCCLib
```

All three print the same answers, on a Pi 4 and an ARMX6:

```
pi is about 3.141592653712 (off by 1.2e-10)
exp (1) = 2.7182818284590451, sin (1) = 0.8414709848078965
```

Only the time changes. This is on one core:

| Build | Pi 4 | ARMX6 |
| --- | --- | --- |
| CLib (FPA) | 2.81 s | 5.25 s |
| -DMWC_FPA | 0.11 s | 0.39 s |
| Fast | 0.10 s | 0.37 s |

## Worked example 2: a makefile project with its own library

`Report` prints the mean and deviation of some temperatures. The sums are in a second file, `c.stats`, whose functions return `double`:

```c
double mean (const double *a, int n)
{
  double t = 0; int i;
  for (i = 0; i < n; i++) t += a[i];
  return t / n;
}
```

This is `MakeMWC`, the new makefile, in `examples/guide/2-makefile`. `MakeFPA`, beside it, is the old one. Only the `CFLAGS` and `LIBS` lines are different:

```makefile
CC      = cc
CFLAGS  = -c -c99 -depend !Depend -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -I@
LIBS    = o.stats MWCCLib:o.MWCCLib

Report: o.report $(LIBS)
        link -aif -o $@ o.report $(LIBS)

o.report: c.report h.stats
        $(CC) $(CFLAGS) -o $@ c.report
o.stats: c.stats h.stats
        $(CC) $(CFLAGS) -o $@ c.stats
```

It was `-apcs 3/32bit -Otime -IC:,@` and `o.stats C:o.stubs` before. If you’ve built it with MakeFPA, delete its two object files first. Then run the new makefile:

```
Delete o.report
Delete o.stats
amu -f MakeMWC
```

Both builds print `mean 20.833, deviation 1.869`.

### What happens if one object is missed

With `o.stats` left over from the CLib build and `o.report` compiled for MWCCLib, the program links and runs. It prints this:

```
mean 0.000, deviation 1.869
```

The old `mean`, compiled for FPA, leaves its answer in an FPA register, and the caller looks in r0 and r1. The linker gives no warning about `mean`, so delete every object when you change over.

### Finding objects that still use FPA

`CheckObjs` comes with MWCCLib from version 0.08, in the same folder as `ReadMe`. Give it object files, libraries or directories:

```
*MWCCLib:CheckObjs o
o.stats: 13 FPA instructions, first in mean
2 object files checked: 1 still uses FPA. Compile it again before you link with MWCCLib
```

- **It gives a return code:** 0 if there’s no FPA, 1 if there is, and 2 if it couldn’t check something, whatever else it found.
- **In a library,** it names each member that uses FPA. That does no harm if your program doesn’t use that member. If it does, the member must not pass a `float` or `double` to or from your program, or call a maths function, `atof` or `strtod` itself. Some of the DDE’s own libraries have a few of these: RISC_OSLib’s font selector calls `atof`, so it needs recompiling. Don’t call one from a worker core.
- **It only reads object files and libraries,** not finished programs. Those always have some FPA code in them: MWCCLib’s own, for machines without VFP.
- **It can’t see a missing `-zpz0`,** so check that in the makefile.

To check on every build, put it in the makefile, before the link. If it finds any FPA, `amu` stops there. Leave out any library that you’ve already checked and know is safe:

```makefile
Report: o.report $(LIBS)
        MWCCLib:CheckObjs o.report $(LIBS)
        link -aif -o $@ o.report $(LIBS)
```

To see the instructions themselves, use `decaof -c`, from the DDE. Look for instructions such as `LDFD`, `ADFD`, `MVFD` and `DVFD`:

```
*decaof -c o.stats
  0x00001c:  ed93b100  .... : LDFD     f3,[r3]
  0x000020:  ee030180  .... : ADFD     f0,f3,f0
```

An object compiled for MWCCLib has calls such as `BL _dadd` there instead.

## Worked example 3: handling floating-point errors

Errors are the main thing that behaves differently between the fast build and CLib. This example tries 1/0 twice, and then two maths functions that fail.

```c
static jmp_buf back;
static void stopped (int sig) { sig = sig; signal (SIGFPE, stopped); longjmp (back, 1); }

static double divide (double a, double b) { return a / b; }

int main (void)
{
  volatile double x;
  fenv_t env;

  /* 1: let it happen. FPA stops the program here; signal catches that */
  signal (SIGFPE, stopped);
  if (setjmp (back) == 0) { x = divide (1, 0); printf ("1/0 went on: %s\n", kind (x)); }
  else printf ("1/0 stopped with SIGFPE\n");

  /* 2: ask for no stops, then look at the flags: the same in every build */
  feholdexcept (&env);
  x = divide (1, 0);
  printf ("1/0 with feholdexcept: %s, divide-by-zero flag %s\n", kind (x),
          fetestexcept (FE_DIVBYZERO) ? "set" : "clear");
  fesetenv (&env);

  /* 3: a maths function's own error */
  errno = 0; x = log (-1);
  printf ("log (-1): %s, errno %s\n", kind (x), errno == EDOM ? "EDOM" : "0");
  ...
```

`kind` returns “NaN”, “infinity” or “a number”. What each build prints:

| Test | CLib (FPA), and -DMWC_FPA | Fast |
| --- | --- | --- |
| 1/0 | Stopped with SIGFPE | Went on: infinity |
| 1/0 after `feholdexcept` | Infinity, flag set | Infinity, flag set |
| `log (-1)` | A number (-DBL_MAX), `EDOM` | NaN, `EDOM` |
| `exp (1000)` | A number (DBL_MAX), `ERANGE` | Infinity, `ERANGE` |
| `exp (1000) == HUGE_VAL` | Yes | Yes |

**On a machine without VFP, the Fast build is different:** its sums set no flags, and its maths functions are CLib’s, so `exp (1000)` gives DBL_MAX, which isn’t equal to `HUGE_VAL`.

To write code that works in every build:

- **Check before you divide.** Or call `feholdexcept` first and look at the flags after, if every machine you care about has VFP.
- **Test `errno`,** not the value, after a maths function.
- **Don’t compare the value with a number such as `1e308`.** `HUGE_VAL` works with VFP, but not in the Fast build without it.
- **If a user can see the result,** test it with `isfinite` before you print it. The fast build prints `inf` or `nan` where CLib would have stopped with an error.

## Worked example 4: using the worker cores

This finds the area under exp(-x²) with four million sums and `exp` calls, split into 200 strips. MWCJobs, two files that come with this example, hands the strips to the cores. The machine needs [MWC](https://github.com/adyoull/riscos-mwc); without it the program does all the work on core 0. The program prints how many worker cores it found, and 0 means that MWC isn’t running.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/cores-dark.svg">
  <img src="images/cores.svg" alt="A timeline: 14 items one after another on one core, then shared by core 0 and three worker cores">
</picture>

### The work, as a function

The function gets one pointer to what every strip needs, and the number of the strip to do. It’s ordinary C with `double` in it.

```c
#include "mwcjobs.h"

#define STRIPS 200                      /* pieces of work */
#define STEPS  20000                    /* sums in each */

typedef struct { double from, width; double part[STRIPS]; } Work;

static void strip (void *arg, int i)    /* runs on any core, for one piece */
{
  Work *w = arg;
  double h = w->width / STEPS, x = w->from + i * w->width, sum = 0;
  int n;
  for (n = 0; n < STEPS; n++)
  {
    double m = x + (n + 0.5) * h;
    sum += exp (-m * m) * h;
  }
  w->part[i] = sum;                     /* its own place: no lock needed */
}
```

### Starting it and waiting

```c
static double area (Work *w, int threads, double *seconds)
{
  clock_t start = clock ();
  mwcj_job *job = mwcj_start (strip, w, STRIPS, threads);
  double total = 0;
  int i, failed = !job || mwcj_wait (job) != 0;
  if (job) mwcj_end (job);
  if (failed) { fprintf (stderr, "The job failed\n"); exit (EXIT_FAILURE); }
  for (i = 0; i < STRIPS; i++) total += w->part[i];     /* always in the same order */
  *seconds = (double) (clock () - start) / CLOCKS_PER_SEC;
  return total;
}
```

`threads` is 0 for every worker core, or `MWCJ_CORE0` for core 0 alone. Adding the parts up in a fixed order makes the answer the same however the strips were shared out.

### Building it

```
cc -c -apcs 3/32bit -Otime -IC: -o o.mwcjobs c.mwcjobs
cc -c -c99 -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -o o.cores c.cores
link -aif -o cores o.cores o.mwcjobs MWCCLib:o.MWCCLib
```

`c.mwcjobs` has no floating point in it, so it’s compiled in the ordinary way. `MWCJobs:o.MWCJobsLib` works too, if you have the MWCJobs folder and have run its `SetPath`.

### Results

| Build | Pi 4, core 0 | Pi 4, 4 cores | ARMX6, core 0 | ARMX6, 4 cores |
| --- | --- | --- | --- | --- |
| CLib (FPA) | 23.98 s | “The job failed” | 40.59 s | “The job failed” |
| -DMWC_FPA | 5.17 s | 1.27 s | 16.83 s | 4.20 s |
| Fast | 0.29 s | 0.07 s | 0.86 s | 0.21 s |

The answer was the same to the last bit on one core and on four. The CLib build prints “The job failed” when it tries the other cores, because there’s no FPEmulator there. Without MWC, the MWCCLib program still works, and does every strip on core 0.

### In a desktop program

`mwcj_wait` holds the desktop up, so poll the job on null events instead:

```c
    case 0:                                 /* null event */
      if (job && (left = mwcj_poll (job, 5)) <= 0)
        {
          mwcj_end (job); job = 0;
          if (left < 0) report ("The job failed"); else show_result ();
        }
      break;
```

### Passing data and waking up

**Data goes in and comes out through one pointer.** `mwcj_start` takes a pointer to a struct of yours, and passes it to your function with each item’s number. Put in it whatever the items need, and a place for each answer. The struct must still be there when the job ends, so make it `static` or get it from `malloc`. While the job runs:

- don’t change what the items read;
- don’t use the answers until `mwcj_wait` or `mwcj_poll` gives 0.

**A desktop program can sleep until the job is done.** The job has a poll word, which the Wimp watches for you. It stays 0 while the job runs and becomes 1 when it’s finished. This is from `c.desk`, beside `c.cores`, where `swi` is a small function that calls a SWI:

```c
int *word = mwcj_pollword (job);
int mask = word ? 1 << 22 : 0;          /* bit 22: r3 is a poll word */

while (left > 0 && !quit)
{
  int soon = swi (OS_ReadMonotonicTime, 0, 0, 0, 0) + 100;
  reason = swi (Wimp_PollIdle, mask, (int) block, soon, (int) word);
  if (reason == 13) wakes++;            /* the poll word isn't 0: finished, or no MWC */
  if (reason == 0) looks++;             /* once a second, in case the job failed */
  if (reason == 13 || reason == 0) left = mwcj_poll (job, 5);
  if ((reason == 17 || reason == 18) && block[4] == 0) quit = 1;
}
mwcj_end (job);                         /* nothing uses w now; the answers are all there if left is 0 */
```

- **Look once a second as well.** A job that fails doesn’t set the word.
- **Without MWC,** the word is 1 from the start. The Wimp keeps coming back, and `mwcj_poll` does the work a little at a time.

**You don’t wake the cores yourself.** `mwcj_start` starts the threads. At the end, the last item sets the poll word, which the Wimp looks at. If core 0 is waiting in `mwcj_wait` instead, MWC wakes it with its doorbell, an interrupt from one core to another.

**For threads that stay running** and take work as it arrives, MWCJobs isn’t the right tool. Use MWC’s own threads, with `MWC_FutexWait` to sleep and `MWC_FutexWake` to wake: see [the MWC developer guide](https://github.com/adyoull/riscos-mwc/blob/main/docs/DEVELOPER-GUIDE.md#waiting-and-waking).

### Rules for the function

- **Fine on a worker:** sums, the maths functions, `sprintf`, `sscanf`, `strtod`, `memcpy`, `strlen`, `setjmp` and `longjmp`.
- **A `longjmp` must stay inside one call of your function,** back to a `setjmp` that the same call made. Catch the error there, and give core 0 a value that says so.
- **Not on a worker:** `printf`, files, `malloc`, `_kernel_swi` and the Wimp.
- **`errno` is one word for all the cores,** so don’t use it in the function. Check the value instead.
- **Each item writes its own memory,** or takes a lock with `mwcj_lock`.
- **The stack is 16 KB, of which 15 KB is yours,** and can’t grow. Put big arrays in the struct.
- **With `-DMWC_FPA`, an error such as 1/0 on a worker makes the whole job fail,** and `mwcj_wait` or `mwcj_poll` gives -1. In the fast build it gives infinity and carries on.
- **On core 0, the same error can end your program.** Core 0 does items too: in `mwcj_wait`, and all of them if MWC isn’t loaded. There, `-DMWC_FPA` raises `SIGFPE`, as in any other code. If errors are possible, call `feholdexcept (&env)` at the start of the function and `fesetenv (&env)` before it returns: nothing between them stops, on any core. Without the `fesetenv`, errors stay off in your main program too, once core 0 has done an item.

### What’s shared between the cores

Your function can run on every core at the same moment. This is what MWCCLib keeps to one thread, and what it doesn’t:

| | On its own for each thread? | What that means |
| --- | --- | --- |
| Sums, maths functions, `sprintf`, `sscanf`, `strtod` | Yes | They use only registers and the thread’s own stack. MWCCLib writes to none of its own memory after it has started |
| Rounding | Always the same | To the nearest number, on every core, so every core gives the same answer |
| Flags, as in `fetestexcept` | Yes | A new thread starts with none set. It sees only its own |
| `feholdexcept` | Yes | Call it in the function itself: calling it in `main` doesn’t cover the workers |
| `errno` | **No** | A maths function on any core can change it. `atof` puts back the value it found, which can undo another core’s |
| `rand`, `strtok` | **No** | They’re the Shared C Library’s, and keep one state for the program. Don’t use them |

The library’s own test, `cltest` in the `test` folder, gave the same answers, to the last bit, on core 0 and on three workers, in both builds.

**What makes a job fail with `-DMWC_FPA`:** a sum that’s invalid (such as 0/0), divides by zero or overflows, and some of C99’s functions, such as `log2(0)`. MWCCLib finds these in software afterwards, and stops that thread. An error on a worker doesn’t raise `SIGFPE` in your program, so check for -1 from `mwcj_wait`. An error in an item that core 0 does will raise it. Underflow and inexact answers never stop a job, and nor do C90’s functions, such as `log(-1)` and `exp(1000)`: they set `errno` and give CLib’s value.

These need a machine with VFP, which is every machine that MWC runs on.

[The MWCJobs guide](https://github.com/adyoull/riscos-mwc/blob/main/jobs/MWCJobs/Guide.md) covers locks, SWIs, the poll word and BBC BASIC.

## Worked example 5: complex numbers, and compiler faults to avoid

`<complex.h>` works, but cc 5.97 makes wrong code for some complex sums with `/softfp`, mostly without saying so. The faults are the compiler’s, not MWCCLib’s. This program shows two of them:

```c
volatile double x = 3, y = 4;
double complex z = CMPLX (x, y);
show ("-z", -z, z * -1);
show ("x - I * y", x - I * y, CMPLX (x, -y));
```

```
-z                         -3+0i, should be -3-4i
x - I * y                  3+0i, should be 3-4i
```

Write these instead:

| Avoid | Write |
| --- | --- |
| `-z` | `z * -1` |
| `x - I * y`, with x and y real | `CMPLX (x, -y)` |
| Comparing a `float complex` with anything, or testing it with `if` or `!` | Cast it to `double complex` first |
| A `float` times `I` | `CMPLX (0, f)` |
| Imaginary variables | `CMPLX (0, y)` |

Here are the first two in use, for a resistor, coil and capacitor in series, and for the roots of a quadratic:

```c
static double complex impedance (double r, double l, double c, double f)
{
  double w = 2 * acos (-1.0) * f;
  return CMPLX (r, w * l - 1 / (w * c));        /* not r + I * (...) or r - I / (...) */
}

static void roots (double a, double b, double c, double complex *p, double complex *q)
{
  double complex s = csqrt (CMPLX (b * b - 4 * a * c, 0));
  *p = (s - b) / (2 * a);
  *q = (s * -1 - b) / (2 * a);                  /* s * -1, not -s */
}
```

All three builds print the same:

```
 100.0 Hz: |z| =  160.841 ohms, phase  -71.89 degrees
 503.3 Hz: |z| =   50.000 ohms, phase    0.00 degrees
2000.0 Hz: |z| =  127.885 ohms, phase   66.98 degrees
x*x + 2x + 5 = 0: -1.000+2.000i and -1.000-2.000i
```

`catan` and `catanh` are right in the fast build. With `-DMWC_FPA` they give CLib’s wrong answers, on purpose.

## Worked example 6: calling your own assembler

Each sum in C is a call, so a tight loop is quicker in VFP assembler. This is a dot product, called from C:

```c
double dot (const double *a, const double *b, int n);           /* s.dot */
```

```armasm
; Doubles in memory, in r0-r3 and in the answer have the high word first, as FPA has them.
; VFP has the low word first, so the two words are swapped on the way in and out.
        AREA    |C$$code|, CODE, READONLY
        ARM
        EXPORT  dot
dot
        PUSH    {r4, r5, lr}
        VMOV.I64 d0, #0                 ; the total
        CMP     r2, #0
        BLE     done
next
        LDMIA   r0!, {r3, r4}           ; high, low
        VMOV    d1, r4, r3              ; VFP wants low, high
        LDMIA   r1!, {r5, ip}
        VMOV    d2, ip, r5
        VMLA.F64 d0, d1, d2
        SUBS    r2, r2, #1
        BNE     next
done
        VMOV    r1, r0, d0              ; the answer: high in r0, low in r1
        POP     {r4, r5, pc}
        END
```

```
objasm -apcs 3/32bit/softfp -CPU Cortex-A9 s.dot o.dot
cc -c -c99 -apcs 3/32bit/softfp -jMWCCLib:,C: -Otime -zpz0 -o o.usedot c.usedot
link -aif -o usedot o.usedot o.dot MWCCLib:o.MWCCLib
```

These are the times for 20,000 dot products of 1,000 numbers, on one core. Both versions are in the same program, built with MWCCLib’s fast build, and give the same answer. It wasn’t timed with CLib.

| Version | Pi 4 | ARMX6 |
| --- | --- | --- |
| C | 0.22 s | 0.74 s |
| Assembler | 0.04 s | 0.26 s |

### How values are passed

| Value | Where it goes |
| --- | --- |
| First `double` | r0 (high word), r1 (low word) |
| Second `double` | r2 (high), r3 (low). More go on the stack |
| `float` | Passed as a double, in two registers, even with a prototype |
| A `double` answer | r0 (high), r1 (low) |
| A `float` answer | r0 |

Arguments fill r0 to r3 in order, with no gaps, and then the stack. In `f (int n, double x)`, x is in r1 (high) and r2 (low). After three ints, a `double` is split between r3 and the stack.

A `double` is two 32-bit words. The DDE keeps the high one first, and VFP wants the low one first.

**Watch the word order.** `VLDR d0, [r0]` on a C `double` loads it with its halves swapped. A `float` in memory has one word, so `VLDR s0, [r0]` is fine.

- **You can use d0 to d7 and d16 to d31 freely.** Keep d8 to d15 as you found them.
- **MWCCLib has already made a VFP context,** so you don’t need to ask VFPSupport for one.
- **This routine needs VFP and NEON.** On a machine without them, such as an Iyonix, call a C version instead.

## Checking your port against the CLib build

Keep the CLib build and compare the two programs’ answers as files, not by eye.

1. Build with CLib first, and save its answers: a CSV export, a saved document or printed output.
2. Build with `-DMWC_FPA` and compare. Ordinary answers should match exactly. [ACCURACY.md](ACCURACY.md#where--dmwc_fpa-isnt-clib-to-the-last-bit) has the few exceptions.
3. Make the fast build and compare again. Expect differences in the last digit or two, infinities where CLib stopped or gave a huge number, and right answers where CLib has a mistake.
4. Look into anything else. If step 2 passed and step 3 shows a big difference, check the table of CLib’s mistakes below first.
5. Print numbers with `%.17g` when you compare. Fewer digits hide small differences.

A difference in step 2 usually means an object is still compiled for FPA. `MWCCLib:CheckObjs` finds it.

Leave clocks and random numbers out of the comparison: they change on every run.

This is how Fireworkz and PipeDream 4 were checked. With version 0.07, PipeDream’s CLib and `-DMWC_FPA` builds saved the same files for 18 of 19 example sheets, apart from the random numbers in one. The nineteenth shows the time. GenANN’s trained networks are the same bit for bit too.

## Troubleshooting

| What you see | Why, and what to do |
| --- | --- |
| Linker: “Code/data or FP calling standard conflict for symbol ...” | Expected, from about ten to thousands of them, for `main`, `printf` and MWCCLib’s own functions, and for functions of yours that take or return `double` |
| Linker: “Attribute conflict between AREA ... {VFP}” | Expected when you link VFP assembler |
| Linker: “multiply defined” | `C:o.stubs` comes before MWCCLib: remove it. Or your program has its own `round`, `fmin` or similar and also uses another C99 function that comes with it: rename yours |
| cc: “corrupted register” or another internal error | A fault in cc 5.97. If the line has complex numbers in it, see worked example 5. Otherwise use `-Ospace` in place of `-Otime`, with `-zpz0` still last |
| Answers are 0 or nonsense, with no error | An object or library is still compiled for FPA. `MWCCLib:CheckObjs o` names it. Delete all the objects and rebuild |
| Some sums are wrong, in a function with several `static const double` values | `-zpz0` is missing, or comes before `-Otime` |
| A complex number loses its imaginary part | A compiler fault: see worked example 5 |
| `inf` or `nan` where the program used to stop | The fast build doesn’t stop at errors. Check for them, or use `-DMWC_FPA` |
| “The job failed”, or `mwcj_wait` gives -1 | FPA code ran on a worker core, or with `-DMWC_FPA` there was an error such as 1/0 |
| `atan2 (0, 0)`, `log2f (8)` or `catan` is wrong | You’re using `-DMWC_FPA`, which copies CLib’s mistakes. The fast build is right |
| `sprintf ("%g")` is slow | It’s exact in the fast build. Print less often, or scale to a whole number and use `%d` |

To test the way that machines without VFP work, type `*Set MWCCLib$FPA 1` before you run the program, and `*Unset MWCCLib$FPA` after. Don’t use the worker cores while it’s set.

## Reference

### What’s covered

- **Sums:** all of them, compares and conversions, with 64-bit whole numbers too.
- **Headers:** `<math.h>`, `<complex.h>`, `<fenv.h>`, `<stdio.h>`, `<stdlib.h>` and `<time.h>`. Include them as usual.
- **Not tested:** `<tgmath.h>`, and use inside a module.

### Macros and settings

| Name | Where | What it does |
| --- | --- | --- |
| `MWC_FPA` | `-DMWC_FPA`, or `#define` before the headers | FPA compatibility mode: CLib’s own answers, errors and mistakes, for the whole program |
| `MWC_KEEP_CSE` | `#define` before the headers | Stops the headers from turning off the optimisation that `-zpz0` turns off |
| `MWCCLib$Path` | System variable, when you build | Where the library is |
| `MWCCLib$FPA` | System variable, when you run | Set to 1 to act as a machine without VFP, for a test |

### Machines

| Machine | What happens |
| --- | --- |
| Pi 2 and later, ARMX6, Titanium | Everything is VFP, on any core. Tested on a Pi 4 and an ARMX6 |
| Iyonix, StrongARM Risc PC, Pi 1 and Zero | Sums are done in whole numbers. Maths functions are CLib’s, on FPA; with -DMWC_FPA, most are in whole numbers too. Tested in emulators only |
| ARM610, ARM710, A7000 | Won’t run |

The same program runs on all but the last row. It checks the machine each time it starts.

VFP needs the VFPSupport module, which recent RISC OS 5 has in its ROM. If it isn’t there, the program still runs, but in whole numbers and much more slowly.

### CLib’s mistakes, copied with -DMWC_FPA

**With `-DMWC_FPA`, these answers are wrong on purpose.** They are CLib 6.23’s own, copied so that a program gives the answers it always has. The fast build has them right.

| Call | CLib (FPA), and -DMWC_FPA | Fast, and right |
| --- | --- | --- |
| `catan(1+1i)` | 0.6662 + 1.0613i | 1.0172 + 0.4024i |
| `catanh(-1-1i)` | -1.0613 - 0.6662i | -0.4024 - 1.0172i |
| `log2f(8)` | -893; every power of 2 is 896 too small | 3 |
| `llrintf(-0.7)`, `llroundf(-0.5)` | 4294967295 | -1 |
| `round(4503599627370497)`, `roundf(8388609)` | One more | The same number |
| `remquo(1, 1e10, &q)` | q isn’t set | q is 0 |
| `tgamma(0.9999999999999993)` | 0.893 | 1.0000000000000004 |
| `printf("%.20g", 1e18)` | 1 | 1000000000000000000 |
| `strtod("1e")` | 0 | 1 |
| `sqrt(-1)`, `log(-1)`, `acos(2)`, `asin(2)` | -DBL_MAX | NaN |
| `sin(1e10)`, `cos(1e10)`, `tan(1e10)` | -DBL_MAX | The answer |
| `exp(1000)` | DBL_MAX | Infinity |
| `atan2(2, INFINITY)` | 2 | 0 |
| `atan2(0, 0)` | -DBL_MAX | 0 |
| `atan2(-1e-200, -1e200)` | π | -π |
| `pow(1, INFINITY)`, `pow(-1, INFINITY)` | -DBL_MAX | 1 |
| `modf(NAN, &i)` | 0 | NaN |

The `ReadMe` says when each one happens. There may be others.

### Accuracy

In the fast build, answers are usually right to the last digit or two. [How accurate MWCCLib is](ACCURACY.md) has the largest error found in each function, beside CLib’s, and what happens at infinity, NaN and the smallest numbers.

### Limits

- **`printf` and `scanf` always use a full stop** for the decimal point, whatever `setlocale` says.
- **The fast `printf` gives 18 digits,** then zeros. With `-DMWC_FPA` it’s CLib’s 17.
- **`feholdexcept` is for one thread,** not the whole program.
- **Your program must be recompiled.** MWCCLib can’t speed up a program you only have as a binary.

### The files

| In the download | What it is |
| --- | --- |
| `MWCCLib` | The library, headers and source, with `ReadMe`, `BuildLib` and `CheckObjs` |
| `examples/guide` | The worked examples in this guide, with `BuildAll` |
| `examples/smallpt` | A ray tracer on every core |
| `test`, `results` | The tests, and what they gave. This guide’s timings are in the two folders whose names start with `bench-31dec` |
| `docs` | This guide, how accurate MWCCLib is, and the real programs built and tested with it |

MWCCLib is copyright © 2026 Andrew Youll, under the MIT licence. Parts are from ROOL’s RISC_OSLib (Apache), musl (MIT), LLVM (Apache with exceptions), FPEmulator (BSD) and GCC’s libgcc (GPL 3 with the Runtime Library Exception). [`PROVENANCE.md`](../PROVENANCE.md) has the versions. The `LICENSE` files come with the library, and your program should carry them too.

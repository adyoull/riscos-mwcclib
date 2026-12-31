<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# How accurate MWCCLib is

**In the fast build, answers are usually right to the last digit or two.** At awkward values, such as infinity, NaN and the smallest numbers, it gave the C standard's answer every time: 29,600 of 29,600. CLib gave it for 28,151.

**CLib is a little closer in everyday maths.** FPA works in more digits than a `double` has, so many of CLib's answers are the nearest number there is. MWCCLib's are usually the nearest or the next one, and at most two away in everyday functions. CLib is far worse in `tgamma`, `lgamma` and `erfc`.

**In FPA compatibility mode, answers are CLib's own,** apart from the few rare cases described below.

## Ordinary numbers

The largest error found in 3,000 answers from each function, in **ulp**: one ulp is the gap between a number and the next one that a `double` (or `float`) can hold. An error of 0.50 is as good as it can be. `-DMWC_FPA` has the same figures as CLib.

| Function | `double`, CLib (FPA) | `double`, Fast | `float`, CLib (FPA) | `float`, Fast |
| --- | --- | --- | --- | --- |
| `exp` | 0.50 | 0.50 | 0.50 | 0.50 |
| `exp2` | 0.52 | 0.50 | 0.50 | 0.50 |
| `expm1` | 0.51 | 0.73 | 0.50 | 0.74 |
| `log` | 0.50 | 0.50 | 0.50 | 0.65 |
| `log2` | 0.50 | 0.50 | 0.50 | 0.68 |
| `log10` | 0.50 | 0.52 | 0.50 | 0.75 |
| `log1p` | 0.50 | 0.74 | 0.50 | 0.75 |
| `pow` | 0.51 | 0.50 | 0.50 | 0.50 |
| `sin` | 0.50 | 0.76 | 0.50 | 0.50 |
| `cos` | 3.23 | 0.67 | 0.50 | 0.50 |
| `tan` | 0.50 | 0.75 | 0.50 | 0.80 |
| `asin` | 0.50 | 0.74 | 0.50 | 0.64 |
| `acos` | 0.50 | 0.80 | 0.50 | 0.71 |
| `atan` | 0.50 | 0.66 | 0.50 | 0.76 |
| `atan2` | 1.29 | 1.17 | 0.50 | 1.35 |
| `sinh` | 1.44 | 1.34 | 0.50 | 1.72 |
| `cosh` | 1.39 | 0.99 | 0.50 | 0.95 |
| `tanh` | 1.18 | 1.85 | 0.50 | 1.81 |
| `asinh` | 1.30 | 1.30 | 0.50 | 1.37 |
| `acosh` | 2.09 | 1.37 | 0.50 | 1.30 |
| `atanh` | 1.65 | 1.47 | 0.50 | 1.45 |
| `hypot` | 0.50 | 0.84 | 0.50 | 0.81 |
| `cbrt` | 0.50 | 0.66 | 0.50 | 0.50 |
| `erf` | 7.16 | 0.82 | 0.93 | 0.75 |
| `erfc` | 250 | 1.72 | 1.99 | 2.39 |
| `tgamma` | 6.6 million | 6.76 | 16.1 million | 0.50 |
| `lgamma` | 2.6 million | 144 | 2,140 | 226 |

- **`lgamma` is the fast build's weak spot, for negative numbers only.** Where the answer passes through 0, near -2.457 for example, its last few digits are wrong. For positive `double` numbers the largest error was 1.75.
- **CLib's `log2f` is worse than its 0.50 looks.** Every power of 2 comes out 896 too small, but none of these questions happened to be one.
- **These are the largest errors found, not proven limits.** Another test may find one that's a little larger.

These are exactly right in the fast build, every time: `+`, `-`, `*`, `/`, `sqrt`, `ceil`, `floor`, `trunc`, `round`, `rint`, `fmod`, `remainder` and `fdim`.

## The whole range

Another 3,000 numbers for each function came from everything a `double` or `float` can hold, from the smallest subnormal to the largest number.

- **Fast:** no errors larger than about the same as in the table above, and no failures. `sin(1e300)` is right.
- **CLib (FPA) and `-DMWC_FPA`** go wrong in several places, among them:
  - `sin`, `cos` and `tan` give no usable answer above about 3e9 to 1.3e10. That was about half of these `double` numbers, and a third of the `float` ones.
  - `cos` can be 2 million ulp out for numbers around 1e9.
  - `pow` for `double` gives the largest number, not infinity, when the answer is too big.
  - `atan2` can give π where it should give -π.
  - `erf` gives 0 for the very smallest `double` numbers, `lgamma` gives infinity, and `fmod` and `remainder` are slightly wrong.

## Awkward values

Each function was given 0, 1, the numbers just either side of 1, small whole numbers and halves, 2^53, the smallest and largest subnormals, the smallest and largest ordinary numbers, infinity and NaN, positive and negative. Functions of two numbers, and the four sums, had every pair.

| Build | The C standard's answer |
| --- | --- |
| CLib (FPA) | 28,151 of 29,600 |
| `-DMWC_FPA` | 28,151 of 29,600 |
| Fast | 29,600 of 29,600 |

- **"The C standard's answer"** means what glibc gives on Linux. Where that's an ordinary number, up to 8 ulp of difference was allowed. Infinities and zeros had to match, with their signs, and a NaN had to be a NaN.
- **Most of CLib's misses** are a huge number where the standard has infinity or NaN, such as `log(0)` and `sqrt(-1)`. The [developer guide](DEVELOPER-GUIDE.md#clibs-mistakes-copied-with--dmwc_fpa) lists the ones to know about.
- **Not covered:** signalling NaNs, the error flags and `errno`.

## Where -DMWC_FPA isn't CLib to the last bit

In this test, nowhere: all 509,600 answers were the same, even the bits inside a NaN. That's version 0.08, built with C 5.97, in the emulator, on the Pi 4 and on the ARMX6. A second test, `test/fpa-exact`, found the same there for 120,000 complex answers and their error flags. In the emulator, the same complex sums stopped the program.

These few still differ:

- **`fmod`, `remainder` and their `float` forms, when the first number is a subnormal** (for `float`, smaller than 1.2e-38). FPEmulator's answer there is wrong, and what the program sees depends on what it does with it next, and on where the compiler keeps it. MWCCLib gives the same when the answer is simply stored or printed. With a minus sign, a cast to `float`, a sum or a function of your own in between, it can differ, and a divide can stop the program in one build and not the other. In a test of 3,300 such uses made up at random, about 950 differed. The fast build is right.
- **`printf("%a")` and `cproj`.** CLib uses memory or registers there that it never set, so there's nothing to copy. MWCCLib is right in both builds.
- **The bits inside a few NaNs.** `erfcf` of a negative NaN has the other sign, and so can `cpow`, a complex multiply, and a sum of two NaNs.

## Rounding

Answers are always rounded to the nearest number. `fesetround` can't change that, in CLib or in MWCCLib: it returns something other than 0 for any other direction.

## How it was tested

`test/accuracy` has the program, and `results/accuracy/accuracy.txt` has every figure. The two builds with MWCCLib 0.08, made with C 5.97, were run on a Raspberry Pi 4, on an ARMX6 and in the QEMU emulator on 31 December 2026, and gave the same answers everywhere. CLib's were run in the emulator and, earlier that day, on the Pi 4, built with C 5.92: the same again. The exact answers were worked out with mpmath, to at least 200 bits.

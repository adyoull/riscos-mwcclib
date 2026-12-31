<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# Where MWCCLib's code comes from

If a fault is reported in one of these projects, this says whether MWCCLib could have it too. All of it is in version 0.07 too, except CLib's own complex sums for `-DMWC_FPA`, which are new in 0.08.

| From | Version | What it's used for | Files in `MWCCLib` | Licence |
| --- | --- | --- | --- | --- |
| [ROOL's RISC_OSLib](https://gitlab.riscosopen.org/RiscOS/Sources/Lib/RISC_OSLib) | 6.23 (22 August 2026) | The headers, `printf`, `scanf`, the stubs, complex numbers, and CLib's own maths for `-DMWC_FPA` | `h`, except `mwcfpa` and `mwxnames`; `c.mwcprintf`, `c.mwcfpprint`, `c.mwcscanf`, `c.mwccxfn`, `c.mwxmath`; `s.mwcstub1` to `s.mwcstub8`, parts of `s.mwxfpa` (from `make/cx.h`, which follows `s.cxsupport`) | Apache 2.0 |
| [musl](https://musl.libc.org/) | Git commit `77eea77896d2`, 18 November 2026 (its `VERSION` says 1.2.6), from the [kraj/musl](https://github.com/kraj/musl) mirror | The fast maths functions | `s.mwcmisc`, `s.mwctrig`, `s.mwcexp`, `s.mwcspec`, `s.mwxmisc` | MIT |
| [LLVM](https://github.com/llvm/llvm-project), compiler-rt's builtins | 18.1.8: all 38 files are the same as that release's | Sums in whole numbers, on machines without VFP | `s.mwcsoft`, `s.mwxsoft` | Apache 2.0 with exceptions |
| [ROOL's FPEmulator](https://gitlab.riscosopen.org/RiscOS/Sources/HWSupport/FPASC) | 4.39 (30 March 2024) | Its methods, followed step by step in new C, so that `-DMWC_FPA` gives FPA's answers | `s.mwxfpa`, from `make/dec.h` and `make/trans.h` | BSD |
| GCC's libgcc | 13.3.0 (Ubuntu's build) | 960 bytes that turn whole numbers into a `double`, for `fma` | In `s.mwcmisc` | [GPL 3](https://www.gnu.org/licenses/gpl-3.0.html) with the [GCC Runtime Library Exception](MWCCLib/LICENSE-libgcc) |
| Andrew Youll | | Everything else: the VFP sums, starting up, choosing between the two builds, error handling, `setjmp` on worker cores and `CheckObjs` | The rest | MIT |

- **musl's and LLVM's C code isn't changed.** It's compiled with GCC 13.3.0, and the result is written out as ObjAsm source. That's why the `s` files are long lists of instructions.
- **RISC_OSLib's code is changed** where its files say so.
- **Your program still uses the Shared C Library in the ROM** for everything that isn't floating point. On a machine without VFP, it uses that library's maths functions too.

## Checking it

The scripts in [`make`](make/README.md) were run again from these sources on 31 December 2026. Every file in `MWCCLib` that they make came out exactly the same.

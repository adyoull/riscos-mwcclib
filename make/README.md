<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# How the library's sources are made

You don't need this folder to use MWCCLib or to rebuild it. Everything that the library is built from is in `MWCCLib`, already made: run `BuildLib` there on RISC OS with ROOL's DDE.

These scripts make some of those files. They run on Linux with GCC's `arm-linux-gnueabihf` and `arm-linux-gnueabi` compilers, and need the source of ROOL's RISC_OSLib and of musl, which aren't here.

| Script | What it makes |
| --- | --- |
| `gen.py` | The headers, `printf`, `scanf` and one stub file, from RISC_OSLib |
| `stubs.py` | The other stub files, from RISC_OSLib's stubs |
| `cplx.py` | Complex numbers |
| `build.py`, then `fallback.py` | The fast routines, and what they become on a machine without VFPv3 |
| `buildx.py`, then `fallbackx.py`, then `onelib.py` | The same for `-DMWC_FPA`, and the table that joins the two |
| `newversion.py` | The next version number |

Run them in this folder, in this order. `RISC_OSLib` and `musl` stand for where those sources are:

```
python3 gen.py RISC_OSLib ../MWCCLib
python3 cplx.py RISC_OSLib ../MWCCLib
python3 build.py musl ../MWCCLib/s
python3 fallback.py ../MWCCLib/s
mkdir -p build/xs
python3 buildx.py musl build/xs
python3 fallbackx.py build/xs
python3 onelib.py build/xs ../MWCCLib
```

`stubs.py` needs RISC_OSLib's stubs already assembled with ROOL's `objasm`; it says how at its start.

`softfp` is LLVM's whole-number arithmetic. `cx.h` is CLib's way of doing complex sums, for `-DMWC_FPA`. `host` and `fpa` are tests that run on Linux.

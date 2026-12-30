<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# For AI coding agents

**Making a program use MWCCLib?** Follow [the developer guide](docs/DEVELOPER-GUIDE.md). Delete every old object first, use `-j` and not `-I`, and put `-zpz0` after any `-O`.

**Changing MWCCLib itself?**

1. Run `python3 make/newversion.py` once for each new build of the library, and say what changed in [CHANGELOG.md](CHANGELOG.md).
2. These files are made by the scripts in `make`: those in `MWCCLib/c` and `MWCCLib/s` that say "Do not edit" or "Made by", `MWCCLib/c/mwccxfn`, and all of `MWCCLib/h` but `mwcfpa`. Change the script, not the file.
3. Don't say a change works until it has run on RISC OS.
4. If a change makes a diagram or chart wrong, edit `art/make-diagrams.py` or `art/make-charts.py` in the same change, and run it.
5. Every benchmark value has its unit. The builds are called CLib (FPA), -DMWC_FPA and Fast, in that order.

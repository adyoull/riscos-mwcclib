<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# How accurate are the answers?

`acc.c` asks every maths function 6,000 questions in `double` and 6,000 in `float`, then the awkward values, and writes the answers to a file. `accuracy.py` works out how far each is from the exact one. [`docs/ACCURACY.md`](../../docs/ACCURACY.md) has the results.

1. **On RISC OS,** put `acc.c` in a `c` directory as `acc`, make `o`, `log` and `d`, set `C$Path` and `MWCCLib$Path`, and run `Build`. Then run `accA d.A`, `accP d.P` and `accF d.F`: CLib (FPA), `-DMWC_FPA` and Fast.
2. **On Linux,** make the list of questions, then check the answers. It needs Python 3 and mpmath:

```
gcc -O1 -fno-builtin -ffp-contract=off -std=gnu99 acc.c -o acc -lm
./acc questions
python3 accuracy.py questions A P F > accuracy.txt
```

<!-- Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE). -->
# setjmp and longjmp

`sjtest.c` jumps out of calls 20 deep and checks that every variable is as it was. It does so on core 0, on a stack that isn't CLib's (`onstack.s`), and on MWC's worker cores if MWC is loaded. It needs `mwcjobs` from `examples/guide/4-cores`.

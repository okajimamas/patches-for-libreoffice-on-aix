# C++ exceptions, RTTI and dlopen across shared libraries

LibreOffice throws C++ exceptions in one shared library and catches them in another, and its UNO bridge builds exceptions and type information at run time. This test checks that the compiler, the C++ library and the loader support this.

    sh run.sh

- On AIX it uses the compiler in `LLVM=` (default `/opt/llvm-22`) and the C++ library in `LIBCXX=` (default `/build/libcxx-22`). It also runs on Linux.
- The output goes to `/tmp/lo-eh-test.<number>`, or to `OUT=`. Nothing else is written.
- There are three ways to link: `plain`, `hidden` (hidden symbols, as LibreOffice builds) and `brtl` (run-time linking of AIX, only on AIX).
- Each test runs in its own process, so the others go on if one crashes.
- `PASS` and `FAIL` are results. `FACT` lines only report a value, such as the position of a `double` in a structure, `pow()` or `malloc(0)`.
- Tests named `bridge:` are small versions of what the UNO bridge does.

Results in December 2026:

- AIX 7.3 TL4 SP2, Clang 22.1.8: all 17 tests pass in all six combinations (three ways to link, `dlopen` with local and global symbols).
- x86_64 Linux, Clang 18: all 15 tests pass with libc++, and all 16 with libstdc++.

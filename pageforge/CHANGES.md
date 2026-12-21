# Fixes after review

None of these change any required output: Table 5, both tiny --dump files, both tiny
structure lines and all 48 rows of results/results.csv are byte-identical before and after.

1. Trace reader accepted malformed lines (`1 RW`, `2 Rx`, `3 R 99` were read as reads).
   It now requires exactly `<page_id> <R|W>`.
2. Ops reader silently truncated keys (`I 1.5` -> 1, `G 2abc` -> 2) and ignored extra tokens
   (`I 5 6`). Keys are now parsed as whole 64-bit integers; anything else is an error.
3. Extendible hash: keys sharing many low bits (e.g. 0, 2^40, 2^41, ...) doubled the directory
   until the process was killed for lack of memory (and 1 << 64 is undefined behaviour).
   Global depth is now capped at 24 with a clear error.
4. `<frames>` overflow (`99999999999999999999`) was clamped to LONG_MAX and accepted; now rejected.
5. Clock pre-allocated its ring for <frames>, so a large frame count allocated memory up front.
   The ring now grows as frames fill (same behaviour, same results).
6. CMake: set policy CMP0135 to silence the FetchContent warning; README documents offline builds.
7. Tests added for all of the above (16 tests, clean under ASan + UBSan).

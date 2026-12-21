# PageForge Lite

Buffer pool + page-replacement policies (LRU, Clock, LRU-2, ARC) and two page-based indexes
(extendible hash, B+tree) in C++17 (STL + GoogleTest only).

## Build, test, run
    cmake -S . -B build && cmake --build build -j        # one command to configure, one to build
    ./build/pf_tests                                      # GoogleTest suite (Table 5, tiny --dump files, invariants)
    ./build/sim traces/tiny.trace 3 arc                   # -> arc,3,6,18,15,4,0.2500
    ./build/index_sim traces/idx_tiny_btree.ops btree 3 lru --dump
    cmake -S . -B build-asan -DPF_ASAN=ON && cmake --build build-asan -j && ./build-asan/pf_tests   # ASan + UBSan
    scripts/run_experiments.sh build                      # all 48 runs -> results/results.csv
    python3 scripts/make_graphs.py                        # graphs + results/results_table.md (needs matplotlib)

GoogleTest is taken from the system if installed, otherwise downloaded by CMake (FetchContent).
Offline: pass `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/path/to/googletest` (a local checkout), or
`-DPF_TESTS=OFF` to build only `sim` and `index_sim`.

Input is validated strictly: a trace line must be exactly `<page_id> <R|W>` and an ops line exactly
`I|G|D <key>` or `S <lo> <hi>` with whole integers; anything else (`1 RW`, `I 1.5`, `G 2abc`, `I 5 6`)
is reported as an error instead of being silently truncated. The extendible hash stops with an error
if the global depth would pass 24 (keys that share very many low bits), instead of exhausting memory.

## Layout
    include/pf/policy.hpp        Policy interface (RecordAccess, Evict, Remove, Size + OnMiss hook)
    include/pf/{lru,clock,lru2,arc}.hpp
    include/pf/buffer_pool.hpp   hit/miss/eviction/dirty write-back loop, identical for every policy
    include/pf/trace.hpp         trace reader + RunTrace()
    include/pf/{hash,btree}_index.hpp, page_accessor.hpp, index_runner.hpp
    src/sim.cpp, src/index_sim.cpp
    tests/                       GoogleTest
    scripts/crosscheck.py        independent Python re-implementation used only to cross-check results

## Design notes
* `OnMiss(page)` is an empty default hook on `Policy`. Only ARC uses it (its victim depends on whether the
  requested page is in a ghost list). The pool loop is therefore the same for all four policies.
* ARC: `OnMiss` = cases II/III/IV bookkeeping, `Evict` = REPLACE, `Remove` moves the victim to B1/B2
  (or drops it when |T1| = c and B1 is empty), `RecordAccess` = case I and loading into T1/T2.
* Clock: `Evict` only moves the hand to the victim; the next load reuses that frame and moves the hand past it.
* LRU-2: ordered set keyed by (class, time); history is erased in `Remove`.

# ftlc on slonana.cpp, 2026-12-29 (16-thread x86-64, loaded machine; treat absolute times as rough)

Frontend and code generation (`-S`): 734 of 734 files of the validator binary. Linking the validator: not
possible yet, ftlc links only code it compiles (OpenSSL, curl, TBB, ClickHouse and others are prebuilt).

Storage tests (54): 52 behave as with g++. One needs a define the harness did not pass; one was a writer
stall, fixed in src/rt/runtime/malloc.c.

| compile | g++ -O3, 16 parallel | ftlc, profile-trained (build_fast.sh) |
|---|---|---|
| storage test, 16 files | 8.4 s wall, 61 s CPU | 0.43 s wall, 1.2 s CPU |
| bank.cpp to assembly | 13.1 s | 0.92 s |

| runtime, g++ -O3 -march=x86-64-v3 vs ftlc | g++ | ftlc |
|---|---|---|
| test_skv_keyed_lsm | 8.96 s | 9.13 s |
| test_skv_fuzz | 2.59 s | 0.79 s (allocator and streams: 418k vs 13k page faults) |
| BLAKE3, 60k small + 300 MiB | 0.14 s + 0.35 s | 0.145 s + 0.355 s |
| longest write during a background flush | 2.1 ms | 0.14 ms (16 to 21 ms before the fix) |

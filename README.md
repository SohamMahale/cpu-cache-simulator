# CPU Cache Simulator

A trace-driven C++17 simulator for exploring how cache capacity, block size,
associativity and replacement policy affect locality. Each run starts with an
empty cache. Use single-level mode for locality studies or L1/L2 mode to
compare memory traffic and average memory access time (AMAT).

## L1/L2 and write policies

After building below, run this four-access [write trace](writes.trace).

```powershell
.\cache.exe hierarchy 4 4 1 8 1 lru both 1 10 100 writes.trace
```

| Policy | L1 dirty evictions | L2 lookups | Memory reads | Memory writes | AMAT (cycles) |
|---|---:|---:|---:|---:|---:|
| Write-back | 1 | 4 | 3 | 1 | 111 |
| Write-through | 0 | 4 | 3 | 2 | 136 |

Two stores touch the same block. Write-back combines them into one dirty
line. Reading address 4 pushes that line into L2, then reading address 8
evicts it to memory. Write-through sends both stores to memory immediately.

```text
cache hierarchy BLOCK L1_BYTES L1_WAYS L2_BYTES L2_WAYS lru|fifo|random wb|wt|both L1_CYC L2_CYC MEM_CYC TRACE ...
```

Both levels share block size, replacement and write policy. They allocate
on writes and do not enforce inclusion. A bare address means a read.
L2 counts include demand requests, forwarded stores and dirty L1 evictions.
Dirty victims are processed before demand fills. A full-line write-back
miss installs the line without reading memory. Write-through combines a
store and any required fill into one L2 lookup. Dirty lines remaining at
trace end are not flushed.

**AMAT** = L1 cycles + (L2 lookups × L2 cycles + memory transactions ×
memory cycles) / CPU accesses. Each cost is incremental. Reads and writes
use the same memory cost and all transactions are serialized. For the
write-back example this gives 1 + (4 × 10 + 4 × 100) / 4 = 111 cycles.
The example costs are illustrative. The model omits write buffers, overlap,
prefetching and coherence.

## What changes the hit rate?

Measured hit rates over 16,384 accesses per synthetic workload with 64-byte blocks
and 4 KiB of data capacity. [Full results for all 48 runs](results.csv)

| Workload | Direct | 2-way LRU | 2-way FIFO | 2-way random |
| --- | ---: | ---: | ---: | ---: |
| Sequential 4-byte stride | 93.75% | 93.75% | 93.75% | 93.75% |
| Alternate addresses 0 and 4096 | 0.00% | 99.99% | 99.99% | 99.99% |
| Revisit address 0 between new conflicting blocks | 0.00% | 49.99% | 25.00% | 24.49% |
| Scan an 8 KiB array eight times | 93.75% | 93.75% | 93.75% | 94.55% |

- **Conflict misses** arise when addresses 0 and 4096 compete for one line.
  Two ways hold both blocks, leaving just two initial misses.
- **Replacement matters** when a frequently reused block competes with a stream
  of new blocks. LRU refreshes the hot block on every hit. FIFO periodically
  evicts it because hits leave insertion order unchanged.
- **Capacity matters** for the repeated scan. Increasing the two-way LRU cache
  to 8 KiB cuts misses from 1,024 to 128, one per distinct block.

## Build and run

Use GCC with C++17 support. The simulator has no external dependencies.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o cache.exe
.\cache.exe 16 4 1 lru example.trace
.\cache.exe 16 4 2 all example.trace
```

On Linux, use the same compiler command with `-o cache` and run `./cache`.

```text
cache BYTES BLOCK_BYTES WAYS lru|fifo|random|all TRACE [TRACE ...]
```

Capacity must be divisible by block size. Ways must divide the number of
lines. All three values must be positive. Use one way for direct mapping
or as many ways as lines for full associativity. Pass multiple files to
compare independent workloads. Redirect stdout to save CSV.

Each trace line contains one unsigned 64-bit byte address in decimal or
hexadecimal, optionally preceded by R or W. Blank lines and # comments
are ignored. Each access touches one block. Writes allocate on a miss.

```text
R 0x00
W 3    # same block as 0 for four-byte blocks
16
0
0x10
```

Expected results for this [example](example.trace) are one hit and four
misses with direct mapping, or three hits and two misses with two ways.

## Implementation

The simulator divides the address by block size to get a block number.
The remainder after division by set count selects the set, and the quotient
is the tag. Each lookup scans at most W ways in a contiguous array. Empty
lines fill first. LRU tracks last use, FIFO tracks insertion time, and random
selects a uniform victim using MT19937 seeded with 42. Random results can
vary across standard library implementations.

Trace replay uses O(W) time per access and O(capacity / block size) cache
storage, plus the current input line. The model counts cache events. It
reports timing and write traffic only in hierarchy mode.
These synthetic results describe the simulated configurations only.

## Run tests and reproduce the table

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic tests.cpp -o tests.exe
.\tests.exe
python benchmark.py cache.exe | Set-Content -Encoding ascii results.csv
```

The benchmark driver uses Python 3.9+ and the standard library. It creates
temporary traces, runs four configurations across three policies and checks
known hit and miss counts. On Linux use `python3 benchmark.py ./cache > results.csv`.

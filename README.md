# E20 Two-Level Cache Simulator

A C++ simulation of the E20 processor and a configurable two-level (L1/L2) cache hierarchy, built for CS-UY 2214. The project is split into two programs that build on each other — a base CPU simulator and a full cache simulator.

---

## Project Structure

```
.
├── src/
│   ├── sim.cpp          # Phase 1 — E20 CPU simulator (no cache)
│   └── simcache.cpp     # Phase 2 — E20 CPU + L1/L2 cache simulator
├── build/
│   ├── sim              # Compiled binary for sim.cpp
│   └── simcache         # Compiled binary for simcache.cpp
├── traces/              # Memory access trace files (.bin + .s)
└── docs/
    ├── cache_simulator_prd.docx       # Project requirements document
    └── cache_simulator_prototype.html # Visual prototype / diagram
```

---

## sim.cpp vs simcache.cpp

| | `sim.cpp` | `simcache.cpp` |
|---|---|---|
| **Purpose** | Phase 1 — pure CPU simulation | Phase 2 — CPU + cache hierarchy |
| **What it does** | Loads an E20 binary, executes all instructions, prints final PC/register/memory state | Everything sim.cpp does, plus simulates L1 and L2 caches with LRU eviction |
| **Cache support** | None | L1 only, or L1 + L2 (configurable via `--cache`) |
| **Output** | Final CPU state (PC, 8 registers, memory dump) | Per-access cache log (HIT / MISS / SW) for each memory instruction |
| **Key addition** | — | `Block` and `Cache` structs, `LRU_protocol()`, `cache_request()` |

In short: `sim.cpp` is the foundation. `simcache.cpp` wraps it with a cache layer that intercepts every `lw` (load) and `sw` (store) instruction and routes it through the cache hierarchy before hitting main memory.

---

## Building

Requires a C++17-compatible compiler (g++ or clang++).

```bash
# Compile the base simulator
g++ -std=c++17 -o build/sim src/sim.cpp

# Compile the cache simulator
g++ -std=c++17 -o build/simcache src/simcache.cpp
```

---

## Usage

### sim — Base CPU Simulator

```bash
./build/sim <trace.bin>
```

Runs the E20 program in `trace.bin` and prints the final state of all registers and memory.

```bash
# Example
./build/sim traces/loop1.bin
```

**Output:**
```
Final state:
    pc=   12
    $0=    0
    $1=   10
    ...
```

---

### simcache — Cache Simulator

```bash
./build/simcache --cache <config> <trace.bin>
```

Runs the same E20 simulation but intercepts every memory access and routes it through a configurable cache.

#### Cache Config Format

**One cache (L1 only):**
```
--cache <size>,<associativity>,<blocksize>
```

**Two caches (L1 + L2):**
```
--cache <L1size>,<L1assoc>,<L1blocksize>,<L2size>,<L2assoc>,<L2blocksize>
```

| Parameter | Description | Valid values |
|---|---|---|
| `size` | Total cache size in memory cells | Powers of 2 |
| `associativity` | Number of ways per set | 1, 2, 4, 8, 16 |
| `blocksize` | Words per cache block | 1, 2, 4, 8, 16, 32, 64 |

The number of rows is computed automatically: `rows = size / (associativity × blocksize)`

#### Examples

```bash
# Direct-mapped L1 cache, size=256, blocksize=4
./build/simcache --cache 256,1,4 traces/loop1.bin

# 4-way associative L1, plus an 8-way associative L2
./build/simcache --cache 256,4,4,2048,8,8 traces/stride4.bin

# Write-through test
./build/simcache --cache 128,2,8 traces/write-through.bin
```

**Output format per memory access:**
```
L1 HIT    pc:   14    addr:   32    row:   4
L1 MISS   pc:   18    addr:   96    row:   6
L2 MISS   pc:   18    addr:   96    row:   3
L1 SW     pc:   22    addr:   48    row:   5
```

- `HIT` — data found in this cache level
- `MISS` — data not found; block loaded from the next level (with LRU eviction if needed)
- `SW` — store-write, data written into this cache level

---

## Trace Files

The `traces/` directory contains E20 assembly programs (`.s`) and their compiled binaries (`.bin`) used to test the simulators.

| File | Description |
|---|---|
| `loop1–3` | Simple loop programs |
| `array-sum` | Array summation (tests sequential access patterns) |
| `array-sum-extended` | Larger array-sum variant |
| `math` | Arithmetic operations |
| `subroutine1–2` | Function call / return sequences |
| `vars1` | Variable access patterns |
| `assoc2`, `assoc2a` | Associativity stress tests |
| `stride4` | Strided memory access (cache-unfriendly pattern) |
| `write-through` | Store-heavy program |
| `test` | General-purpose test |

---

## How the Cache Works

1. On every `lw` or `sw` instruction, `simcache` computes the memory address.
2. It checks L1 first. If the block's tag matches a valid entry in the target row → **HIT**.
3. On a **MISS**, the block is loaded into L1 (and L2 if configured). If the row is full, the **Least Recently Used** block is evicted.
4. With two caches, a miss in L1 checks L2 before going to main memory. A hit in L2 does not back-fill L1.
5. Stores (`sw`) are written into all cache levels unconditionally (**write-through** behavior), logged as `SW`.

---

## Course

CS-UY 2214 — Computer Architecture and Organization  
New York University Tandon School of Engineering  
Adapted from starter code by Jeff Epstein

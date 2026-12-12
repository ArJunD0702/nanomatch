# NanoMatch: Ultra-Low Latency Order Matching Engine

## Introduction
NanoMatch is a deterministic, sub-microsecond limit order book (LOB) and matching engine written in C++17. The primary goal of this project is to demonstrate hardware sympathy. In high-frequency trading (HFT), the most brilliant trading algorithm is not truly useful if the underlying execution engine is not fast enough.

Standard C++ abstractions (`std::unordered_map`, `std::list`, `new`/`delete`) are designed for general-purpose safety, not deterministic latency. They scatter data across the heap, defeating the CPU's hardware prefetcher, and rely heavily on OS memory allocators. NanoMatch strips away these abstractions, utilizing contiguous custom data structures, memory mapping, and lock-free concurrency to process NASDAQ TotalView ITCH 5.0 market data at over 8.3 million messages per second.

This project is divided into two executable targets to measure different performance profiles:
*   **`nanomatch_bench`**: Isolates the core matching engine using Google Benchmark to measure the absolute latency (in nanoseconds) of individual operations like Add, Cancel, and Execute.
*   **`nanomatch`**: Replays a massive 12GB+ NASDAQ ITCH daily file to measure overall system throughput (messages per second) and memory-mapped ingestion speed.

---

## Architecture: No-Copy Data Ingestion

The NASDAQ ITCH file contains millions of binary messages. Reading this using standard `std::ifstream` would require copying gigabytes of data from the kernel space to the application's user space, destroying throughput.

NanoMatch solves this using **Memory-Mapped Files (`mmap`)**. 
The `mmap` system call maps the ITCH file directly into the program's virtual address space. As the parser walks through the file, the OS loads pages into memory on demand. Because the file is binary, we can use `reinterpret_cast` to cast the raw memory addresses directly into our packed Protocol structs (like `AddOrder`).
*   **Result:** Zero copying of bytes. 
*   **Endianness:** Network packets arrive in Big-Endian format. We utilize custom `r16`, `r32`, and `r64` structs that intercept the byte payload and perform bitwise shifts to convert them to the Little-Endian format required by x86 CPUs, avoiding any unaligned memory access faults.

---

## Inside the Matching Core

The core of the engine is designed entirely around CPU cache lines. Every data structure is built to try reduce the number of cache misses.

### 1. The Pre-Allocated Order Pool
Dynamic memory allocation (`new Order()`) is bad for latency. It forces the OS to search the heap for free space, causing fragmentation and unpredictable execution times.

NanoMatch uses a custom **`OrderPool`**. 
At startup, it asks the OS for memory exactly once, allocating a massive contiguous array of 10,000,000 `Order` structs. To manage free memory in O(1) time, it utilizes a stack of `free_indices_`.
*   **Allocation:** Pop an index off the top of the stack and return the pointer to that slot in the array.
*   **Deallocation:** Push the index of the removed order back onto the stack.
Because allocations and deallocations reuse the same indices, newly freed memory is immediately recycled for the next order, keeping the data piping hot in the L1 cache.

### 2. Cache-Friendly Hash Tables (`FlatHashTable`)
Standard `std::unordered_map` relies on linked lists (chaining) to handle hash collisions. Following pointers to isolated nodes in the heap forces the CPU to stall while waiting for RAM fetches.

NanoMatch implements a custom **`FlatHashTable`** utilizing open-addressing and linear probing.
All `Entry` structs are packed sequentially in a single contiguous array. If a hash collision occurs, the engine simply checks the very next slot in memory. This continuous traversal allows the CPU's hardware prefetcher to load the next slots into the cache before the engine even asks for them.
*   **Tombstone Deletions:** When an order is executed or canceled, we cannot simply mark its hash table slot as `EMPTY`. Doing so would break the linear probe chain for any orders that collided and were stored after it. Instead, we mark it as `DELETED` (a tombstone), instructing the lookup loop to keep probing.

### 3. Order Books and Price Levels
Instead of using (slow) `std::map` trees, each `OrderBook` maintains two `FlatHashTable`s (one for Bids, one for Asks) that map discrete price points to a `PriceLevel` struct.

Each `PriceLevel` manages an intrusive doubly-linked list of `Order` structs. Because the `next` and `prev` pointers live directly inside the `Order` memory block (provided by the `OrderPool`), iterating through the queue to enforce price-time priority requires zero additional pointer hops to external nodes.

---

## Lock-Free Concurrency & False Sharing Prevention

When orders match, the engine must generate an execution report (`TradeLogger`). However, writing to a `.csv` file on a disk takes milliseconds, which would halt the nanosecond-speed matching engine.

To solve this, NanoMatch uses a **Single-Producer-Single-Consumer (SPSC) Ring Buffer**.
*   **The Producer:** The main thread executing the matches pushes trade records into the buffer instantly and immediately continues matching.
*   **The Consumer:** A detached background thread continuously drains the buffer and handles the slow disk I/O.

The queue is entirely lock-free, utilizing `std::atomic` indices. However, this introduces the risk of False Sharing.
CPUs load memory in 64-byte cache lines. If the Producer's write index (`local_tail_`) and the Consumer's read index (`local_head_`) happen to sit on the same cache line in RAM, every update by the Producer will invalidate the Consumer's cache across the CPU cores, causing catastrophic performance degradation.
NanoMatch solves this by explicitly padding the atomic variables using `alignas(64)`, forcing them onto separate cache lines and ensuring the cores never stall each other.

---

## Performance & Benchmarks

The benchmarks below empirically validate the cache-optimized design. Tests were executed on an Arch Linux environment utilizing a 24-core CPU at 5.0 GHz with 48 KiB L1 Data Caches.

### 1. Google Benchmark Results (Microbenchmarks)
This benchmark isolates the engine and compares the custom data structures against an STL baseline (`std::unordered_map` + `new Order`). 

![Microbenchmarks & Cache](screenshots/bench.png)

*   **Optimized `AddOrder`:** 28.1 ns / op (vs 52.7 ns for the STL Baseline)
*   **Optimized `AddOrder` p99 Latency:** 8.68 ns (vs 667.1 ns for the STL Baseline)
*   **L1 Data Cache Miss Rate:** 0.98%

**Interpretation:** The custom `OrderPool` and `FlatHashTable` completely eliminate the severe tail latency (p99) spikes caused by the OS heap allocator in the STL baseline, dropping worst-case latency from ~667ns down to under 9ns.

### 2. Full System Replay
This test feeds a raw, multi-ticker ITCH binary file through the memory-mapped parser and routes it into the matching engine.

![System Replay](screenshots/throughput.png)

*   **Throughput:** 8.34 Million messages/sec
*   **Total Messages Processed:** 282,229,684
*   **End-to-End p50 Latency:** 168 CPU Cycles

### 3. CPU Profiling (Flame Graph)
A visual flame graph generated via Linux `perf`, capturing the CPU's call stack and execution time overhead.

![CPU Flame Graph](screenshots/graph.png)

**Interpretation:** The absence of `operator new`, `malloc`, or `std::__detail::_Map_base` in the optimized execution paths confirms that the system successfully bypasses kernel abstractions, keeping processing time strictly bound to the core matching logic.

---

## Build & Run Instructions

**Prerequisites:**
Ensure `cmake` and a modern C++ compiler (GCC 9+ or Clang) are installed on your system.

**Build Steps:**
Generate the build files and compile the executables using the following commands:
```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

**Run Microbenchmarks:**
To execute the Google Benchmark suite and verify low-level operation latency:
```bash
./nanomatch_bench
```

**Run ITCH Replay Engine:**
To run the main execution engine, pass the path to extracted ITCH file. An ITCH file is not provided in the repository:
```bash
./nanomatch path/to/your/itch/file
```

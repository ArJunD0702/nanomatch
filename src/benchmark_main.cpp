#include <benchmark/benchmark.h>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <x86intrin.h>

#include "MatchingEngine.hpp"
#include "TradeLogger.hpp"
#include "Order.hpp"

// Lock iterations to 8M to prevent OrderPool exhaustion (Capacity is 10M)
constexpr uint64_t BENCH_ITERS = 8000000;
// Exact hardware TSC frequency got from journalctl
constexpr double CLOCK_GHZ = 2.4192; 

// STL baseline
static void BM_STLBaseline_AddOrder(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  std::unordered_map<uint64_t, Order*> stl_map;
  uint64_t order_id = 1;

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    Order* new_order = new Order();
    new_order->order_id = order_id;
    stl_map[order_id] = new_order;

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);
    order_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ; 
  }

  for (auto& pair : stl_map) {
    delete pair.second;
  }
}

// Optimized AddOrder
static void BM_Optimized_AddOrder(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  TradeLogger dummy_logger("dummy.csv", 1024);
  MatchingEngine engine(dummy_logger);
  uint64_t order_id = 1;

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    engine.add_order(1, order_id, true, 100, 50000);

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);
    order_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ;
  }
}

// ExecuteOrder
static void BM_ExecuteOrder_Full(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  TradeLogger dummy_logger("dummy.csv", 1024);
  MatchingEngine engine(dummy_logger);

  // Setup: Fill the book before the timer starts
  for (uint64_t i = 1; i <= BENCH_ITERS; ++i) {
    engine.add_order(1, i, true, 100, 50000);
  }

  uint64_t order_id = 1;

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    // Executing all 100 shares forces unlinking and deallocation
    engine.execute_order(1, order_id, 100, 1, 0);

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);
    order_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ; 
  }
}

// CancelOrder
static void BM_CancelOrder_Partial(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  TradeLogger dummy_logger("dummy.csv", 1024);
  MatchingEngine engine(dummy_logger);

  for (uint64_t i = 1; i <= BENCH_ITERS; ++i) {
    engine.add_order(1, i, true, 100, 50000);
  }

  uint64_t order_id = 1;

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    // Canceling 50 shares tests the lightweight arithmetic path
    engine.cancel_order(1, order_id, 50);

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);
    order_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ; 
  }
}

// DeleteOrder
static void BM_DeleteOrder(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  TradeLogger dummy_logger("dummy.csv", 1024);
  MatchingEngine engine(dummy_logger);

  for (uint64_t i = 1; i <= BENCH_ITERS; ++i) {
    engine.add_order(1, i, true, 100, 50000);
  }

  uint64_t order_id = 1;

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    engine.delete_order(1, order_id);

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);
    order_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ; 
  }
}

// ReplaceOrder
static void BM_ReplaceOrder(benchmark::State& state) {
  std::vector<uint64_t> cycle_durations;
  cycle_durations.reserve(BENCH_ITERS); 

  TradeLogger dummy_logger("dummy.csv", 1024);
  MatchingEngine engine(dummy_logger);

  for (uint64_t i = 1; i <= BENCH_ITERS; ++i) {
    engine.add_order(1, i, true, 100, 50000);
  }

  uint64_t old_id = 1;
  uint64_t new_id = BENCH_ITERS + 1; 

  for (auto _ : state) {
    uint64_t start = __rdtsc();

    // Tests unlinking the old order, allocating new memory, and hashing the new ID
    engine.replace_order(1, old_id, new_id, 200, 50005);

    uint64_t end = __rdtsc();
    cycle_durations.push_back(end - start);

    old_id++;
    new_id++;
  }

  state.SetItemsProcessed(state.iterations()); 

  if (!cycle_durations.empty()) {
    std::sort(cycle_durations.begin(), cycle_durations.end());
    size_t p99_idx = static_cast<size_t>(cycle_durations.size() * 0.99);
    state.counters["p99_cycles"] = cycle_durations[p99_idx];
    state.counters["p99_ns"] = static_cast<double>(cycle_durations[p99_idx]) / CLOCK_GHZ; 
  }
}

// Register all benchmarks with the hardcoded iteration cap
BENCHMARK(BM_STLBaseline_AddOrder)->Iterations(BENCH_ITERS);
BENCHMARK(BM_Optimized_AddOrder)->Iterations(BENCH_ITERS);
BENCHMARK(BM_ExecuteOrder_Full)->Iterations(BENCH_ITERS);
BENCHMARK(BM_CancelOrder_Partial)->Iterations(BENCH_ITERS);
BENCHMARK(BM_DeleteOrder)->Iterations(BENCH_ITERS);
BENCHMARK(BM_ReplaceOrder)->Iterations(BENCH_ITERS);

BENCHMARK_MAIN();

#include "Parser.hpp"
#include "MatchingEngine.hpp"
#include "TradeLogger.hpp"

#include <chrono>
#include <iostream>
#include <vector>
#include <algorithm>

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <itch_file>\n";
    return 1;
  }

  TradeLogger logger("executions.csv", 16'777'216);
  MatchingEngine engine(logger);

  MappedFile file = map_itch_file(argv[1]);

  std::vector<uint64_t> latencies;
  latencies.reserve(30'000'000);

  logger.start();

  auto start = std::chrono::steady_clock::now();

  ParseStats stats = parse_itch_stream(file, engine, latencies);

  auto end = std::chrono::steady_clock::now();

  logger.stop();

  unmap_itch_file(file);

  std::chrono::duration<double> elapsed = end - start;

  std::sort(latencies.begin(), latencies.end());

  std::cout << "--- Parse Statistics ---\n";
  std::cout << "Total Messages     : " << stats.total_messages << '\n';
  std::cout << "Add Orders (A/F)   : " << stats.adds << '\n';
  std::cout << "Executions (E/C)   : " << stats.executes << '\n';
  std::cout << "Cancels (X)        : " << stats.cancels << '\n';
  std::cout << "Deletes (D)        : " << stats.deletes << '\n';
  std::cout << "Replaces (U)       : " << stats.replaces << '\n';

  std::cout << "\n--- Performance ---\n";
  std::cout << "Replay time        : " << elapsed.count() << " s\n";
  std::cout << "Throughput         : " << (stats.total_messages / elapsed.count()) / 1e6 << " M msg/s\n\n";

  if (!latencies.empty()) {
    size_t count = latencies.size();

    uint64_t p50 = latencies[count * 0.50];
    uint64_t p90 = latencies[count * 0.90];
    uint64_t p99 = latencies[count * 0.99];
    uint64_t p999 = latencies[count * 0.999];

    std::cout << "--- Latency Percentiles (CPU Cycles) ---\n";
    std::cout << "p50   : " << p50 << '\n';
    std::cout << "p90   : " << p90 << '\n';
    std::cout << "p99   : " << p99 << '\n';
    std::cout << "p99.9 : " << p999 << '\n';
  }

  return 0;
}

#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

struct MappedFile {
  const uint8_t* data = nullptr;
  size_t size = 0;
  int fd = -1;
};

MappedFile map_itch_file(const std::string& filepath);
void unmap_itch_file(MappedFile& mapped);

class MatchingEngine;

struct ParseStats {
  uint64_t total_messages = 0;
  uint64_t adds = 0;       // A and F combined
  uint64_t executes = 0;   // E and C combined
  uint64_t cancels = 0;    // X
  uint64_t deletes = 0;    // D
  uint64_t replaces = 0;   // U
};

ParseStats parse_itch_stream(const MappedFile& file, MatchingEngine& engine, std::vector<uint64_t>& latencies);

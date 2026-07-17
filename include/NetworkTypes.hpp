#pragma once

#include <cstdint>

#pragma pack(push, 1)

struct r16 {
  uint8_t data[2];

  // Converts a 16-bit integer from Big-Endian (network byte order) 
  // to Little-Endian (host system byte order).
  inline operator uint16_t() const {
    return (static_cast<uint16_t>(data[0]) << 8) |
           (static_cast<uint16_t>(data[1]));
  }
};

struct r32 {
  uint8_t data[4];

  inline operator uint32_t() const {
    return (static_cast<uint32_t>(data[0]) << 24) |
           (static_cast<uint32_t>(data[1]) << 16) |
           (static_cast<uint32_t>(data[2]) <<  8) |
           (static_cast<uint32_t>(data[3]));
  }
};

struct r48 {
  uint8_t data[6];

  inline operator uint64_t() const {
    return (static_cast<uint64_t>(data[0]) << 40) |
           (static_cast<uint64_t>(data[1]) << 32) |
           (static_cast<uint64_t>(data[2]) << 24) |
           (static_cast<uint64_t>(data[3]) << 16) |
           (static_cast<uint64_t>(data[4]) <<  8) |
           (static_cast<uint64_t>(data[5]));
  }
};

struct r64 {
  uint8_t data[8];

  inline operator uint64_t() const {
    return (static_cast<uint64_t>(data[0]) << 56) |
           (static_cast<uint64_t>(data[1]) << 48) |
           (static_cast<uint64_t>(data[2]) << 40) |
           (static_cast<uint64_t>(data[3]) << 32) |
           (static_cast<uint64_t>(data[4]) << 24) |
           (static_cast<uint64_t>(data[5]) << 16) |
           (static_cast<uint64_t>(data[6]) <<  8) |
           (static_cast<uint64_t>(data[7]));
  }
};

#pragma pack(pop)

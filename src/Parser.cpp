#define ENABLE_BENCHMARK 1

#include "Parser.hpp"
#include "Protocol.hpp"
#include "MatchingEngine.hpp"

#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <x86intrin.h>

MappedFile map_itch_file(const std::string& filepath) {
  MappedFile mapped;
  mapped.fd = open(filepath.c_str(), O_RDONLY);

  if (mapped.fd < 0) {
    throw std::runtime_error(filepath);
  }

  struct stat sb;
  if (fstat(mapped.fd, &sb) < 0) {
    close(mapped.fd);
    throw std::runtime_error("");
  }
  mapped.size = sb.st_size;

  void* addr = mmap(nullptr, mapped.size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, mapped.fd, 0);
  if (addr == MAP_FAILED) {
    close(mapped.fd);
    throw std::runtime_error("");
  }

  mapped.data = static_cast<const uint8_t*>(addr);
  return mapped;
}

void unmap_itch_file(MappedFile& mapped) {
  if (mapped.data && mapped.size > 0) {
    munmap(const_cast<uint8_t*>(mapped.data), mapped.size);
    mapped.data = nullptr;
    mapped.size = 0;
  }

  if (mapped.fd >= 0) {
    close(mapped.fd);
    mapped.fd = -1;
  }
}

ParseStats parse_itch_stream(const MappedFile& file, MatchingEngine& engine, std::vector<uint64_t>& latencies) {
  size_t offset = 0;
  ParseStats stats;

  while (offset + sizeof(r16) <= file.size) {
    const uint16_t msg_len = *reinterpret_cast<const r16*>(file.data + offset);
    offset += sizeof(r16);

    if (offset + msg_len > file.size) {
      throw std::runtime_error("");
    }

    // Zero-Copy Parsing:
    // Instead of reading bytes into a local buffer, we cast the memory-mapped
    // OS page directly into our Protocol structs.
    //
    // Note: The structs in Protocol.hpp must be packed (#pragma pack(push, 1))
    // to prevent the compiler from inserting padding bytes, which would misalign
    // the payload with the actual ITCH binary specification.
    const char message_type = payload[0];
    const uint8_t* payload = file.data + offset;
    const char message_type = payload[0];

#ifdef ENABLE_BENCHMARK
    unsigned int aux_start;
    uint64_t start_cycles = __rdtscp(&aux_start);
#endif

    switch (message_type) {
      case 'A': {
        stats.adds++;
        const auto* msg = reinterpret_cast<const AddOrder*>(payload);
        engine.add_order(msg->stock_locate, msg->order_reference_number, msg->buy_sell_indicator == 'B', msg->shares, msg->price);
        break;
      }
      case 'F': {
        stats.adds++;
        const auto* msg = reinterpret_cast<const AddOrderMPID*>(payload);
        engine.add_order(msg->stock_locate, msg->order_reference_number, msg->buy_sell_indicator == 'B', msg->shares, msg->price);
        break;
      }
      case 'E': {
        stats.executes++;
        const auto* msg = reinterpret_cast<const OrderExecuted*>(payload);
        engine.execute_order(msg->stock_locate, msg->order_reference_number, msg->executed_shares,
        *reinterpret_cast<const r64*>(payload + 23), *reinterpret_cast<const r48*>(payload + 5));
        break;
      }
      case 'C': {
        stats.executes++;
        const auto* msg = reinterpret_cast<const OrderExecutedWithPrice*>(payload);
        engine.execute_order_with_price(msg->stock_locate, msg->order_reference_number, msg->executed_shares,
        msg->execution_price, *reinterpret_cast<const r64*>(payload + 23), *reinterpret_cast<const r48*>(payload + 5));
        break;
      }
      case 'X': {
        stats.cancels++;
        const auto* msg = reinterpret_cast<const OrderCancel*>(payload);
        engine.cancel_order(msg->stock_locate, msg->order_reference_number, msg->cancelled_shares);
        break;
      }
      case 'D': {
        stats.deletes++;
        const auto* msg = reinterpret_cast<const OrderDelete*>(payload);
        engine.delete_order(msg->stock_locate, msg->order_reference_number);
        break;
      }
      case 'U': {
        stats.replaces++;
        const auto* msg = reinterpret_cast<const OrderReplace*>(payload);
        engine.replace_order(msg->stock_locate, msg->original_order_reference_number, msg->new_order_reference_number, msg->shares, msg->price);
        break;
      }
      default: {
        break;
      }
    }

#ifdef ENABLE_BENCHMARK
    unsigned int aux_end;
    uint64_t end_cycles = __rdtscp(&aux_end);
    latencies.push_back(end_cycles - start_cycles);
#endif

    offset += msg_len;
    stats.total_messages++; // Count every message parsed
  }

  return stats;
}

#pragma once

#include <atomic>
#include <vector>
#include <string>
#include <fstream>
#include <thread>
#include <charconv>
#include <stdexcept>
#include <cstdint>
#include <x86intrin.h>

struct TradeRecord {
  uint64_t timestamp;
  uint64_t order_id;
  uint64_t match_number;
  uint32_t shares;
  uint32_t price;
  char type;
};

class TradeLogger {
public:
  explicit TradeLogger(const std::string& filename, size_t capacity = 1'048'576)
    : capacity_(capacity), mask_(capacity - 1), buffer_(capacity), is_running_(false) {
    if ((capacity & (capacity - 1)) != 0) {
      throw std::invalid_argument("Capacity must be a power of 2");
    }
    out_file_.open(filename, std::ios::binary | std::ios::trunc);
    if (out_file_.is_open()) {
      out_file_ << "Timestamp,OrderID,Shares,Price,MatchNumber,Type\n";
    }
  }

  ~TradeLogger() {
    stop();
  }

  TradeLogger(const TradeLogger&) = delete;
  TradeLogger& operator=(const TradeLogger&) = delete;

  void start() {
    if (is_running_.exchange(true)) {
      return;
    }
    writer_thread_ = std::thread(&TradeLogger::process_logs, this);
  }

  void stop() {
    if (!is_running_.exchange(false)) {
      return;
    }
    if (writer_thread_.joinable()) {
      writer_thread_.join();
    }
    flush_remaining();
  }

  inline bool log_trade(
    uint64_t timestamp,
    uint64_t order_id,
    uint32_t shares,
    uint32_t price,
    uint64_t match_number,
    char type
  ) {
    size_t next_tail = (local_tail_ + 1) & mask_;

    if (next_tail == cached_head_) {
      cached_head_ = head_.load(std::memory_order_acquire);
      if (next_tail == cached_head_) {
        return false;
      }
    }

    TradeRecord& record = buffer_[local_tail_];
    record.timestamp = timestamp;
    record.order_id = order_id;
    record.shares = shares;
    record.price = price;
    record.match_number = match_number;
    record.type = type;

    local_tail_ = next_tail;

    tail_.store(local_tail_, std::memory_order_release);
    return true;
  }

private:
  size_t capacity_;
  size_t mask_;
  std::vector<TradeRecord> buffer_;

  // --- PRODUCER STATE (Core A) ---
  // alignas(64) pads the variables to the exact size of an x86 L1 cache line
  // Prevents both CPU cores invalidating cache lines.
  alignas(64) size_t local_tail_{0}; 
  size_t cached_head_{0}; 

  // Written by Producer, read by Consumer.
  // memory_order_release ensures all prior writes to the buffer_ are visible
  // to the consumer before the tail index is updated.
  std::atomic<size_t> tail_{0};

  // --- CONSUMER STATE (Core B) ---
  alignas(64) size_t local_head_{0};
  size_t cached_tail_{0};
  std::atomic<size_t> head_{0}; // Written by Consumer, read by Producer

  std::atomic<bool> is_running_;
  std::thread writer_thread_;
  std::ofstream out_file_;

  template <typename T>
  inline void write_int(T value) {
    char buf[32];
    auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), value);
    out_file_.write(buf, ptr - buf);
  }

  inline void write_record(const TradeRecord& record) {
    write_int(record.timestamp);
    out_file_.put(',');
    write_int(record.order_id);
    out_file_.put(',');
    write_int(record.shares);
    out_file_.put(',');
    if (record.type == 'C') {
      write_int(record.price);
    }
    out_file_.put(',');
    write_int(record.match_number);
    out_file_.put(',');
    out_file_.put(record.type);
    out_file_.put('\n');
  }

  void process_logs() {
    while (is_running_.load(std::memory_order_relaxed)) {
      if (local_head_ == cached_tail_) {
        cached_tail_ = tail_.load(std::memory_order_acquire);
        if (local_head_ == cached_tail_) {
          _mm_pause();
          continue;
        }
      }

      while (local_head_ != cached_tail_) {
        write_record(buffer_[local_head_]);
        local_head_ = (local_head_ + 1) & mask_;
      }

      head_.store(local_head_, std::memory_order_release);
    }
  }

  void flush_remaining() {
    cached_tail_ = tail_.load(std::memory_order_acquire);
    while (local_head_ != cached_tail_) {
      write_record(buffer_[local_head_]);
      local_head_ = (local_head_ + 1) & mask_;
    }
    head_.store(local_head_, std::memory_order_release);
    out_file_.flush();
  }
};

#pragma once

#include <cstddef>
#include <stdexcept>
#include <cstdint>
#include "Order.hpp"

class OrderPool {
public:
  explicit OrderPool(size_t capacity = 10'000'000);

  ~OrderPool();

  OrderPool(const OrderPool&) = delete;
  OrderPool& operator=(const OrderPool&) = delete;

  Order* allocate();

  void deallocate(Order* order);

private:
  Order* pool_ = nullptr;
  uint32_t* free_indices_ = nullptr;
  size_t top_ = 0;
  size_t capacity_ = 0;
};

inline OrderPool::OrderPool(size_t capacity) {
  if (capacity == 0) {
    throw std::invalid_argument("OrderPool capacity must be positive.");
  }

  capacity_ = capacity;

  pool_ = new Order[capacity_];
  free_indices_ = new uint32_t[capacity_];

  for (size_t i = 0; i < capacity_; i++) {
    free_indices_[i] = static_cast<uint32_t>(capacity_ - 1 - i);
  }

  top_ = capacity_;
}

inline OrderPool::~OrderPool() {
  delete[] pool_;
  delete[] free_indices_;
}

inline Order* OrderPool::allocate() {
  if (top_ == 0) [[unlikely]] {
    throw std::runtime_error("OrderPool exhausted.");
  }

  top_--;
  uint32_t index = free_indices_[top_];

  Order* order = &pool_[index];

  order->prev = nullptr;
  order->next = nullptr;
  order->level = nullptr;

  return order;
}

inline void OrderPool::deallocate(Order* order) {
  order->prev = nullptr;
  order->level = nullptr;

  uint32_t index = static_cast<uint32_t>(order - pool_);

  free_indices_[top_] = index;
  top_++;
}

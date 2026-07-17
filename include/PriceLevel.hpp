#pragma once

#include <cstdint>

struct Order;

struct PriceLevel {
  uint32_t price = 0;
  uint32_t total_shares = 0;
  uint32_t order_count = 0;

  bool is_buy = false;

  Order* head = nullptr;
  Order* tail = nullptr;
};

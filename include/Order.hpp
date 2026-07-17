#pragma once

#include <cstdint>

struct PriceLevel;

struct Order {
  uint64_t order_id;
  uint32_t shares;
  uint32_t price;

  PriceLevel* level;
  Order* prev;
  Order* next;
};

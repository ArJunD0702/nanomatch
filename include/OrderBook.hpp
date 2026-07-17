#pragma once

#include "FlatHashTable.hpp"
#include "PriceLevel.hpp"
#include <cstdint>

class MatchingEngine;

class OrderBook {
public:
  OrderBook() = default;
  ~OrderBook();

  OrderBook(const OrderBook&) = delete;
  OrderBook& operator=(const OrderBook&) = delete;

  void add_order(MatchingEngine& engine, uint64_t order_id, bool is_buy, uint32_t shares, uint32_t price);

private:
  FlatHashTable<uint32_t, PriceLevel*> bids_;
  FlatHashTable<uint32_t, PriceLevel*> asks_;
  FlatHashTable<uint32_t, PriceLevel*>& get_side(bool is_buy);
};

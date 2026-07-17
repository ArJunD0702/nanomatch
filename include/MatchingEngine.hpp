#pragma once

#include "OrderPool.hpp"
#include "FlatHashTable.hpp"
#include "TradeLogger.hpp"
#include <cstdint>

class Order;
class OrderBook;

class MatchingEngine {
public:
  explicit MatchingEngine(TradeLogger& logger);
  ~MatchingEngine();

  MatchingEngine(const MatchingEngine&) = delete;
  MatchingEngine& operator=(const MatchingEngine&) = delete;

  void add_order(uint16_t stock_locate, uint64_t order_id, bool is_buy, uint32_t shares, uint32_t price);
  void execute_order(uint16_t stock_locate, uint64_t order_id, uint32_t executed_shares, uint64_t match_number,
  uint64_t timestamp);

  void execute_order_with_price(uint16_t stock_locate, uint64_t order_id, uint32_t executed_shares,
  uint32_t execution_price, uint64_t match_number, uint64_t timestamp);

  void cancel_order(uint16_t stock_locate, uint64_t order_id, uint32_t cancelled_shares);
  void delete_order(uint16_t stock_locate, uint64_t order_id);
  void replace_order(uint16_t stock_locate, uint64_t old_order_id, uint64_t new_order_id, uint32_t shares,
  uint32_t price);

private:
  static constexpr uint32_t MAX_STOCKS = 65536;
  OrderBook* books[MAX_STOCKS] = {};
  OrderPool order_pool{10'000'000};
  FlatHashTable<uint64_t, Order*> order_map;
  TradeLogger& logger_;

  OrderBook* get_book(uint16_t stock_locate);
  Order* find_order(uint64_t order_id);

  void register_order(uint64_t order_id, Order* order);
  void unregister_order(uint64_t order_id);
  void unlink_order(Order* order);

  friend class OrderBook;
};

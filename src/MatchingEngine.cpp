#include "MatchingEngine.hpp"
#include "OrderBook.hpp"
#include "OrderPool.hpp"
#include "FlatHashTable.hpp"
#include "Order.hpp"
#include "PriceLevel.hpp"

MatchingEngine::MatchingEngine(TradeLogger& logger) : logger_(logger) {}

MatchingEngine::~MatchingEngine() {
  for (uint32_t i = 0; i < MAX_STOCKS; ++i) {
    delete books[i];
  }
}

OrderBook* MatchingEngine::get_book(uint16_t stock_locate) {
  if (books[stock_locate] == nullptr) {
    books[stock_locate] = new OrderBook();
  }

  return books[stock_locate];
}

Order* MatchingEngine::find_order(uint64_t order_id) {
  return order_map.find(order_id);
}

void MatchingEngine::register_order(uint64_t order_id, Order* order) {
  order_map.insert(order_id, order);
}

void MatchingEngine::unregister_order(uint64_t order_id) {
  order_map.erase(order_id);
}

void MatchingEngine::unlink_order(Order* order) {
  PriceLevel* level = order->level;

  if (order->prev) {
    order->prev->next = order->next;
  }
  else {
    level->head = order->next;
  }

  if (order->next) {
    order->next->prev = order->prev;
  }
  else {
    level->tail = order->prev;
  }

  level->order_count--;
  level->total_shares -= order->shares;
}

void MatchingEngine::add_order(uint16_t stock_locate, uint64_t order_id, bool is_buy, uint32_t shares, uint32_t price) {
  get_book(stock_locate)->add_order(*this, order_id, is_buy, shares, price);
}

void MatchingEngine::execute_order(uint16_t stock_locate, uint64_t order_id, uint32_t executed_shares,
uint64_t match_number, uint64_t timestamp) {
  (void)stock_locate;

  Order* order = order_map.find(order_id);
  if (!order) {
    return;
  }

  PriceLevel* level = order->level;

  if (executed_shares >= order->shares) {
    unlink_order(order);
    order_map.erase(order_id);
    order_pool.deallocate(order);
  }
  else {
    order->shares -= executed_shares;
    level->total_shares -= executed_shares;
  }

  logger_.log_trade(timestamp, order_id, executed_shares, 0, match_number, 'E');
}

void MatchingEngine::execute_order_with_price(uint16_t stock_locate, uint64_t order_id, uint32_t executed_shares,
uint32_t execution_price, uint64_t match_number, uint64_t timestamp) {
  (void)stock_locate;

  Order* order = order_map.find(order_id);
  if (!order) {
    return;
  }

  PriceLevel* level = order->level;

  if (executed_shares >= order->shares) {
    unlink_order(order);
    order_map.erase(order_id);
    order_pool.deallocate(order);
  }
  else {
    order->shares -= executed_shares;
    level->total_shares -= executed_shares;
  }

  logger_.log_trade(timestamp, order_id, executed_shares, execution_price, match_number, 'C');
}

void MatchingEngine::cancel_order(uint16_t stock_locate, uint64_t order_id, uint32_t cancelled_shares) {
  (void)stock_locate;

  Order* order = order_map.find(order_id);
  if (!order) {
    return;
  }

  PriceLevel* level = order->level;

  if (cancelled_shares >= order->shares) {
    unlink_order(order);
    order_map.erase(order_id);
    order_pool.deallocate(order);
  }
  else {
    order->shares -= cancelled_shares;
    level->total_shares -= cancelled_shares;
  }
}

void MatchingEngine::delete_order(uint16_t stock_locate, uint64_t order_id) {
  (void)stock_locate;

  Order* order = order_map.find(order_id);
  if (!order) {
    return;
  }

  unlink_order(order);
  order_map.erase(order_id);
  order_pool.deallocate(order);
}

void MatchingEngine::replace_order(uint16_t stock_locate, uint64_t old_order_id, uint64_t new_order_id, 
uint32_t shares, uint32_t price) {
  Order* old_order = order_map.find(old_order_id);
  if (!old_order) {
    return;
  }

  bool is_buy = old_order->level->is_buy;

  unlink_order(old_order);
  order_map.erase(old_order_id);
  order_pool.deallocate(old_order);
  add_order(stock_locate, new_order_id, is_buy, shares, price);
}

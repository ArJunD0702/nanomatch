#include "OrderBook.hpp"
#include "MatchingEngine.hpp"
#include "Order.hpp"
#include "PriceLevel.hpp"

FlatHashTable<uint32_t, PriceLevel*>& OrderBook::get_side(bool is_buy) {
  return (is_buy ? bids_ : asks_);
}

OrderBook::~OrderBook() {
  bids_.delete_all_values();
  bids_.clear();

  asks_.delete_all_values();
  asks_.clear();
}

void OrderBook::add_order(MatchingEngine& engine, uint64_t order_id, bool is_buy, uint32_t shares, uint32_t price) {
  FlatHashTable<uint32_t, PriceLevel*>& side = get_side(is_buy);
  PriceLevel* level = side.find(price);

  if (level == nullptr) {
    level = new PriceLevel();
    level->price = price;
    level->is_buy = is_buy;
    side.insert(price, level);
  }

  Order* order = engine.order_pool.allocate();

  order->order_id = order_id;
  order->shares = shares;
  order->price = price;
  order->level = level;

  order->prev = level->tail;
  order->next = nullptr;

  if (level->tail) {
    level->tail->next = order;
  }
  else {
    level->head = order;
  }

  level->tail = order;
  level->order_count++;
  level->total_shares += shares;
  engine.register_order(order_id, order);
}

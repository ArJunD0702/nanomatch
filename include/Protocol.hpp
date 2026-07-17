#pragma once

#include "NetworkTypes.hpp"

#pragma pack(push, 1)

struct AddOrder {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
  char buy_sell_indicator;
  r32  shares;
  char stock[8];
  r32  price;
};

struct AddOrderMPID {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
  char buy_sell_indicator;
  r32  shares;
  char stock[8];
  r32  price;
  char attribution[4];
};

struct OrderExecuted {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
  r32  executed_shares;
  r64  match_number;
};

struct OrderExecutedWithPrice {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
  r32  executed_shares;
  r64  match_number;
  char printable;
  r32  execution_price;
};

struct OrderCancel {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
  r32  cancelled_shares;
};

struct OrderDelete {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  order_reference_number;
};

struct OrderReplace {
  char message_type;
  r16  stock_locate;
  r16  tracking_number;
  r48  timestamp;
  r64  original_order_reference_number;
  r64  new_order_reference_number;
  r32  shares;
  r32  price;
};

#pragma pack(pop)

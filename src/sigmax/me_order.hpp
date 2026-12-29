#pragma once

#include <array>
#include <sstream>

#include "constraints.hpp"
#include "order_type.hpp"

namespace sigmax {

struct MEOrder
{
    TickerId ticker_id_{ TickerId_INVALID };
    ClientId client_id_{ ClientId_INVALID };
    OrderId client_order_id_{ OrderId_INVALID };
    OrderId market_order_id_{ OrderId_INVALID };
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    Qty qty_{ Qty_INVALID };
    Priority priority_{ Priority_INVALID };

    MEOrder *prev_order_{ nullptr };
    MEOrder *next_order_{ nullptr };

    MEOrder() = default;
    MEOrder(const TickerId ticker_id,
        const ClientId client_id,
        const OrderId corder_id,
        const OrderId morder_id,
        const Side side,
        const Price price,
        const Qty qty,
        const Priority prio)
        : ticker_id_(ticker_id), client_id_(client_id), client_order_id_(corder_id), market_order_id_(morder_id), side_(side),
          price_(price), qty_(qty), priority_(prio)
    {}

    static std::string ToString(const MEOrder& order);
};

using OrderHashMap = std::array<MEOrder*, ME_MAX_ORDER_IDS>;
using ClientOrderHashMap = std::array<OrderHashMap, ME_MAX_NUM_CLIENTS>;

}// namespace sigmax

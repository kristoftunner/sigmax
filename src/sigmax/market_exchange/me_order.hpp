#pragma once

#include <array>
#include <iterator>
#include <sstream>

#include "constraints.hpp"
#include "helpers.hpp"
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

    static std::string ToString(const MEOrder &order);
};

using OrderHashMap = std::array<MEOrder *, ME_MAX_ORDER_IDS>;
using ClientOrderHashMap = std::array<OrderHashMap, ME_MAX_NUM_CLIENTS>;

struct MEOrdersAtPrice
{
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    MEOrder *first_order_{ nullptr };
    MEOrdersAtPrice *prev_entry_{ nullptr };
    MEOrdersAtPrice *next_entry_{ nullptr };
    MEOrdersAtPrice(const Side side, const Price price, MEOrder *const first_order, MEOrdersAtPrice *const prev_entry, MEOrdersAtPrice *const next_entry)
        : side_(side), price_(price), first_order_(first_order), prev_entry_(prev_entry), next_entry_(next_entry)
    {}

    static std::string ToString(const MEOrdersAtPrice &orders);
};
using OrdersAtPriceHashMap = std::array<MEOrdersAtPrice *, ME_MAX_PRICE_LEVELS>;
}// namespace sigmax
template<> struct fmt::formatter<sigmax::MEOrder> : sigmax::ConverterFormatter<sigmax::MEOrder::ToString>
{
};
template<> struct fmt::formatter<sigmax::MEOrdersAtPrice> : sigmax::ConverterFormatter<sigmax::MEOrdersAtPrice::ToString>
{
};

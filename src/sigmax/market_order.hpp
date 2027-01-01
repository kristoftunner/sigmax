#pragma once

#include <array>
#include <sstream>

#include "constraints.hpp"
#include "order_type.hpp"

namespace sigmax {

struct MarketOrder
{
    OrderId order_id_{ OrderId_INVALID };
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    Qty qty_{ Qty_INVALID };
    Priority priority_{ Priority_INVALID };

    MarketOrder *prev_order_{ nullptr };
    MarketOrder *next_order_{ nullptr };

    MarketOrder() = default;
    MarketOrder(const OrderId order_id,
        const Side side,
        const Price price,
        const Qty qty,
        const Priority priority,
        MarketOrder *const prev_order,
        MarketOrder *const next_order) noexcept
        : order_id_(order_id), side_(side), price_(price), qty_(qty), priority_(priority), prev_order_(prev_order), next_order_(next_order)
    {}

    static std::string ToString(const MarketOrder &order);
};

struct MarketOrdersAtPrice
{
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    MarketOrder *first_mkt_order_{ nullptr };

    MarketOrdersAtPrice *prev_entry_{ nullptr };
    MarketOrdersAtPrice *next_entry_{ nullptr };

    MarketOrdersAtPrice() = default;

    MarketOrdersAtPrice(const Side side,
        const Price price,
        MarketOrder *const first_order,
        MarketOrdersAtPrice *const prev_entry,
        MarketOrdersAtPrice *next_entry)
        : side_(side), price_(price), first_mkt_order_(first_order), prev_entry_(prev_entry), next_entry_(next_entry)
    {}

    static std::string ToString(const MarketOrdersAtPrice &orders);
};

struct BBO{
    Price bid_price_{Price_INVALID};
    Price ask_price_{Price_INVALID};
    Qty bid_qty_{Qty_INVALID};
    Qty ask_qty_{Qty_INVALID};

    static std::string ToString(const BBO& bbo);
};

using OrderHashMap = std::array<MarketOrder *, ME_MAX_ORDER_IDS>;
using OrdersAtPriceHashMap = std::array<MarketOrdersAtPrice *, ME_MAX_PRICE_LEVELS>;

}// namespace sigmax

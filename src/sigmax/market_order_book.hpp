#pragma once

#include "constraints.hpp"
#include "log.hpp"
#include "market_order.hpp"
#include "market_update.hpp"
#include "mempool.hpp"
#include "order_type.hpp"

namespace sigmax {
class TradeEngine;
class MarketOrderBook final
{
public:
    MarketOrderBook(const TickerId ticker_id)
        : ticker_id_(ticker_id), orders_at_price_pool_(ME_MAX_PRICE_LEVELS), order_pool_(ME_MAX_ORDER_IDS)
    {}
    ~MarketOrderBook();

    void SetTradeEngine(TradeEngine *const trade_engine) { trade_engine_ = trade_engine; }
    void OnMarketUpdate(const MEMarketUpdate* const market_update) noexcept;

private:
    const TickerId ticker_id_;
    TradeEngine *trade_engine_{ nullptr };
    OrderHashMap oid_to_order_;
    MemPool<MarketOrdersAtPrice> orders_at_price_pool_;
    MarketOrdersAtPrice *bids_by_price_{ nullptr };
    MarketOrdersAtPrice *asks_by_price_{ nullptr };
    OrdersAtPriceHashMap price_orders_at_price_;
    MemPool<MarketOrder> order_pool_;

    BBO bbo_;

    using MarketOrderBookHashmap = std::array<MarketOrderBook *, ME_MAX_TICKERS>;
};
}// namespace sigmax

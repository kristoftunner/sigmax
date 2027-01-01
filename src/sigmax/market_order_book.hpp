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
    void OnMarketUpdate(const MEMarketUpdate *const market_update) noexcept;

private:
    void UpdateBBO(const bool update_bid, const bool update_ask);
    size_t PriceToindex(Price price) { return static_cast<size_t>(price) % ME_MAX_PRICE_LEVELS; }
    /// @brief Assuming that we do not have a price level at this price
    auto AddOrdersAtPrice(MarketOrdersAtPrice *new_orders_at_price) noexcept
    {
        price_orders_at_price_.at(PriceToindex(new_orders_at_price->price_)) = new_orders_at_price;
        const auto best_orders_by_price{ new_orders_at_price->side_ == Side::BUY ? bids_by_price_ : asks_by_price_ };
        if (!best_orders_by_price) {/// @note edge-case when we the order book side is empty
            (new_orders_at_price->side_ == Side::BUY ? bids_by_price_ : asks_by_price_) = new_orders_at_price;
            new_orders_at_price->prev_entry_ = new_orders_at_price->next_entry_ = new_orders_at_price;
        } else {
            auto target{ best_orders_by_price };
            bool add_after = ((new_orders_at_price->side_ == Side::SELL && new_orders_at_price->price_ > target->price_)
                              || (new_orders_at_price->side_ == Side::BUY && new_orders_at_price->price_ < target->price_));
            if (add_after) {
                target = target->next_entry_;
                add_after = ((new_orders_at_price->side_ == Side::SELL && new_orders_at_price->price_ > target->price_)
                             || (new_orders_at_price->side_ == Side::BUY && new_orders_at_price->price_ < target->price_));
            }
            while (add_after && target != best_orders_by_price) {
                add_after = ((new_orders_at_price->side_ == Side::SELL && new_orders_at_price->price_ > target->price_)
                             || (new_orders_at_price->side_ == Side::BUY && new_orders_at_price->price_ < target->price_));
                if (add_after) { target = target->next_entry_; }
            }
            if (add_after) {/// add new order after target
                if (target == best_orders_by_price) { target = best_orders_by_price->prev_entry_; }
                new_orders_at_price->prev_entry_ = target;
                target->next_entry_->prev_entry_ = target;
                target->next_entry_->next_entry_ = new_orders_at_price;
                new_orders_at_price->next_entry_ = target->next_entry_;
                target->next_entry_ = new_orders_at_price;
            } else {/// add new order before target
                new_orders_at_price->prev_entry_ = target->prev_entry_;
                new_orders_at_price->next_entry_ = target;
                target->prev_entry_->next_entry_ = new_orders_at_price;
                target->prev_entry_ = new_orders_at_price;
                if ((new_orders_at_price->side_ == Side::BUY && new_orders_at_price->price_ > best_orders_by_price->price_)
                    || (new_orders_at_price->side_ == Side::SELL && new_orders_at_price->price_ < best_orders_by_price->price_)) {
                    target->next_entry_ = (target->next_entry_ == best_orders_by_price ? new_orders_at_price : target->next_entry_);
                    (new_orders_at_price->side_ == Side::BUY ? bids_by_price_ : asks_by_price_) = new_orders_at_price;
                }
            }
        }
    }

    void AddOrder(MarketOrder *const order) noexcept
    {
        const MarketOrdersAtPrice *orders_at_price{ GetOrdersAtPrice(order->price_) };
        if (!orders_at_price) {
            order->next_order_ = order->prev_order_ = order;
            MarketOrdersAtPrice *const new_orders_at_price{ orders_at_price_pool_.allocate(
                order->side_, order->price_, order, nullptr, nullptr) };
            AddOrdersAtPrice(new_orders_at_price);
        } else {
            MarketOrder *const first_order{ orders_at_price->first_mkt_order_ };

            first_order->prev_order_->next_order_ = order;
            order->prev_order_ = first_order->prev_order_;
            order->next_order_ = first_order;
            first_order->prev_order_ = order;
        }

        oid_to_order_.at(static_cast<size_t>(order->order_id_)) = order;
    }

    void RemoveOrder(MarketOrder *const order) noexcept;
    void RemoveOrdersAtPrice(const Side side, const Price price) noexcept;
    Qty CheckForMatch(const ClientId client_id,
        const OrderId order_id,
        const TickerId ticker_id,
        const Side side,
        const Price price,
        const Qty qty,
        const Qty new_market_order_id);
    MarketOrdersAtPrice *GetOrdersAtPrice(const Price price) { return price_orders_at_price_.at(PriceToindex(price)); }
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

#pragma once

#include <boost/beast/core/role.hpp>
#include <openssl/ssl.h>

#include "client_response.hpp"
#include "constraints.hpp"
#include "market_update.hpp"
#include "me_order.hpp"
#include "mempool.hpp"
#include "order_type.hpp"

namespace sigmax {
class MatchingEngine;

class MEOrderBook final
{
public:
    MEOrderBook(const TickerId ticker_id, MatchingEngine *const matching_engine);
    MEOrderBook() = delete;
    MEOrderBook(const MEOrderBook &) = delete;
    MEOrderBook(MEOrderBook &&) = delete;
    MEOrderBook &operator=(const MEOrderBook &) = delete;
    MEOrderBook &operator=(MEOrderBook &&) = delete;
    ~MEOrderBook();
    void Add(const ClientId client_id, const OrderId client_order_id, TickerId ticker_id, Side side, Price price, Qty qty) noexcept
    {
        const OrderId new_market_order_id{ GenerateNewMarketOrderid() };
        client_response_ = {
            ClientResponseType::ACCEPTED, client_id, ticker_id, client_order_id, new_market_order_id, side, price, 0, qty
        };
        matching_engine_->SendClientResponse(&client_response_);
        const Qty leaves_qty{ CheckForMatch(client_id, client_order_id, ticker_id, side, price, qty, new_market_order_id) };
        if (leaves_qty) {
            const Priority priority{ GetNextPriority(price) };
            MEOrder *order{ order_pool_.allocate(
                ticker_id, client_id, client_order_id, new_market_order_id, side, price, leaves_qty, priority) };
            AddOrder(order);
            market_update_ = { MarketUpdateType::ADD, new_market_order_id, ticker_id, side, price, leaves_qty, priority };
            matching_engine_->SendMarketUpdate(&market_update_);
        }
    }

    void Cancel(const ClientId client_id, const OrderId order_id, const TickerId ticker_id) noexcept;
    void RemoveOrder(MEOrder *const order) noexcept;
    void RemoveOrdersAtPrice(const Side side, const Price price) noexcept;
    Qty CheckForMatch(const ClientId client_id,
        const OrderId order_id,
        const TickerId ticker_id,
        const Side side,
        const Price price,
        const Qty qty,
        const Qty new_market_order_id);
    void Match(const TickerId ticker_id,
        const ClientId client_id,
        const Side side,
        const OrderId client_order_id,
        const OrderId new_market_order_id,
        MEOrder * const itr,
        Qty *leaves_qty) noexcept;

private:
    OrderId GenerateNewMarketOrderid() noexcept { return next_market_order_id_++; }
    size_t PriceToindex(Price price) { return static_cast<size_t>(price) % ME_MAX_PRICE_LEVELS; }
    MEOrdersAtPrice *GetOrdersAtPrice(const Price price) { return price_orders_at_price_.at(PriceToindex(price)); }
    Priority GetNextPriority(const Price price) noexcept
    {
        const MEOrdersAtPrice *orders_at_price{ GetOrdersAtPrice(price) };
        if (!orders_at_price) {
            return 1lu;
        } else {
            return orders_at_price->first_order_->prev_order_->priority_ + 1;
        }
    }

    /// @brief Assuming that we do not have a price level at this price
    auto AddOrdersAtPrice(MEOrdersAtPrice *new_orders_at_price) noexcept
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

    void AddOrder(MEOrder *const order) noexcept
    {
        const MEOrdersAtPrice *orders_at_price{ GetOrdersAtPrice(order->price_) };
        if (!orders_at_price) {
            order->next_order_ = order->prev_order_ = order;
            MEOrdersAtPrice *const new_orders_at_price{ orders_at_price_pool_.allocate(
                order->side_, order->price_, order, nullptr, nullptr) };
            AddOrdersAtPrice(new_orders_at_price);
        } else {
            MEOrder *const first_order{ orders_at_price->first_order_ };

            first_order->prev_order_->next_order_ = order;
            order->prev_order_ = first_order->prev_order_;
            order->next_order_ = first_order;
            first_order->prev_order_ = order;
        }

        cid_oid_to_order_.at(static_cast<size_t>(order->client_id_)).at(static_cast<size_t>(order->client_order_id_)) = order;
    }

    TickerId ticker_id_{ TickerId_INVALID };
    MatchingEngine *matching_engine_{ nullptr };
    ClientOrderHashMap cid_oid_to_order_;///< hashmap storing orders per client

    MEOrdersAtPrice *bids_by_price_{ nullptr };///< double linked list for bids
    MEOrdersAtPrice *asks_by_price_{ nullptr };///< doulbe linked list of asks

    OrdersAtPriceHashMap price_orders_at_price_;

    MemPool<MEOrdersAtPrice> orders_at_price_pool_;
    MemPool<MEOrder> order_pool_;

    MEClientResponse client_response_;
    MEMarketUpdate market_update_;

    OrderId next_market_order_id_{ 1 };

    std::string time_str_;
};
using OrderBookHashMap = std::array<MEOrderBook *, ME_MAX_TICKERS>;
}// namespace sigmax

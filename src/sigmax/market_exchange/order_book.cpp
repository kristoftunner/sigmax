#include "order_book.hpp"
#include "client_response.hpp"
#include "constraints.hpp"
#include "market_update.hpp"
#include "me_order.hpp"
#include "order_type.hpp"
#include <boost/beast/core/role.hpp>
#include <boost/endian/detail/order.hpp>

namespace sigmax {
MEOrderBook::MEOrderBook(const TickerId ticker_id, MatchingEngine *const matching_engine)
    : ticker_id_(ticker_id), matching_engine_(matching_engine), orders_at_price_pool_(ME_MAX_PRICE_LEVELS), order_pool_(ME_MAX_ORDER_IDS)
{}

MEOrderBook::~MEOrderBook()
{
    matching_engine_ = nullptr;
    bids_by_price_ = asks_by_price_ = nullptr;
    for (auto &itr : cid_oid_to_order_) { itr.fill(nullptr); }
}

void MEOrderBook::Cancel(const ClientId client_id, const OrderId order_id, const TickerId ticker_id) noexcept
{
    bool is_cancelable{ client_id < cid_oid_to_order_.size() };
    MEOrder *exchange_order{ nullptr };
    if (is_cancelable) {
        auto &co_itr{ cid_oid_to_order_.at(client_id) };
        exchange_order = co_itr.at(order_id);
        is_cancelable = (exchange_order != nullptr);
    }
    if (!is_cancelable) {
        client_response_ = { ClientResponseType::CANCEL_REJECTED,
            client_id,
            ticker_id,
            order_id,
            OrderId_INVALID,
            Side::INVALID,
            Price_INVALID,
            Qty_INVALID,
            Qty_INVALID };
    } else {
        client_response_ = { ClientResponseType::CANCEL_REJECTED,
            client_id,
            ticker_id,
            order_id,
            exchange_order->market_order_id_,
            exchange_order->side_,
            exchange_order->price_,
            Qty_INVALID,
            exchange_order->qty_ };
        market_update_ = { MarketUpdateType::CANCEL,
            exchange_order->market_order_id_,
            ticker_id,
            exchange_order->side_,
            exchange_order->price_,
            0,
            exchange_order->priority_ };

        RemoveOrder(exchange_order);
        matching_engine_->SendMarketUpdate(&market_update_);
    }

    matching_engine_->SendClientResponse(&client_response_);
}

void MEOrderBook::RemoveOrder(MEOrder *const order) noexcept
{
    MEOrdersAtPrice *const orders_at_price{ GetOrdersAtPrice(order->price_) };
    if (order->prev_order_ == order) {
        RemoveOrdersAtPrice(order->side_, order->price_);
    } else {
        MEOrder *const order_before{ order->prev_order_ };
        MEOrder *const order_after{ order->next_order_ };
        order_before->next_order_ = order_after;
        order_after->prev_order_ = order_before;

        if (orders_at_price->first_order_ == order) { orders_at_price->first_order_ = order_after; }
        order->prev_order_ = order->next_order_ = nullptr;
    }

    cid_oid_to_order_.at(static_cast<size_t>(order->client_id_)).at(static_cast<size_t>(order->client_order_id_)) = nullptr;
    order_pool_.free(order);
}

void MEOrderBook::RemoveOrdersAtPrice(const Side side, const Price price) noexcept
{
    const MEOrdersAtPrice *best_orders_by_price{ (side == Side::BUY ? bids_by_price_ : asks_by_price_) };
    auto orders_at_price{ GetOrdersAtPrice(price) };

    if (orders_at_price->next_entry_ == orders_at_price) {/// this side of the book will be empty
        (side == Side::BUY ? bids_by_price_ : asks_by_price_) = nullptr;
    } else {
        orders_at_price->prev_entry_->next_entry_ = orders_at_price->next_entry_;
        orders_at_price->next_entry_->prev_entry_ = orders_at_price->prev_entry_;

        if (orders_at_price == best_orders_by_price) {
            (side == Side::BUY ? bids_by_price_ : asks_by_price_) = orders_at_price->next_entry_;
        }

        orders_at_price->prev_entry_ = orders_at_price->next_entry_ = nullptr;

        orders_at_price_pool_.free(orders_at_price);
    }
}

Qty MEOrderBook::CheckForMatch(const ClientId client_id,
    const OrderId client_order_id,
    const TickerId ticker_id,
    const Side side,
    const Price price,
    const Qty qty,
    const Qty new_market_order_id)
{
    Qty leaves_qty{ qty };
    if (side == Side::BUY) {
        while (leaves_qty && asks_by_price_) {
            MEOrder * const ask_itr{ asks_by_price_->first_order_ };
            if (price < ask_itr->price_) { break; }
            Match(ticker_id, client_id, side, client_order_id, new_market_order_id, ask_itr, &leaves_qty);
        }
    } else if (side == Side::SELL) {
        while (leaves_qty && bids_by_price_) {
            MEOrder * const bid_itr{ bids_by_price_->first_order_ };
            if (price > bid_itr->price_) { break; }
            Match(ticker_id, client_id, side, client_order_id, new_market_order_id, bid_itr, &leaves_qty);
        }
    }

    return leaves_qty;
}

void MEOrderBook::Match(const TickerId ticker_id,
    const ClientId client_id,
    const Side side,
    const OrderId client_order_id,
    const OrderId new_market_order_id,
    MEOrder *const itr,
    Qty *leaves_qty) noexcept
{
    const auto order{ itr };
    const auto order_qty{ order->qty_ };
    const auto fill_qty{ std::min(*leaves_qty, order_qty) };
    *leaves_qty -= fill_qty;
    order->qty_ -= fill_qty;
    client_response_ = {
        ClientResponseType::FILLED, client_id, ticker_id, client_order_id, new_market_order_id, side, itr->price_, fill_qty, *leaves_qty
    };
    matching_engine_->SendClientResponse(&client_response_);

    client_response = {ClientResponseType::FILLED, order->client_order_id_, ticker_id, order->client_order_id_, order->market_order_id_, order->side_, itr->price_, fill_qty, order->qty_};
    matching_engine_->SendClientResponse(&client_response_); /// Q: Why do we need two client responses??
    market_update_ = {MarketUpdateType::TRADE, OrderId_INVALID, ticker_id, side, itr->price_, fill_qty, Priority_INVALID};

    if(!order->qty_){
        market_update_ = {MarketUpdateType::CANCEL, order->market_order_id_, ticker_id, order->side_, order->price_, order_qty, Priority_INVALID};
        matching_engine_->SendMarketUpdate(&market_update_);
        RemoveOrder(order);
    } else{
        market_update_ = {MarketUpdateType::MODIFY, order->market_order_id_, ticker_id, order->side_, order->price_, order->qty, order->priority_};
        matching_engine_->SendMarketUpdate(&market_update_);
    }
}

}// namespace sigmax

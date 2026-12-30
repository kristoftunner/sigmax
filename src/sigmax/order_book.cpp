#include "order_book.hpp"
#include "constraints.hpp"
#include "me_order.hpp"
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

    void MEOrderBook::RemoveOrder(MEOrder* const order) noexcept
{
    MEOrdersAtPrice* const orders_at_price{GetOrdersAtPrice(order->price_)};
    if(order->prev_order_ == order){
        RemoveOrdersAtPrice(order->side_, order->price_);
    }
    else{
        MEOrder* const order_before {order->prev_order_};
        MEOrder* const order_after{order->next_order_};
        order_before->next_order_ = order_after;
        order_after->prev_order_ = order_before;

        if(orders_at_price->first_order_ == order)
        {
            orders_at_price->first_order_ = order_after;
        }
        order->prev_order_ = order->next_order_ = nullptr;
    }

    cid_oid_to_order_.at(static_cast<size_t>(order->client_id_)).at(static_cast<size_t>(order->client_order_id_)) = nullptr;
    order_pool_.free(order);
}

    void MEOrderBook::RemoveOrdersAtPrice(const Side side, const Price price) noexcept
{
    const MEOrdersAtPrice* best_orders_by_price{(side == Side::BUY ? bids_by_price_ : asks_by_price_)};
    auto orders_at_price{GetOrdersAtPrice(price)};

    if(orders_at_price->next_entry_ == orders_at_price){ /// this side of the book will be empty
        (side == Side::BUY ? bids_by_price_ : asks_by_price_) = nullptr;
    }
    else{
        orders_at_price->prev_entry_->next_entry_ = orders_at_price->next_entry_;
        orders_at_price->next_entry_->prev_entry_ = orders_at_price->prev_entry_;

        if(orders_at_price == best_orders_by_price){
            (side == Side::BUY ? bids_by_price_ : asks_by_price_) = orders_at_price->next_entry_;
        }

        orders_at_price->prev_entry_ = orders_at_price->next_entry_ = nullptr;

        orders_at_price_pool_.free(orders_at_price);
    }

}

}// namespace sigmax

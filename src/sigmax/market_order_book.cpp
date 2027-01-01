#include "market_order_book.hpp"
#include "log.hpp"
#include "market_order.hpp"
#include "market_update.hpp"
#include "order_type.hpp"
#include "sigmax_exit_codes.hpp"
#include <boost/asio/detail/impl/socket_ops.ipp>

namespace sigmax {
MarketOrderBook::~MarketOrderBook()
{
    trade_engine_ = nullptr;
    bids_by_price_ = nullptr;
    asks_by_price_ = nullptr;
    oid_to_order_.fill(nullptr);
}

void MarketOrderBook::OnMarketUpdate(const MEMarketUpdate *const market_update) noexcept
{
    const bool bid_updated{ (bids_by_price_ && market_update->side_ == Side::BUY && market_update->price_ >= bids_by_price_->price_) };
    const bool ask_updated{ (asks_by_price_ && market_update->side_ == Side::SELL && market_update->price_ <= asks_by_price_->price_) };

    switch (market_update->type_) {
    case MarketUpdateType::ADD: {
        MarketOrder *const order = order_pool_.allocate(market_update->order_id_,
            market_update->side_,
            market_update->price_,
            market_update->qty_,
            market_update->priority_,
            nullptr,
            nullptr);
        AddOrder(order);
    } break;
    case MarketUpdateType::CANCEL: {
        MarketOrder *const order{ oid_to_order_.at(market_update->order_id_) };
        RemoveOrder(order);
    } break;
    case MarketUpdateType::TRADE: {
        trade_engine_->OnTradeUpdate(market_update, this);
        return;
    } break;
    case MarketUpdateType::CLEAR: {
        for (auto &order : oid_to_order_) {
            if (order) { order_pool_.free(order); }
            oid_to_order_.fill(nullptr);

            if (bids_by_price_) {
                for (auto bid{ bids_by_price_->next_entry_ }; bid != bids_by_price_; bid = bid->next_entry_) {
                    orders_at_price_pool_.free(bid);
                }
            }

            if (asks_by_price_) {
                for (auto ask{ asks_by_price_->next_entry_ }; ask != asks_by_price_; ask = ask->next_entry_) {
                    orders_at_price_pool_.free(ask);
                }
            }
        }
        bids_by_price_ = nullptr;
        asks_by_price_ = nullptr;
    } break;
    case MarketUpdateType::INVALID:
    case MarketUpdateType::SNAPSHOT_START:
    case MarketUpdateType::SNAPSHOT_END:
        break;
    default:
        FAIL_FATAL(true, SigmaxExitCodes::INIT_ERROR, "Invalid MarketUpdateType received: {}", AsInt(market_update->type_));
    }

    UpdateBBO(bid_updated, ask_updated);

    trade_engine_->OnOrderBookUpdate(market_update->ticker_id_, market_update->price_, market_update->side_);
}

void MarketOrderBook::UpdateBBO(const bool update_bid, const bool update_ask)
{
    if (update_bid) {
        if (bids_by_price_) {
            bbo_.bid_price_ = bids_by_price_->price_;
            bbo_.bid_qty_ = bids_by_price_->first_mkt_order_->qty_;
            for (auto order{ bids_by_price_->first_mkt_order_->next_order_ }; order != bids_by_price_->first_mkt_order_;
                order = order->next_order_) {
                bbo_.bid_qty_ += order->qty_;
            }
        } else {
            bbo_.bid_price_ = Price_INVALID;
            bbo_.bid_qty_ = Qty_INVALID;
        }
    }
    if (update_ask) {
        if (asks_by_price_) {
            bbo_.ask_price_ = asks_by_price_->price_;
            bbo_.ask_qty_ = asks_by_price_->first_mkt_order_->qty_;
            for (auto order{ asks_by_price_->first_mkt_order_->next_order_ }; order != asks_by_price_->first_mkt_order_;
                order = order->next_order_) {
                bbo_.ask_qty_ += order->qty_;
            }
        } else {
            bbo_.ask_price_ = Price_INVALID;
            bbo_.ask_qty_ = Qty_INVALID;
        }
    }
}

void MarketOrderBook::RemoveOrder(MarketOrder *const order) noexcept
{
    MarketOrdersAtPrice *const orders_at_price{ GetOrdersAtPrice(order->price_) };
    if (order->prev_order_ == order) {
        RemoveOrdersAtPrice(order->side_, order->price_);
    } else {
        MarketOrder *const order_before{ order->prev_order_ };
        MarketOrder *const order_after{ order->next_order_ };
        order_before->next_order_ = order_after;
        order_after->prev_order_ = order_before;

        if (orders_at_price->first_mkt_order_ == order) { orders_at_price->first_mkt_order_ = order_after; }
        order->prev_order_ = order->next_order_ = nullptr;
    }

    oid_to_order_.at(static_cast<size_t>(order->order_id_)) = nullptr;
    order_pool_.free(order);
}

void MarketOrderBook::RemoveOrdersAtPrice(const Side side, const Price price) noexcept
{
    const MarketOrdersAtPrice *best_orders_by_price{ (side == Side::BUY ? bids_by_price_ : asks_by_price_) };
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

}// namespace sigmax

#include "market_order_book.hpp"
#include <boost/asio/detail/impl/socket_ops.ipp>

namespace sigmax{
MarketOrderBook::~MarketOrderBook()
{
    trade_engine_ = nullptr;
    bids_by_price_ = nullptr;
    asks_by_price_ = nullptr;
    oid_to_order_.fill(nullptr);
}

    void MarketOrderBook::OnMarketUpdate(const MEMarketUpdate* const market_update) noexcept
    {
    const bool bid_updated{(bids_by_price_ && market_update->side_ == Side::BUY && market_update->price_ >= bids_by_price_->price_)};
    const bool aks_updated{(asks_by_price_ && market_update->side_ == Side::SELL && market_update->price_ <= asks_by_price_->price_)};

    switch(market_update->type_){
        case MarketUpdateType::ADD:{
            MarketOrder* const order = order_pool_.allocate(market_update->order_id_, market_update->side_, market_update->price_, market_update->qty_, market_update->priority_, nullptr, nullptr);
            AddOrder(order);
        }
        break;
        case MarketUpdateType::CANCEL:{
            MarketOrder* const order{oid_to_order_.at(market_update->order_id_)};
            RemoveOrder(order);
        }
        break;
        case MarketUpdateType::TRADE:{
            trade_engine_->OnTradeUpdate(market_update, this);
            return;
        }
        break;
        case MarketUpdateType::CLEAR:{
            for(auto& order : oid_to_order_){
                if(order){
                    order_pool_.free(order);
                }
                oid_to_order_.fill(nullptr);

                if(bids_by_price_){
                    for(auto bid{bids_by_price_->next_entry; bid != bids_by_price_; bid = bid->next_entry_})
                }
            }
        }
    }
}

}

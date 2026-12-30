#include "market_data_publisher.hpp"

#include "log.hpp"
#include "market_update.hpp"
#include <iterator>

namespace sigmax {
void MarketDataPublisher::Run()
{
    LOG_INFO("Starting market data publisher");
    while (run_) {
        for (MEMarketUpdate *market_update{ outgoing_md_updates_->GetNextToRead() }; outgoing_md_updates_->Size() && market_update;
            market_update = outgoing_md_updates_->GetNextToRead()) {
            LOG_INFO("Sending seq: {} {}", next_inc_seq_num_, MEMarketUpdate::ToString(*market_update));
            incremental_socket_.Send(&next_inc_seq_num_, sizeof(next_inc_seq_num_));
            incremental_socket_.Send(market_update, sizeof(MEMarketUpdate));
            auto next_write{ snapshot_md_updates_.GetNextWriteTo() };
            next_write->seq_num_ = next_inc_seq_num_;
            next_write->me_market_update_ = *market_update;
            snapshot_md_updates_.UpdateWriteIndex();
            ++next_inc_seq_num_;
        }

        incremental_socket_.SendAndRecv();
    }
}


}// namespace sigmax

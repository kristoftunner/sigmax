#include "snapshot_synthesizer.hpp"

#include <fmt/format.h>

#include "helpers.hpp"
#include "market_update.hpp"
#include "order_type.hpp"

namespace sigmax {
void SnapshotSynthesizer::Start()
{
    run_ = true;
    ASSERT(CreateThread(-1, "Exchange/SnapshotSynthesizer", [this]() { Run(); }) != nullptr, "Failed to start SnapshotSynthesizer thread.");
}
SnapshotSynthesizer::~SnapshotSynthesizer() { Stop(); }

void SnapshotSynthesizer::AddToSnapshot(const MDPMarketUpdate *market_update)
{
    const auto &me_market_update{ market_update->me_market_update_ };
    auto *orders{ &ticker_orders_.at(me_market_update.ticker_id_) };
    switch (me_market_update.type_) {
    case sigmax::MarketUpdateType::ADD: {
        auto order{ orders->at(me_market_update.order_id_) };
        ASSERT(order == nullptr,
            fmt::format("Receieved: {}, but order already exists: {}",
                MEMarketUpdate::ToString(me_market_update),
                (order ? MEMarketUpdate::ToString(*order) : " ")));
        orders->at(me_market_update.order_id_) = order_pool_.allocate(me_market_update);
    } break;
    case MarketUpdateType::MODIFY: {
        auto order{ orders->at(me_market_update.order_id_) };
        ASSERT(order != nullptr, "Expecting existing order");
        ASSERT(order->side_ == me_market_update.side_, "Expecting existing order match new one");

        order->qty_ = me_market_update.qty_;
        order->price_ = me_market_update.price_;
    } break;
    case MarketUpdateType::CANCEL: {
        auto order{ orders->at(me_market_update.order_id_) };
        ASSERT(order != nullptr, "Expecting existing order");
        ASSERT(order->order_id_ == me_market_update.order_id_, "Expecting existing order match the new one");
        ASSERT(order->side_ == me_market_update.side_, "Expecting existing order match new one");
        order_pool_.free(order);
        orders->at(me_market_update.order_id_) = nullptr;

    } break;
    case MarketUpdateType::SNAPSHOT_START:
    case MarketUpdateType::CLEAR:
    case MarketUpdateType::SNAPSHOT_END:
    case MarketUpdateType::TRADE:
    case MarketUpdateType::INVALID:
        break;
    }

    ASSERT(market_update->seq_num == last_inc_seq_num_ + 1, "Expected incremental seq_nums to increase");
    last_inc_seq_num_ = market_update->seq_num_;
}

void SnapshotSynthesizer::PublishSnapshot()
{
    size_t snapshot_size{0};
    const MDPMarketUpdate start_market_update{snapshot_size++, {MarketUpdateType::SNAPSHOT_START, last_inc_seq_num_}};
    LOG_INFO("{} ", MDPMarketUpdate::ToString(start_market_update));
    snapshot_socket_.Send(&start_market_update, sizeof(start_market_update));

    for (size_t ticker_id{ 0 }; ticker_id < ticker_orders_.size(); ++ticker_id) {
        const auto &orders{ ticker_orders_.at(ticker_id) };

        /// First send a CLEAR update
        MEMarketUpdate me_market_update;
        me_market_update.type_ = MarketUpdateType::CLEAR;
        me_market_update.ticker_id_ = ticker_id;

        const MDPMarketUpdate clear_market_update{ snapshot_size++, me_market_update };
        snapshot_socket_.Send(&clear_market_update, sizeof(clear_market_update));
        for (const auto order : orders) {
            if (order) {
                const MDPMarketUpdate market_update { snapshot_size++, *order };
                snapshot_socket_.Send(&market_update, sizeof(market_update));
                snapshot_socket_.SendAndRecv();
            }
        }
    }

    const MDPMakretUpdate end_market_update{snapshot_size++, {MarketUpdateType::SNAPSHOT_END, last_inc_seq_num_}};
    snapshot_socket_.Send(&end_market_update, sizeof(end_market_update));
    snapshot_socket_.SendAndRecv();
    LOG_INFO("Published snapshot of {} orders", snapshot_socket_ - 1);
}

void SnapshotSynthesizer::Run()
    {
    LOG_INFO("Running the SnapshotSynthesizer");
    while(run_)
    {
        for(MDPMarketUpdate* market_update{snapshot_md_updates_->GetNextToRead()}; snapshot_md_updates_->size() && market_update; market_update = snapshot_md_updates_->GetNextToRead())
        {
            LOG_INFO("Processing market update:{}", MDPMarketUpdate::ToString(*market_update));
            AddToSnapshot(market_update);
            snapshot_md_updates_->UpdateReadIndex();
        }

        if(GetCurrentNanos() - last_snapshot_time_ > 60 * kNanosToSecs){
            last_snapshot_time_ = GetCurrentNanos();
            PublishSnapshot();
        }
    }
}


}// namespace sigmax

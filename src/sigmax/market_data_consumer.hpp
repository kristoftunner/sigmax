#pragma once

#include <map>

#include "log.hpp"
#include "thread_wrapper.hpp"
#include "market_update.hpp"
#include "mcast_socket.hpp"
#include "sigmax_exit_codes.hpp"

namespace sigmax {

class MarketDataConsumer
{
public:
    MarketDataConsumer(MEMarketUpdateLFQueue *const market_updates,
        const std::string &iface,
        const std::string &snapshot_ip,
        const int snapshot_port,
        const std::string &incremental_ip,
        const int incremental_port);
    ~MarketDataConsumer(){
        Stop();
        
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(5s); /// TODO: remove these waits
    }

    void Start()
    {
        run_ = true;
        FAIL_FATAL(CreateThread(-1, "Trading/MarketDataConsumer", [this]() { Run(); }) != nullptr,
            SigmaxExitCodes::INTERNAL_ERROR,
            "Failed to start MarketData thread.");
    }

    void Stop(){
        run_ = false;
    }

    void Run() noexcept;
    void RecvCallback(McastSocket* const socket);

private:
    void StartSnapshotSync();
    void QueueMessage(const bool is_snapshot, const MDPMarketUpdate* const request);
    void CheckSnapshotSync();
    size_t next_exp_inc_seq_num_{ 1 };
    MEMarketUpdateLFQueue *incoming_md_updates_{ nullptr };
    volatile bool run_{ false }; /// TODO: check if we could use atomics here

    McastSocket incremental_mcast_socket_, snapshot_mcast_socket_;

    bool in_recovery_{ false };///< set when packet drop is detected
    const std::string iface_;
    const std::string snapshot_ip_;
    const int snapshot_port_;
    using QueuedMarketUpdates = std::map<size_t, MEMarketUpdate>;
    QueuedMarketUpdates snapshot_queue_msgs_;
    QueuedMarketUpdates incremental_queued_msgs_;
};

}// namespace sigmax

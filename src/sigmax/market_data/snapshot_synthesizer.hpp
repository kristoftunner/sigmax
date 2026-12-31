#pragma once

#include "constraints.hpp"
#include "market_update.hpp"
#include "mempool.hpp"
#include "log.hpp"
#include "mcast_socket.hpp"

namespace sigmax {
class SnapshotSynthesizer
{
public:
    SnapshotSynthesizer(MDPMarketUpdateLFQueue *const market_updates,
        const std::string &iface,
        const std::string &snapshot_ip,
        const int snapshot_port)
        : snapshot_md_updates_(market_updates), order_pool_(ME_MAX_ORDER_IDS)
    {
        FAIL_FATAL(snapshot_socket_.Init(snapshot_ip, iface, snapshot_port, false) >= 0,
            SigmaxExitCodes::INIT_ERROR,
            "Unable to create snapshot mcast socket, error: {}",
            std::strerror(errno));
    }
    ~SnapshotSynthesizer();

    void Start();
    void Run();
    void Stop() { run_ = false; }
    void AddToSnapshot(const MDPMarketUpdate* market_update);
    void PublishSnapshot();

private:
    MDPMarketUpdateLFQueue *snapshot_md_updates_{ nullptr };
    volatile bool run_{ false };
    std::string time_str_;

    McastSocket snapshot_socket_{};
    std::array<std::array<MEMarketUpdate *, ME_MAX_ORDER_IDS>, ME_MAX_TICKERS> ticker_orders_;
    size_t last_inc_seq_num_{ 0 };
    Nanos last_snapshot_time_{ 0 };
    MemPool<MEMarketUpdate> order_pool_;
};
}// namespace sigmax

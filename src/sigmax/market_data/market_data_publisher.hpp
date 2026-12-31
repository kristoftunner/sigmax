#pragma once

#include "constraints.hpp"
#include "market_update.hpp"
#include "snapshot_synthesizer.hpp"
#include "thread_wrapper.hpp"
#include "log.hpp"

namespace sigmax {
class MarketDataPublisher
{
public:
    MarketDataPublisher(MEMarketUpdateLFQueue *const outgoing_md_updates,
        const std::string &iface,
        const std::string &snapshot_ip,
        const int snapshot_port,
        const std::string &incremental_ip,
        const int incremental_port)
        : outgoing_md_updates_(outgoing_md_updates), snapshot_md_updates_(ME_MAX_MARKET_UPDATES), run_{ false }
    {
        FAIL_FATAL(incremental_socket_.Init(incremental_ip, iface, incremental_port, false) >= 0,
            SigmaxExitCodes::INIT_ERROR,
            "Unable to create incremental mcast socket, error: {}",
            std::strerror(errno));
        snapshot_synthesizer_ = new SnapshotSynthesizer(&snapshot_md_updates_, iface, snapshot_ip, snapshot_port);
        ;
    }
    ~MarketDataPublisher()
    {
        Stop();

        using namespace std::chrono_literals;
        std::this_thread::sleep_for(5s);/// TODO: harden this, we shouldnt depend on a wait like this
        delete snapshot_synthesizer_;
        snapshot_synthesizer_ = nullptr;
    }

    void Start()
    {
        run_ = true;

        FAIL_FATAL(CreateThread(-1, "Exchange/MarketDataPublisher", [this]() { Run(); }) != nullptr,
            SigmaxExitCodes::INIT_ERROR,
            "Failed to start MarketData thread.");

        snapshot_synthesizer_->Start();
    }

    void Stop()
    {
        run_ = false;
        snapshot_synthesizer_->Stop();
    }

    void Run();


private:
    size_t next_inc_seq_num_{ 1 };
    MEMarketUpdateLFQueue *outgoing_md_updates_{ nullptr };///< LF queue forwarding market updates from the matching engine
    MDPMarketUpdateLFQueue snapshot_md_updates_;///< queue to the snapshot snapshot synthesizer
    volatile bool run_ = false;
    McastSocket incremental_socket_;///< socket for the UDP multicast snapshot streams
    SnapshotSynthesizer *snapshot_synthesizer_{ nullptr };
};
}// namespace sigmax

#include "market_data_consumer.hpp"
#include "log.hpp"
#include "market_update.hpp"
#include "sigmax_exit_codes.hpp"

namespace sigmax {
MarketDataConsumer::MarketDataConsumer(MEMarketUpdateLFQueue *const market_updates,
    const std::string &iface,
    const std::string &snapshot_ip,
    const int snapshot_port,
    const std::string &incremental_ip,
    const int incremental_port)
    : incoming_md_updates_(market_updates), iface_(iface), snapshot_ip_(snapshot_ip), snapshot_port_(snapshot_port)
{
    auto recv_callback = [this](McastSocket *socket) { RecvCallBack(socket); };

    incremental_mcast_socket_.recv_callback_ = recv_callback;
    FAIL_FATAL(incremental_mcast_socket_.Init(incremental_ip, iface, incremental_port, true) >= 0,
        SigmaxExitCodes::INTERNAL_ERROR,
        "Unable to create incremental mcast socket, error: {}",
        std::strerror(errno));

    FAIL_FATAL(incremental_mcast_socket_.JoinM(incremental_ip, iface, incremental_port),
        SigmaxExitCodes::INTERNAL_ERROR,
        "Join failed on socket: {}, error: {}",
        incremental_mcast_socket_.fd_,
        std::strerror(errno));

    snapshot_mcast_socket_.recv_callback_ = recv_callback;
}

void MarketDataConsumer::Run() noexcept
{
    LOG_INFO("Starting MarketDataConsumer");
    while (run_) {
        incremental_mcast_socket_.SendAndRecv();
        snapshot_mcast_socket_.SendAndRecv();
    }
}

void MarketDataConsumer::RecvCallback(McastSocket *const socket)
{
    const auto is_snapshot{ (socket->fd_ == snapshot_mcast_socket_.fd_) };
    if (is_snapshot && !in_recovery_) {
        socket->recv_valid_idx_ = 0;
        LOG_WARN("Not expecting snapshot messages");
        return;
    }

    if (socket->recv_valid_idx_ >= sizeof(MDPMarketUpdate)) {
        size_t i{ 0 };
        for (; i + sizeof(MDPMarketUpdate) <= socket->recv_valid_idx_; i += sizeof(MDPMarketUpdate)) {
            auto request = reinterpret_cast<MDPMarketUpdate *>(socket->recv_buffer_ + i);
            LOG_INFO(
                "Recieved on socket {} len: {} request: {}", (is_snapshot ? "Snapshot" : "Incremental"), sizeof(MDPMarketUpdate), *request);

            const bool already_in_recovery{ in_recovery_ };
            in_recovery_ = (already_in_recovery || request->seq_num_ != next_exp_inc_seq_num_);

            if (in_recovery_) {
                if (!already_in_recovery) {
                    LOG_INFO("Packet drops on socket:{}. SeqNum expected: {} recieved: {}",
                        (is_snapshot ? "Snapshot" : "Incremental"),
                        next_exp_inc_seq_num_,
                        request->seq_num_);
                    StartSnapshotSync();
                }

                QueueMessage(is_snapshot, request);
            } else if (!is_snapshot) {
                LOG_INFO("Processing incremental: {}", *request);
                ++next_exp_inc_seq_num_;

                auto next_write{ incoming_md_updates_->GetNextWriteTo() };
                *next_write = std::move(request->me_market_update_);
                incoming_md_updates_->UpdateWriteIndex();
            }
        }

        memcpy(socket->recv_buffer_, socket->recv_buffer_ + i, socket->recv_valid_idx_ - i);
    }
}
void MarketDataConsumer::StartSnapshotSync()
{
    snapshot_queue_msgs_.clear();
    incremental_queued_msgs_.clear();
    FAIL_FATAL(snapshot_mcast_socket_.Init(snapshot_ip_, iface_, snapshot_port_, true) >= 0,
        SigmaxExitCodes::INTERNAL_ERROR,
        "Unable to create snapshot mcast socket, error: {}",
        std::strerror(errno));
    FAIL_FATAL(snapshot_mcast_socket_.JoinM(snapshot_ip_, iface_, snapshot_port_),
        SigmaxExitCodes::INTERNAL_ERROR,
        "Join failed on socket: {} with error: {}",
        snapshot_mcast_socket_.fd_,
        std::strerror(errno));
}

void MarketDataConsumer::QueueMessage(const bool is_snapshot, const MDPMarketUpdate *const request)
{
    if (is_snapshot) {
        if (snapshot_queue_msgs_.find(request->seq_num_) != snapshot_queue_msgs_.end()) {
            LOG_WARN("Packet drops on snapshot socket. Recieved for a 2nd time: {}", request);
            snapshot_queue_msgs_.clear();
        }
        snapshot_queue_msgs_[request->seq_num_] = request->me_market_update_;
    } else {
        incremental_queued_msgs_[request->seq_num_] = request->me_market_update_;
    }

    CheckSnapshotSync();
}

void MarketDataConsumer::CheckSnapshotSync()
{
    if (snapshot_queue_msgs_.empty()) { return; }
    const auto &first_snapshot_msg{ snapshot_queue_msgs_.begin()->second };
    if (first_snapshot_msg.type_ != MarketUpdateType::SNAPSHOT_START) {
        LOG_INFO("Returning because have not see a SNAPSHOT_START yet.");
        snapshot_queue_msgs_.clear();
        return;
    }

    std::vector<MEMarketUpdate> final_events;

    bool have_complete_snapshot{ true };
    size_t next_snapshot_seq{ 0 };
    for (auto &snapshot_itr : snapshot_queue_msgs_) {
        LOG_INFO("{} => {}", snapshot_itr.first, snapshot_itr.second);
        if (snapshot_itr.first != next_snapshot_seq) {
            have_complete_snapshot = false;
            LOG_INFO("Detected gap in snapshot stream expected:{} found: {}", next_snapshot_seq, snapshot_itr.first);
            break;
        }

        if (snapshot_itr.second.type_ != MarketUpdateType::SNAPSHOT_START && snapshot_itr.second.type_ != MarketUpdateType::SNAPSHOT_END) {
            final_events.push_back(snapshot_itr.second);
        }
        ++next_snapshot_seq;
    }

    if (!have_complete_snapshot) {
        LOG_WARN("Retruning because found gaps in snapshot stream");
        snapshot_queue_msgs_.clear();
        return;
    }

    const auto &last_snapshot_msg{ snapshot_queue_msgs_.rbegin()->second };
    if (last_snapshot_msg.type_ != MarketUpdateType::SNAPSHOT_END) {
        LOG_INFO("Returning becase we have not seen a SNAPSHOT_END");
        return;
    }

    bool have_complete_incremental{ true };
    size_t num_incrementals{ 0 };
    next_exp_inc_seq_num_ = last_snapshot_msg.order_id_ + 1;

    for (auto inc_itr{ incremental_queued_msgs_.begin() }; inc_itr != incremental_queued_msgs_.end(); ++inc_itr) {
        if (inc_itr->first < next_exp_inc_seq_num_) { continue; }

        if(inc_itr->first != next_exp_inc_seq_num_){
            LOG_INFO("Detected gap in incremental stream expected:{} found:{} {}", next_exp_inc_seq_num_, inc_itr->first, inc_itr->second);
            have_complete_snapshot = false;
            break;
        }
        if(inc_itr->second.type_ != MarketUpdateType::SNAPSHOT_START && inc_itr->second.type_ != MarketUpdateType::SNAPSHOT_END){
            final_events.push_back(inc_itr->second);
        }

        ++next_exp_inc_seq_num_;
        ++num_incrementals;
    }

    for(const auto& itr : final_events){
        MEMarketUpdate* next_write = incoming_md_updates_->GetNextWriteTo();
        *next_write = itr;
        incoming_md_updates_->UpdateWriteIndex();
    }

    LOG_INFO("Recovered {} snapshot and {} incremental orders", snapshot_queue_msgs_.size() - 2, num_incrementals);
    snapshot_queue_msgs_.clear();
    incremental_queued_msgs_.clear();
        in_recovery_ = false;
    snapshot_mcast_socket_.Leave();
}

}// namespace sigmax

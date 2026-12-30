#pragma once

#include "client_request.hpp"
#include "log.hpp"

namespace sigmax {
constexpr const size_t ME_MAX_PENDING_REQUESTS{ 1024UL };
class FIFOSequencer
{
public:
    FIFOSequencer(ClientRequestLFQueue *const client_requests) : incoming_requests_(client_requests) {}

    void AddCLientRequest(const Nanos rx_time, const MEClientRequest &request)
    {
        if (pending_size_ >= ME_MAX_PENDING_REQUESTS) {
            LOG_FATAL("Too many pending requests in the FIFOSequencer");//// TODO: have better error handling
        }
        pending_client_requests_.at(pending_size_++) = std::move(RecvTimeClientRequest(rx_time, request));
    }

    void SequenceAndPublish()
    {
        if (!pending_size_) { return; }

        LOG_INFO("Processing {} requests", pending_size_);

        std::sort(pending_client_requests_.begin(), pending_client_requests_.begin() + pending_size_);

        for (size_t i{ 0UL }; i < pending_size_; ++i) {
            const auto &client_request{ pending_client_requests_.at(i) };
            LOG_INFO(
                "Writing RX: {} Req: {} to FIFO", client_request.recv_time_, client_request.request_.ToString(client_request.request_));

            MEClientRequest *const next_write{ incoming_requests_->GetNextWriteTo() };
            *next_write = std::move(client_request.request_);
            incoming_requests_->UpdateWriteIndex();
        }

        pending_size_ = 0;
    }

private:
    ClientRequestLFQueue *const incoming_requests_{ nullptr };
    std::string time_str_;

    struct RecvTimeClientRequest
    {
        Nanos recv_time_{ 0 };
        MEClientRequest request_;
        bool operator<(const RecvTimeClientRequest &rhs) const { return (recv_time_ < rhs.recv_time_); }
    };
    std::array<RecvTimeClientRequest, ME_MAX_PENDING_REQUESTS> pending_client_requests_;
    size_t pending_size_{ 0 };
};
}// namespace sigmax

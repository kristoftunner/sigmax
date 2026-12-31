#pragma once

#include <functional>

#include "client_request.hpp"
#include "client_response.hpp"
#include "constraints.hpp"
#include "fifo_sequencer.hpp"
#include "log.hpp"
#include "tcp_server.hpp"
#include "tcp_socket.hpp"
#include "thread_wrapper.hpp"

namespace sigmax {
class OrderServer
{
public:
    OrderServer(ClientRequestLFQueue *const client_requests,
        ClientResposeLFQueue *const client_responses,
        const std::string &iface,
        const int port);
    ~OrderServer();
    void Start();
    void Stop();

private:
    auto RecvCallback(TCPSocket *const socket, const Nanos rx_time) noexcept
    {
        LOG_INFO("Recieved socket: {} len: {} rx: {}", socket->fd_, socket->next_recv_valid_index_, rx_time);

        if (socket->next_recv_valid_index_ >= sizeof(OMClientRequest)) {
            size_t i{ 0 };
            for (; i + sizeof(OMClientRequest) <= socket->next_recv_valid_index_; i += sizeof(OMClientRequest)) {
                const OMClientRequest *const request{ reinterpret_cast<const OMClientRequest *const>(socket->recv_buffer_ + i) };
                LOG_INFO("Received {}", OMClientRequest::ToString(*request));
                if (cid_tcp_socket_[static_cast<size_t>(request->me_client_request_.client_id_)] == nullptr) {
                    cid_tcp_socket_[static_cast<size_t>(request->me_client_request_.client_id_)] = socket;
                }
                if (cid_tcp_socket_[static_cast<size_t>(request->me_client_request_.client_id_)] != socket) {
                    LOG_ERROR("Recieved ClientRequest from ClientId:{} on wrong socket: {} expected socket{}",
                        request->me_client_request_.client_id_,
                        socket->fd_,
                        cid_tcp_socket_[static_cast<size_t>(request->me_client_request_.client_id_)]->fd_);
                    continue;
                }
                auto &next_exp_seq_num_{ cid_next_exp_seq_num_[static_cast<size_t>(request->me_client_request_.client_id_)] };
                if (request->seq_num_ != next_exp_seq_num_) {
                    LOG_ERROR("Incorrect sequence number, ClientId: {} seq_num expected: {} received: {}",
                        request->me_client_request_.client_id_,
                        next_exp_seq_num_,
                        request->seq_num_);
                    continue;
                }
                /// TODO: handle more errors here

                ++next_exp_seq_num_;

                fifo_sequencer_.AddCLientRequest(rx_time, request->me_client_request_);
            }
            memcpy(socket->recv_buffer_, socket->recv_buffer_ + i, socket->next_recv_valid_index_ - i);
            socket->next_recv_valid_index_ -= i;
        }
    }

    auto Run() noexcept
    {
        LOG_INFO("Running the order server");
        while (run_) {
            tcp_server_.Poll();
            tcp_server_.SendAndRecv();

            for (auto client_response = outgoing_responses_->GetNextToRead(); outgoing_responses_->Size() && client_response;
                client_response = outgoing_responses_->GetNextToRead()) {
                auto &next_outgoing_seq_num_{ cid_next_outgoin_seg_num_[static_cast<size_t>(client_response->client_id_)] };
                LOG_INFO("Processing cid:{} seq:{} {}",
                    client_response->client_id_,
                    next_outgoing_seq_num_,
                    MEClientResponse::ToString(*client_response));

                FAIL_FATAL(cid_tcp_socket_[static_cast<size_t>(client_response->client_id_)] != nullptr,
                    SigmaxExitCodes::INTERNAL_ERROR,
                    "Dont have a TCPSocket for ClientId: {}",
                    client_response->client_id_);
                cid_tcp_socket_[static_cast<size_t>(client_response->client_id_)]->Send(
                    &next_outgoing_seq_num_, sizeof(next_outgoing_seq_num_));
                cid_tcp_socket_[static_cast<size_t>(client_response->client_id_)]->Send(client_response, sizeof(MEClientResponse));
                outgoing_responses_->UpdateReadIndex();
                ++next_outgoing_seq_num_;
            }
        }
    }

    auto RecvFinishedCallback() noexcept { fifo_sequencer_.SequenceAndPublish(); }
    const std::string iface_;
    const int port_{ 0 };

    ClientResposeLFQueue *outgoing_responses_{ nullptr };
    volatile bool run_{ false };
    std::string time_str_;

    std::array<size_t, ME_MAX_NUM_CLIENTS> cid_next_outgoin_seg_num_;
    std::array<size_t, ME_MAX_NUM_CLIENTS> cid_next_exp_seq_num_;
    std::array<TCPSocket *, ME_MAX_NUM_CLIENTS> cid_tcp_socket_;
    TCPServer tcp_server_;

    FIFOSequencer fifo_sequencer_;
};
}// namespace sigmax

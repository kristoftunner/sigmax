#include "order_server.hpp"
#include <thread>
#include "log.hpp"

namespace sigmax {
OrderServer::OrderServer(ClientRequestLFQueue *client_requests,
    ClientResposeLFQueue *client_responses,
    const std::string &iface,
    const int port)
    : iface_(iface), port_(port), outgoing_responses_(client_responses), fifo_sequencer_(client_requests)
{
    cid_next_outgoin_seg_num_.fill(1);
    cid_next_exp_seq_num_.fill(1);
    cid_tcp_socket_.fill(nullptr);

    tcp_server_.recv_callback_ = [this](auto socket, auto rx_time) { RecvCallback(socket, rx_time); };
    tcp_server_.recv_finished_callback_ = [this]() { RecvFinishedCallback(); };
}
OrderServer::~OrderServer()
{
    Stop();
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(1s);
}
void OrderServer::Start()
{
    run_ = true;
    tcp_server_.Listen(iface_, port_);

    FAIL_FATAL(CreateThread(-1, "Exchange/OrderServer", [this]() { Run(); }) != nullptr, SigmaxExitCodes::INIT_ERROR, "Failed to start OrderServer thread.");
}

void OrderServer::Stop() { run_ = false; }



}// namespace sigmax

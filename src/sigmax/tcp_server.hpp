#pragma once

#include "tcp_socket.hpp"

namespace sigmax {
struct TCPServer
{
    int efd_{ -1 };
    TCPSocket listener_socket_;
    epoll_event events_[1024];
    std::vector<TCPSocket *> sockets_, receive_sockets_, send_sockets_, disconnected_sockets_;

    std::function<void(TCPSocket *s, Nanos rx_time)> recv_callback_;
    std::function<void()> recv_finished_callback_;
    std::string time_str_;

    explicit TCPServer()
    {
        recv_callback_ = [this](auto socket, auto rx_time) { DefaultRecvCallback(socket, rx_time); };
        recv_finished_callback_ = [this]() { DefaultRecvFinishedCallback(); };
    }
    TCPServer(const TCPServer &) = delete;
    TCPServer(TCPServer &&) = delete;
    TCPServer &operator=(const TCPServer &) = delete;
    TCPServer &operator=(TCPServer &&) = delete;

    void DefaultRecvCallback(TCPSocket *socket, Nanos rx_time) noexcept
    { LOG_INFO("TCPServer::defaultRecvCallback() socket: {} len: {} at {}", socket->fd_, socket->next_recv_valid_index_, rx_time); }

    void DefaultRecvFinishedCallback() noexcept { LOG_INFO("TCPServer::defaultRecvFinishedBacllback()"); }

    void Destroy();
    void Listen(const std::string &iface, int port);
    bool EpollAdd(TCPSocket* socket);
    bool EpollDel(TCPSocket* socket);
    void Del(TCPSocket* socket);
    void Poll() noexcept;
    void SendAndRecv() noexcept;
};
}// namespace sigmax

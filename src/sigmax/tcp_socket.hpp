#pragma once

#include <functional>

#include "helpers.hpp"
#include "log.hpp"
#include "socket_utils.hpp"

namespace sigmax {
constexpr const size_t kTCPBufferSize = 64UL * 1024UL * 1024UL;

struct TCPSocket
{
    int fd_{ -1 };
    char *send_buffer_{ nullptr };
    size_t next_send_valid_index_{ 0UL };
    char *recv_buffer_{ nullptr };
    size_t next_recv_valid_index_{ 0UL };

    bool send_disconnected_{ false };
    bool recv_disconnected_{ false };

    std::function<void(TCPSocket *s, Nanos rx_time)> recv_callback_;

    std::string time_str_;

    sockaddr_in in_in_addr_;

    explicit TCPSocket();
    TCPSocket(const TCPSocket &) = delete;
    TCPSocket(TCPSocket &&) = delete;
    TCPSocket &operator=(const TCPSocket &) = delete;
    TCPSocket &operator=(TCPSocket &&) = delete;

    ~TCPSocket();

    void Destroy() noexcept;
    int Connect(const std::string &ip, const std::string &iface, int port, bool is_listening);
    void Send(const void *data, size_t len);/// TODO: use a span he
    bool SendAndRecv();
    /// @brief Default TCP connection recieve callback function
    auto DefaultRecvCallback(TCPSocket *socket, Nanos rx_time) noexcept
    { LOG_INFO("DefaultRecvCallback - fd: {}, len: {} at: {}", socket->fd_, socket->next_recv_valid_index_, rx_time); }
};


}// namespace sigmax

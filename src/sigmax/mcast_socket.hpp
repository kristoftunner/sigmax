#pragma once

#include <functional>
#include <stdlib.h>
#include <cstdint>
#include <string>

namespace sigmax {
constexpr const size_t kMcastBufferSize{ 64 * 1024 * 1024 };
/// TODO: harden and use better state/error handling
struct McastSocket
{
    explicit McastSocket();
    McastSocket(const McastSocket &) = delete;
    McastSocket(McastSocket &&) = delete;
    McastSocket &operator=(const McastSocket &) = delete;
    McastSocket &operator=(McastSocket &&) = delete;

    enum class McastSocketState : uint8_t { Uninitialized = 0, Initialized = 1, Subscribed = 2, Error = 3 };

    int Init(const std::string &iface, const std::string &ip, const int port, const bool is_listening);
    bool JoinM(const std::string &ip, const std::string& iface, const int port);
    bool Leave();
    bool SendAndRecv();
    void Send(const void *const data, const size_t size) noexcept;

    int fd_{ -1 };
    McastSocketState state_{ McastSocketState::Uninitialized };
    size_t recv_valid_idx_{ 0UL };
    size_t send_valid_idx_{ 0UL };
    char *send_buffer_{ nullptr };
    char *recv_buffer_{ nullptr };
    std::function<void(McastSocket *)> recv_callback_{ nullptr };
};
}// namespace sigmax

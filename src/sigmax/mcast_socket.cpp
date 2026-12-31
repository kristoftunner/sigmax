#include "mcast_socket.hpp"

#include <cstdlib>
#include <cstring>
#include <new>
#include <sys/socket.h>

#include "log.hpp"
#include "socket_utils.hpp"

namespace sigmax {
McastSocket::McastSocket()
{
    send_buffer_ = reinterpret_cast<char *>(std::aligned_alloc(std::hardware_constructive_interference_size, kMcastBufferSize));
    recv_buffer_ = reinterpret_cast<char *>(std::aligned_alloc(std::hardware_constructive_interference_size, kMcastBufferSize));
}
int McastSocket::Init(const std::string &iface, const std::string &ip, const int port, const bool is_listening)
{
    if(state_ != McastSocketState::Uninitialized){
        Leave();
    }
    fd_ = CreateSocket(ip, iface, port, true, false, is_listening, 0, false);
    state_ = fd_ != -1 ? McastSocketState::Initialized : McastSocketState::Uninitialized;
    return fd_;
}
bool McastSocket::JoinM(const std::string &ip) { 
    const std::string iface{""};
    return Join(fd_, ip, iface, 0); }
bool McastSocket::Leave()
{
    const int ret{ close(fd_) };
    if (ret) { LOG_ERROR("Failed to leave UDP subscription, error: {}", std::string(std::strerror(errno))); }
    fd_ = -1;
    return ret;
}
bool McastSocket::SendAndRecv()
{
    /// read
    const ssize_t bytes_read{ recv(
        fd_, reinterpret_cast<void *>(recv_buffer_[recv_valid_idx_]), kMcastBufferSize - recv_valid_idx_, MSG_DONTWAIT) };
    if (bytes_read == -1) {
        /// TODO: harden
        LOG_ERROR("Recv failed with: {}", std::string(strerror(errno)));
    } else if (bytes_read > 0) {
        /// TODO: harden
        recv_valid_idx_ += static_cast<size_t>(bytes_read);
        LOG_INFO("Read from socket: {} {} bytes", fd_, bytes_read);
    }

    /// send - TODO: harden and log
    if (send_valid_idx_) { const ssize_t ret = ::send(fd_, &send_buffer_[send_valid_idx_], send_valid_idx_, MSG_DONTWAIT | MSG_NOSIGNAL); }
    send_valid_idx_ = 0;
    return bytes_read > 0;
}

void McastSocket::Send(const void *const data, const size_t size) noexcept
{
    /// TODO: hardening
    if (size > 0) {
        memcpy(&send_buffer_[send_valid_idx_], data, size);
        send_valid_idx_ += size;
    }
}

}// namespace sigmax

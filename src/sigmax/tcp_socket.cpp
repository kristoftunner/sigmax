#include "tcp_socket.hpp"
#include "helpers.hpp"
#include "log.hpp"
#include "socket_utils.hpp"
#include <sys/socket.h>

namespace sigmax {

TCPSocket::TCPSocket()
{
    send_buffer_ = new char[kTCPBufferSize];
    recv_buffer_ = new char[kTCPBufferSize];

    recv_callback_ = [this](auto socket, auto rx_time) { DefaultRecvCallback(socket, rx_time); };
}
TCPSocket::~TCPSocket()
{
    delete[] send_buffer_;
    send_buffer_ = nullptr;
    delete[] recv_buffer_;
    recv_buffer_ = nullptr;
}

void TCPSocket::Destroy() noexcept
{
    close(fd_);
    fd_ = -1;
}

int TCPSocket::Connect(const std::string &ip, const std::string &iface, int port, bool is_listening)
{
    Destroy();
    fd_ = CreateSocket(ip, iface, port, false, false, is_listening, 0, true);
    in_in_addr_.sin_addr.s_addr = INADDR_ANY;
    in_in_addr_.sin_port = htons(static_cast<uint16_t>(port));
    in_in_addr_.sin_family = AF_INET;

    return fd_;
}

void TCPSocket::Send(const void *data, size_t len)
{
    if (len > 0) {
        memcpy(send_buffer_ + next_send_valid_index_, data, len);
        next_send_valid_index_ += len;
    }
}

bool TCPSocket::SendAndRecv()
{
    char ctrl[CMSG_SPACE(sizeof(struct timeval))];
    struct cmsghdr *cmsg{ reinterpret_cast<cmsghdr *>(&ctrl) };

    iovec iov;
    iov.iov_base = recv_buffer_ + next_recv_valid_index_;
    iov.iov_len = kTCPBufferSize - next_recv_valid_index_;


    msghdr msg;
    msg.msg_control = ctrl;
    msg.msg_controllen = sizeof(ctrl);
    msg.msg_name = &in_in_addr_;
    msg.msg_namelen = sizeof(in_in_addr_);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    const auto n_rcv{ recvmsg(fd_, &msg, MSG_DONTWAIT) };
    if (n_rcv > 0) {
        next_recv_valid_index_ += static_cast<size_t>(n_rcv);
        Nanos kernel_time{ 0 };
        timeval time_kernel;
        if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_TIMESTAMP && cmsg->cmsg_len == CMSG_LEN(sizeof(time_kernel))) {
            memcpy(&time_kernel, CMSG_DATA(cmsg), sizeof(time_kernel));
            kernel_time = time_kernel.tv_sec * kNanosToSecs + time_kernel.tv_usec * kNanosToMicros;
        }

        const Nanos user_time{ GetCurrentNanos() };

        LOG_INFO("read socket: {} len:{} utime: {} ktime: {} diff: {}",
            fd_,
            next_recv_valid_index_,
            user_time,
            kernel_time,
            user_time - kernel_time);
        recv_callback_(this, kernel_time);
    }

    size_t n_send{ std::min(kTCPBufferSize, next_send_valid_index_) };
    while (n_send > 0) {
        size_t n_send_this_msg{ std::min(static_cast<size_t>(next_send_valid_index_), n_send) };
        const int flags{ MSG_DONTWAIT | MSG_NOSIGNAL | (n_send_this_msg < n_send ? MSG_MORE : 0) };
        ssize_t n = ::send(fd_, send_buffer_, n_send_this_msg, flags);
        if (n < 0) {
            if (!WouldBlock()) {
                send_disconnected_ = true;
                break;
            }
        }

        LOG_INFO("send socket: {} len:{}", fd_, n);
        n_send -= static_cast<size_t>(n);
        FAIL_FATAL(n == static_cast<ssize_t>(n_send_this_msg), SigmaxExitCodes::INTERNAL_ERROR, "Dont support partial length yet.");
    }
    next_send_valid_index_ = 0;

    return (n_rcv > 0);
}
}// namespace sigmax

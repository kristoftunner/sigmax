#include "tcp_socket.hpp"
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
    in_in_addr_.sin_port = htons(port);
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

bool TCPSocket::SendAndRecv() {
    char ctrl[CMSG_SPACE(sizeof(struct timeval))];
    struct cmsghdr *cmsg{reinterpret_cast<cmsghdr*>(&ctrl)};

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

    const auto n_rcv{recvmsg(fd_, &msg, MSG_DONTWAIT)};
    if(n_rcv > 0)
    {
        next_recv_valid_index_ += n_rcv;
        Nanos kernel_time{0};
        struct timeval time_kernel;
        if(cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_TIMESTAMP && cmsg->cmsg_len == CMSG_LEN(sizeof(time_kernel)))
        {
            kernel_time = time_kernel.tv_sec
        }
    }
}


}// namespace sigmax

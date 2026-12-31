#include "tcp_server.hpp"
#include "socket_utils.hpp"
#include <boost/container/container_fwd.hpp>
#include <cstring>
#include <filesystem>
#include <sys/socket.h>
#include "log.hpp"

namespace sigmax {
void TCPServer::Destroy()
{
    close(efd_);
    efd_ = -1;
    listener_socket_.Destroy();
}

void TCPServer::Listen(const std::string &iface, int port)
{
    Destroy();
    efd_ = epoll_create(1);
    FAIL_FATAL(efd_ >= 0, SigmaxExitCodes::INIT_ERROR, "epoll_create() failed with error: {}", std::strerror(errno));
    FAIL_FATAL(listener_socket_.Connect("", iface, port, true) >= 0,
        SigmaxExitCodes::INIT_ERROR,
        "Listener socket failed to connect on iface:{} port: {}; error: {}",
        iface,
        port,
        std::strerror(errno));
    FAIL_FATAL(EpollAdd(&listener_socket_), SigmaxExitCodes::INIT_ERROR, "Failed to setup epoll for socket: {}", listener_socket_.fd_);
}

bool TCPServer::EpollAdd(TCPSocket *socket)
{
    epoll_event ev{};
    ev.events = EPOLLET | EPOLLIN;
    ev.data.ptr = reinterpret_cast<void *>(socket);
    if (epoll_ctl(efd_, EPOLL_CTL_ADD, socket->fd_, &ev) != 0) {
        LOG_ERROR("epoll_ctl on socket:{} failed with error: {}", socket->fd_, std::strerror(errno));
        return false;
    } else {
        return true;
    }
}

bool TCPServer::EpollDel(TCPSocket *socket)
{
    if (epoll_ctl(efd_, EPOLL_CTL_DEL, socket->fd_, nullptr) != 0) {
        LOG_ERROR("epoll_ctl del on socket:{} failed with error: {}", socket->fd_, std::strerror(errno));
        return false;
    } else {
        return true;
    }
}

void TCPServer::Del(TCPSocket *socket)
{
    EpollDel(socket);
    sockets_.erase(std::remove(sockets_.begin(), sockets_.end(), socket), sockets_.end());
    receive_sockets_.erase(std::remove(receive_sockets_.begin(), receive_sockets_.end(), socket), receive_sockets_.end());
    send_sockets_.erase(std::remove(send_sockets_.begin(), send_sockets_.end(), socket), send_sockets_.end());
}

void TCPServer::Poll() noexcept
{
    const size_t max_events{ 1 + sockets_.size() };

    for (auto socket : disconnected_sockets_) { Del(socket); }

    const int n{ epoll_wait(efd_, events_, max_events, 0) };
    if(n == 0)
    {
        LOG_WARN("Something went wrong in the server");
    }

    bool have_new_connections{ false };
    for (int i{ 0 }; i < n; i++) {
        epoll_event &event{ events_[i] };
        TCPSocket *socket{ reinterpret_cast<TCPSocket *>(event.data.ptr) };
        if (event.events & EPOLLIN) {
            if (socket == &listener_socket_) {
                LOG_INFO("EPOLLIN linstener_socket:{}", socket->fd_);
                have_new_connections = true;
                continue;
            }
            LOG_INFO("EPOLLIN socket: {}", socket->fd_);
            if (std::find(receive_sockets_.begin(), receive_sockets_.end(), socket) == receive_sockets_.end()) {
                receive_sockets_.push_back(socket);
            }
        }
        if (event.events & EPOLLOUT) {
            LOG_INFO("EPOLLOUT socket: {}", socket->fd_);
            if (std::find(send_sockets_.begin(), send_sockets_.end(), socket) == send_sockets_.end()) { send_sockets_.push_back(socket); }
        }
        if (event.events & (EPOLLERR | EPOLLHUP)) {
            LOG_INFO("EPOLERR socket: {}", socket->fd_);
            if (std::find(disconnected_sockets_.begin(), disconnected_sockets_.end(), socket) == disconnected_sockets_.end()) {
                disconnected_sockets_.push_back(socket);
            }
        }
    }

    while (have_new_connections) {
        LOG_INFO("Have new connection");
        sockaddr_storage addr;
        socklen_t addr_len{ sizeof(addr) };
        const int fd = accept(listener_socket_.fd_, reinterpret_cast<sockaddr *>(&addr), &addr_len);
        if (fd == -1) { break; }

        FAIL_FATAL(SetNonBlocking(fd) && SetNoDelay(fd), SigmaxExitCodes::INTERNAL_ERROR, "Failed to set non-blocking or no-delay on socket: {}", fd);
        LOG_INFO("Accepted socket: {}", fd);

        TCPSocket *socket{ new TCPSocket() };
        socket->fd_ = fd;
        socket->recv_callback_ = recv_callback_;
        FAIL_FATAL(EpollAdd(socket), SigmaxExitCodes::INTERNAL_ERROR, "Unable to add socket, error:{}", std::strerror(errno));

        if (std::find(sockets_.begin(), sockets_.end(), socket) == sockets_.end()) { sockets_.push_back(socket); }
        if (std::find(receive_sockets_.begin(), receive_sockets_.end(), socket) == receive_sockets_.end()) {
            receive_sockets_.push_back(socket);
        }
    }
}
void TCPServer::SendAndRecv() noexcept
{
    auto recv{ false };
    for (auto socket : receive_sockets_) {
        if (socket->SendAndRecv()) { recv = true; }
    }
    if (recv) { recv_finished_callback_(); }
    for (auto socket : send_sockets_) { socket->SendAndRecv(); }
}

}// namespace sigmax

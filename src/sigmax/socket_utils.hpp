#pragma once

#include <string_view>
#include <string>

#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

namespace sigmax {

constexpr int kMaxTCPServerBacklog{ 1024 };
std::string GetIfaceIP(const std::string_view &iface);

/// @brief sets the socket to non-blocking
bool SetNonBlocking(const int fd);

/// @brief Disabling Nagle's algorithm
bool SetNoDelay(const int fd);
bool SetNoDelay(const int fd);
bool SetSOTimestamp(const int fd);
bool WouldBlock();
bool SetMcastTTL(const int fd, const int ttl);
bool SetTTL(const int fd, const int ttl);
bool Join(const int fd, const std::string &ip, const std::string &iface, const int port);
int CreateSocket(const std::string &t_ip,
    const std::string &iface,
    const int port,
    const bool is_udp,
    const bool is_blocking,
    const bool is_listening,
    const int ttl,
    const bool needs_so_timestamp);

}// namespace sigmax

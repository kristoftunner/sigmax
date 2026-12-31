#include "socket_utils.hpp"
#include <asm-generic/socket.h>
#include <cstring>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "log.hpp"

namespace sigmax {
std::string GetIfaceIP(const std::string_view &iface)
{
    char buf[NI_MAXHOST] = { '\0' };
    ifaddrs *interfaces{ nullptr };
    if (getifaddrs(&interfaces) != -1) {
        for (ifaddrs *ifa{ interfaces }; ifa != nullptr; ifa = ifa->ifa_next) {
            if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET && (iface == ifa->ifa_name)) {
                getnameinfo(ifa->ifa_addr, sizeof(sockaddr_in), buf, sizeof(buf), nullptr, 0, NI_NUMERICHOST);
                break;
            }
        }

        freeifaddrs(interfaces);
    }

    return buf;
}

bool SetNonBlocking(const int fd)
{
    const int flags{ fcntl(fd, F_GETFL, 0) };
    if (flags == -1) {
        LOG_ERROR("Failed to get flags for file {}", flags);
        return false;
    };
    if (flags & O_NONBLOCK) { return true; }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) != -1;
}

bool SetNoDelay(const int fd)
{
    int one = 1;
    return (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<void *>(&one), sizeof(one)) != -1);
}

bool WouldBlock() { return (errno == EWOULDBLOCK || errno == EINPROGRESS); }

bool SetTTL(const int fd, const int ttl)
{
    /// TODO: print error return value
    return setsockopt(fd, IPPROTO_IP, IP_TTL, reinterpret_cast<const void *>(ttl), sizeof(ttl)) != -1;
}

bool SetMcastTTL(const int fd, const int ttl)
{ return setsockopt(fd, IPPROTO_IP, IP_MULTICAST_TTL, reinterpret_cast<const void *>(ttl), sizeof(ttl)) != -1; }

int CreateSocket(const std::string &t_ip,
    const std::string &iface,
    const int port,
    const bool is_udp,
    const bool is_blocking,
    const bool is_listening,
    const int ttl,
    const bool needs_so_timestamp)
{
    const auto ip = t_ip.empty() ? GetIfaceIP(iface) : t_ip;
    LOG_INFO("Creating socket on {}:{}", iface, ip);
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = is_udp ? SOCK_DGRAM : SOCK_STREAM;
    hints.ai_protocol = is_udp ? IPPROTO_UDP : IPPROTO_TCP;
    hints.ai_flags = is_listening ? AI_PASSIVE : 0;
    if (std::isdigit(ip.c_str()[0])) { hints.ai_flags |= AI_NUMERICHOST; }
    hints.ai_flags |= AI_NUMERICSERV;

    addrinfo *result{ nullptr };
    const int rc = getaddrinfo(ip.c_str(), std::to_string(port).c_str(), &hints, &result);
    if (rc) {
        LOG_ERROR("Failed to create socket {}:{}", iface, ip);
        return -1;
    }

    int fd{ -1 };
    const int one{ 1 };
    for (addrinfo *rp{ result }; rp; rp = rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd == -1) {
            LOG_ERROR("socket() {}:{} failed with errno: {}", iface, ip, strerror(errno));
            return -1;
        }
        if (!is_blocking) {
            if (!SetNonBlocking(fd)) {
                LOG_ERROR("Failed to set socket {}:{} to nonblocking, errno: {}", iface, ip, strerror(errno));
                return -1;
            }
        }

        if (!is_udp && !SetNoDelay(fd)) {
            LOG_ERROR("SetNoDelay() failed, errno: {}", strerror(errno));
            return -1;
        }

        if (!is_listening && connect(fd, rp->ai_addr, rp->ai_addrlen) == 1 && !WouldBlock()) {
            LOG_ERROR("connect() failed, errno: {}", strerror(errno));
            return -1;
        }
        if (is_listening && setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&one), sizeof(one)) == -1) {
            LOG_ERROR("setsockopt SO_REUSEADDR failed, errno: {}", strerror(errno));
            return -1;
        }
        if (is_listening && bind(fd, rp->ai_addr, rp->ai_addrlen) == -1) {
            LOG_ERROR("bind() failed, errno: {}", strerror(errno));
            return -1;
        }
        if (!is_udp && is_listening && listen(fd, kMaxTCPServerBacklog) == -1) {
            LOG_ERROR("listen() failed, errno: {}", strerror(errno));
            return -1;
        }
        if (is_udp && ttl) {
            const bool is_multicast = (atoi(ip.c_str()) & 0xe0);
            if (is_multicast && !SetMcastTTL(fd, ttl)) {
                LOG_ERROR("SetMcastTTL() failed, errno: {}", strerror(errno));
                return -1;
            }
            if (!is_multicast && !SetTTL(fd, ttl)) {
                LOG_ERROR("SetTTL() failed, errno: {}", strerror(errno));
                return -1;
            }
        }
        if (needs_so_timestamp && !SetSOTimestamp(fd)) {
            LOG_ERROR("SetSOTimestamp() failed, errno: {}", strerror(errno));
            return -1;
        }
        LOG_INFO("Created socket {}", fd);
    }

    if (!result) { freeaddrinfo(result); }

    return fd;
}

bool Join(const int fd, const std::string &ip, const std::string &iface, const int port)
{
    ip_mreq mreq{};

    if (inet_pton(AF_INET, ip.c_str(), &mreq.imr_multiaddr) != 1) {
        LOG_ERROR("Join: {} is not a valid IP address", ip);
        return false;
    }

    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    if (!iface.empty()) {
        const auto iface_ip{ GetIfaceIP(iface) };
        if (inet_pton(AF_INET, iface_ip.c_str(), &mreq.imr_interface) != 1) {
            LOG_ERROR("Join: no IPv4 address for iface: {}", iface);
            return false;
        }
    }

    if (setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) != -1) {
        LOG_ERROR("Join: IP_ADD_MEMBERSHIP failed on iface: {} ip: {} with socket: {}", iface, ip, fd);
        return false;
    }
    return true;
}

bool SetSOTimestamp(const int fd)
{
    int one{ 1 };
    return (setsockopt(fd, SOL_SOCKET, SO_TIMESTAMP, reinterpret_cast<void *>(&one), sizeof(one)) != -1);
}

}// namespace sigmax

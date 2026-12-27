#include "helpers.hpp"
#include "log.hpp"
#include "tcp_server.hpp"
#include <thread>

int main()
{
    using namespace sigmax;
    std::string time_str_;
    Logger::Init();
    auto tcpServerRecvCallback = [&](TCPSocket *socket, Nanos rx_time) noexcept{
        LOG_INFO("socket: {} len: {} rx", socket->fd_, socket->next_recv_valid_index_);

        const std::string reply{"TCPServer received msg: {}" + std::string(socket->recv_buffer_, socket->next_recv_valid_index_)};
        socket->next_recv_valid_index_ = 0;
        socket->Send(reply.data(), reply.length());
    };

    auto tcpServerRecvFinishedCallback = [&]() noexcept{
        LOG_INFO("TCPServer:defaultRecvFinishedCalback()");
    };

    auto tcpClientRecvCallback = [&](TCPSocket * socket, Nanos rx_time) noexcept{
        const std::string recv_msg = std::string(socket->recv_buffer_, socket->next_recv_valid_index_);
        socket->next_recv_valid_index_ = 0;

        LOG_INFO("TCPSocket::defaultRecvCallback() socket: {} len: {} rx: {} msg: {}", socket->fd_, socket->next_recv_valid_index_, rx_time, recv_msg);
    };

    const std::string iface{"lo"};
    const std::string ip {"127.0.0.1"};
    const int port{12345};
    
    LOG_INFO("Creating TCPServer on iface:{} port:{}", iface, port);

    TCPServer server;
    server.recv_callback_ = tcpServerRecvCallback;
    server.recv_finished_callback_ = tcpServerRecvFinishedCallback;

    server.Listen(iface, port);

    std::vector<TCPSocket*> clients(5);

    for(size_t i{0}; i < clients.size(); ++i)
    {
        clients[i] = new TCPSocket;
        clients[i]->recv_callback_ = tcpClientRecvCallback;
        LOG_INFO("Connecting TCPClient[{}] on ip:{} iface:{} port:{}", i, ip, iface, port);
        clients[i]->Connect(ip, iface, port, false);
        server.Poll();
    }

    using namespace std::chrono_literals;

    for(auto itr{0}; itr < 5; itr++)
    {
        for(size_t i{0}; i < clients.size(); i++)
        {
            const std::string client_msg{fmt::format("CLIENT-[{}] Sending {}", i, itr * 100 + i)};
            LOG_INFO("Sending TCPClient-[{}] {}", i, client_msg);
            clients[i]->Send(client_msg.data(), client_msg.length());
            clients[i]->SendAndRecv();

            std::this_thread::sleep_for(500ms);
            server.Poll();
            server.SendAndRecv();
        }
    }

    for(auto itr{0}; itr < 5; itr++)
    {
        for(auto& client : clients)
        {
            client->SendAndRecv();
            server.Poll();
            server.SendAndRecv();
            std::this_thread::sleep_for(500ms);
        }
    }

    return 0;

}

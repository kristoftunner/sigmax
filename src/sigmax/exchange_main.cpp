#include <boost/endian/detail/order.hpp>
#include <csignal>
#include <thread>

#include "client_request.hpp"
#include "client_response.hpp"
#include "constraints.hpp"
#include "market_data_publisher.hpp"
#include "market_update.hpp"
#include "matching_engine.hpp"
#include "sigmax_exit_codes.hpp"
#include "order_server.hpp"

using namespace sigmax;

MatchingEngine* matching_engine{nullptr};
MarketDataPublisher* market_data_publisher{nullptr};
OrderServer* order_server{nullptr};

void signal_handler(int){
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(10s); /// TODO: hardening - do not use these timers
    
    delete matching_engine;
    matching_engine = nullptr;
    delete market_data_publisher;
    market_data_publisher = nullptr;
    delete order_server;
    order_server = nullptr;


    std::this_thread::sleep_for(10s);
    std::_Exit(AsInt(SigmaxExitCodes::SUCCESS));
}

int main()
{
    Logger::Init();

    std::signal(SIGINT, signal_handler);

    constexpr const int sleep_time{100*1000};
    ClientRequestLFQueue client_requests(ME_MAX_CLIENT_UPDATES);
    ClientResposeLFQueue client_responses(ME_MAX_CLIENT_UPDATES);
    MEMarketUpdateLFQueue market_updates(ME_MAX_MARKET_UPDATES);

    LOG_INFO("Starting Matching Engine...");
    MatchingEngine* matching_engine{new MatchingEngine(&client_requests, &client_responses, &market_updates)};
    matching_engine->Start();

    const std::string mkt_pub_iface{"lo"};
    const std::string snap_pub_ip{"233.252.14.1"};
    const std::string inc_pub_ip{"233.252.14.3"};
    const int snap_pub_port{20000};
    const int inc_pub_port{20001};

    LOG_INFO("Starting market data publisher...");
    market_data_publisher = new MarketDataPublisher(&market_updates, mkt_pub_iface, snap_pub_port, inc_pub_ip, inc_pub_port);
    market_data_publisher->Start();

    const std::string order_gw_iface{"lo"};
    const int order_gw_prot{12345};
    
    LOG_INFO("Starting order server...");
    order_server = new OrderServer(&client_requests, &client_response, order_gw_iface, order_gw_port);
    order_server->Start();

    while(true){
        LOG_INFO("Sleeping for a few milliseconds..");
        usleep(sleep_time * 1000);
    }
}

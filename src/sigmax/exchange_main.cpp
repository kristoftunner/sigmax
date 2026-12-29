#include <csignal>
#include <thread>

#include "client_request.hpp"
#include "client_response.hpp"
#include "constraints.hpp"
#include "market_exchange.hpp"
#include "matching_engine.hpp"
#include "sigmax_exit_codes.hpp"
using namespace sigmax;

void signal_handler(int){
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(10s);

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
    while(true){
        LOG_INFO("Sleeping for a few milliseconds..");
        usleep(sleep_time * 1000);
    }
}

#pragma once

#include "client_request.hpp"
#include "client_response.hpp"
#include "market_exchange.hpp"

namespace sigmax {
class MatchingEngine final
{
public:
    MatchingEngine(ClientRequestLFQueue *client_requests, ClientResposeLFQueue *client_responses, MEMarketUpdateLFQueue *market_updates);
    MatchingEngine() = delete;
    MatchingEngine(const MatchingEngine &) = delete;
    MatchingEngine(MatchingEngine &&) = delete;
    MatchingEngine &operator=(const MatchingEngine &) = delete;
    MatchingEngine &operator=(MatchingEngine &&) = delete;
    ~MatchingEngine();

    void Start();
    void Stop() noexcept;
    void Run() noexcept;

private:
    OrderBookHashMap ticker_order_book_;
    ClientRequestLFQueue *incoming_requests_{ nullptr };
    ClientResposeLFQueue *outgoing_ogw_responses_{ nullptr };
    MEMarketUpdateLFQueue *outgoing_md_updates_{ nullptr };
    volatile bool run_{ false };

    std::string time_str_;
};
}// namespace sigmax

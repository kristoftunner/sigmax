#include "matching_engine.hpp"

#include "client_request.hpp"
#include "thread_wrapper.hpp"
#include "log.hpp"

namespace sigmax {
MatchingEngine::MatchingEngine(ClientRequestLFQueue *client_requests,
    ClientResposeLFQueue *client_responses,
    MEMarketUpdateLFQueue *market_updates)
    : incoming_requests_(client_requests), outgoing_ogw_responses_(client_responses), outgoing_md_updates_(market_updates)
{
    for (size_t i{ 0 }; i < ticker_order_book_.size(); ++i) { ticker_order_book_[i] = new MEOrderBook(i, this); }
}

MatchingEngine::~MatchingEngine()
{
    run_ = false;

    using namespace std::chrono_literals;

    outgoing_ogw_responses_ = nullptr;
    outgoing_md_updates_ = nullptr;

    for (auto &order_book : ticker_order_book_) {
        delete order_book;
        order_book = nullptr;
    }
}

void MatchingEngine::Start()
{
    run_ = true;
    FAIL_FATAL(CreateThread(-1, "Excahnge/MatchingEngine", [this]() { Run(); }) != nullptr,
        SigmaxExitCodes::INIT_ERROR,
        "Failed to start MatchingEngine thread");
}

void MatchingEngine::Stop() noexcept { run_ = false; }

void MatchingEngine::Run() noexcept
{
    LOG_INFO("MatchingEngine Run started");
    while (run_) {
        const MEClientRequest *const me_client_request{ incoming_requests_->GetNextToRead() };
        if (me_client_request) {
            LOG_INFO("Processing {}", me_client_request->ToString(*me_client_request));
            ProcessClientRequest(me_client_request);
            incoming_requests_->UpdateReadIndex();
        }
    }
}

}// namespace sigmax

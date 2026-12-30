#pragma once

#include "client_request.hpp"
#include "client_response.hpp"
#include "log.hpp"
#include "market_update.hpp"
#include "order_book.hpp"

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
    void ProcessClientRequest(const MEClientRequest *client_request)
    {
        /// TODO: harden with nullptr checks
        MEOrderBook *order_book{ ticker_order_book_[static_cast<size_t>(client_request->client_id_)] };
        switch (client_request->type_) {
        case ClientRequestType::NEW: {
            order_book->Add(client_request->client_id_,
                client_request->order_id_,
                client_request->ticker_id_,
                client_request->side_,
                client_request->price_,
                client_request->qty_);
        } break;
        case sigmax::ClientRequestType::CANCEL: {
            order_book->Cancel(client_request->client_id_, client_request->order_id_, client_request->ticker_id_);
        } break;
        default:
            LOG_FATAL("Recieved invalid client->request-type: {}", ConvertClientRequestTypeToString(client_request->type_));
            break;
        }
    }

    void SendClientResponse(const MEClientResponse *client_response) noexcept
    {
        LOG_INFO("Sending {}", MEClientResponse::ToString(*client_response));
        MEClientResponse* const next_write{outgoing_ogw_responses_->GetNextWriteTo()};
        *next_write = std::move(*client_response);
        outgoing_ogw_responses_->UpdateWriteIndex();
    }

    void SendMarketUpdate(const MEMarketUpdate* market_update) noexcept{
        LOG_INFO("Sending {}", MEMarketUpdate::ToString(*market_update));
        MEMarketUpdate* const next_write{outgoing_md_updates_->GetNextWriteTo()};
        *next_write = std::move(*market_update);
        outgoing_md_updates_->UpdateWriteIndex();
    }

private:
    OrderBookHashMap ticker_order_book_;
    ClientRequestLFQueue *incoming_requests_{ nullptr };
    ClientResposeLFQueue *outgoing_ogw_responses_{ nullptr };
    MEMarketUpdateLFQueue *outgoing_md_updates_{ nullptr };
    volatile bool run_{ false };

    std::string time_str_;
};
}// namespace sigmax

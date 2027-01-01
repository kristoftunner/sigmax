#pragma once

#include <sstream>

#include "helpers.hpp"
#include "order_type.hpp"
#include "spsc_queue.hpp"

namespace sigmax {

#pragma pack(push, 1)
enum class ClientResponseType : uint8_t { INVALID = 0, ACCEPTED = 1, CANCELED = 2, FILLED = 3, CANCEL_REJECTED = 4 };
std::string ConvertClientResponseTypeToString(const ClientResponseType type);

struct MEClientResponse
{
    ClientResponseType type_{ ClientResponseType::INVALID };
    ClientId client_id_{ ClientId_INVALID };
    TickerId ticker_id_{ TickerId_INVALID };
    OrderId client_order_id{ OrderId_INVALID };///< ID that the client sent to the server in the request
    OrderId market_order_id_{ OrderId_INVALID };///< Unique order ID in the market, internally specified by the matching engine
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    Qty exec_qty{ Qty_INVALID };///< how much qty is was executed in the event corresponding to this response
    Qty leaves_qty_{ Qty_INVALID };///< How much the original order`s quantity is left

    static std::string ToString(const MEClientResponse &response)
    {
        std::stringstream ss;
        ss << "MEClientResponse" << "[" << "type:" << ConvertClientResponseTypeToString(response.type_)
           << " client:" << ConvertClientIDToString(response.client_id_) << " ticker:" << ConvertTickerIDToString(response.ticker_id_)
           << " coid:" << ConvertOrderIDToString(response.client_order_id) << " moid:" << ConvertOrderIDToString(response.market_order_id_)
           << " side:" << ConvertSideToString(response.side_) << " price:" << ConvertPriceToString(response.price_)
           << " exec_qty:" << ConvertQtyToString(response.exec_qty) << " leaves_qty:" << ConvertQtyToString(response.leaves_qty_) << "] ";
        return ss.str();
    }
};

struct OMClientResponse
{
    size_t seq_num_{ 0 };
    MEClientResponse me_client_response_;

    static std::string ToString(const OMClientResponse &response)
    {
        std::stringstream ss;
        ss << "OMClientResponse" << "[" << "seq::" << response.seq_num_ << " " << MEClientResponse::ToString(response.me_client_response_)
           << "] ";
        return ss.str();
    }
};
#pragma pack(pop)

using ClientResposeLFQueue = LFQueue<MEClientResponse>;

}// namespace sigmax
template<> struct fmt::formatter<sigmax::MEClientResponse> : sigmax::ConverterFormatter<sigmax::MEClientResponse::ToString>
{
};
template<> struct fmt::formatter<sigmax::OMClientResponse> : sigmax::ConverterFormatter<sigmax::OMClientResponse::ToString>
{
};

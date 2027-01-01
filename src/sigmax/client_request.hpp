#pragma once

#include "helpers.hpp"
#include "order_type.hpp"
#include "spsc_queue.hpp"

namespace sigmax {
#pragma pack(push, 1)
enum class ClientRequestType : uint8_t { INVALID = 0, NEW = 1, CANCEL = 2 };

std::string ConvertClientRequestTypeToString(const ClientRequestType type);

/// @brief structure to be used by the order server coming from clients and forwarded to the matching engine
struct MEClientRequest
{
    ClientId client_id_{ ClientId_INVALID };
    TickerId ticker_id_{ TickerId_INVALID };
    OrderId order_id_{ OrderId_INVALID };
    Price price_{ Price_INVALID };
    Side side_{ Side::INVALID };
    Qty qty_{ Qty_INVALID };
    ClientRequestType type_{ ClientRequestType::INVALID };

    static std::string ToString(const MEClientRequest &request)
    {
        std::stringstream ss;
        ss << "MEClientRequest" << "[" << "type:" << ConvertClientRequestTypeToString(request.type_)
           << " client:" << ConvertClientIDToString(request.client_id_) << " ticker:" << ConvertTickerIDToString(request.ticker_id_)
           << " oid:" << ConvertOrderIDToString(request.order_id_) << " side:" << ConvertSideToString(request.side_)
           << " qty:" << ConvertQtyToString(request.qty_) << " price:" << ConvertPriceToString(request.price_) << "] ";
        return ss.str();
    }
};

struct OMClientRequest
{
    size_t seq_num_{ 0 };
    MEClientRequest me_client_request_;

    static std::string ToString(const OMClientRequest &request)
    {
        std::stringstream ss;
        ss << "OMClientRequest" << "[" << "seq::" << request.seq_num_ << " " << MEClientRequest::ToString(request.me_client_request_)
           << "] ";
        return ss.str();
    }
};
#pragma pack(pop)

using ClientRequestLFQueue = LFQueue<MEClientRequest>;

}// namespace sigmax
template<> struct fmt::formatter<sigmax::MEClientRequest> : sigmax::ConverterFormatter<sigmax::MEClientRequest::ToString>
{
};
template<> struct fmt::formatter<sigmax::OMClientRequest> : sigmax::ConverterFormatter<sigmax::OMClientRequest::ToString>
{
};

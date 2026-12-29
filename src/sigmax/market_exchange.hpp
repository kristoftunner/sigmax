#pragma once

#include <sstream>

#include "order_type.hpp"
#include "spsc_queue.hpp"

namespace sigmax {

#pragma pack(push, 1)
enum class MarketUpdateType : uint8_t { INVALID = 0, ADD = 1, MODIFY = 2, CANCEL = 3, TRADE = 4 };

inline std::string ConvertMarketUpdateTypeToString(const MarketUpdateType type)
{
    switch (type) {
    case sigmax::MarketUpdateType::INVALID:
        return "INVALID";
    case sigmax::MarketUpdateType::ADD:
        return "ADD";
    case sigmax::MarketUpdateType::MODIFY:
        return "MODIFY";
    case sigmax::MarketUpdateType::CANCEL:
        return "CANCEL";
    case sigmax::MarketUpdateType::TRADE:
        return "TRADE";
    default:
        return "UNKOWN";
    }
}

struct MEMarketUpdate
{
    MarketUpdateType type_{ MarketUpdateType::INVALID };
    OrderId order_id_{ OrderId_INVALID };
    TickerId ticker_id_{ TickerId_INVALID };
    Side side_{ Side::INVALID };
    Price price_{ Price_INVALID };
    Qty qty_{ Qty_INVALID };
    Priority priority_{ Priority_INVALID };///< Priority of the order in the FIFO for the orders at the same price level

    static std::string ToString(const MEMarketUpdate &update)
    {
        std::stringstream ss;
        ss << "MEMarketUpdate" << "[" << "type:" << ConvertMarketUpdateTypeToString(update.type_)
           << " order:" << ConvertOrderIDToString(update.order_id_) << " ticker:" << ConvertTickerIDToString(update.ticker_id_)
           << " side:" << ConvertSideToString(update.side_) << " qty:" << ConvertQtyToString(update.qty_)
           << " price:" << ConvertPriceToString(update.price_) << " priority:" << ConvertPriorityToString(update.priority_) << "] ";
        return ss.str();
    }
};
#pragma pack(pop)

using MEMarketUpdateLFQueue = LFQueue<MEMarketUpdate>;
}// namespace sigmax

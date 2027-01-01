#pragma once

#include <sstream>

#include "helpers.hpp"
#include "order_type.hpp"
#include "spsc_queue.hpp"

namespace sigmax {

#pragma pack(push, 1)
enum class MarketUpdateType : uint8_t {
    INVALID = 0,
    CLEAR = 1,
    ADD = 2,
    MODIFY = 3,
    CANCEL = 4,
    TRADE = 5,
    SNAPSHOT_START = 6,
    SNAPSHOT_END = 7
};

inline std::string ConvertMarketUpdateTypeToString(const MarketUpdateType type)
{
    switch (type) {
    case sigmax::MarketUpdateType::INVALID:
        return "INVALID";
    case sigmax::MarketUpdateType::CLEAR:
        return "CLEAR";
    case sigmax::MarketUpdateType::ADD:
        return "ADD";
    case sigmax::MarketUpdateType::MODIFY:
        return "MODIFY";
    case sigmax::MarketUpdateType::CANCEL:
        return "CANCEL";
    case sigmax::MarketUpdateType::TRADE:
        return "TRADE";
    case sigmax::MarketUpdateType::SNAPSHOT_START:
        return "SNAPSHOT_START";
    case sigmax::MarketUpdateType::SNAPSHOT_END:
        return "SNAPSHOT_END";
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

/// @brief Market participant POD type
struct MDPMarketUpdate
{
    size_t seq_num_{ 0 };
    MEMarketUpdate me_market_update_;

    static std::string ToString(const MDPMarketUpdate &market_update)
    {
        std::stringstream ss;
        ss << "MDPMarketUpdate" << "[" << "seq:" << market_update.seq_num_ << " "
           << MEMarketUpdate::ToString(market_update.me_market_update_) << "] ";
        return ss.str();
    }

};
#pragma pack(pop)

using MEMarketUpdateLFQueue = LFQueue<MEMarketUpdate>;
using MDPMarketUpdateLFQueue = LFQueue<MDPMarketUpdate>;
}// namespace sigmax
template<> struct fmt::formatter<sigmax::MEMarketUpdate> : sigmax::ConverterFormatter<sigmax::MEMarketUpdate::ToString>
{
};
template<> struct fmt::formatter<sigmax::MDPMarketUpdate> : sigmax::ConverterFormatter<sigmax::MDPMarketUpdate::ToString>
{
};

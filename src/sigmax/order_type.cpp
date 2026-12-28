#include "order_type.hpp"

#include <map>

#include "helpers.hpp"
#include "log.hpp"
#include "sigmax_exit_codes.hpp"

namespace sigmax {

//TickerId StrToSymbol(const std::string_view &symbol_str)
//{
//    static const std::map<TickerId, std::string> symbol_map{ { TickerId::BNBBTC, "BNBBTC" }, { TickerId::BNBUSDT, "BNBUSDT" } };
//
//    for (const auto &key : symbol_map) {
//        if (key.second == symbol_str) { return key.first; }
//    }
//
//    /// Failed to find requested symbol, something is got really wrong -> exiting
//    LOG_FATAL("Wrong or not registered symbol: {}", symbol_str);
//    std::_Exit(AsInt(SigmaxExitCodes::BINANCE_API_ERROR));
//}

const std::string ConvertOrderIDToString(OrderId id)
{
    if (id == OrderId_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(id);
    }
}

const std::string ConvertTickerIDToString(TickerId id)
{
    if (id == TickerId_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(id);
    }
}
const std::string ConvertClientIDToString(ClientId id)
{
    if (id == ClientId_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(id);
    }
}
const std::string ConvertPriceToString(Price id)
{
    if (id == Price_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(id);
    }
}
const std::string ConvertQtyToString(Qty id)
{
    if (id == Qty_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(id);
    }
}
const std::string ConvertSideToString(const Side side)
{
    switch (side) {
    case Side::BUY:
        return "BUY";
    case Side::SELL:
        return "SELL";
    case Side::INVALID:
        return "INVALID";
    default:
        return "UNKNOWN";
    }
}

}// namespace sigmax

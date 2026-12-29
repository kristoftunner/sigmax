#include "order_type.hpp"

#include <map>

#include "helpers.hpp"
#include "log.hpp"
#include "sigmax_exit_codes.hpp"

namespace sigmax {

TickerId StrToSymbol(const std::string_view &symbol_str)
{
    return -1;
}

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

const std::string ConvertPriorityToString(Priority prio)
{
    if (prio == Priority_INVALID) {
        return "INVALID";
    } else {
        return std::to_string(prio);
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

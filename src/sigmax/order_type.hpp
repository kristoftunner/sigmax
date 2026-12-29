#pragma once
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "helpers.hpp"

namespace sigmax {

enum class Side : std::uint8_t { BUY, SELL, INVALID };
enum class OrderState : std::uint8_t { NEW, PARTIAL, FILLED, CANCELLED };

using Timestamp = int64_t;
using OrderId = uint64_t;// using an int because of the undefined overflow behavour of uints
using TickerId = int32_t;
using ClientId = int32_t;
using Price = int64_t;
using Qty = uint32_t;
using Priority = uint32_t;

constexpr OrderId OrderId_INVALID{ std::numeric_limits<OrderId>::max() };
constexpr TickerId TickerId_INVALID{ std::numeric_limits<TickerId>::max() };
constexpr ClientId ClientId_INVALID{ std::numeric_limits<ClientId>::max() };
constexpr Price Price_INVALID{ std::numeric_limits<Price>::max() };
constexpr Qty Qty_INVALID{ std::numeric_limits<Qty>::max() };
constexpr Priority Priority_INVALID{ std::numeric_limits<Priority>::max() };

constexpr const int64_t kFixedPointShift{ 100000000 };

// TODO: use better instrument id
// lets use a string for now for the instrument ID and use an enum or an integer later with a proper
// perf analysis
struct BidsAsks
{
    int64_t price;
    int64_t quantity;
};

struct BookDepthUpdate
{
    Timestamp event_ts;
    TickerId symbol;// later probably this should be an enum
    int64_t first_update_id;
    int64_t final_update_id;
    std::vector<BidsAsks> bids;
    std::vector<BidsAsks> asks;
};

struct BookInitData
{
    Timestamp event_ts;
    TickerId symbol;// later probably this should be an enum
    uint32_t update_id;
    std::vector<BidsAsks> bids;
    std::vector<BidsAsks> asks;
};

TickerId StrToSymbol(const std::string_view &symbol_str);
const std::string ConvertOrderIDToString(const OrderId id);
const std::string ConvertTickerIDToString(const TickerId id);
const std::string ConvertClientIDToString(const ClientId id);
const std::string ConvertPriceToString(const Price id);
const std::string ConvertQtyToString(const Qty id);
const std::string ConvertSideToString(const Side side);
const std::string ConvertPriorityToString(const Priority prio);

}// namespace sigmax


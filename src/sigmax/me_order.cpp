#include "me_order.hpp"
#include "order_type.hpp"

namespace sigmax {
std::string MEOrder::ToString(const MEOrder &order)
{
    std::stringstream ss;
    ss << "MEOrder" << "[" << "ticker:" << ConvertTickerIDToString(order.ticker_id_)
       << " client:" << ConvertClientIDToString(order.client_id_) << " ticker:" << ConvertTickerIDToString(order.ticker_id_)
       << " coid:" << ConvertOrderIDToString(order.client_order_id_) << " moid:" << ConvertOrderIDToString(order.market_order_id_)
       << " side:" << ConvertSideToString(order.side_) << " qty:" << ConvertQtyToString(order.qty_)
       << " price:" << ConvertPriceToString(order.price_) << " priority:" << ConvertPriorityToString(order.priority_) << "] ";
    return ss.str();
}

}// namespace sigmax

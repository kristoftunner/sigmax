#include "me_order_book.hpp"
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

std::string MEOrdersAtPrice::ToString(const MEOrdersAtPrice &orders)
{
    std::stringstream ss;
    ss << "MEOrdersAtPrice" << "["
       << " side:" << ConvertSideToString(orders.side_) << " price:" << ConvertPriceToString(orders.price_)
       << " first_me_order_:" << (orders.first_order_ ? orders.first_order_->ToString(*orders.first_order_) : " ")
       << " prev_entry_:" << (orders.prev_entry_ ? orders.prev_entry_->ToString(*orders.prev_entry_) : " ")
       << " next_entry_:" << (orders.next_entry_ ? orders.next_entry_->ToString(*orders.next_entry_) : " ") << "] ";
    return ss.str();
}

}// namespace sigmax

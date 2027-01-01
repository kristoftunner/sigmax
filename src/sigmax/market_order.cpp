#include "market_order.hpp"
#include "order_type.hpp"

namespace sigmax {
std::string MarketOrder::ToString(const MarketOrder &order)
{
    std::stringstream ss;
    ss << "MarketOrder" << "[" << "oid:" << ConvertOrderIDToString(order.order_id_) << " side:" << ConvertSideToString(order.side_)
       << " price:" << ConvertPriceToString(order.price_) << " qty:" << ConvertQtyToString(order.qty_)
       << " prio:" << ConvertPriorityToString(order.priority_)
       << " prev:" << ConvertOrderIDToString((order.prev_order_ ? order.prev_order_->order_id_ : OrderId_INVALID))
       << " next:" << ConvertOrderIDToString((order.next_order_ ? order.next_order_->order_id_ : OrderId_INVALID)) << "] ";
    return ss.str();
}

std::string MarketOrdersAtPrice::ToString(const MarketOrdersAtPrice &orders)
{
    std::stringstream ss;
    ss << "MarketOrdersAtPrice" << "["
       << " side:" << ConvertSideToString(orders.side_) << " price:" << ConvertPriceToString(orders.price_)
       << " first_mkt_order_:" << (orders.first_mkt_order_ ? orders.first_mkt_order_->ToString(*orders.first_mkt_order_) : " ")
       << " prev_entry_:" << (orders.prev_entry_ ? orders.prev_entry_->ToString(*orders.prev_entry_) : " ")
       << " next_entry_:" << (orders.next_entry_ ? orders.next_entry_->ToString(*orders.next_entry_) : " ") << "] ";
    return ss.str();
}

std::string BBO::ToString(const BBO &bbo)
{
    std::stringstream ss;
    ss << "BBO{" << ConvertQtyToString(bbo.bid_qty_) << "@" << ConvertPriceToString(bbo.bid_price_) << "X"
       << ConvertPriceToString(bbo.ask_price_) << "@" << ConvertQtyToString(bbo.ask_qty_) << "}";
    return ss.str();
}

}// namespace sigmax

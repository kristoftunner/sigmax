#include "client_response.hpp"
#include "order_type.hpp"

namespace sigmax {
std::string ConvertClientResponseTypeToString(const ClientResponseType type)
{
    switch (type) {
    case sigmax::ClientResponseType::INVALID:
        return "INVALID";
    case sigmax::ClientResponseType::ACCEPTED:
        return "ACCEPTED";
    case sigmax::ClientResponseType::CANCELED:
        return "CANCELED";
    case sigmax::ClientResponseType::FILLED:
        return "FILLED";
    case sigmax::ClientResponseType::CANCEL_REJECTED:
        return "CANCEL_REJECTED";
    default:
        return "UNKOWN";
    }
}

}// namespace sigmax

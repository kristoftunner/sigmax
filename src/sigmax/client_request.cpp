#include "client_request.hpp"

namespace sigmax {
std::string ConvertClientRequestTypeToString(const ClientRequestType type)
{
    switch (type) {
    case ClientRequestType::CANCEL:
        return "CANCEL";
    case ClientRequestType::INVALID:
        return "INVALID";
    case ClientRequestType::NEW:
        return "NEW";
    default:
        return "UNKOWN";
    }
}

}// namespace sigmax

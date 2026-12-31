#include "sigmax_exit_codes.hpp"

#include <map>

namespace sigmax {

const std::string_view ConvertSigmaxExitCodeToString(const SigmaxExitCodes code)
{
    static std::map<SigmaxExitCodes, std::string_view> exit_code_mapping{
        { SigmaxExitCodes::SUCCESS, "SIGMAX_SUCCESS" },
        { SigmaxExitCodes::INIT_ERROR, "INIT_ERROR" },
        { SigmaxExitCodes::MEMPOOL_ERROR, "MEMPOOL_ERROR" },
        { SigmaxExitCodes::BINANCE_API_ERROR, "BINANCE_API_ERROR" },
        { SigmaxExitCodes::INTERNAL_ERROR, "INTERNAL_ERROR" },
    };

    const auto it{ exit_code_mapping.find(code) };
    if (it == exit_code_mapping.end()) { return "UNKNOWN_EXIT_CODE"; }
    return it->second;
}
}// namespace sigmax

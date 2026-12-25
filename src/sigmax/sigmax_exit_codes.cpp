#include "sigmax_exit_codes.hpp"

namespace sigmax {

const std::string_view ConvertSigmaxExitCodeToString(const SigmaxExitCodes code)
{
    static std::map<SigmaxExitCodes, std::string_view> exit_code_mapping{
        { SigmaxExitCodes::SUCCESS, "SIGMAX_SUCCESS" },
        { SigmaxExitCodes::MEMPOOL_ERROR, "MEMPOOL_ERROR" },
        { SigmaxExitCodes::BINANCE_API_ERROR, "BINANCE_API_ERROR" },
    };

    const auto it{ exit_code_mapping.find(code) };
    if (it == exit_code_mapping.end()) {
        std::_Exit(AsInt(code));
    } else {
        return it->second;
    }
}
}// namespace sigmax

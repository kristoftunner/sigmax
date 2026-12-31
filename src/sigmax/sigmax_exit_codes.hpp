#pragma once

#include <string_view>

#include "helpers.hpp"

namespace sigmax {
/// @brief Unix convention 0 - success, 1-127 for internal errors, 128-255 for signals
/// @details When adding new exit codes, DO NOT CHANGE THE EXISTING ONES
enum class SigmaxExitCodes : int {
    SUCCESS = 0,
    /// @note Internal errors
    INIT_ERROR = 10,
    MEMPOOL_ERROR = 20,
    BINANCE_API_ERROR = 100,
    INTERNAL_ERROR = 127,
};

const std::string_view ConvertSigmaxExitCodeToString(const SigmaxExitCodes code);

}// namespace sigmax

template<> struct fmt::formatter<sigmax::SigmaxExitCodes> : sigmax::ConverterFormatter<sigmax::ConvertSigmaxExitCodeToString>
{
};

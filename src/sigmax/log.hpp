#pragma once
#include <cstdio>
#include <cstdlib>
#include <memory>

#include <fmt/format.h>

#include <spdlog/fmt/ostr.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/spdlog.h>

#include "helpers.hpp"
#include "sigmax_exit_codes.hpp"

namespace sigmax {

// TODO: create a logger for each module at some point
// TODO: add __LINE__ __FILE__ and __FUNCTION__ macros, set up spdlog 
// The init check lives in GetLogger() so every macro gets it and the macros stay single expressions
// (safe inside unbraced if/else).
#define LOG_DEBUG(...) ::sigmax::Logger::GetLogger()->debug(__VA_ARGS__)
#define LOG_INFO(...) ::sigmax::Logger::GetLogger()->info(__VA_ARGS__)
#define LOG_WARN(...) ::sigmax::Logger::GetLogger()->warn(__VA_ARGS__)
#define LOG_ERROR(...) ::sigmax::Logger::GetLogger()->error(__VA_ARGS__)
#define LOG_FATAL(...) ::sigmax::Logger::GetLogger()->critical(__VA_ARGS__)

class Logger
{
public:
    static void Init();
    static bool IsInitialized() { return s_initialized; }

    /// @brief Returns the global logger.
    /// @details Terminates the process with SigmaxExitCodes::INIT_ERROR if Init() was not called first,
    /// instead of dereferencing a null logger.
    static std::shared_ptr<spdlog::logger> GetLogger()
    {
        if (!s_initialized) [[unlikely]] {
            std::fputs("sigmax: Logger used before Logger::Init() was called\n", stderr);
            std::_Exit(AsInt(SigmaxExitCodes::INIT_ERROR));
        }
        return s_logger;
    }

    // template<typename... Args> static void Debug(Args &&...args) { s_logger->debug(std::forward<Args>(args)...); }

    // template <typename FormatSrtingType, typename... Args>
    // static void Info(FormatSrtingType&& first, Args&&... rest)
    //{
    //     s_logger->info(std::forward<FormatSrtingType>(first), std::forward<Args>(rest)...);
    // }

    // template<typename... Args> static void Warn(Args &&...args) { s_logger->warn(std::forward<Args>(args)...); }

    // template<typename... Args> static void Error(Args &&...args) { s_logger->error(std::forward<Args>(args)...); }

private:
    static std::shared_ptr<spdlog::logger> s_logger;
    static inline bool s_initialized{ false };
};
}// namespace sigmax

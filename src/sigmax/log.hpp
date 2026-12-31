#pragma once
#include <cassert>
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

/// @brief Terminate the process if @p cond is false (an unrecoverable runtime error, active in every build type).
/// @details Logs @p cond, file, line, @p exit_code and the fmt-formatted message with LOG_FATAL, flushes the log,
///          then exits with @p exit_code (a SigmaxExitCodes). In debug builds (NDEBUG not defined) it asserts first,
///          so a debugger stops at the failure; without a debugger that aborts (SIGABRT) instead of using @p exit_code.
///          The message is only formatted on failure. Usage:
///          FAIL_FATAL(fd >= 0, SigmaxExitCodes::INIT_ERROR, "socket() failed: {}", std::strerror(errno));
#define FAIL_FATAL(cond, exit_code, ...)                     \
    do {                                                     \
        if (!(cond)) [[unlikely]] {                          \
            LOG_FATAL("FAIL_FATAL({}) at {}:{} exit code {}: {}", \
                #cond,                                       \
                __FILE__,                                    \
                __LINE__,                                    \
                exit_code,                                   \
                fmt::format(__VA_ARGS__));                   \
            ::sigmax::FatalExit(exit_code);                  \
        }                                                    \
    } while (0)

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

/// @brief Exit path of FAIL_FATAL: flush the log, assert in debug builds, then _Exit with @p code.
[[noreturn]] inline void FatalExit(const SigmaxExitCodes code) noexcept
{
    Logger::GetLogger()->flush();
    assert(false && "FAIL_FATAL reached, see the log for details");
    std::_Exit(AsInt(code));
}
}// namespace sigmax

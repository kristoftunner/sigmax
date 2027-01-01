#include "log.hpp"
#include "spdlog/sinks/stdout_color_sinks.h"

namespace sigmax {
std::shared_ptr<spdlog::logger> Logger::s_logger;

void Logger::Init()
{
    if (!s_initialized) {
        // [2026-12-31 16:23:52] [tcp_server.cpp]:[21] [info] message; only the severity is colored
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%s]:[%#] [%^%l%$] %v");
        s_logger = spdlog::stdout_color_mt("core");
        s_logger->set_level(spdlog::level::info);
        s_initialized = true;
    }
}
}// namespace sigmax

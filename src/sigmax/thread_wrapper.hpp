#include <cstdint>
#include <sched.h>
#include <string_view>
#include <utility>
#include <chrono>

#include <pthread.h>

#include "log.hpp"

namespace sigmax {

bool SetCpuAffinity(const uint32_t cpuid, const pthread_t &t, const std::string_view &name);

template<typename F, typename... Args>
[[nodiscard]] auto CreateThread(const uint32_t cpuid, const std::string_view &name, F &&func, Args &&...args)
{
    std::atomic<bool> failed{ false };
    std::atomic<bool> running{false};
    auto thread_body = [&] {
        pthread_t t = pthread_self();
        if (cpuid >= 0 && SetCpuAffinity(cpuid, t, name)) {
            LOG_ERROR("Failed to set affinity");
            failed = false;
            return false;
        }
        LOG_INFO("Set core affinitiy to {} for thread {}({})", cpuid, name, t);

        running = true; 
        std::invoke(F(std::forward<Args>(args)...));
    };

    std::thread* t{new std::thread(thread_body)};

    while(!running && !failed)
    {
        using namespace std::literals::chrono_literals;
        std::this_thread::sleep_for(1s);
    }

    if(failed){
        t->join();
        delete t;
        t = nullptr;
    }

    return t;
}

}// namespace sigmax

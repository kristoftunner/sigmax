#include <cstdint>
#include <sched.h>
#include <string_view>
#include <utility>
#include <iostream>

#include <pthread.h>

#include "log.hpp"

namespace sigmax {

bool SetCpuAffinity(const int cpuid, const pthread_t &t, const std::string_view &name);

/// TODO: use a unique_ptr instead of raw pointers
template<typename F, typename... Args>
[[nodiscard]] auto CreateThread(const int cpuid, const std::string_view &name, F &&func, Args &&...args)
{
    std::atomic<bool> failed{ false };
    std::atomic<bool> running{ false };
    auto thread_body = [&running, &failed, cpuid, &name, func = std::forward<F>(func), ... args = std::forward<Args>(args)]() mutable {
        pthread_t t = pthread_self();
        if (cpuid >= 0 && !SetCpuAffinity(cpuid, t, name)) {
            failed = true;
            return false;
        }

        running = true;
        std::invoke(std::move(func), std::move(args)...);
        return true;
    };

    std::thread *t{ new std::thread(std::move(thread_body)) };

    while (!running && !failed) {
        using namespace std::literals::chrono_literals;
        std::this_thread::sleep_for(10ms); /// TODO: remove this sleep for lazy spinlock
    }

    if (failed) {
        t->join();
        delete t;
        t = nullptr;
    }

    return t;
}

}// namespace sigmax

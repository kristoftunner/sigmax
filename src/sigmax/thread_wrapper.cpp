#pragma once

#include "thread_wrapper.hpp"

namespace sigmax {
bool SetCpuAffinity(const uint32_t cpuid, const pthread_t &t, const std::string_view &name)
{
    /// TODO: check for good cpuid
    pthread_attr_t attrs{};
    cpu_set_t cset;
    CPU_ZERO(&cset);
    CPU_SET(cpuid, &cset);
    const int ret{ pthread_setaffinity_np(t, sizeof(cset), &cset) };
    if (ret < 0) {
        LOG_ERROR("Failed to set cpu affinity({}) to thread: {}", cpuid, name);
        return false;
    }

    return true;
}

}// namespace sigmax

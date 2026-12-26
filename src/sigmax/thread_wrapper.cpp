#pragma once

#include "thread_wrapper.hpp"

#include <cpuid.h>
#include <sched.h>

namespace sigmax {
bool SetCpuAffinity(const int cpuid, const pthread_t &t, const std::string_view &name)
{

    cpu_set_t set;
    int allowed_count{ 0 };
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        allowed_count = CPU_COUNT(&set);// CPU_ISSET(id, &set) tests one ID
    } else {
        return false;
    }
    if(cpuid >= allowed_count)
    {
        LOG_ERROR("Trying to set higher CPU affinity ({}) than allowed ({})", cpuid, allowed_count - 1);
        return false;
    }

    /// TODO: check for good cpuid
    cpu_set_t cset;
    CPU_ZERO(&cset);
    CPU_SET(cpuid, &cset);
    const int ret{ pthread_setaffinity_np(t, sizeof(cset), &cset) };
    if (ret != 0) {
        LOG_ERROR("Failed to set cpu affinity({}) to thread: {}", cpuid, name);
        return false;
    } else {
        LOG_INFO("Set core affinitiy to {} for thread {}({})", cpuid, name, t);
        return true;
    }
}

}// namespace sigmax

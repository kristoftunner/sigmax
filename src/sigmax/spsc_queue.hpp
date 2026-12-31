#pragma once

#include <atomic>
#include <stdlib.h>
#include <vector>

#include "helpers.hpp"
#include "log.hpp"

namespace sigmax {

/// TODO: there is a big bug here, we dont check if write index overflows and overwriting the last reads - this might be a design question
template<typename T> class LFQueue
{
public:
    explicit LFQueue(const size_t size) : data_(size) {}
    LFQueue() = delete;
    LFQueue(const LFQueue &) = delete;
    LFQueue(LFQueue &&) = delete;
    LFQueue &operator=(const LFQueue &) = delete;
    LFQueue &operator=(LFQueue &&) = delete;

    /// @brief Contract: 1) get the next read pointer -> 2) consume/process the data, do not store it internally in the client -> 3) update
    /// the read index
    T *GetNextToRead() { return write_idx_ == read_idx_ ? nullptr : &data_[read_idx_]; }

    /// @brief this step invalidates the pointer got from GetNextRead function
    void UpdateReadIndex() noexcept
    {
        read_idx_ = (read_idx_ + 1) % data_.size();
        FAIL_FATAL(num_elements_ != 0, SigmaxExitCodes::INTERNAL_ERROR, "Read an invalid in: {}", pthread_self());
        num_elements_--;
    }

    /// @brief Get the pointer to write to before updating the queue state
    T *GetNextWriteTo() { return &data_[write_idx_]; }

    void UpdateWriteIndex()
    {
        write_idx_ = (write_idx_ + 1) % data_.size();
        num_elements_++;
    }
    size_t Size() const { return num_elements_.load(); }

private:
    std::atomic<size_t> read_idx_{ 0 };
    std::atomic<size_t> write_idx_{ 0 };
    std::atomic<size_t> num_elements_{ 0 };
    std::vector<T> data_;
};
}// namespace sigmax

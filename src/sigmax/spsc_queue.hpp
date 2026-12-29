#pragma once

#include <atomic>
#include <stdlib.h>
#include <vector>

#include "helpers.hpp"

namespace sigmax {

template<typename T> class LFQueue
{
public:
    explicit LFQueue(const size_t size) : data_(size) {}
    LFQueue() = delete;
    LFQueue(const LFQueue &) = delete;
    LFQueue(LFQueue &&) = delete;
    LFQueue &operator=(const LFQueue &) = delete;
    LFQueue &operator=(LFQueue &&) = delete;

    /// @brief get and consume the read value(user side)
    /// @return nullptr if no data left in the queue - the user has to make sure that UpdateReadIndex is not called if nullptr is got from
    /// this
    T *GetNextToRead() const { return write_idx_ == read_idx_ ? nullptr : &data_[read_idx_]; }

    void UpdateReadIndex() noexcept
    {
        read_idx_ = (read_idx_ + 1) % data_.size();
        ASSERT(num_elements_ != 0, fmt::format("Read an invalid in: {}", std::to_string(pthread_self())));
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

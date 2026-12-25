#pragma once

#include <iterator>
#include <utility>
#include <vector>

#include "log.hpp"

/// @note memory pool with fixed sized allocations(?)
/// fixed or dynamic size? -> lets use fixed-size mempool

namespace sigmax {

template<typename T> class MemPool
{
public:
    explicit MemPool(const size_t elems)
    {
        data_.resize(elems);
        if (elems == 0) {
            next_free_index_ = -1;
        } else {
            next_free_index_ = 0;
        }
    }
    ~MemPool() {}
    MemPool(const MemPool &) = delete;
    MemPool(const MemPool &&) = delete;
    MemPool operator=(const MemPool &) = delete;
    MemPool operator=(MemPool &&) = delete;

    struct MemObject
    {
        T data{};
        bool is_free_{ false };
    };

    /// @brief allocate a single element
    template<typename... Args> T *allocate(Args &&...args)
    {
        if (next_free_index_ < 0) {
            LOG_ERROR("MemPool(elements:{}, size:{}) is out of memory", data_.size(), sizeof(T));
            return nullptr;
        }
        void *block{ &data_[next_free_index_] };
        T *const ret = new (block) T(std::forward<Args>(args)...);
        data_[next_free_index_].is_free_ = false;
        /// @note running forward for looking the next free element - there are definetely much more sofisticated implementations
        const size_t starting_index{ next_free_index_ };
        do {
            next_free_index_ = (next_free_index_ + 1) % data_.size();
            if (data_[next_free_index_].is_free_) { break; }
        } while (next_free_index_ != starting_index);
        if (next_free_index_ == starting_index) { next_free_index_ = -1; }
        return ret;
    }
    bool free(const T *const data)
    {
        const intptr_t idx{(reintepret_cast<const void* const>(data) - reinterpret_cast<const void* const>(data_.data())) / sizeof(MemObject)};
        if (idx < 0 || idx >= data_.size()) {
            LOG_ERROR("Tried to free non-resident data at {:p}", data);
            return false;
        }
        next_free_index_ = idx;
        data_[next_free_index_].is_free_ = true;
        return true;
    }

private:
    int next_free_index_;
    std::vector<MemObject> data_;
};
}// namespace sigmax

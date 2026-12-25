#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

#include <fmt/format.h>

#include "log.hpp"

namespace sigmax {

/// @brief Fixed-size memory pool: storage for `capacity` objects of type T is reserved up front, objects are only
/// constructed on allocate() and destroyed on free().
/// @note finding the next free slot is a linear forward scan - there are definitely more sophisticated implementations
template<typename T> class MemPool
{
public:
    explicit MemPool(const std::size_t capacity) : slots_(capacity)
    {
        if (capacity > 0) { next_free_index_ = 0; }
    }
    ~MemPool()
    {
        for (Slot &slot : slots_) {
            if (!slot.is_free) { std::destroy_at(slot.ptr()); }
        }
    }
    MemPool(const MemPool &) = delete;
    MemPool(MemPool &&) = delete;
    MemPool &operator=(const MemPool &) = delete;
    MemPool &operator=(MemPool &&) = delete;

    /// @brief construct a single element in a free slot
    /// @return pointer to the new element, nullptr if the pool is full
    template<typename... Args> [[nodiscard]] T *allocate(Args &&...args)
    {
        if (!next_free_index_) {
            LOG_ERROR("MemPool(elements:{}, size:{}) is out of memory", slots_.size(), sizeof(T));
            return nullptr;
        }
        const std::size_t idx{ *next_free_index_ };
        Slot &slot{ slots_[idx] };
        // construct first: if T's constructor throws, the slot stays free
        T *const ret{ std::construct_at(slot.ptr(), std::forward<Args>(args)...) };
        slot.is_free = false;
        ++used_;
        next_free_index_ = FindFreeFrom(idx + 1);
        return ret;
    }

    /// @brief destroy an element previously returned by allocate() and give its slot back to the pool
    /// @return false (and nothing happens) for nullptr, pointers not owned by this pool and double frees
    bool free(const T *const data)
    {
        if (data == nullptr) { return false; }
        const std::optional<std::size_t> idx{ IndexOf(data) };
        if (!idx) {
            LOG_ERROR("Tried to free non-resident data at {}", fmt::ptr(data));
            return false;
        }
        Slot &slot{ slots_[*idx] };
        if (slot.is_free) {
            LOG_ERROR("Double free of data at {}", fmt::ptr(data));
            return false;
        }
        std::destroy_at(slot.ptr());
        slot.is_free = true;
        --used_;
        // reuse the slot just freed: it is likely still in cache
        next_free_index_ = *idx;
        return true;
    }

    [[nodiscard]] std::size_t capacity() const { return slots_.size(); }
    [[nodiscard]] std::size_t size() const { return used_; }
    [[nodiscard]] std::size_t available() const { return slots_.size() - used_; }
    [[nodiscard]] bool full() const { return used_ == slots_.size(); }
    [[nodiscard]] bool empty() const { return used_ == 0; }

private:
    struct Slot
    {
        // uninitialised storage: T does not need to be default constructible and no T is built before allocate()
        alignas(T) std::byte storage[sizeof(T)];
        bool is_free{ true };

        T *ptr() { return std::launder(reinterpret_cast<T *>(storage)); }
    };

    /// @brief first free slot at or after `start` (wrapping around), nullopt if the pool is full
    [[nodiscard]] std::optional<std::size_t> FindFreeFrom(const std::size_t start) const
    {
        if (full()) { return std::nullopt; }
        const std::size_t n{ slots_.size() };
        for (std::size_t i{ 0 }; i < n; ++i) {
            const std::size_t idx{ (start + i) % n };
            if (slots_[idx].is_free) { return idx; }
        }
        return std::nullopt;
    }

    /// @brief index of the slot `data` points to, nullopt if it does not point to the start of one of our slots
    [[nodiscard]] std::optional<std::size_t> IndexOf(const T *const data) const
    {
        // compare as integers: relational comparison of pointers into different arrays is unspecified
        const auto addr{ reinterpret_cast<std::uintptr_t>(data) };
        const auto begin{ reinterpret_cast<std::uintptr_t>(slots_.data()) };
        const auto end{ begin + slots_.size() * sizeof(Slot) };
        if (addr < begin || addr >= end) { return std::nullopt; }
        const std::uintptr_t offset{ addr - begin };
        if (offset % sizeof(Slot) != 0) { return std::nullopt; }
        return static_cast<std::size_t>(offset / sizeof(Slot));
    }

    std::vector<Slot> slots_;
    std::optional<std::size_t> next_free_index_;
    std::size_t used_{ 0 };
};
}// namespace sigmax

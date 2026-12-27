#pragma once

#include <chrono>
#include <iostream>
#include <ctime>
#include <functional>
#include <string_view>
#include <type_traits>

#include <fmt/format.h>

namespace sigmax {

/// @brief Cast a scoped enum to its underlying integral type.
/// @details Use this at every conversion site instead of writing static_cast<UnderlyingType>(...);
///          keeps the cast tied to the enum's declared underlying type even if it changes later.
template<typename E> constexpr auto AsInt(E e) noexcept -> std::underlying_type_t<E>
{
    static_assert(std::is_enum_v<E>, "AsInt requires an enum type");
    return static_cast<std::underlying_type_t<E>>(e);
}

/// @brief Base for fmt::formatter specializations that delegate to an existing converter.
/// @details Makes a type usable with fmt::format (and therefore the LOG_* macros). ConvertFn may be a free function
///          taking the value or a member function of it, and must return something convertible to std::string_view.
///          Inherits from fmt::formatter<std::string_view>, so string format specs such as "{:<20}" work too.
template<auto ConvertFn> struct ConverterFormatter : fmt::formatter<std::string_view>
{
    template<typename T, typename FormatContext> auto format(const T &value, FormatContext &ctx) const -> decltype(ctx.out())
    { return fmt::formatter<std::string_view>::format(std::invoke(ConvertFn, value), ctx); }
};

inline void ASSERT(bool cond, const std::string& msg) noexcept
{
    if(!cond)
    {
        std::cerr << msg << std::endl;
        std::_Exit(-1);
    }
}

inline auto GetCurrentNanos() noexcept
{ return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

inline auto &GetCurrentTimeStr(std::string *time_str)
{
    const auto time{ std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()) };
    time_str->assign(std::ctime(&time));
    if (!time_str->empty()) { time_str->at(time_str->length() - 1) = '\0'; }
    return *time_str;
}

using Nanos = int64_t;
constexpr const Nanos kNanosToMicros{ 1000 };
constexpr const Nanos kMicrosToMillis{ 1000 };
constexpr const Nanos kMillisToSecs{ 1000 };
constexpr const Nanos kNanosToMillis{ kNanosToMicros * kMicrosToMillis };
constexpr const Nanos kNanosToSecs{ kNanosToMillis * kMillisToSecs };

}// namespace sigmax

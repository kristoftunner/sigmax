#pragma once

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
    {
        return fmt::formatter<std::string_view>::format(std::invoke(ConvertFn, value), ctx);
    }
};

using Nanos = int64_t;

}// namespace sigmax

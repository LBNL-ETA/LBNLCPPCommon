#pragma once

#include <functional>
#include <optional>
#include <vector>

namespace lbnl
{
    //
    // Invokes the function with the contained value when the optional is engaged;
    // does nothing otherwise. For the common "optional field -> setter" pattern,
    // where the callable exists purely for its side effect (the monadic and_then
    // deliberately rejects void-returning functions).
    //
    template<typename T, typename Func>
    constexpr void apply_if_present(const std::optional<T> & value, Func && func)
    {
        if(value.has_value())
        {
            std::invoke(std::forward<Func>(func), value.value());
        }
    }

    //
    // Computes the average of a vector of std::optional<T>.
    // Ignores nullopt entries. Returns nullopt if all values are empty.
    //
    // Requires:
    // - T must support default construction, operator+=, and operator/ with scalar.
    //
    // Note: For integer types T, this performs integer division which truncates
    // the result. For example, average of {1, 2} returns 1, not 1.5.
    // Use floating-point types if precise averaging is required.
    //
    template<typename T>
    [[nodiscard]] constexpr std::optional<T> average_optional(const std::vector<std::optional<T>>& values)
    {
        T sum{};
        size_t count = 0;

        for (const auto& val : values)
        {
            if (val)
            {
                sum += *val;
                ++count;
            }
        }

        if (count == 0)
        {
            return std::nullopt;
        }

        return sum / static_cast<T>(count);
    }

} // namespace lbnl

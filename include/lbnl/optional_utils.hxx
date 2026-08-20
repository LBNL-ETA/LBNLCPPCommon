#pragma once

#include <functional>
#include <optional>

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

} // namespace lbnl
